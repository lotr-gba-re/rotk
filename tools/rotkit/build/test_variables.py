"""Helper headers are explicit, self-contained, and separate from public types."""

from pathlib import Path
import re
import shutil
import subprocess

import pytest

from rotkit.build import variables
from rotkit.paths import CARVED_INCLUDE, INCLUDE, ROOT

HELPER_HEADERS = sorted(
    path for root in (INCLUDE, ROOT / "hacks") for path in root.rglob("*_helpers.h")
)


def test_helper_headers_are_not_auto_included(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    include = tmp_path / "include"
    carved = tmp_path / "carved/include"
    for root in (include, carved):
        for name in (
            "types.h",
            "actor/lootPile.h",
            "font_helpers.h",
            "actor/lootPile_helpers.h",
        ):
            header = root / name
            header.parent.mkdir(parents=True, exist_ok=True)
            header.touch()
    output = tmp_path / "build/variables.h"
    monkeypatch.setattr(variables, "INCLUDE", include)
    monkeypatch.setattr(variables, "CARVED_INCLUDE", carved)
    monkeypatch.setattr(variables, "OUT", output)
    monkeypatch.setattr(
        variables, "data_rows", lambda: [("0x02000000", "g_TestValue", "u32")]
    )

    variables.run()

    generated = output.read_text()
    assert '#include "types.h"' in generated
    assert '#include "actor/lootPile.h"' in generated
    assert "_helpers.h" not in generated
    assert generated.index('#include "types.h"') < generated.index(
        "extern u32 g_TestValue;"
    )


def test_inline_helpers_have_module_headers() -> None:
    pattern = re.compile(r"^static inline [^\n]*?\b(\w+)\(", re.MULTILINE)
    for root in (ROOT / "src/c", INCLUDE, ROOT / "hacks"):
        for path in root.rglob("*"):
            if path.suffix not in (".c", ".h"):
                continue
            names = pattern.findall(path.read_text())
            if not names:
                continue
            assert path.name.endswith("_helpers.h"), path
            module = path.stem.removesuffix("_helpers")
            if path.parent.name in ("actor", "scene"):
                module = f"{path.parent.name}_{module}"
            assert all(name.startswith(f"{module}_") for name in names), (path, names)


@pytest.mark.parametrize(
    "header", HELPER_HEADERS, ids=lambda path: str(path.relative_to(ROOT))
)
def test_helper_headers_are_self_contained(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, header: Path
) -> None:
    compiler = shutil.which("arm-none-eabi-gcc")
    if compiler is None:
        pytest.skip("needs arm-none-eabi-gcc")
    monkeypatch.setattr(variables, "OUT", tmp_path / "variables.h")
    variables.run()

    subprocess.run(
        [
            compiler,
            "-std=gnu11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Wno-cast-function-type",
            "-fsyntax-only",
            f"-I{INCLUDE}",
            f"-I{CARVED_INCLUDE}",
            f"-I{tmp_path}",
            "-x",
            "c",
            "-",
        ],
        input=f'#include "{header}"\n',
        text=True,
        capture_output=True,
        check=True,
    )
