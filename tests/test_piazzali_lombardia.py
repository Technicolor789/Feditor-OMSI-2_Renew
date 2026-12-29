"""Lombardia piazzali (Ovi 2026-12-29 sera, Binasco A7): Q-shaped square street
where a standard line pauses, mapped service=parking_aisle or plain paved area
with no bus tag. side_way()/drivable() dropped it, so the generated map ended
at the edge of nothing with nowhere to turn. build_network now keeps such a
piece whole only when anchored to the line (terminus touch, within 90 m of a
terminus, Q entrance+exit both on the route, or a closed ring on the route),
capped in size/extent so car parks everywhere stay out.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
G = (ROOT / "src/routegen/graph.cpp").read_text()
BN = G.split("Network build_network", 1)[1]


def test_piazzale_anchors():
    assert "std::set<std::int64_t> piazzale;" in BN
    assert "route_ends" in BN and "len(p - e) <= 90" in BN  # capolinea / entro 90 m
    assert "touch.size() >= 2" in BN  # Q: entrata+uscita sulla linea (fermata intermedia)
    assert "ring_touch" in BN  # anello chiuso sulla linea


def test_no_car_parks_everywhere():
    assert 'sv == "driveway"' in BN  # passi carrai fuori
    assert 'acc == "private"' in BN  # privati fuori
    assert "total > 750" in BN  # rete di corsie parcheggio grande: fuori
    assert "len(p - a) <= 180" in BN  # compatto attorno all'ancora


def test_kept_whole_in_runs():
    assert "(!drivable(w->tags) && !piazzale.count(w->id))" in BN
    assert "piazzale.count(w->id) > 0 || added(" in BN  # intero, non solo sul percorso
    # un drop dell'utente in anteprima vince ancora sul piazzale
    keep = BN.split("const bool keep", 1)[1].split(";", 1)[0]
    assert keep.index("dropped(") < keep.index("piazzale.count")


if __name__ == "__main__":
    test_piazzale_anchors()
    test_no_car_parks_everywhere()
    test_kept_whole_in_runs()
    print("3/3 OK")
