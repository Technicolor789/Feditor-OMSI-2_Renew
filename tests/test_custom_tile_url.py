from pathlib import Path
root = Path(__file__).resolve().parents[1]
cpp = (root / "src/map/map_geo_tools.cpp").read_text(encoding="utf-8")
ui = (root / "src/ui/map_editor_imgui_panel.cpp").read_text(encoding="utf-8")
guide = (root / "assets/provider-tile-personalizzati.txt").read_text(encoding="utf-8")
assert (root / "docs/provider-tile-personalizzati.txt").read_bytes() == (root / "assets/provider-tile-personalizzati.txt").read_bytes()
for token in ("{z}", "{x}", "{y}", "{ty}", "{z3857}", "{quadkey}", "Licenze", "OpenStreetMap", "tile.openstreetmap.org/{z}/{x}/{y}.png"):
    assert token in guide, token
assert "custom_aerial_url_error" in cpp and "Manca {z}" in cpp and "Manca {x}" in cpp and "Manca {y}" in cpp
assert "URL tile personalizzato" in ui and "open_custom_tile_provider_guide" in ui
assert "CustomAerialUrl" in ui and "Apri guida provider tile" in ui
assert "mai in mappe pubblicate" in ui
print("custom tile url guide ok")
