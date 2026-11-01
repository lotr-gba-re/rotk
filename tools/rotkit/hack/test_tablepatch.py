"""Standalone compiled table splices and malformed-input regressions."""

from collections.abc import Callable
from pathlib import Path
import shutil
import struct
import subprocess

import pytest

from rotkit.hack import tablepatch as tp
from rotkit.paths import ROOT


@pytest.fixture
def compile_patch(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> Callable[[str], Path]:
    for tool in ("gcc", "ld", "nm", "objcopy", "readelf"):
        executable = f"arm-none-eabi-{tool}"
        if shutil.which(executable) is None:
            pytest.skip(f"needs {executable}")
    monkeypatch.setenv("NM", "arm-none-eabi-nm")
    monkeypatch.setenv("OBJCOPY", "arm-none-eabi-objcopy")
    monkeypatch.setenv("READELF", "arm-none-eabi-readelf")
    monkeypatch.setattr(tp, "table_counts", lambda: {"DemoTable": 3})
    (tmp_path / "game_symbols.ld").write_text(
        "PROVIDE(demo_callback = 0x08012345);\nPROVIDE(DemoValues = 0x08123450);\n"
    )

    def compile_source(patches: str) -> Path:
        source = tmp_path / "patch.c"
        source.write_text(
            '#include "tablepatch.h"\n'
            "typedef struct DemoEntry {\n"
            "    u32 value;\n"
            "    void (*callback)(void);\n"
            "} DemoEntry;\n"
            "enum { INDEX = 2, ALIAS = 2 };\n"
            "extern void demo_callback(void);\n" + patches + "\n"
        )
        obj = tmp_path / "patch.o"
        linked = tmp_path / "patch.elf"
        subprocess.run(
            [
                "arm-none-eabi-gcc",
                "-c",
                "-std=gnu11",
                "-O2",
                "-mcpu=arm7tdmi",
                "-mthumb",
                "-I",
                str(ROOT / "hacks"),
                "-I",
                str(ROOT / "include"),
                str(source),
                "-o",
                str(obj),
            ],
            check=True,
        )
        subprocess.run(
            [
                "arm-none-eabi-ld",
                "--emit-relocs",
                "-T",
                str(ROOT / "hacks/tables.ld"),
                str(obj),
                "-o",
                str(linked),
            ],
            cwd=tmp_path,
            check=True,
        )
        return linked

    return compile_source


def test_enum_entry_and_linked_thumb_pointer(
    compile_patch: Callable[[str], Path], tmp_path: Path
) -> None:
    linked = compile_patch(
        "TABLE_ENTRY(DemoEntry, DemoTable, INDEX) = {0x11223344, demo_callback};"
    )
    section = tp.read_section(str(linked))
    entries = tp.collect_entries(tp.read_symbols(str(linked)), section)
    assert len(entries) == 1
    entry = entries[0]
    assert (entry.table, entry.index, entry.table_offset, entry.size, entry.label) == (
        "DemoTable",
        2,
        16,
        8,
        "[INDEX]",
    )
    assert section[entry.section_offset : entry.section_offset + 8] == struct.pack(
        "<II", 0x11223344, 0x08012345
    )
    out = tmp_path / "patch.inc"
    tp.run(str(linked), str(out))
    assert out.read_text().splitlines()[-2:] == [
        ".org DemoTable + 0x10",
        "    .byte 0x44,0x33,0x22,0x11,0x45,0x23,0x01,0x08   ; DemoTable[INDEX] (8 B)",
    ]


def test_field_preserves_other_bytes(
    compile_patch: Callable[[str], Path], tmp_path: Path
) -> None:
    linked = compile_patch(
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = demo_callback;"
    )
    section = tp.read_section(str(linked))
    entries = tp.collect_entries(tp.read_symbols(str(linked)), section)
    assert len(entries) == 1
    entry = entries[0]
    assert (entry.index, entry.table_offset, entry.size, entry.label) == (
        2,
        20,
        4,
        "[INDEX].callback",
    )
    original = bytes(range(24))
    patched = bytearray(original)
    patched[entry.table_offset : entry.table_offset + entry.size] = section[
        entry.section_offset : entry.section_offset + entry.size
    ]
    assert patched == original[:20] + struct.pack("<I", 0x08012345)
    out = tmp_path / "field.inc"
    tp.run(str(linked), str(out))
    assert out.read_text().splitlines()[-2:] == [
        ".org DemoTable + 0x14",
        "    .byte 0x45,0x23,0x01,0x08   ; DemoTable[INDEX].callback (4 B)",
    ]


@pytest.mark.parametrize("overlap", [False, True])
def test_enum_alias_ranges(
    compile_patch: Callable[[str], Path], tmp_path: Path, overlap: bool
) -> None:
    field = "value" if overlap else "callback"
    value = "2" if overlap else "demo_callback"
    linked = compile_patch(
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, value) = 1;\n"
        f"TABLE_FIELD(DemoEntry, DemoTable, ALIAS, {field}) = {value};"
    )
    out = tmp_path / "aliases.inc"
    if overlap:
        with pytest.raises(SystemExit, match="overlaps"):
            tp.run(str(linked), str(out))
        assert not out.exists()
    else:
        tp.run(str(linked), str(out))
        assert out.read_text().count(".org DemoTable +") == 2


def test_linked_game_data_pointer(
    compile_patch: Callable[[str], Path], tmp_path: Path
) -> None:
    linked = compile_patch(
        "typedef struct DataEntry { u32 value; const u32 *data; } DataEntry;\n"
        "extern const u32 DemoValues[4];\n"
        "TABLE_FIELD(DataEntry, DemoTable, INDEX, data) = &DemoValues[1];"
    )
    out = tmp_path / "data.inc"
    tp.run(str(linked), str(out))
    assert out.read_text().splitlines()[-2:] == [
        ".org DemoTable + 0x14",
        "    .byte 0x54,0x34,0x12,0x08   ; DemoTable[INDEX].data (4 B)",
    ]


def test_null_pointer(compile_patch: Callable[[str], Path], tmp_path: Path) -> None:
    linked = compile_patch("TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = 0;")
    out = tmp_path / "null.inc"
    tp.run(str(linked), str(out))
    assert out.read_text().splitlines()[-1] == (
        "    .byte 0x00,0x00,0x00,0x00   ; DemoTable[INDEX].callback (4 B)"
    )


@pytest.mark.parametrize(
    "patches",
    [
        "typedef struct DataEntry { u32 value; const u32 *data; } DataEntry;\n"
        "static const u32 payload[] = {0x11223344};\n"
        "TABLE_FIELD(DataEntry, DemoTable, INDEX, data) = payload;",
        "typedef struct DataEntry { u32 value; const u32 *data; } DataEntry;\n"
        "TABLE_FIELD(DataEntry, DemoTable, INDEX, data) = (const u32[]){0x11223344};",
        "typedef struct DataEntry { u32 value; const u32 *data; } DataEntry;\n"
        "TABLE_FIELD(DemoEntry, DemoTable, 0, value) = 1;\n"
        "TABLE_FIELD(DataEntry, DemoTable, INDEX, data) = &__tp_DemoTable__0__value;",
        "extern void weak_callback(void) __attribute__((weak));\n"
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = weak_callback;",
    ],
    ids=["local-array", "compound-literal", "patch-value", "undefined-weak"],
)
def test_unsupported_pointer_target(
    compile_patch: Callable[[str], Path], tmp_path: Path, patches: str
) -> None:
    linked = compile_patch(patches)
    out = tmp_path / "unsupported.inc"
    out.write_text("unchanged\n")
    with pytest.raises(SystemExit, match="Only absolute game-symbol pointers"):
        tp.run(str(linked), str(out))
    assert out.read_text() == "unchanged\n"


def test_empty_table_patch(
    compile_patch: Callable[[str], Path], tmp_path: Path
) -> None:
    linked = compile_patch("")
    out = tmp_path / "empty.inc"
    tp.run(str(linked), str(out))
    assert ".org" not in out.read_text().split("\n\n", 1)[1]


def test_multiple_table_objects(
    compile_patch: Callable[[str], Path], tmp_path: Path
) -> None:
    linked = compile_patch("TABLE_FIELD(DemoEntry, DemoTable, 0, value) = 1;")
    first = tmp_path / "first.o"
    shutil.copyfile(linked.with_suffix(".o"), first)
    linked = compile_patch(
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = demo_callback;"
    )
    subprocess.run(
        [
            "arm-none-eabi-ld",
            "--emit-relocs",
            "-T",
            str(ROOT / "hacks/tables.ld"),
            str(first),
            str(linked.with_suffix(".o")),
            "-o",
            str(linked),
        ],
        cwd=tmp_path,
        check=True,
    )
    out = tmp_path / "multiple.inc"
    tp.run(str(linked), str(out))
    assert out.read_text().count(".org DemoTable +") == 2


@pytest.mark.parametrize("callback", ["0", "demo_callback"])
def test_unlinked_object_rejected(
    compile_patch: Callable[[str], Path], tmp_path: Path, callback: str
) -> None:
    linked = compile_patch(
        f"TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = {callback};"
    )
    out = tmp_path / "unlinked.inc"
    with pytest.raises(SystemExit, match="expected a linked ELF executable"):
        tp.run(str(linked.with_suffix(".o")), str(out))
    assert not out.exists()


@pytest.mark.parametrize(
    "patches",
    [
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, value) = 1;",
        "TABLE_FIELD(DemoEntry, DemoTable, INDEX, callback) = 0;",
        "typedef struct DataEntry { u32 value; const u32 *data; } DataEntry;\n"
        "static const u32 payload[] = {0x11223344};\n"
        "TABLE_FIELD(DataEntry, DemoTable, INDEX, data) = payload;",
    ],
    ids=["scalar", "null", "local-pointer"],
)
@pytest.mark.parametrize("remove_after_link", [False, True])
def test_missing_relocation_records(
    compile_patch: Callable[[str], Path],
    tmp_path: Path,
    patches: str,
    remove_after_link: bool,
) -> None:
    linked = compile_patch(patches)
    if remove_after_link:
        subprocess.run(
            ["arm-none-eabi-objcopy", "--remove-section=.rel.tablepatch", str(linked)],
            check=True,
        )
    else:
        subprocess.run(
            [
                "arm-none-eabi-ld",
                "-T",
                str(ROOT / "hacks/tables.ld"),
                str(linked.with_suffix(".o")),
                "-o",
                str(linked),
            ],
            cwd=tmp_path,
            check=True,
        )
    out = tmp_path / "missing-relocations.inc"
    with pytest.raises(SystemExit, match="missing relocation check records"):
        tp.run(str(linked), str(out))
    assert not out.exists()
    out.write_text("unchanged\n")
    with pytest.raises(SystemExit, match="missing relocation check records"):
        tp.run(str(linked), str(out))
    assert out.read_text() == "unchanged\n"


@pytest.mark.parametrize("header", [b"", b"not an ELF file" + bytes(20)])
def test_invalid_elf_header(tmp_path: Path, header: bytes) -> None:
    obj = tmp_path / "invalid.elf"
    obj.write_bytes(header)
    out = tmp_path / "invalid.inc"
    with pytest.raises(SystemExit, match="expected a linked ELF executable"):
        tp.run(str(obj), str(out))
    assert not out.exists()


@pytest.mark.parametrize(
    ("table", "index", "message"),
    [
        ("Unknown", 2, "unknown table"),
        ("DemoTable", 3, "out of range"),
        ("DemoTable", -1, "out of range"),
    ],
)
def test_invalid_destination(table: str, index: int, message: str) -> None:
    with pytest.raises(SystemExit, match=message):
        tp.validate(
            [tp.Entry(table, index, 0, index * 8, 4, "[INDEX]")], {"DemoTable": 3}
        )


@pytest.mark.parametrize(
    ("symbols", "section", "message"),
    [
        ([tp.Symbol("__tp_DemoTable__INDEX", 12, 4)], b"", "no destination metadata"),
        (
            [tp.Symbol("__tpm_DemoTable__INDEX", 0, 12)],
            bytes(12),
            "metadata without a value",
        ),
        ([tp.Symbol("__tp_bad", 0, 4)], b"", "cannot parse patch symbol"),
        ([tp.Symbol("__tpbad", 0, 4)], b"", "cannot parse patch symbol"),
    ],
)
def test_unpaired_or_malformed_symbols(
    symbols: list[tp.Symbol], section: bytes, message: str
) -> None:
    with pytest.raises(SystemExit, match=message):
        tp.collect_entries(symbols, section)


@pytest.mark.parametrize(
    ("offset", "size", "section", "message"),
    [
        (0, 8, bytes(12), "invalid metadata"),
        (-1, 12, bytes(12), "invalid metadata"),
        (1, 12, bytes(12), "invalid metadata"),
        (0, 12, bytes(11), "invalid metadata"),
        (0, 12, struct.pack("<III", 2, 0, 0), "extends beyond"),
        (0, 12, struct.pack("<III", 2, 8, 5), "extends beyond"),
    ],
)
def test_invalid_metadata(offset: int, size: int, section: bytes, message: str) -> None:
    symbols = [
        tp.Symbol("__tp_DemoTable__INDEX", 12, 4),
        tp.Symbol("__tpm_DemoTable__INDEX", offset, size),
    ]
    with pytest.raises(SystemExit, match=message):
        tp.collect_entries(symbols, section)


def test_truncated_payload(tmp_path: Path) -> None:
    section = struct.pack("<III", 2, 8, 0) + b"\x01\x02\x03"
    symbols = [
        tp.Symbol("__tp_DemoTable__INDEX", 12, 4),
        tp.Symbol("__tpm_DemoTable__INDEX", 0, 12),
    ]
    entries = tp.collect_entries(symbols, section)
    tp.validate(entries, {"DemoTable": 3})
    out = tmp_path / "truncated.inc"
    out.write_text("unchanged\n")
    with pytest.raises(SystemExit, match="truncated.*want 4 B.*got 3"):
        tp.emit(entries, section, str(out))
    assert out.read_text() == "unchanged\n"
