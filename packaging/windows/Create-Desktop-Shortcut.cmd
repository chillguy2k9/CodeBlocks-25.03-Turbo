@echo off
setlocal
set "APP_DIR=%~dp0"
if "%APP_DIR:~-1%"=="\" set "APP_DIR=%APP_DIR:~0,-1%"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ws = New-Object -ComObject WScript.Shell; $lnk = Join-Path ([Environment]::GetFolderPath('Desktop')) 'CodeBlocks 25.03 Turbo.lnk'; $s = $ws.CreateShortcut($lnk); $s.TargetPath = '%APP_DIR%\CodeBlocks-Turbo.exe'; $s.WorkingDirectory = '%APP_DIR%'; $s.IconLocation = '%APP_DIR%\CodeBlocks-Turbo.exe,0'; $s.Save(); Write-Host 'Created Desktop shortcut:' $lnk"
pause
