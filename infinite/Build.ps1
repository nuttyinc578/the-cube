# PowerShell 7, Windows x64. The 6.x Python checkout is not a build dependency.
param([switch]$SkipInstaller,[switch]$TestInstall)
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
. ./infinite/Dependencies.ps1
& ./infinite/Icon.ps1
$version = '7.0.0-nightly.1'
$exe = 'The Cube Infinite.exe'
$portable = "The-Cube-Infinite-Spring-$version-Portable.zip"
$setup = "The-Cube-Infinite-$version-Setup"
$package = Join-Path $PWD 'build/infinite-game'
$download = Join-Path $PWD 'build/infinite-download'
$deps = (Resolve-Path build/deps).Path
$bin = Join-Path $deps "$llvm/bin"
$box = Join-Path $deps "box2d-$boxId"
$env:PATH = "$bin;" + $env:PATH
$env:TEMP = $env:TMP = (Resolve-Path build).Path
foreach ($folder in $package,$download) {
    if (Test-Path -LiteralPath $folder) {throw "Choose a clean build directory. Existing files in $folder will be preserved."}
    New-Item -ItemType Directory -Path $folder | Out-Null
}
$common=@('-std=c++17','-O2','-static','-DNDEBUG','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00',"-I$deps","-I$box/include","-I$box/src",'-Iinfinite')
$physics = Get-ChildItem -LiteralPath "$box/src" -Filter '*.cpp' -Recurse | Select-Object -ExpandProperty FullName
& "$bin/windres.exe" infinite/version.rc -O coff -o build/spring.res
if ($LASTEXITCODE) { throw 'Version resource failed' }
& "$bin/clang++.exe" @common -s -municode -mwindows infinite/main.cpp @physics build/spring.res -lgdiplus -lgdi32 -lshell32 -lwinhttp -lbcrypt -ladvapi32 -lwinmm -lole32 -luuid -o "$package/$exe"
if ($LASTEXITCODE) { throw 'Game compilation failed' }
& "$bin/clang++.exe" @common -s infinite/cli.cpp -lbcrypt -lshell32 -o "$package/cpe.exe"
if ($LASTEXITCODE) { throw 'CPELoader compilation failed' }
$info=(Get-Item -LiteralPath "$package/$exe").VersionInfo
if ($info.ProductVersion -ne $version -or !$info.IsPreRelease) { throw 'Wrong executable version' }
Copy-Item -LiteralPath 'infinite/spring.json','LICENCE.txt','infinite/NIGHTLY_7.0.0.md' -Destination $package
Copy-Item -LiteralPath "$box/LICENSE" -Destination "$package/Box2D-LICENSE.txt"
Copy-Item -LiteralPath "$deps/nlohmann/LICENSE.MIT" -Destination "$package/JSON-LICENSE.txt"
Copy-Item -LiteralPath "$deps/$llvm/LICENSE.TXT" -Destination "$package/LLVM-LICENSE.txt"
$files=@{}
foreach ($name in $exe,'cpe.exe','spring.json') {
    $files[$name]=(Get-FileHash -LiteralPath "$package/$name").Hash.ToLowerInvariant()
}
@{version=$version;loader='3.0';files=$files} | ConvertTo-Json | Set-Content -LiteralPath "$package/cpe-manifest.json" -Encoding utf8NoBOM
Compress-Archive -Path "$package/*" -DestinationPath "$download/$portable"
Copy-Item -LiteralPath 'infinite/NIGHTLY_7.0.0.md' -Destination $download
if (!$SkipInstaller) {
    $compiler = @("$env:ProgramFiles\Inno Setup 7\ISCC.exe","$([Environment]::GetFolderPath('ProgramFilesX86'))\Inno Setup 6\ISCC.exe","$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
        Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1
    if (!$compiler) { throw 'Install Inno Setup 6 or 7' }
    & $compiler "/DPayloadDir=$package" "/DOutputDir=$download" "/DReleaseVersion=$version" "/DGameExe=$exe" '/DGameName=The Cube Infinite Nightly' '/DInstallerId=3D578ECB-C655-46F5-8772-8158C193B09D' "/DSetupName=$setup" "/DReleaseIcon=$PWD\build\spring.ico" '/DWindowsVersion=7.0.0.1' 'installer/TheCubeBetaNightly.iss'
    if ($LASTEXITCODE) { throw 'Setup compilation failed' }
}
Get-ChildItem -LiteralPath $download -File | Where-Object { $_.Extension -in '.zip','.exe' } | Sort-Object Name |
    ForEach-Object { (Get-FileHash -LiteralPath $_.FullName).Hash.ToLowerInvariant() + '  ' + $_.Name } |
    Set-Content -LiteralPath "$download/SHA256SUMS.txt" -Encoding ascii
& ./infinite/Verify.ps1 -SkipInstaller:$SkipInstaller -TestInstall:$TestInstall
