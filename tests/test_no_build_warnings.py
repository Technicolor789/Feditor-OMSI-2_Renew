"""Warning di build segnalati da Ovi il 28 dicembre 2026: non devono tornare.

Controlli statici (la prova vera resta la build Windows):
- Rust two_wheels.rs: lim0 senza valore iniziale morto, niente `st` inutilizzato
  in rider_near;
- Rust rigid/body.rs: force senza valore iniziale morto e senza mut (assegnato una
  sola volta in entrambi i rami, mai modificato dopo), torque resta ZERO;
- C++ graph.cpp: niente `f` inutilizzato e niente shadowing dei nomi segnalati
  (d/at/ring/n) né degli altri trovati con -Wshadow nello stesso file.
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATCH = (ROOT / "patches" / "openOMSI-feditor.patch").read_text()
GRAPH = (ROOT / "src" / "routegen" / "graph.cpp").read_text()


def test_rust_two_wheels_lim0_no_dead_initial_value():
    assert "+        let mut lim0;\n+        let mut lim1 = half - edge;" in PATCH
    assert "let (mut lim0, mut lim1)" not in PATCH


def test_rust_two_wheels_rider_near_no_unused_st():
    m = re.search(r"fn rider_near.*?\n\+        let mut marks", PATCH, re.S)
    assert m and "let st = &c.state;" not in m.group(0)


def test_rust_body_force_no_dead_initial_value():
    assert "+        let force;\n+        let mut torque = Vec3::ZERO;" in PATCH
    assert "+        let mut force;" not in PATCH
    assert "let (mut force, mut torque) = (Vec3::ZERO, Vec3::ZERO);" not in PATCH.replace(
        "-        let (mut force, mut torque) = (Vec3::ZERO, Vec3::ZERO);", ""
    )


def test_cpp_graph_no_unused_f():
    assert "const auto& f = net.edges[s.e];" not in GRAPH


def test_cpp_graph_renamed_shadowed_names():
    for name in ("heading_dir", "along_at", "ring_need", "walls", "struct Hop"):
        assert name in GRAPH, name
    # i vecchi nomi che oscuravano parametro/locale, nelle forme segnalate
    assert "const V2d d = heading(w, i, step);" not in GRAPH
    assert "double at = 0, last = 0;" not in GRAPH
    assert "double at = 0, clear = -1, wide = 0;" not in GRAPH
    assert "const double ring = c.ring_r" not in GRAPH
    assert "int n = (std::min)(30," not in GRAPH
