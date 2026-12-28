# package.ps1 -Exe <RevXRecomp.exe> [-Version 1.0.0] [-Private]
# Puts a finished build in dist\RevXRecomp-v<version>-Windows-x64.zip. -Private: the exe contains translated game code; never share that zip.
param([string]$Version = 'dev', [Parameter(Mandatory)][string]$Exe, [switch]$Private)
$ErrorActionPreference = 'Stop'; $root = Split-Path $PSScriptRoot
$n = "RevXRecomp-v$Version-Windows-x64"; if ($Private) { $n += '-private' }; $d = "$root\dist\$n"
if (Test-Path $d) { Remove-Item $d -Recurse }; if (Test-Path "$d.zip") { Remove-Item "$d.zip" }; New-Item -ItemType Directory -Force "$d\hd" | Out-Null
Copy-Item $Exe "$d\RevXRecomp.exe"
foreach ($f in 'LICENSE', 'THIRD_PARTY.md', 'README.md', 'LEESMIJ.md', 'recomplauncher.json', 'third_party\gamecontrollerdb\gamecontrollerdb.txt') { Copy-Item "$root\$f" $d }
Copy-Item "$root\shaders", "$root\licenses" $d -Recurse
$hd = 'Put DDS files here (BC7, BC3, BC1 or RGBA) named <address>_<width>x<height>.dds.', 'Make templates with "Export the sprites on screen" (F1, Picture).', '', 'Zet hier DDS-bestanden (BC7, BC3, BC1 of RGBA) met de naam <adres>_<breedte>x<hoogte>.dds.', 'Maak sjablonen met "Exporteer sprites in beeld" (F1, Beeld).', ''
[IO.File]::WriteAllText("$d\hd\README.txt", ($hd -join "`r`n"))
# Files at the top of the zip: RecompLauncher looks for recomplauncher.json next to the program. Entry names need forward slashes.
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem; $z = [IO.Compression.ZipFile]::Open("$d.zip", 'Create')
try { foreach ($f in Get-ChildItem $d -Recurse -File) { [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $f.FullName, $f.FullName.Substring($d.Length + 1).Replace('\', '/'), 'Optimal') } } finally { $z.Dispose() }
Remove-Item $d -Recurse; Get-Item "$d.zip" | Select-Object Name, Length
