# Collisioni rinomine warning (28 dicembre)

Causa: rinomine parziali wave2 nella stessa translation unit. In mod_coop la dichiarazione panel era `stp`, ma il blocco hint usava ancora `st` (StreetTools). In loop_04 la dichiarazione frame in loop_03 era `frame_h`, ma gli usi restavano `fh`, risolvendo alla lambda `fh` di mod_coop. In suelo due `d_home` diversi (diff e distanza) si oscuravano.

Fix: hint su `stp`, loop_04 tutto `frame_h`, distanza suelo `d_far`. Audit file con `frame_h` e pattern `*_in`: altri casi legittimi/distinti.
