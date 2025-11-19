@echo off
setlocal

:: --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- ::
:: Note: This script assumes that it will be called from project's root directory. ::
:: --- --- --- --- --- --- --- --- --- --- --- -- ---- -- --- --- --- --- ---- --- ::

:: --- Build from an environment where MSVC compiler tools exist ------------
where /q cl || (
  call C:\"Program Files"\"Microsoft Visual Studio"\2022\Community\VC\Auxiliary\Build\vcvarsall.bat x64 > nul
)

:: --- Prepare arguments ----------------------------------------------------
set "release=0"
set "asan=0"
for %%a in (%*) do set "%%a=1"

:: --- Prepare build directory ---------------------------------------------
set root=%CD%
if not exist %root%\build mkdir %root%\build

:: --- Determine build configuration ---------------------------------------
set debug=
set cl_optimize_flags=

if "%release%"=="1" (
  set debug=0
  set cl_optimize_flags=/O2
  echo [release]
) else (
  set debug=1
  set cl_optimize_flags=/Od
  echo [debug]
)

:: --- Compiler flags -----------------------------------------------------
set client_exe_name=client.exe
set server_exe_name=server.exe

set client_build_flags=/DR_BACKEND_GL=1 /DBUILD_CLI=0 /DBUILD_DEBUG=%debug%
set server_build_dlags=/DBUILD_CLI=1 /DBUILD_DEBUG=%debug%

set cl_warning_flags=/D_CRT_SECURE_NO_WARNINGS /wd4201 /wd4456 /wd4505 /W4
set cl_common=/nologo /FC /Zi /diagnostics:caret /std:c++17

if "%asan%"=="1" (
  set cl_common=%cl_common% /fsanitize=address
  echo [asan enabled]
)

set client_compiler_flags=%cl_common% %cl_optimize_flags% %client_build_flags% %cl_warning_flags%
set server_compiler_flags=%cl_common% %cl_optimize_flags% %server_build_flags% %cl_warning_flags%

:: --- Includes -----------------------------------------------------------
set freetype="%root%\src\third_party\freetype-2.11.1"

set includes=
set includes=%includes% /FI %freetype%\include\ft2build.h
set includes=%includes% /I %freetype%\include
set includes=%includes% /I ..\src\third_party\opengl
set includes=%includes% /I ..\src\third_party\stb
set includes=%includes% /I ..\src

:: -- Linker flags --------------------------------------------------------
set linker_flags=/link %freetype%\build\freetype.lib /ignore:4099 /INCREMENTAL:no

:: --- Build targets ------------------------------------------------------
set client_targets=
set client_targets=%client_targets% %root%\src\client\cl_main.cpp

set server_targets=
set server_targets=%server_targets% %root%\src\server\sv_main.cpp

:: --- Compile and link the client program --------------------------------
pushd %root%\build
cl.exe /Fe:%client_exe_name% %client_compiler_flags% %includes% %client_targets% %linker_flags%

:: --- Compile and link the server program --------------------------------
pushd %root%\build
cl.exe /Fe:%server_exe_name% %server_compiler_flags% %includes% %server_targets% %linker_flags%

:: --- Unset variables ----------------------------------------------------
for %%a in (%*) do set "%%a=0"
endlocal
