# Sneak Before Stealing 1.1.2 — build notes

This update fixes GOG recognition: SKSE encodes GOG 1.6.1179 as packed 0x010649B1 (REL::Version 1.6.1179.1), while the game file/Address Library remain 1.6.1179.0. RuntimeSupport.h shares the correct constants between the metadata, Query and Load. The same binary retains 1.5.97.0, 1.6.1170.0 and 1.7.104.0. WarningDisplay.h is byte-identical to 1.1.0. Other feature code is unchanged apart from version text.

## Toolchain
MSVC 19.52.37029 x64, C++23/latest, Release /MD /O2 /EHsc /Zc:preprocessor /utf-8 /Zi, /DEBUG linking. The build links a matching local SE+AE Release static library from alandtse/CommonLibSSE-NG ng commit 7a60f4de794095d7b0f8928d1b930a52e9a7da83. An unrelated local NativeLatentFunction.h modification is not instantiated by this plugin, which registers no Papyrus functions.

The final binary and regression tests were compiled and linked directly with MSVC. A prior Ninja/PCH path encountered environment-specific C1902 PDB-manager errors; the direct compiler path succeeds.

## Reproduction
In an x64 Visual Studio developer shell, set COMMONLIB_SOURCE to the pinned checkout, COMMONLIB_PREBUILT_LIB to its matching SE+AE Release /MD CommonLibSSE.lib, and DEPENDENCY_PREFIX to the x64-windows-static-md dependency installation. Run build-msvc.cmd to build the DLL, or build-msvc.cmd test for the actual settings-renderer/INI/warning regression tests.

For a source-library CMake build, provide COMMONLIB_SOURCE and a vcpkg toolchain. Dependencies include spdlog, fmt, directxtk, directxmath, rapidcsv and xbyak. CMakeLists.txt disables VR and CommonLib tests; SBS_BUILD_TESTS=ON enables this plugin's standalone regression-test target. Headers and a prebuilt CommonLib library must match exactly.

## Completed checks
Compilation/linking, Windows DLL loading, explicit runtime manifest decoding, Query acceptance for the four supported runtimes, unsupported/editor rejection, and regression tests of all existing warning and settings behavior passed. loader-tests.cpp checks the actual DLL metadata, SKSE exact-list scan semantics, Query and unsupported/editor Load rejection, including store identifiers 0/1/2 and plugin version 1.1.2.0. Supports is also covered by the production regression tests used by both Query and Load. To build the lightweight loader test, run cl /EHsc /MD /O2 loader-tests.cpp /Fe:loader-tests.exe and pass the absolute DLL path as its argument.

GOG's versionlib-1-6-1179-0.bin (format 2, 428510 entries) was decoded, and all 16 hooked vtable IDs plus seven related API/global IDs have nonzero offsets. This confirms ID coverage, not the semantic correctness of arbitrary addresses. Existing 1.7.104 EXE/vtable and required SMF export checks also passed.

No auto-deployment is configured. The installation package contains only the plugin DLL, default INI, documentation and required third-party license notices. Runtime dependencies are not redistributed.

