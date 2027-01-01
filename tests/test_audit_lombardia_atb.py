import pathlib
B = pathlib.Path(__file__).resolve().parent.parent
ui = (B/"src/ui/route_import_window.cpp").read_text()
idx = (B/"src/routegen/line_index.inc.cpp").read_text()
osm = (B/"src/routegen/osm_data.cpp").read_text()
reg = (B/"tools/operator_registry.py").read_text()
src = (B/"tools/gtfs_sources.py").read_text()
def test_dropdown_zones():
    for z in ["Lombardia ATB Bergamo","Lombardia Brescia Trasporti","Lombardia TEB Tram Bergamo","Lombardia STIE","Lombardia FORTI","Lombardia SAL"]:
        assert z in idx, z
def test_panels_inapp():
    for s in ["ATB Bergamo CCISS NeTEx Asset 131309","ATB Bergamo nel CCISS Dataset 5486","Brescia Trasporti CCISS NeTEx Asset 132312","TEB Tram Bergamo nel CCISS","STIE nel CCISS","FORTI nel CCISS","ATB Bergamo PDF orari linee"]:
        assert s in ui, s
    assert "Asset/132312" in ui and "Asset/131309" in ui and "kCcissAtbAssetUrl, true" in ui and "open_source_url" not in ui
def test_registry_and_sources():
    assert "teb-bergamo" in reg and "Asset 132312" in reg
    assert "cciss-brescia-netex" in src and "cciss-atb-netex" in src and "Asset 131309" in reg
    assert '"132312") return "Brescia Trasporti"' in osm
    assert '"131309") return "ATB Bergamo"' in osm
if __name__ == "__main__":
    test_dropdown_zones(); test_panels_inapp(); test_registry_and_sources(); print("3/3 OK")
