import io, sys, zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gtfs_sources as g

def make_zip(tmp, start="20261216", end="20270105", feed_info=True):
    p = tmp / "feed.zip"
    files = {
        "agency.txt": "agency_id,agency_name,agency_url,agency_timezone\nAT,Autolinee Toscane,https://example.it,Europe/Rome\n",
        "routes.txt": "route_id,route_short_name\n21,21\n",
        "stops.txt": "stop_id,stop_name,stop_lat,stop_lon\n1,Piazza Mazzini,43.87,10.24\n",
        "trips.txt": "route_id,service_id,trip_id\n21,WKD,t1\n",
        "stop_times.txt": "trip_id,arrival_time,departure_time,stop_id,stop_sequence\nt1,08:00:00,08:00:00,1,1\n",
        "calendar.txt": f"service_id,monday,tuesday,wednesday,thursday,friday,saturday,sunday,start_date,end_date\nWKD,1,1,1,1,1,0,0,{start},{end}\n",
    }
    if feed_info:
        files["feed_info.txt"] = ("feed_publisher_name,feed_publisher_url,feed_lang,"
            f"feed_start_date,feed_end_date,feed_version\nRegione Toscana,https://dati.toscana.it,it,{start},{end},v1\n")
    with zipfile.ZipFile(p, "w") as z:
        for n, t in files.items(): z.writestr(n, t)
    return p

def test_validate_and_period(tmp_path):
    r = g.validate_gtfs(make_zip(tmp_path))
    assert r["ok"] and r["period"] == ["20261216", "20270105"]
    assert r["period_source"] == "feed_info.txt" and r["counts"]["routes"] == 1

def test_current_feed_never_relabelled_2005(tmp_path):
    r = g.validate_gtfs(make_zip(tmp_path))
    assert g.classify_year(r, 2026)["light"] == "verde"
    c = g.classify_year(r, 2005)
    assert c["light"] == "rosso" and "mai rietichettato" in c["why"]

def test_archived_feed_proves_its_year(tmp_path):
    r = g.validate_gtfs(make_zip(tmp_path, "20050901", "20060630"))
    assert g.classify_year(r, 2005, archived=True)["light"] == "verde"

def test_calendar_fallback_and_bad_zip(tmp_path):
    r = g.validate_gtfs(make_zip(tmp_path, feed_info=False))
    assert r["period_source"] == "calendar.txt"
    bad = tmp_path / "bad.zip"; bad.write_bytes(b"not a zip")
    assert g.validate_gtfs(bad)["ok"] is False

def test_catalog_filters(tmp_path):
    csv_text = (
        "id,data_type,provider,name,location.country_code,location.municipality,"
        "location.subdivision_name,urls.direct_download,urls.license,authentication_type,status,redirect.id,is_official\n"
        "mdb-1,gtfs,Autolinee Toscane,AT,IT,Viareggio,Toscana,https://x/gtfs.zip,https://x/lic,0,active,,true\n"
        "mdb-2,gtfs,KeyFeed,K,IT,Roma,Lazio,https://x/k.zip,,1,active,,\n"
        "mdb-3,gtfs,Old,O,IT,Pisa,Toscana,https://x/o.zip,,0,active,mdb-1,\n"
        "mdb-4,gtfs,French,F,FR,Paris,,https://x/f.zip,,0,active,,\n")
    rows = g.parse_catalog_csv(csv_text, "IT", "toscane")
    assert [r["id"] for r in rows] == ["mdb-1"]

def test_sources_for_viareggio():
    ids = [s.id for s in g.sources_for("Viareggio")]
    assert "at-toscana" in ids and "mobility-database-catalog" in ids
    assert all(s.url.startswith("https://") for s in g.SOURCES)
