@echo off
rem Prépare une copie de WLED prête à compiler pour le panneau de Claudy (Windows).
rem   outils\preparer.bat            -> WLED v16.0.1 dans .\WLED
rem   outils\preparer.bat v16.0.2    -> une autre version (à tes risques)
rem Puis : cd WLED, npm ci, pio run -t upload
chcp 65001 >nul
setlocal
set VERSION=%1
if "%VERSION%"=="" set VERSION=v16.0.1
set ICI=%~dp0..
set DEST=%ICI%\WLED

if not exist "%DEST%\.git" (
  git clone --depth 1 --branch %VERSION% https://github.com/wled/WLED.git "%DEST%" || goto :erreur
) else (
  echo WLED deja present dans %DEST%
)

copy /Y "%ICI%\platformio_override.ini" "%DEST%\platformio_override.ini" >nul || goto :erreur
if exist "%DEST%\usermods\claudy_humeur" rmdir /S /Q "%DEST%\usermods\claudy_humeur"
xcopy /E /I /Y "%ICI%\usermods\claudy_humeur" "%DEST%\usermods\claudy_humeur" >nul || goto :erreur

findstr /C:"SEENGREAT_V2_S3_PINOUT" "%DEST%\wled00\bus_manager.cpp" >nul
if errorlevel 1 (
  echo ATTENTION : cette version de WLED ne connait pas SEENGREAT_V2_S3_PINOUT. Utilise v16.0.1 ou plus recent.
  goto :erreur
)
echo.
echo Pret. Ensuite :
echo   cd "%DEST%"
echo   npm ci
echo   pio run -t upload
exit /b 0

:erreur
echo Echec de la preparation.
exit /b 1
