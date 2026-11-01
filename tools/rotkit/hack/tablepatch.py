"""Compiled data-table patches -> armips .org/.byte splices.

A data-table patch defines only the table data it changes, via the macros in hacks/tablepatch.h:

    TABLE_ENTRY(type, Table, index) = { ... };                 // one whole element
    TABLE_FIELD(type, Table, index, field) = value;            // one field of one element

Both macros emit a typed value and a `TablePatchMeta` destination in `.tablepatch`.
The metadata holds the numeric index, element stride, and field offset. This permits enum
indices without interpreting C names and validates field patches against the table's bounds.
The extractor emits armips fragments that splice the compiled values over the live table:

    .org CloakPrefixes + 0x0
        .byte 0xf4,0x04,0x03,...   ; CloakPrefixes[0] (12 B)
    .org EnemyTypeInfos + 0x1f4
        .byte 0x07                 ; EnemyTypeInfos[ENEMY_TYPE_SPIDER].family (1 B)

Input must be linked with hacks/tables.ld and --emit-relocs.
Pointer relocations may target absolute game symbols, not temporary-image storage.
<Table> resolves via build/game_symbols.inc.
Untouched entries and fields stay base ROM. Run by the Makefile hack recipe.
"""

import os
import re
import struct
import subprocess
import sys
import tempfile
from collections import namedtuple

from rotkit.stores import data_symbols

SECTION = ".tablepatch"
VALUE_PREFIX = "__tp_"
META_PREFIX = "__tpm_"
COUNT_RE = re.compile(r"\[(\d+)\]$")
META_FORMAT = "<III"
META_SIZE = struct.calcsize(META_FORMAT)

# One patched table region: table name, element index, where its bytes sit
# in SECTION, its byte offset within the table, its size, and a readable label.
Entry = namedtuple("Entry", "table index section_offset table_offset size label")
# One defined symbol: name and (address in SECTION, size). SECTION starts at address 0.
Symbol = namedtuple("Symbol", "name offset size")


def table_counts() -> dict[str, int]:
    """data-table name -> element count N, from the `<type>[N]` rows of config/data.cfg."""
    counts: dict[str, int] = {}
    for sym in data_symbols():
        match = COUNT_RE.search(sym.type)
        if match:
            counts[sym.name] = int(match.group(1))
    return counts


def validate_elf(obj: str) -> None:
    """Require a linked ARM ELF and reject pointer relocations into temporary storage."""
    with open(obj, "rb") as fh:
        header = fh.read(20)
    if (
        len(header) != 20
        or header[:6] != b"\x7fELF\x01\x01"
        or struct.unpack_from("<HH", header, 16) != (2, 40)  # ET_EXEC, EM_ARM
    ):
        sys.exit(
            "tablepatch: expected a linked ELF executable (ELF32 little-endian ARM), "
            "not a relocatable object. Link with hacks/tables.ld and --emit-relocs"
        )

    readelf = os.environ.get("READELF", "arm-none-eabi-readelf")
    result = subprocess.run(
        [readelf, "-rWs", obj],
        capture_output=True,
        text=True,
        check=True,
        env={**os.environ, "LC_ALL": "C"},
    )
    symbols: dict[int, tuple[str, str]] = {}
    checks: set[int] = set()
    relocations: list[tuple[int, int, str]] = []
    table = ""
    for line in result.stdout.splitlines():
        heading = re.match(r"(?:Relocation section|Symbol table) '([^']+)'", line)
        if heading:
            table = heading.group(1)
            continue
        parts = line.split()
        if table == ".symtab" and len(parts) >= 7 and parts[0].endswith(":"):
            index = parts[0][:-1]
            if index.isdigit():
                name = parts[7] if len(parts) > 7 else "<unnamed>"
                symbols[int(index)] = (name, parts[6])
                if name == "TablePatchRelocationCheck":
                    checks.add(int(parts[1], 16))
        elif table in (f".rel{SECTION}", f".rela{SECTION}") and len(parts) >= 3:
            if re.fullmatch(r"[0-9a-fA-F]+", parts[0]):
                offset, info = (int(value, 16) for value in parts[:2])
                relocations.append((offset, info >> 8, parts[2]))

    retained = {offset for offset, _, kind in relocations if kind == "R_ARM_ABS32"}
    if not checks or not checks <= retained:
        sys.exit(
            "tablepatch: missing relocation check records. "
            "Compile through hacks/tablepatch.h and link with --emit-relocs"
        )
    for offset, symbol_index, kind in relocations:
        # The header's check record deliberately points into .tablepatch.
        if offset in checks:
            continue
        target, section = symbols.get(symbol_index, ("<unknown>", "UND"))
        if section != "ABS":
            sys.exit(
                f"tablepatch: {SECTION}+0x{offset:x} references '{target}' "
                f"in section {section}. Only absolute game-symbol pointers are supported"
            )
        if kind != "R_ARM_ABS32":
            sys.exit(
                f"tablepatch: unsupported relocation {kind} to '{target}' "
                f"at {SECTION}+0x{offset:x} (expected R_ARM_ABS32)"
            )


def read_symbols(obj: str) -> list[Symbol]:
    """Every sized symbol in `obj`, via arm-none-eabi-nm."""
    nm = os.environ.get("NM", "arm-none-eabi-nm")
    res = subprocess.run(
        [nm, "-S", "--defined-only", obj], capture_output=True, text=True, check=True
    )
    symbols = []
    for line in res.stdout.splitlines():
        parts = line.split()
        if len(parts) != 4:  # value, size, type, name (unsized syms have 3 -> skip)
            continue
        value, size, _typ, name = parts
        symbols.append(Symbol(name, int(value, 16), int(size, 16)))
    return symbols


def read_section(obj: str, section: str = SECTION) -> bytes:
    """Raw bytes of `section` in `obj`, via arm-none-eabi-objcopy (empty if the section is absent)."""
    objcopy = os.environ.get("OBJCOPY", "arm-none-eabi-objcopy")
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as tmp_file:
        tmp_path = tmp_file.name
    try:
        subprocess.run(
            [objcopy, "-O", "binary", f"--only-section={section}", obj, tmp_path],
            check=True,
        )
        with open(tmp_path, "rb") as fh:
            return fh.read()
    finally:
        os.unlink(tmp_path)


def collect_entries(symbols: list[Symbol], section: bytes) -> list[Entry]:
    """Pair each typed value with its numeric destination metadata."""
    entries = []
    values = {}
    metas = {}
    for symbol in symbols:
        if symbol.name.startswith(VALUE_PREFIX):
            values[symbol.name[len(VALUE_PREFIX) :]] = symbol
        elif symbol.name.startswith(META_PREFIX):
            metas[symbol.name[len(META_PREFIX) :]] = symbol
        elif symbol.name.startswith("__tp"):
            sys.exit(f"tablepatch: cannot parse patch symbol {symbol.name}")
    for key, value in values.items():
        parts = key.split("__")
        if len(parts) not in (2, 3) or any(
            not re.fullmatch(r"[A-Za-z0-9_]+", part) for part in parts
        ):
            sys.exit(f"tablepatch: cannot parse patch symbol {value.name}")
        meta = metas.pop(key, None)
        if meta is None:
            sys.exit(
                f"tablepatch: {value.name} has no destination metadata "
                "(compile it through hacks/tablepatch.h)"
            )
        if (
            meta.size != META_SIZE
            or meta.offset < 0
            or meta.offset + META_SIZE > len(section)
        ):
            sys.exit(f"tablepatch: {meta.name} has invalid metadata in {SECTION}")
        index, stride, offset = struct.unpack_from(META_FORMAT, section, meta.offset)
        if stride == 0 or offset + value.size > stride:
            sys.exit(f"tablepatch: {value.name} extends beyond its {stride} B element")
        label = f"[{parts[1]}]"
        if len(parts) == 3:
            label += f".{parts[2]}"
        entries.append(
            Entry(
                parts[0],
                index,
                value.offset,
                index * stride + offset,
                value.size,
                label,
            )
        )
    if metas:
        sys.exit(f"tablepatch: metadata without a value: {', '.join(sorted(metas))}")
    return entries


def validate(entries: list[Entry], counts: dict[str, int]) -> None:
    """Exit on an unknown table, an out-of-range index, or overlapping patches."""
    ranges: dict[str, list[tuple[int, int, Entry]]] = {}
    for entry in entries:
        if entry.table not in counts:
            sys.exit(
                f"tablepatch: unknown table '{entry.table}' - add a config/data.cfg row for it first"
            )
        if not 0 <= entry.index < counts[entry.table]:
            sys.exit(
                f"tablepatch: {entry.table}[{entry.index}] out of range "
                f"(table has {counts[entry.table]} entries)"
            )
        if entry.size < 1:
            sys.exit(f"tablepatch: {entry.table} {entry.label} patches no bytes")
        ranges.setdefault(entry.table, []).append(
            (entry.table_offset, entry.size, entry)
        )
    for table, patches in ranges.items():
        patches.sort(key=lambda patch: patch[0])
        previous_end = -1
        previous: Entry | None = None
        for offset, size, entry in patches:
            if offset < previous_end:
                assert previous is not None
                sys.exit(f"tablepatch: {table} {entry.label} overlaps {previous.label}")
            previous_end = offset + size
            previous = entry


def emit(entries: list[Entry], section: bytes, out: str) -> None:
    """Write the armips fragment: one `.org <Table> + offset` / `.byte <patch>` per entry."""
    patches = []
    for entry in sorted(entries, key=lambda e: (e.table, e.table_offset)):
        data = section[entry.section_offset : entry.section_offset + entry.size]
        if entry.section_offset < 0 or len(data) != entry.size:
            sys.exit(
                f"tablepatch: {entry.table} {entry.label} truncated in {SECTION} "
                f"(want {entry.size} B at +0x{entry.section_offset:x}, got {len(data)})"
            )
        patches.append((entry, data))
    with open(out, "w") as fh:
        fh.write("; GENERATED by rotkit hack tablepatch - do not edit.\n")
        fh.write("; table splices: .org <Table> + byte offset ; .byte <patch>.\n\n")
        for entry, data in patches:
            fh.write(f".org {entry.table} + 0x{entry.table_offset:x}\n")
            fh.write(
                f"    .byte {','.join(f'0x{byte:02x}' for byte in data)}"
                f"   ; {entry.table}{entry.label} ({entry.size} B)\n"
            )


def run(obj: str, out: str) -> None:
    validate_elf(obj)
    symbols = read_symbols(obj)
    has_patch = any(symbol.name.startswith("__tp") for symbol in symbols)
    section = read_section(obj) if has_patch else b""
    entries = collect_entries(symbols, section)
    validate(entries, table_counts())
    emit(entries, section, out)
    print(
        f"wrote {os.path.relpath(out)}: {len(entries)} table "
        f"{'entry' if len(entries) == 1 else 'entries'}"
    )
