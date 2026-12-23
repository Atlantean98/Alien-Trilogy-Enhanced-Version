param([string]$OutputDirectory)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
$source=Join-Path $projectRoot 'decompilation/cpp/CoopSecureTransport.cs'
if(!$OutputDirectory){$OutputDirectory=Join-Path $projectRoot 'decompilation/cpp/build'}
# The project's icon and a manifest (no admin rights): antivirus engines guess worse about a program that carries neither.
$icon=Join-Path $projectRoot 'tools/package/public-icon.ico'
$manifest=Join-Path $projectRoot 'tools/package/coop-helper.manifest'
$target=Join-Path ([System.IO.Path]::GetFullPath($OutputDirectory)) 'TrilogyCoopTransport.exe'
& 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe' /nologo /target:winexe /optimize+ /platform:x64 /reference:System.Security.dll "/win32icon:$icon" "/win32manifest:$manifest" "/out:$target" $source
if($LASTEXITCODE -ne 0){throw 'Secure co-op transport build failed'}
