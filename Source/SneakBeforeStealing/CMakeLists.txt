cmake_minimum_required(VERSION 3.25)
project(SneakBeforeStealing VERSION 1.1.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
if(NOT COMMONLIB_SOURCE)
  set(COMMONLIB_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../dependencies/CommonLibSSE-NG")
endif()
set(COMMONLIB_PREBUILT OFF CACHE BOOL "Build bundled corresponding source" FORCE)
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "Match distributed library configuration" FORCE)
if(COMMONLIB_PREBUILT_LIB)
  # Must match this checkout's SE+AE, Release /MD build. No dependency DLLs are bundled.


  add_library(CommonLibLocal STATIC IMPORTED)
  set_target_properties(CommonLibLocal PROPERTIES IMPORTED_LOCATION "${COMMONLIB_PREBUILT_LIB}")
  target_include_directories(CommonLibLocal INTERFACE "${COMMONLIB_SOURCE}/include" "${DEPENDENCY_PREFIX}/include" "${DEPENDENCY_PREFIX}/include/directxtk")
  target_compile_definitions(CommonLibLocal INTERFACE ENABLE_SKYRIM_SE=1 ENABLE_SKYRIM_AE=1 HAS_SKYRIM_MULTI_TARGETING=1 WINVER=0x0601 _WIN32_WINNT=0x0601 USING_XINPUT SPDLOG_COMPILED_LIB SPDLOG_FMT_EXTERNAL)
  target_link_libraries(CommonLibLocal INTERFACE "${DEPENDENCY_PREFIX}/lib/spdlog.lib" "${DEPENDENCY_PREFIX}/lib/fmt.lib" "${DEPENDENCY_PREFIX}/lib/DirectXTK.lib" advapi32 bcrypt d3d11 d3dcompiler dbghelp dxgi ole32 version)
  set(CLIB_TARGET CommonLibLocal)
else()
  set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
  set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
  set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
  set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
  add_subdirectory("${COMMONLIB_SOURCE}" commonlib)
  set(CLIB_TARGET CommonLibSSE::CommonLibSSE)
endif()
add_library(SneakBeforeStealing SHARED src/main.cpp)
target_link_libraries(SneakBeforeStealing PRIVATE ${CLIB_TARGET})
target_compile_options(SneakBeforeStealing PRIVATE /Zc:preprocessor /permissive- /EHsc /utf-8 /Zi)
target_link_options(SneakBeforeStealing PRIVATE /DEBUG /INCREMENTAL:NO)
target_precompile_headers(SneakBeforeStealing PRIVATE src/pch.h)

option(SBS_BUILD_TESTS "Build standalone settings/warning regression tests" OFF)
if(SBS_BUILD_TESTS)
  add_executable(SBSRegressionTests tests.cpp)
  target_link_libraries(SBSRegressionTests PRIVATE ${CLIB_TARGET})
  target_compile_options(SBSRegressionTests PRIVATE /Zc:preprocessor /permissive- /EHsc /utf-8 /Zi)
  target_precompile_headers(SBSRegressionTests PRIVATE src/pch.h)
endif()





