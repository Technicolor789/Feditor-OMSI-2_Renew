@echo off
rem Builds Feditor (Release) into build\Release.
rem Needs: Visual Studio 2022 C++ tools, CMake 3.24+, vcpkg (VCPKG_ROOT) with glfw3 and imgui, Rust (cargo).
setlocal
if "%VCPKG_ROOT%"=="" (
    echo Set VCPKG_ROOT to your vcpkg folder first, e.g.  set VCPKG_ROOT=C:\vcpkg
    exit /b 1
)
if not exist third_party\openOMSI\Cargo.toml (
    echo Fetching the openOMSI submodule...
    git submodule update --init --recursive || exit /b 1
)
rem Feditor's changes on top of the pinned openOMSI commit (patches\README.md).
rem Three states are possible in third_party\openOMSI:
rem   1. clean pinned commit        -> the patch applies, apply it;
rem   2. current patch already in   -> reverse-check succeeds, nothing to do;
rem   3. an OLDER patch is applied (e.g. after pulling a Feditor update that
rem      grew the patch while the submodule pin stayed the same) or the
rem      submodule sits on the wrong commit -> neither check succeeds.
rem State 3 used to be skipped silently, leaving ffi\omsi_vehicle_ffi to
rem compile against stale openOMSI code (missing PadSticks, SimDevice, ...).
rem Now it self-heals: reset ONLY the submodule to its pinned commit and
rem re-apply the current patch. Local edits inside third_party\openOMSI are
rem discarded in that case; the rest of Feditor is untouched.
rem Note: "git submodule update --force" alone is NOT enough for state 3:
rem it resets tracked files but leaves untracked files the old patch
rem created (e.g. crates\omsi-sim\src\ai_traffic\curb.rs), so re-applying
rem the current patch then fails with "already exists in working
rem directory". The reset --hard + clean -fd below run only inside
rem third_party\openOMSI and remove those leftovers first. Warning: that
rem also discards any local edits and untracked files inside the
rem submodule (never anything outside it).
rem The patch is LF-only (.gitattributes: patches/*.patch text eol=lf).
rem A CRLF copy of it (checked out before .gitattributes existed) makes
rem git apply report every added line as "trailing whitespace" -- the CR
rem is read as content. --whitespace=nowarn below keeps an old CRLF copy
rem from flooding the build log; the patch in the repo has no trailing
rem whitespace on added lines (tests/test_patch_whitespace.py guards it).
rem To refresh an old CRLF copy once: git checkout -- patches/openOMSI-feditor.patch
set "OPENOMSI_PATCH=%~dp0patches\openOMSI-feditor.patch"
git -C third_party\openOMSI apply --check "%OPENOMSI_PATCH%" 2>nul
if not errorlevel 1 goto apply_patch
git -C third_party\openOMSI apply --check --reverse "%OPENOMSI_PATCH%" 2>nul
if not errorlevel 1 goto patch_ok
echo openOMSI submodule is stale ^(older patch or wrong commit^).
echo Resetting third_party\openOMSI to its pinned commit and re-applying the current patch...
echo Warning: local edits and untracked files inside third_party\openOMSI will be discarded.
git submodule update --init --force --recursive -- third_party/openOMSI
if errorlevel 1 goto patch_fail
git -C third_party\openOMSI reset --hard HEAD
if errorlevel 1 goto patch_fail
git -C third_party\openOMSI clean -fd
if errorlevel 1 goto patch_fail
goto apply_patch
:apply_patch
git -C third_party\openOMSI apply --whitespace=nowarn "%OPENOMSI_PATCH%"
if errorlevel 1 goto patch_fail
goto patch_ok
:patch_fail
echo ERROR: could not put third_party\openOMSI at its pinned commit with patches\openOMSI-feditor.patch applied.
echo Try manually:
echo   git submodule update --init --force --recursive -- third_party/openOMSI
echo   git -C third_party\openOMSI reset --hard HEAD
echo   git -C third_party\openOMSI clean -fd
echo then re-run build.bat. If it still fails, send the full output above.
exit /b 1
:patch_ok
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows || exit /b 1
cmake --build build --config Release --target omsi_f4_viewer -- /m || exit /b 1
echo.
echo Done: build\Release\omsi_f4_viewer.exe
