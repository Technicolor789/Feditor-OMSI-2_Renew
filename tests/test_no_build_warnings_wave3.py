"""Wave-3 build warnings: _wfopen sweep, DrawCB alignment, shadowing, UTF-8 coop."""
import pathlib, re
ROOT = pathlib.Path(__file__).resolve().parent.parent
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="ignore")
def test_no_dangerous_crt_outside_safe_crt():
    bad = []
    for base in ("src", "include"):
        for f in (ROOT / base).rglob("*"):
            if f.suffix not in (".cpp", ".hpp", ".h") or "third_party" in f.parts: continue
            if f.name == "safe_crt.hpp": continue
            for i, line in enumerate(f.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
                if re.search(r"\b(_wfopen|_wgetenv|getenv|fopen|sscanf|u8path)\s*\(", line) and "safe_crt::" not in line:
                    bad.append(f"{f.relative_to(ROOT)}:{i}:{line.strip()}")
    assert not bad, bad
def test_wfopen_helper_and_sites():
    assert "_wfopen_s" in read("include/omsi/safe_crt.hpp")
    for p in ("src/gfx/dx12/shader_cache.hpp", "src/gfx/dx12/o3d/internal.hpp", "src/editor/map_packager.cpp"):
        assert "safe_crt::wfopen" in read(p), p
def test_drawcb_explicit_padding():
    s = read("src/gfx/dx12/dx12_renderer.hpp")
    assert "char pad[256 - 2 * sizeof(f4f23ma::ma4)]" in s
    assert "static_assert(sizeof(DrawCB) == 256" in s
def test_shadowing_and_unused():
    assert "half_u" in read("src/gfx/dx12/o3d/tree_crown.cpp")
    assert "anchor_idx" not in read("src/map/map_tile_layout.cpp")
    coop = read("src/net/coop_session.cpp")
    assert "upnp_map(std::uint16_t map_port" in coop and "upnp_msg" in coop and "unmap_port" in coop
def test_coop_utf8_conversion():
    coop = read("src/net/coop_session.cpp")
    assert "ext = omsi::wide_to_utf8(we);" in coop
    assert "ext.assign(we.begin(), we.end())" not in coop
