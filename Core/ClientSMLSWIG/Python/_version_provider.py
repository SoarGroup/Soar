"""scikit-build-core dynamic version provider delegating to versioningit."""

from __future__ import annotations


from pathlib import Path


def dynamic_metadata(field: str, settings: dict[str, object] | None = None) -> str:
    if field != "version":
        msg = "Only the 'version' field is supported"
        raise ValueError(msg)
    import versioningit

    return versioningit.get_version(project_dir=Path(__file__).resolve().parent)
