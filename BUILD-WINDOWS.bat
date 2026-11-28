@echo off
setlocal EnableExtensions
cd /d "%~dp0"

echo ======================================================
echo   Mix-R Verb - Windows VST3 build helper
echo ======================================================
echo.

where cmake >nul 2>nul
if errorlevel 1 (
  echo ERROR: CMake nije pronadjen u PATH-u.
  echo Instaliraj CMake 3.22 ili noviji, pa pokreni ovaj fajl ponovo.
  pause
  exit /b 1
)

if not defined JUCE_DIR set "JUCE_DIR=C:\JUCE\extras\Build\CMake"
if not exist "%JUCE_DIR%\JUCEConfig.cmake" (
  echo ERROR: Ne mogu da pronadjem JUCEConfig.cmake.
  echo Trenutno JUCE_DIR je: %JUCE_DIR%
  echo.
  echo Instaliraj/raspakuj JUCE 8, pa podesi JUCE_DIR na:
  echo   JUCE folder\extras\Build\CMake
  echo Primer:
  echo   set JUCE_DIR=C:\JUCE\extras\Build\CMake
  echo.
  echo Zatim ponovo pokreni BUILD-WINDOWS.bat.
  pause
  exit /b 1
)

where msbuild >nul 2>nul
if errorlevel 1 (
  echo UPOZORENJE: MSBuild nije u PATH-u. CMake ce pokusati da koristi Visual Studio 2022.
  echo Ako Visual Studio 2022 nije instaliran sa C++ desktop workload-om, build nece uspeti.
  echo.
)

if not exist build mkdir build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="%JUCE_DIR%"
if errorlevel 1 goto :failed

cmake --build build --config Release --target MixRVerb_VST3
if errorlevel 1 goto :failed

set "PLUGIN=build\MixRVerb_artefacts\Release\VST3\Mix-R Verb.vst3"
if not exist "%PLUGIN%" (
  echo ERROR: Build je prijavio uspeh, ali VST3 paket nije pronadjen na ocekivanoj putanji:
  echo %PLUGIN%
  echo Proveri folder build\MixRVerb_artefacts\Release\VST3\
  pause
  exit /b 1
)

set "DEST=%LOCALAPPDATA%\Programs\Common\VST3\Mix-R Verb.vst3"
if not exist "%LOCALAPPDATA%\Programs\Common\VST3" mkdir "%LOCALAPPDATA%\Programs\Common\VST3"
if exist "%DEST%" rmdir /s /q "%DEST%"
xcopy "%PLUGIN%" "%DEST%\" /E /I /H /Y >nul
if errorlevel 1 goto :failed

echo.
echo USPESNO: Mix-R Verb VST3 je napravljen i kopiran u:
echo %DEST%
echo.
echo Ponovo pokreni Studio One 8 i proveri Plug-in Manager.
echo Ovo je prva build verzija; potrebno je audio testiranje u DAW-u.
pause
exit /b 0

:failed
echo.
echo BUILD NIJE USPEO. Procitaj poruku iznad i proveri CMake, JUCE 8 i Visual Studio 2022.
pause
exit /b 1
