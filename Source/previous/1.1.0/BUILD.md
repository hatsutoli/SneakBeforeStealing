# Build and validation

The released binary was compiled and linked with MSVC 19.52.37029 x64, C++23/latest, Release optimization, `/MD`, `/EHsc`, `/Zc:preprocessor`, `/utf-8`, and debug symbols. It links an existing Release SE+AE CommonLib static library built from the same local checkout. CMake configuration also succeeded; the final compile/link used MSVC directly because the Ninja/PCH path failed with MSVC C1902 (PDB manager mismatch) in this environment. The direct `/Zi` compiler and linker invocations completed successfully.

CommonLib lineage: alandtse/CommonLibSSE-NG, `ng`, commit `7a60f4de794095d7b0f8928d1b930a52e9a7da83`. The local checkout has an unrelated modification to `NativeLatentFunction.h`; this plugin registers no Papyrus functions and does not instantiate that facility.

For a fresh source build, acquire that revision and its dependencies, then use a Visual Studio x64 developer shell:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCOMMONLIB_SOURCE=C:/dev/CommonLibSSE-NG -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static-md
cmake --build build
```

The CommonLib source-build dependency set includes spdlog, fmt, directxtk, directxmath, rapidcsv and xbyak. Disable VR as done in CMakeLists.txt. Build with Release CRT, never Debug CRT. No automatic deployment is configured.

Alternatively, `COMMONLIB_PREBUILT_LIB` and `DEPENDENCY_PREFIX` select a matching local SE+AE Release `/MD` static build. Never mix headers and a library from different CommonLib revisions or runtime configurations.

The plugin exports one explicit Query, Version and Load triad. Explicit zero-terminated PluginVersionData avoids the declaration helper defaulting unused runtime slots to 1.0.0 in this CommonLib revision. The metadata and Load function both restrict the game to 1.5.97.0, 1.6.1170.0 and 1.7.104.0. Address Library is still required, even though compatibility is declared as an explicit runtime list.

Hooks: primary vtable slot 0x37 for fourteen world-object classes, player primary vtable slot 0xCC for PickUpObject, and FxDelegate primary vtable slot 1 for container ItemTransfer/TakeAll callbacks. All originals are retained. BOOK activation is intentionally excluded to permit reading; taking still passes the pickup guard. Inventory access uses the CommonLib runtime-data accessor.

Static verification checks the local 1.7.104 EXE, Address Library format 5 mappings, executable-section targets, required SMF exports, DLL x64 architecture, SKSE exports, explicit runtime metadata and release-CRT dependencies. These checks do not prove in-game load or gameplay behavior. No game was launched, and no live MO2 files were modified.

The install ZIP contains the DLL, default INI, README and license notices. SKSE, Address Library, SMF, VC++ runtime and game files are not redistributed.


Standalone smoke.cpp was compiled and run successfully. Windows LoadLibrary succeeded. Query accepted 1.5.97, 1.6.1170 and 1.7.104; rejected 1.6.640, 1.7.105 and VR 1.4.15; Query and Load rejected editor mode and Load rejected unsupported runtimes before SKSE initialization. Supported-runtime Load is intentionally not called by this harness. Run smoke.exe with the absolute DLL path as its only argument.


## 1.1.0 warning presentation

`src/WarningDisplay.h` contains the production warning dispatcher. A `GameWarningBackend` in main.cpp uses the SKSE game-thread queue and CommonLib's `RE::SendHUDMessage::ShowHUDMessage` (SE ID 52050 / AE ID 52933) for notifications. This is the current NG spelling of the standard HUD notification API, not an invented DebugNotification signature. The same notification text is used in MessageBox and HUD modes.

WarningMode=0/1/2 selects MessageBox/default, HUD notification, or Off. Missing/invalid values use 0. Enabled and Language retain their existing meaning. Off never changes a theft decision. Existing guard and hook-installation source sections were compared with 1.0.0 and are unchanged.

Warnings are coalesced while queued, respect settings at delivery time, suppress a second modal while one is open, and throttle HUD notifications to one per 1000 ms. No recurring task, additional hook, worker thread or timer is installed.

`tests.cpp` runs the actual settings renderer with fake SMF controls, actual INI IO in a workspace test folder, and the actual warning dispatcher with a recording backend. Tests passed for migration from a 1.0.0 INI, English/Japanese controls, persistence of each mode, enable toggle preservation, invalid values, pending-task cancellation, duplicate suppression and notification cooldown.

To build with the same direct-MSVC path, set COMMONLIB_SOURCE, COMMONLIB_PREBUILT_LIB and DEPENDENCY_PREFIX in an x64 VS developer shell, then run `build-msvc.cmd`. Run `build-msvc.cmd test` to build/run the regression tests. These variables are build-time paths, not end-user requirements. The script does not deploy to a game or MO2.

A clean CMake environment can instead use `-DSBS_BUILD_TESTS=ON` and build/run SBSRegressionTests. The CMake test target and the portable convenience script are supplied for reproduction; the released binary and completed tests were built with the explicit MSVC commands recorded above.

Prior 1.0.0 in-game validation was reported by the user on 1.7.104 and 1.6.1170. That is not treated as in-game validation of the new 1.1.0 HUD path. No game was initialized in the automated tests.
