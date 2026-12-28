# Ultimi due warning build 28 dicembre 2026

- `mod_coop.inc.cpp` C4189: rimossa `auto& st = panel.imgui_state();` in `draw_coop_ui`, mai usata nello scope; getter senza effetti collaterali.
- `mod_edit_test_mesh.inc.cpp` C4702 alla prima azione `face(...)`: resi espliciti i tipi restituiti da `fixed` e `face` come `std::function<L()>`, già il tipo del campo `UiAct::keys`. Nessun cambio di comportamento; codice raggiungibile da `emt_make_ui_acts()`.
