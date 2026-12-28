from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(p): return (R/p).read_text(encoding='utf-8',errors='ignore')
def test_version_141():
    assert 'kEditorVersion = "1.41"' in read('include/omsi/editor_version.hpp')
    assert 'kNewsVersion = "1.41"' in read('include/omsi/updater.hpp')
def test_italian_stops_humps_campsites():
    assert 'parada_it_' in read('src/routegen/route_map_gen_marks.inc.cpp')
    assert 'Use::camp' in read('src/routegen/route_map_gen_green.inc.cpp')
    assert 'add_pitch' in read('src/routegen/route_map_gen_outdoors.inc.cpp')
    assert 'camp_site' in read('src/routegen/osm_data.cpp')
def test_no_warning_regressions():
    up=read('src/app/updater.cpp')
    assert 'std::getenv' not in up and 'env_cached("FEDITOR_NO_COUNT")' in up
    assert 'bool near_hump' in read('src/routegen/route_map_gen_build.inc.cpp')
    assert 'exchange(zturn[i], 0.f), h' not in read('src/editor/junction_gen.cpp')
def test_renew_sources_still_documented():
    # Renew files are untouched by the 1.41 merge; their presence is checked in repo docs.
    assert 'Luciano' in read('docs/merge-141-28-dicembre.md')
