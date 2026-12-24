# Run in the repository root. Download only the pinned inputs missing from build/deps.
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path build/deps/nlohmann -Force | Out-Null
function Get-PinnedInput([string]$Url,[string]$Path,[string]$Digest) {
    if (!(Test-Path -LiteralPath $Path)) {
        curl.exe --fail --silent --show-error --retry 3 -L $Url -o $Path
        if ($LASTEXITCODE) { throw "Download failed for $Path" }
    }
    if ((Get-FileHash -LiteralPath $Path).Hash -ne $Digest) { throw "Checksum mismatch for $Path" }
}
$jsonId = '55f93686c01528224f448c19128836e7df245f72'
$llvm = 'llvm-mingw-20261215-ucrt-x86_64'
Get-PinnedInput "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/$llvm.zip" 'build/deps/toolchain.zip' '3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797'
Get-PinnedInput "https://raw.githubusercontent.com/nlohmann/json/$jsonId/single_include/nlohmann/json.hpp" 'build/deps/nlohmann/json.hpp' 'AAF127C04CB31C406E5B04A63F1AE89369FCCDE6D8FA7CDDA1ED4F32DFC5DE63'
Get-PinnedInput "https://raw.githubusercontent.com/nlohmann/json/$jsonId/LICENSE.MIT" 'build/deps/nlohmann/LICENSE.MIT' '46A65CFFD1EA955132D95A8DD921640714A8D6B537D2E4E482D31145AE95B603'
if (!(Test-Path "build/deps/$llvm/bin/clang++.exe")) {
    & "$env:SystemRoot\System32\tar.exe" -xf build/deps/toolchain.zip -C build/deps
    if ($LASTEXITCODE) { throw 'Compiler extraction failed' }
}
