import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
def read(p): return (R/p).read_text(errors='ignore')
def test_version_144():
    assert 'kEditorVersion = "1.44"' in read('include/omsi/editor_version.hpp')
    assert 'kNewsVersion = "1.44"' in read('include/omsi/updater.hpp')
def test_updater_counter_off():
    t=read('include/omsi/updater.hpp')
    assert 'OFF by default' in t and 'FEDITOR_RENEW_UPDATE_CHECK=1' in t and 'FEDITOR_RENEW_COUNT=1' in t
def test_no_new_getenv():
    for p in ['src/ui/imgui_overlay.cpp','src/net/coop_session.cpp']:
        assert 'std::getenv' not in read(p), p
def test_144_fixes_present():
    assert 'ConfigDebugHighlightIdConflicts' in read('src/ui/imgui_overlay.cpp')
    assert 'FEDITOR_COOP_DIR' in read('src/net/coop_session.cpp')
    assert 'New in 1.44' in read('README.md')
