"""Ultimo warning Rust + messaggio Ultralight, 28 dicembre 2026.

- rigid/body.rs: `force` e assegnato una sola volta in entrambi i rami di
  air_and_road e mai modificato dopo, quindi niente `mut`
  (warning unused_mut segnalato dalla build Windows di Ovi).
- CMake: Ultralight SDK e opzionale. Senza SDK la build continua e solo
  l'interfaccia web del map editor resta disattivata: il messaggio deve
  dirlo chiaramente e non essere un WARNING giallo.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
PATCH = (ROOT / "patches" / "openOMSI-feditor.patch").read_text()
CMAKE = (ROOT / "CMakeLists.txt").read_text()


def test_rust_body_force_not_mut():
    assert "+        let force;\n+        let mut torque = Vec3::ZERO;" in PATCH
    assert "+        let mut force;" not in PATCH
    assert "index cc8a6e7f3..ae13ac410" in PATCH


def test_cmake_ultralight_optional_status_not_warning():
    assert 'message(WARNING "Ultralight SDK not found' not in CMAKE
    assert "Ultralight SDK opzionale non trovato" in CMAKE
    assert "la build continua normalmente" in CMAKE
    assert "Optional Ultralight SDK not found" in CMAKE
    # il ramo con SDK resta: define + link solo se l'header esiste
    assert 'if(EXISTS "${OMSI_ULTRALIGHT_ROOT}/include/Ultralight/Ultralight.h")' in CMAKE
    assert "OMSI_ULTRALIGHT_UI=1" in CMAKE
