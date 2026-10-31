"""Hack flags retain relative patch selection and normalize macro names."""

from pathlib import Path

import pytest

from rotkit.build import clangd


@pytest.mark.parametrize(
    ("selection", "first", "second", "flat", "have_tables"),
    (
        ("flat", 0, 0, 1, 1),
        ("bugfix/first", 1, 0, 0, 1),
        ("bugfix/second", 0, 1, 0, 0),
        ("bugfix/first bugfix/second", 1, 1, 0, 1),
        ("bugfix bugfix/missing", 0, 0, 0, 0),
        ("", 0, 0, 0, 0),
    ),
)
def test_hack_defines(
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
    selection: str,
    first: int,
    second: int,
    flat: int,
    have_tables: int,
) -> None:
    for patch in ("flat", "bugfix/first", "bugfix/second"):
        (tmp_path / "patches" / patch).mkdir(parents=True)
    for patch in ("flat", "bugfix/first"):
        (tmp_path / "patches" / patch / "tables.c").touch()
    (tmp_path / "patches/notes.txt").touch()
    (tmp_path / "patches/bugfix/notes.txt").touch()
    (tmp_path / "patches/bugfix/tables.c").touch()
    (tmp_path / "patches/bugfix/second/deeper").mkdir()
    (tmp_path / "patches/bugfix/second/deeper/tables.c").touch()
    (tmp_path / "patches.cfg").write_text(f"{selection} # enabled patches\n")
    monkeypatch.setattr(clangd, "HACKS", tmp_path)
    assert clangd._hack_defines() == [
        f"-DHACK_bugfix_first={first}",
        f"-DHACK_bugfix_second={second}",
        f"-DHACK_flat={flat}",
        f"-DHACK_HAVE_TABLES={have_tables}",
    ]
