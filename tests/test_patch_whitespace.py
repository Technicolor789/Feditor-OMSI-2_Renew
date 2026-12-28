"""Guard against the 10159 'trailing whitespace' git-apply warnings.

Root cause (28 Dec 2026): patches/openOMSI-feditor.patch has no trailing
whitespace on added lines in the repo, but on Windows with
core.autocrlf=true it was checked out as CRLF, and git apply reads the
CR at end of line as patch content, warning on every added line.

Fix: .gitattributes pins patches/*.patch to LF, and build.bat applies
with --whitespace=nowarn so an old CRLF copy cannot flood the log.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / "patches" / "openOMSI-feditor.patch"


def test_patch_is_lf_and_added_lines_have_no_trailing_whitespace():
    data = PATCH.read_bytes()
    assert b"\r" not in data, "patch must be LF-only (see .gitattributes)"
    bad = [
        i
        for i, line in enumerate(data.split(b"\n"), 1)
        if line.startswith(b"+")
        and not line.startswith(b"+++")
        and line.rstrip(b" \t") != line
    ]
    assert bad == [], f"added lines with trailing whitespace: {bad[:10]}"


def test_gitattributes_pins_patch_to_lf():
    attrs = (ROOT / ".gitattributes").read_text(encoding="utf-8")
    assert "patches/*.patch text eol=lf" in attrs


def test_build_bat_applies_without_whitespace_flood():
    bat = (ROOT / "build.bat").read_text(encoding="utf-8")
    assert 'apply --whitespace=nowarn "%OPENOMSI_PATCH%"' in bat
