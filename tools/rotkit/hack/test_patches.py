"""Patch discovery and Make selection flags."""

from pathlib import Path
import shutil
import subprocess

import pytest

from rotkit.hack.patches import discover_patches
from rotkit.paths import ROOT


@pytest.fixture
def patch_tree(tmp_path: Path) -> Path:
    root = tmp_path / "hacks/patches"
    for patch in ("flat", "bugfix/first", "bugfix/second"):
        directory = root / patch
        directory.mkdir(parents=True)
        (directory / f"{directory.name}.c").touch()
        (directory / "tables.c").touch()
    for nested in ("flat/deeper", "bugfix/first/deeper"):
        (root / nested).mkdir()
    (root / "notes.txt").touch()
    (root / "bugfix/notes.txt").touch()
    (tmp_path / "hacks/patches.cfg").write_text("flat # default\n")
    return root


def test_discovery(patch_tree: Path) -> None:
    assert discover_patches(patch_tree) == ["bugfix/first", "bugfix/second", "flat"]


def test_flat_only(tmp_path: Path) -> None:
    (tmp_path / "flat").mkdir()
    (tmp_path / "notes.txt").touch()
    assert discover_patches(tmp_path) == ["flat"]


def test_empty_category(tmp_path: Path) -> None:
    (tmp_path / "bugfix").mkdir()
    assert discover_patches(tmp_path) == []


@pytest.mark.parametrize(
    "selection",
    ("flat", "bugfix/first", "bugfix/second", "bugfix/first bugfix/second", ""),
)
def test_make_discovery_and_flags(patch_tree: Path, selection: str) -> None:
    make = shutil.which("make")
    if make is None:
        pytest.skip("needs GNU Make")
    work = patch_tree.parent.parent
    makefile = work / "inspect.mk"
    variables = ("PATCHES", "EQU", "DEF", "HAVE_TAB", "C_SRCS")
    makefile.write_text(
        f"include {ROOT / 'make/hack.mk'}\n"
        "inspect:\n"
        + "".join(f"\t@printf '%s\\n' '{name}=$({name})'\n" for name in variables)
    )
    result = subprocess.run(
        [
            make,
            "--no-print-directory",
            "-f",
            str(makefile),
            "inspect",
            f"HACKS={selection}",
        ],
        cwd=work,
        capture_output=True,
        text=True,
        check=True,
    )
    values = dict(line.split("=", 1) for line in result.stdout.splitlines())
    patches = discover_patches(patch_tree)
    assert values["PATCHES"].split() == patches
    selected = selection.split()
    flags = [(patch.replace("/", "_"), int(patch in selected)) for patch in patches]
    have_tables = int(bool(selected))
    assert values["EQU"].split() == [
        token
        for name, enabled in flags
        for token in ("-equ", f"HACK_{name}", str(enabled))
    ] + ["-equ", "HACK_HAVE_TABLES", str(have_tables)]
    assert values["DEF"].split() == [
        f"-DHACK_{name}={enabled}" for name, enabled in flags
    ] + [f"-DHACK_HAVE_TABLES={have_tables}"]
    assert values["HAVE_TAB"] == str(have_tables)
    assert values["C_SRCS"].split() == [
        f"hacks/patches/{patch}/{Path(patch).name}.c" for patch in sorted(selected)
    ]
