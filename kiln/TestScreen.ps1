param([string]$MapControls="C:/mods/Enshrouded/UnlockMapMarkers/kiln/MapControls.cs")
. "$PSScriptRoot/build.ps1"
$test="$out/../screen-test"
New-Item $test -ItemType Directory -Force|Out-Null
Copy-Item "$Kiln/host/Kiln.*.dll" $test
$refs+="/r:$runtime/System.Text.RegularExpressions.dll"
dotnet $compiler /nologo /nostdlib /nullable:enable @refs "/out:$test/test.dll" "$PSScriptRoot/TestScreen.cs" "$PSScriptRoot/Companion.cs" "$PSScriptRoot/Hero.cs" "$PSScriptRoot/Words.cs" "$MapControls"
if($LASTEXITCODE){throw 'compile'}
'{"runtimeOptions":{"tfm":"net10.0","framework":{"name":"Microsoft.NETCore.App","version":"10.0.0"}}}'|Set-Content "$test/test.runtimeconfig.json"
foreach($arg in '', 'map'){
 & "$Kiln/dotnet/dotnet.exe" "$test/test.dll" @($arg | Where-Object {$_})
 if($LASTEXITCODE){throw 'context'}
}
