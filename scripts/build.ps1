[CmdletBinding()]
param(
    [switch]$Example,
    [switch]$Development,
    [ValidatePattern('^COM[1-9][0-9]*$')][string]$UploadPort
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$src = Join-Path $root 'sketch_air_quality'
$work = Join-Path $root '.arduino'
$cfg = Join-Path $work 'cli.yaml'
$backup = @(Get-ChildItem Env:ARDUINO_*)
$drive = $null
try {
    foreach ($item in $backup) { Remove-Item -LiteralPath "Env:$($item.Name)" }
    foreach ($dir in 'data','downloads','user','cache') {
        New-Item -ItemType Directory -Force -Path (Join-Path $work $dir) | Out-Null
    }
    # Windows GCC expands relative include paths beyond MAX_PATH.
    if ($env:OS -eq 'Windows_NT') {
        foreach ($letter in 90..68) {
            $candidate = "$([char]$letter):"
            if ([IO.DriveInfo]::GetDrives().Name -contains "$candidate\") { continue }
            subst.exe $candidate $work
            if ($LASTEXITCODE -eq 0) { $drive = $candidate; break }
        }
        if (!$drive) { throw 'No drive letter available for the build cache.' }
        $work = "$drive\"
    }
    $base = $work.TrimEnd('\').Replace('\','/').Replace("'","''")
    @"
directories:
  data: '$base/data'
  downloads: '$base/downloads'
  user: '$base/user'
build_cache:
  path: '$base/cache'
"@ | Set-Content -LiteralPath $cfg -Encoding UTF8
    $cli = arduino-cli version --config-file $cfg --format json | ConvertFrom-Json
    if ($cli.VersionString -ne '1.6.1') { throw 'Arduino CLI 1.6.1 required.' }
    $sketch = $src
    if ($Example -or !(Test-Path -LiteralPath "$src/secrets.h" -PathType Leaf)) {
        if ($UploadPort) { throw 'Upload requires local secrets.h.' }
        Write-Host 'Compile-only build with example credentials.'
        $sketch = Join-Path $work "example/$([guid]::NewGuid())/sketch_air_quality"
        New-Item -ItemType Directory -Path $sketch | Out-Null
        Get-ChildItem -LiteralPath $src -File | Where-Object {
            $_.Name -ne 'secrets.h' -and $_.Extension -in '.h','.ino','.cpp','.yaml'
        } | Copy-Item -Destination $sketch
        Copy-Item -LiteralPath "$src/secrets.example.h" -Destination "$sketch/secrets.h"
    }
    $flags = @()
    if ($Development) { $flags += '--build-property','compiler.cpp.extra_flags=-DAIR_QUALITY_TEST=1' }
    if ($UploadPort) { $flags += '--upload','--port',$UploadPort }
    if ($VerbosePreference -eq 'Continue') { $flags += '--verbose' }
    & arduino-cli compile --config-file $cfg --profile esp32c6 --jobs 6 @flags $sketch
    if ($LASTEXITCODE -ne 0) { throw "Build failed for esp32c6." }
} finally {
    if ($drive) { subst.exe $drive /D }
    foreach ($item in $backup) { Set-Item -LiteralPath "Env:$($item.Name)" -Value $item.Value }
}
