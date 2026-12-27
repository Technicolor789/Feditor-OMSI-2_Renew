# Eseguibile Windows Feditor (fork linea-storica-2005)

## Strada facile: GitHub Actions (niente installare sul PC)

1. Apri il fork su GitHub, scheda **Actions**.
2. A sinistra scegli **Build Feditor Windows exe**.
3. Pulsante **Run workflow**, branch `linea-storica-2005`, conferma.
4. Aspetta che finisca verde (compila C++ DirectX 12 + Rust openOMSI, può volerci molto).
5. In fondo alla pagina della run, scarica artifact **Feditor-windows-exe**: dentro c'è `Feditor-<versione>.zip` con exe, DLL e assets. Scompatta e avvia l'exe nella cartella.

È un artifact di prova, non una release ufficiale: nessuna pubblicazione finché non è verificato sul PC.

Nota onesta: oggi le modifiche linea storica sono specifica + prototipo ricerca Python + dati Viareggio 2005; l'exe compilato è ancora essenzialmente Feditor 1.36, finché la finestra anno+città non entra nel codice C++.

## Strada locale: PC Windows (Ryzen + RX 550)

Serve: Visual Studio 2022 o Build Tools con "Desktop development with C++", CMake 3.24+, vcpkg, Rust (cargo), Python 3 per gli strumenti release.

```bat
git clone --recursive https://github.com/Technicolor789/Feditor-OMSI-2_Renew.git
cd Feditor-OMSI-2_Renew
git checkout linea-storica-2005
vcpkg install glfw3:x64-windows imgui[glfw-binding,dx12-binding,win32-binding]:x64-windows
set VCPKG_ROOT=C:\path\to\vcpkg
build.bat
```

Risultato: `build\Release\omsi_f4_viewer.exe`. Per zip completo: `py -3 -m pip install pyinstaller pygame moderngl Pillow`, poi `build_tools.ps1` e `package_release.ps1` → `dist\Feditor-<versione>.zip`.

Su RX 550: qualità bassa/media, FSR, risoluzione ridotta; DirectX 12 supportata ma scheda piccola.
