# PowerShell 7, Windows x64. Activate the Python environment and put Ruby on PATH.
param([switch]$SkipInstaller,[switch]$TestInstall)
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
. ./infinite/Dependencies.ps1
& ./infinite/Icon.ps1
& ./infinite/Icon.ps1 -Studios
$version = '7.0.0-nightly.5'
$exe = 'The Cube Infinite.exe'
$studios = 'The Cube Infinite Studios.exe'
$portable = "The-Cube-Infinite-Spring-$version-Portable.zip"
$setup = "The-Cube-Infinite-$version-Setup"
$package = Join-Path $PWD 'build/spring5-game'
$download = Join-Path $PWD 'build/spring5-download'
$deps = (Resolve-Path build/deps).Path
$bin = Join-Path $deps "$llvm/bin"
$env:PATH = "$bin;" + $env:PATH
$env:TEMP = $env:TMP = (Resolve-Path build).Path
foreach ($folder in $package,$download) {
    if (Test-Path -LiteralPath $folder) {throw "Choose a clean build directory. Existing files in $folder will be preserved."}
    New-Item -ItemType Directory -Path $folder | Out-Null
}
$common=@('-std=c++17','-O2','-static','-DNDEBUG','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00',"-I$deps",'-Iinfinite')
& "$bin/windres.exe" infinite/version.rc -O coff -o build/spring.res
if ($LASTEXITCODE) { throw 'Version resource failed' }
& "$bin/clang++.exe" @common -s -shared infinite/main.cpp build/spring.res -lgdiplus -lgdi32 -lshell32 -lcomdlg32 -lwinhttp -lbcrypt -ladvapi32 -lwinmm -lole32 -luuid -o build/infinite_native.dll
if ($LASTEXITCODE) { throw 'Game compilation failed' }
& "$bin/clang++.exe" @common -s infinite/cli.cpp -lbcrypt -lshell32 -o "$package/cpe.exe"
if ($LASTEXITCODE) { throw 'CPELoader compilation failed' }
& python -m PyInstaller --noconfirm --onefile --windowed --noupx --name 'The Cube Infinite' `
    --distpath $package --specpath build --workpath build/freezer --version-file "$PWD/infinite/version.txt" `
    --icon "$PWD/build/spring.ico" --add-binary "$PWD/build/infinite_native.dll;." `
    --add-data "$PWD/build/spring.png;." --collect-all pymunk --collect-all iroh infinite/app.py
if ($LASTEXITCODE) { throw 'PyInstaller failed' }
$studioInfo = (Get-Content -Raw -LiteralPath 'infinite/version.txt').Replace('The Cube Infinite - Spring Update','The Cube Infinite').Replace('The Cube Infinite','The Cube Infinite Studios').Replace('the_cube_infinite','the_cube_infinite_studios')
$studioInfo | Set-Content -LiteralPath 'build/studios-version.txt' -Encoding utf8NoBOM
& python -m PyInstaller --noconfirm --onefile --windowed --noupx --name 'The Cube Infinite Studios' `
    --distpath $package --specpath build --workpath build/freezer --version-file "$PWD/build/studios-version.txt" `
    --icon "$PWD/build/studios.ico" --add-binary "$PWD/build/infinite_native.dll;." `
    --add-data "$PWD/build/studios.png;." --collect-all pymunk `
    --exclude-module room --exclude-module online --exclude-module iroh infinite/studio_app.py
if ($LASTEXITCODE) { throw 'Studios packaging failed' }
& python infinite/notices.py $package
if ($LASTEXITCODE) { throw 'Missing Python notices' }
New-Item -ItemType Directory -Path "$package/addons" | Out-Null
& ruby infinite/spring.rb "$package/addons/crystal_orchard.json"
if ($LASTEXITCODE) { throw 'Ruby spring pack generation failed' }
Copy-Item -LiteralPath 'addons/summer_burst.py','addons/tropical_twist.rb' -Destination "$package/addons"
foreach ($app in $exe,$studios) {
    $info=(Get-Item -LiteralPath "$package/$app").VersionInfo
    if ($info.ProductVersion -ne $version -or !$info.IsPreRelease -or $info.OriginalFilename -ne $app) { throw "Wrong version information for $app" }
}
Copy-Item -LiteralPath 'infinite/spring.json','LICENCE.txt','infinite/NIGHTLY_7.0.0.md' -Destination $package
Copy-Item -LiteralPath "$deps/nlohmann/LICENSE.MIT" -Destination "$package/JSON-LICENSE.txt"
Copy-Item -LiteralPath "$deps/$llvm/LICENSE.TXT" -Destination "$package/LLVM-LICENSE.txt"
Copy-Item -LiteralPath 'infinite/Open CPE Command Prompt.cmd' -Destination $package
# Ship the CPE sources and bridge tools, excluding local caches and per-player data.
$paths = @(git ls-files -- cpe)
if ($LASTEXITCODE -or !($paths -contains 'cpe/engine.py')) {throw 'Missing tracked CPE files'}
foreach ($relative in $paths) {
    $destination=Join-Path $package $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
    Copy-Item -LiteralPath $relative -Destination $destination
}
Copy-Item -LiteralPath 'infinite/physics.py' -Destination "$package/cpe/infinite_physics.py"
$files=@{}
foreach ($name in $exe,$studios,'cpe.exe','spring.json','cpe/engine.py','cpe/infinite_physics.py','Open CPE Command Prompt.cmd') {
    $files[$name]=(Get-FileHash -LiteralPath "$package/$name").Hash.ToLowerInvariant()
}
@{version=$version;loader='3.0';files=$files} | ConvertTo-Json | Set-Content -LiteralPath "$package/cpe-manifest.json" -Encoding utf8NoBOM
Compress-Archive -Path "$package/*" -DestinationPath "$download/$portable"
Copy-Item -LiteralPath 'infinite/NIGHTLY_7.0.0.md' -Destination $download
if (!$SkipInstaller) {
    $compiler = @("$env:ProgramFiles\Inno Setup 7\ISCC.exe","$([Environment]::GetFolderPath('ProgramFilesX86'))\Inno Setup 6\ISCC.exe","$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
        Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1
    if (!$compiler) { throw 'Install Inno Setup 6 or 7' }
    & $compiler "/DPayloadDir=$package" "/DOutputDir=$download" "/DReleaseVersion=$version" "/DGameExe=$exe" "/DStudiosExe=$studios" '/DGameName=The Cube Infinite Nightly' '/DInstallerId=D1F13DEA-42AF-4A59-9BEF-32E1274B4098' "/DSetupName=$setup" "/DReleaseIcon=$PWD\build\spring.ico" '/DWindowsVersion=7.0.0.5' 'installer/TheCubeBetaNightly.iss'
    if ($LASTEXITCODE) { throw 'Setup compilation failed' }
}
Get-ChildItem -LiteralPath $download -File | Where-Object { $_.Extension -in '.zip','.exe' } | Sort-Object Name |
    ForEach-Object { (Get-FileHash -LiteralPath $_.FullName).Hash.ToLowerInvariant() + '  ' + $_.Name } |
    Set-Content -LiteralPath "$download/SHA256SUMS.txt" -Encoding ascii
& ./infinite/Verify.ps1 -SkipInstaller:$SkipInstaller -TestInstall:$TestInstall
