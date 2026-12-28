# Warning whitespace della patch: causa e fix (28 dicembre 2026)

## Sintomo

Durante `build.bat` su Windows:

```
patches/openOMSI-feditor.patch:792: trailing whitespace.
...
warning: squelched 10154 whitespace errors
warning: 10159 lines add whitespace errors.
```

## Causa vera

La patch nel repo **non** ha spazi finali sulle righe aggiunte
(verificato: 0 righe `+` con trailing whitespace, 0 CR nel file).
Il problema è il checkout Windows: senza `.gitattributes`, con
`core.autocrlf=true` (default di Git for Windows) la patch veniva
scritta su disco in CRLF. `git apply` legge il CR a fine riga come
contenuto della patch e lo segnala come trailing whitespace su
praticamente ogni riga aggiunta: da qui i 10159 warning.

Riprodotto in locale: stessa patch in CRLF → warning su ogni riga
aggiunta; in LF → nessun warning.

## Fix

- `.gitattributes`: `patches/*.patch text eol=lf` (e `*.bat text eol=crlf`).
  Patch LF + autocrlf si applica comunque bene a file CRLF: è git a
  convertire il risultato. Verificato con apply + reverse-check.
- `build.bat`: applica con `--whitespace=nowarn`, così anche una vecchia
  copia CRLF della patch già su disco non allaga il log.
- `tests/test_patch_whitespace.py`: guardia su LF, trailing whitespace
  delle righe aggiunte, `.gitattributes` e `build.bat`.

Nessun cambio di comportamento: contenuto applicato identico.

## Una tantum sul PC

Dopo `git pull`, la copia della patch già su disco può restare CRLF
finché non viene riscritta. Per rinfrescarla subito:

```powershell
git checkout -- patches/openOMSI-feditor.patch
```

Non è obbligatorio: `--whitespace=nowarn` copre già il caso.
