"""Discover flat patches and individual bugfix patches."""

from pathlib import Path


def discover_patches(root: Path) -> list[str]:
    """Return selectable paths relative to hacks/patches, excluding the category."""
    paths = [path for path in root.iterdir() if path.is_dir() and path.name != "bugfix"]
    paths.extend(path for path in (root / "bugfix").glob("*") if path.is_dir())
    return sorted(path.relative_to(root).as_posix() for path in paths)
