# Warning build, terza ondata (28 dicembre 2026)

- `_wfopen` (map_packager, o3d/internal.hpp, shader_cache): nuovo helper
  `omsi::safe_crt::wfopen` con `_wfopen_s` su Windows. Sweep repo: zero
  `_wfopen/_wgetenv/getenv/fopen/sscanf/u8path` nel codice proprio fuori da
  `safe_crt.hpp` (terze parti escluse).
- C4324 DrawCB: padding esplicito a 256 byte, layout GPU invariato
  (view_proj/object per primi), static_assert sulla dimensione.
- C4457 tree_crown `half` -> `half_u`; C4189 `anchor_idx` rimosso;
  C4458 coop `port/status` -> `map_port/upnp_msg/unmap_port`.
- C4244 coop UPnP: IP esterno convertito con `wide_to_utf8` (UTF-8 vero),
  IP locale con `utf8_to_wide`.
- Nessuna soppressione globale. Prova vera: build Windows.
