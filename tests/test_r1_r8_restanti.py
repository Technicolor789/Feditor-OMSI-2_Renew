import pathlib
R = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (R/p).read_text()
def test_eras_documented():
    s = read("include/omsi/versilia_eras.hpp")
    for x in ["1969","CLAP","2005","VaiBus","C.LU.B.","2012","CTT Nord","2021","Autolinee Toscane"]:
        assert x in s
def test_anticrash_1600():
    s = read("include/omsi/auto_area_events.hpp")
    assert "kMaxTiles = 1600" in s and "1800" not in s.split("kMaxTiles")[1][:50]
def test_cou():
    s = read("include/omsi/cou_services.hpp")
    assert "kMaxPerCategory = 3" in s and "simulat" in s
def test_duty_hof_placement_ibis():
    assert "240" in read("include/omsi/duty_plan.hpp")
    assert "synthetic" in read("include/omsi/hof_ibis_pack.hpp")
    assert "kMaxCantieriObjects = 64" in read("include/omsi/versilia_placement.hpp")
    assert "GameplayAdapter" in read("include/omsi/ibis_announce.hpp")
if __name__ == "__main__":
    test_eras_documented(); test_anticrash_1600(); test_cou()
    test_duty_hof_placement_ibis(); print("4/4 OK")
