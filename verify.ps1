param([string]$ctl)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if(!$ctl){$ctl=(Get-Item '../_release/kiln-clean-1215/kilnctl-*.exe').FullName}
$previous=$env:KILN_DATA_DIR
try {
    $env:KILN_DATA_DIR=Join-Path $PWD "build/check-$([guid]::NewGuid())"
    $v=(Get-Content mod.json -Raw|ConvertFrom-Json).version
    & $ctl library import "dist/Air-Time-$v.zip"
    if($LASTEXITCODE){throw 'Import failed'}
    & $ctl profile create "Air Check"
    if($LASTEXITCODE){throw 'Profile creation failed'}
    & $ctl profile add air-check greeneye:air-time kiln:air-time-controls
    if($LASTEXITCODE){throw 'Adding components failed'}
    & $ctl pack build air-check --name "Air Time" --id air-time --version $v --client-only air-time --client-only air-time-controls --optional air-time-controls --out $env:KILN_DATA_DIR
    if($LASTEXITCODE){throw 'Pack validation failed'}
} finally {$env:KILN_DATA_DIR=$previous}

