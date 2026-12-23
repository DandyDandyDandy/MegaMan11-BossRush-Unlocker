@echo off
setlocal
title Mega Man 11 - Boss Rush Unlocker
set "MODBAT=%~f0"
set "MODDIR=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$s = Get-Content -Raw -LiteralPath $env:MODBAT; Invoke-Expression $s.Substring($s.LastIndexOf('#PS-BEGIN'))"
if errorlevel 1 echo. & echo Install failed - see the message above.
echo.
pause
exit /b

#PS-BEGIN  (everything below is PowerShell, run by the line above)
$ErrorActionPreference = 'Stop'
try {
    $src = Join-Path $env:MODDIR 'dinput8.dll'
    if (-not (Test-Path -LiteralPath $src)) {
        throw 'dinput8.dll is not next to Install.bat. Extract the whole zip first, then run Install.bat from the extracted folder.'
    }

    # Find Steam, then every Steam library folder.
    $steamDirs = @()
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam', 'HKCU:\SOFTWARE\Valve\Steam') {
        $props = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
        if ($props) {
            foreach ($name in 'InstallPath', 'SteamPath') {
                if ($props.$name) { $steamDirs += [string]$props.$name }
            }
        }
    }
    $libs = @()
    foreach ($dir in ($steamDirs | Select-Object -Unique)) {
        $libs += $dir
        $vdf = Join-Path $dir 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $vdf) {
            foreach ($line in (Get-Content -LiteralPath $vdf)) {
                $parts = $line.Trim() -split '"'
                if ($parts.Count -ge 4 -and $parts[1] -eq 'path') { $libs += $parts[3].Replace('\\', '\') }
            }
        }
    }

    $game = $null
    foreach ($lib in ($libs | Select-Object -Unique)) {
        $candidate = Join-Path $lib 'steamapps\common\Mega Man 11'
        if (Test-Path -LiteralPath (Join-Path $candidate 'game.exe')) { $game = $candidate; break }
    }
    if (-not $game) {
        Write-Host 'Could not find Mega Man 11 automatically.'
        $game = (Read-Host 'Paste the folder that contains game.exe').Trim().Trim('"')
    }
    if (-not (Test-Path -LiteralPath (Join-Path $game 'game.exe'))) { throw 'game.exe was not found in that folder.' }

    $dst = Join-Path $game 'dinput8.dll'
    if ((Test-Path -LiteralPath $dst) -and ((Get-FileHash -LiteralPath $dst).Hash -ne (Get-FileHash -LiteralPath $src).Hash)) {
        throw "A different dinput8.dll is already in $game (another mod?). Nothing was changed."
    }

    if ($env:MM11_DRYRUN) {
        Write-Host "Dry run: would install to $game"
    } else {
        Copy-Item -LiteralPath $src -Destination $dst -Force
        Write-Host ''
        Write-Host "Installed to $game" -ForegroundColor Green
        Write-Host 'Start the game from Steam, then go to Challenges > Boss Rush.'
    }
} catch {
    Write-Host ''
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
