# Builds CampfireQueue.asi and runs the tests. Use -Install to copy it to the game (RDR2 must be closed).
# Two versions are built from the same source: the default one, and the Bulk version in build\bulk (-Bulk with -Install).
# The game is found through Steam; use -Game "<folder>" if it is somewhere else.
param([string]$Game, [switch]$Install, [switch]$Bulk)
$ErrorActionPreference = 'Stop'
if (-not $Game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    $libraries = if ($steam) { "$steam/steamapps/libraryfolders.vdf" }
    if ($libraries -and (Test-Path $libraries)) {
        $Game = [regex]::Matches((Get-Content $libraries -Raw), '"path"\s+"([^"]+)"') |
            ForEach-Object { $_.Groups[1].Value.Replace('\\', '\') + '\steamapps\common\Red Dead Redemption 2' } |
            Where-Object { Test-Path "$_\RDR2.exe" } | Select-Object -First 1
    }
}
$hook = if ($Game) { Join-Path $Game 'ScriptHookRDR2.dll' }
$checkHook = $hook -and (Test-Path $hook)
if ($Install -and -not ($Game -and (Test-Path "$Game\RDR2.exe"))) { throw 'The game was not found. Use -Game "<folder>".' }
$root = $PSScriptRoot
$out = Join-Path $root 'build'
New-Item -ItemType Directory -Force $out, (Join-Path $out 'bulk') | Out-Null

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'The C++ build tools were not found.' }

$flags = '/nologo /std:c++20 /utf-8 /O2 /W4 /WX /EHsc /MT'
$script = @"
@echo off
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
cd /d "$out" || exit /b 1
cl $flags ..\tests\queue_test.cpp /Fe:queue_test.exe /Fo:queue_test.obj || exit /b 1
cl $flags /LD ..\tests\fake_scripthook.cpp /Fe:ScriptHookRDR2.dll /Fo:fake.obj /link /IMPLIB:ScriptHookRDR2.lib || exit /b 1
cl $flags /LD ..\src\main.cpp /Fe:CampfireQueue.asi /Fo:main.obj /link ScriptHookRDR2.lib /IMPLIB:mod.lib || exit /b 1
cl $flags /DCQ_BULK /LD ..\src\main.cpp /Fe:bulk\CampfireQueue.asi /Fo:bulk\main.obj /link ScriptHookRDR2.lib /IMPLIB:bulk\mod.lib || exit /b 1
cl $flags ..\tests\mod_test.cpp /Fe:mod_test.exe /Fo:mod_test.obj /link ScriptHookRDR2.lib || exit /b 1
.\queue_test.exe || exit /b 1
dumpbin /nologo /imports:ScriptHookRDR2.dll CampfireQueue.asi bulk\CampfireQueue.asi > imports.txt || exit /b 1
$(if ($checkHook) { "dumpbin /nologo /exports `"$hook`" > exports.txt || exit /b 1" })
"@
$bat = Join-Path $out 'build.bat'
Set-Content $bat $script -Encoding ascii
cmd /c "`"$bat`""
if ($LASTEXITCODE) { throw 'Build or tests failed.' }

# The runs against the fake ScriptHook mostly wait, so each version is tested by two processes, each in its own folder.
$results = @()
$tests = foreach ($version in 'default', 'bulk') {
    foreach ($half in 0, 1) {
        $dir = Join-Path $out "test-$version$half"
        New-Item -ItemType Directory -Force $dir | Out-Null
        Copy-Item $(if ($version -eq 'bulk') { "$out\bulk\CampfireQueue.asi" } else { "$out\CampfireQueue.asi" }) $dir -Force
        $results += "$dir\result.txt"
        $arguments = if ($version -eq 'bulk') { "$half bulk" } else { "$half" }
        $test = Start-Process "$out\mod_test.exe" $arguments -WorkingDirectory $dir -NoNewWindow -PassThru -RedirectStandardOutput "$dir\result.txt"
        $null = $test.Handle      # without this the exit code is lost
        $test
    }
}
$tests | Wait-Process
Get-Content $results
if ($tests | Where-Object { $_.ExitCode -ne 0 }) { throw 'The mod test failed.' }

# The default version may not hold a native that changes the inventory, the ammunition, a stat or the experience. The Bulk version
# holds most of them, which shows that the search works.
$changes = 'CB5D11F9508A928D', 'B4158C8C9A3B5DCE', '3E4E811480B3AE79', '106A811C6D3035F3', 'B6CFEC32E3742779', '6A0184E904CDF25E', 'BD861AE8A5181ED7', '09A59688C26D88DF'
$found = foreach ($asi in "$out\CampfireQueue.asi", "$out\bulk\CampfireQueue.asi") {
    $bytes = [BitConverter]::ToString([IO.File]::ReadAllBytes($asi)).Replace('-', '')
    foreach ($native in $changes) {
        $stored = -join (7..0 | ForEach-Object { $native.Substring($_ * 2, 2) })       # little-endian
        if ($bytes.Contains($stored)) { $asi }
    }
}
if ($found -contains "$out\CampfireQueue.asi") { throw 'The default version holds a native that changes the inventory or a stat.' }
if (-not $found) { throw 'The search for natives found none in the Bulk version either, so it does not work.' }

# Every function the mod imports must exist in the real ScriptHook.
if ($checkHook) {
    $names = { param($f) [regex]::Matches((Get-Content $f -Raw), '\?\w+@@\S+') | ForEach-Object Value }
    $missing = & $names "$out\imports.txt" | Where-Object { $_ -notin (& $names "$out\exports.txt") }
    if ($missing) { throw "Missing in the installed ScriptHook: $missing" }
    Write-Output 'Imports match the installed ScriptHook.'
} else { Write-Output 'ScriptHookRDR2 was not found, so the imports were not checked against it.' }

if ($Install) {
    if (Get-Process RDR2 -ErrorAction SilentlyContinue) { throw 'Close RDR2 first.' }
    Copy-Item $(if ($Bulk) { "$out\bulk\CampfireQueue.asi" } else { "$out\CampfireQueue.asi" }) $Game -Force
    if (-not (Test-Path "$Game\CampfireQueue.ini")) { Copy-Item "$root\CampfireQueue.ini" $Game }
    Write-Output "Installed in $Game"
}
