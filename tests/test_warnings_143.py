import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
def t(p): return (R/p).read_text()
def test_c4834_sidecar_checked():
    s=t('src/map/map_geo_tools_part2.inc.cpp')
    assert s.count('if (!write_aerial_sidecar(')==5
    assert '\n        write_aerial_sidecar(' not in s
def test_c4834_ensure_checked():
    s=t('src/map/editor_map_workspace.cpp')
    assert s.count('if (!ensure_global_cfg_utf16(ws.actual_dir))')==6
def test_c5055_enum_cast():
    s=t('src/routegen/decor_shapes.cpp')
    assert '(static_cast<double>(p) + 0.5) / static_cast<double>(kPaints)' in s
    assert '0.3 / static_cast<double>(kPaints)' in s
    assert '(p + 0.5) / kPaints' not in s
def test_c4244_utf8():
    s=t('src/ui/editor_side_panel_views.cpp')
    assert 'WideCharToMultiByte(CP_UTF8' in s
    assert 'std::string url(buf' not in s and 'std::string key(buf' not in s
    assert 'wide_to_utf8(buf)' in s
def test_no_suppressions():
    for p in ['src/map/map_geo_tools_part2.inc.cpp','src/map/editor_map_workspace.cpp','src/routegen/decor_shapes.cpp','src/ui/editor_side_panel_views.cpp']:
        s=t(p)
        assert '4834' not in s and '5055' not in s
