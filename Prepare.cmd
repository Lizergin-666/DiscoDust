@echo off
setlocal
cd /d "%~dp0"
call :club || exit /b 1
call :people || exit /b 1
exit /b 0

:club
if exist "club.dat" powershell.exe -NoProfile -Command "if ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes((Resolve-Path 'club.dat')))).Replace('-','') -eq '94CA9FE4C929FCAE8EE0308C51D5DD351EB8B9ED46A6CB614E5F4662AECE7A42') { exit 0 } else { exit 1 }" && exit /b 0
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; $z=[IO.Compression.ZipFile]::OpenRead((Resolve-Path 'assets\club.zip')); try { [IO.Compression.ZipFileExtensions]::ExtractToFile($z.GetEntry('club.dat'),(Join-Path (Get-Location) 'club.dat.tmp'),$true) } finally { $z.Dispose() }; if ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes((Join-Path (Get-Location) 'club.dat.tmp')))).Replace('-','') -ne '94ca9fe4c929fcae8ee0308c51d5dd351eb8b9ed46a6cb614e5f4662aece7a42') { throw 'Invalid club.dat' }; Rename-Item -LiteralPath 'club.dat.tmp' -NewName 'club.dat'"
exit /b %errorlevel%

:people
if exist "people.dat" powershell.exe -NoProfile -Command "if ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes((Resolve-Path 'people.dat')))).Replace('-','') -eq 'E14E59319ACD2927D879B97BB59A3E3737D3486E02D513AF02DAE9DE7FA71B42') { exit 0 } else { exit 1 }" && exit /b 0
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; $out=[IO.File]::Create((Join-Path (Get-Location) 'people.dat.tmp')); try { foreach($i in 1,2,3){ $z=[IO.Compression.ZipFile]::OpenRead((Resolve-Path ('assets\people'+$i+'.zip'))); try { $s=$z.GetEntry('people.dat.'+$i).Open(); $s.CopyTo($out); $s.Dispose() } finally { $z.Dispose() } } } finally { $out.Dispose() }; if ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes((Join-Path (Get-Location) 'people.dat.tmp')))).Replace('-','') -ne 'e14e59319acd2927d879b97bb59a3e3737d3486e02d513af02dae9de7fa71b42') { throw 'Invalid people.dat' }; Move-Item -Force -LiteralPath 'people.dat.tmp' -Destination 'people.dat'"
exit /b %errorlevel%
