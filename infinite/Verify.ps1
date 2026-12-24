param([switch]$SkipInstaller,[switch]$TestInstall)
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$qa = Join-Path $PWD ('build/spring6-qa-' + [guid]::NewGuid().ToString('N'))
$download = Join-Path $PWD 'build/spring6-download'
$archive = 'The-Cube-Infinite-Spring-7.0.0-nightly.6-Portable.zip'
$setup = 'The-Cube-Infinite-7.0.0-nightly.6-Setup.exe'
$game = 'The Cube Infinite.exe'
$studios = 'The Cube Infinite Studios.exe'
$expected = @($archive)
if (!$SkipInstaller) { $expected += $setup }
$lines = @(Get-Content -LiteralPath "$download/SHA256SUMS.txt")
if ($lines.Count -ne $expected.Count) { throw 'Wrong number of downloads' }
foreach ($file in $expected) {
    $sum = (Get-FileHash -LiteralPath "$download/$file").Hash.ToLowerInvariant()
    if ("$sum  $file" -cnotin $lines) { throw "Checksum mismatch for $file" }
}
function Test-GamePackage([string]$Folder,[string]$Report) {
    & "$Folder/cpe.exe" --verify
    if ($LASTEXITCODE) { throw 'Changed or missing game files' }
    if ((& "$Folder/cpe.exe" --cpeloader --version) -ne 'CPELoader v3.0') { throw 'Wrong CPELoader' }
    if (!(Test-Path "$Folder/cpe/__main__.py") -or !(Test-Path "$Folder/cpe/infinite_physics.py")) { throw 'Missing CPE folder' }
    $shellReport = @("help","verify","exit") | & "$Folder/cpe.exe" --shell
    if ($LASTEXITCODE -or !($shellReport -match 'Package verified')) { throw 'CPE shell failed' }
    & "$Folder/cpe.exe" -connect $Folder -cpeloader
    if ($LASTEXITCODE) {throw 'Legacy connection failed'}
    $p=Start-Process -FilePath "$Folder/$game" -ArgumentList "--self-test ""$Report""" -PassThru -WindowStyle Hidden
    if (!$p.WaitForExit(180000)) {throw 'Smoke test timed out'}
    $lines=Get-Content -LiteralPath "$Report/report.txt"
    $lines | Write-Host
    if ($p.ExitCode -ne 0 -or 'PASS 7.0.0-nightly.6' -notin $lines -or !($lines -match 'PASS Pygame') -or !($lines -match 'PASS Online') -or !($lines -match 'CPELoader 3.0 verified')) {throw 'Smoke test failed'}
    if (!($lines -match 'PASS compatibility') -or !($lines -match 'PASS Studios sign-in') -or !($lines -match 'PASS Studio file imports')) {throw 'Missing Infinite Mode or Studios tests'}
    if (!($lines -match 'PASS Game menu import')) {throw 'Missing game-only project import tests'}
    if (!($lines -match 'PASS Script preview')) {throw 'Missing Studios scripting tests'}
    $editor=Start-Process -FilePath "$Folder/$studios" -ArgumentList "--self-test ""$Report-editor""" -PassThru -WindowStyle Hidden
    if (!$editor.WaitForExit(90000) -or $editor.ExitCode -ne 0) {throw 'Studios startup test failed'}
    $result=Get-Content -LiteralPath "$Report-editor/report.txt"
    if ($result -notmatch 'PASS Studios desktop') {throw 'Studios account gate failed'}
    Write-Host $result
    Copy-Item -LiteralPath "$Report-editor/studios-login.png" -Destination $Report
}
New-Item -ItemType Directory -Path $qa | Out-Null
Expand-Archive -LiteralPath "$download/$archive" -DestinationPath "$qa/portable"
$allowed=@($game,$studios,'cpe.exe','cpe','Open CPE Command Prompt.cmd','addons','licenses','JSON-LICENSE.txt','LLVM-LICENSE.txt','spring.json','cpe-manifest.json','NIGHTLY_7.0.0.md','LICENCE.txt')
if (Compare-Object -ReferenceObject $allowed -DifferenceObject @(Get-ChildItem -LiteralPath "$qa/portable" -Force -Name)) {throw 'Unexpected portable contents'}
Test-GamePackage "$qa/portable" "$qa/screens"
if (!(Test-Path 'build/spring6-preview')) { Copy-Item -LiteralPath "$qa/screens" -Destination 'build/spring6-preview' -Recurse }
# Change only this disposable QA copy.
Add-Content -LiteralPath "$qa/portable/spring.json" -Value ' '
& "$qa/portable/cpe.exe" --verify
if ($LASTEXITCODE -ne 1) {throw 'CPELoader did not flag changed settings'}
$global:LASTEXITCODE=0
if ($TestInstall) {
    if ($SkipInstaller -or $env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') {
        throw 'Run the silent installer test on a disposable hosted runner.'
    }
    $key='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{D1F13DEA-42AF-4A59-9BEF-32E1274B4098}_is1'
    if (Test-Path -LiteralPath $key) { throw 'Refusing to alter an existing copy' }
    function Invoke-TestSetup([string]$Dest,[string]$Consent) {
        $params="/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /NOICONS /TASKS= /DIR=""$Dest"" $Consent"
        $task=Start-Process -FilePath "$download/$setup" -ArgumentList $params -WindowStyle Hidden -PassThru -Wait
        return $task.ExitCode
    }
    $occupied=New-Item -ItemType Directory -Path "$qa/occupied"
    Set-Content -LiteralPath "$occupied/keep.txt" -Value 'preserve'
    if ((Invoke-TestSetup "$qa/declined" '') -eq 0 -or (Test-Path "$qa/declined")) {throw 'Missing MIT consent'}
    if ((Invoke-TestSetup $occupied.FullName '/ACCEPTMIT=yes') -eq 0 -or (Get-Content "$occupied/keep.txt") -ne 'preserve') {throw 'Existing folder changed'}
    if ((Invoke-TestSetup "$qa/installed" '/ACCEPTMIT=yes') -ne 0) {throw 'Installer failed'}
    try {
        Test-GamePackage "$qa/installed" "$qa/installed-test"
        if ((Get-FileHash -LiteralPath "$qa/installed/$game").Hash -ne (Get-FileHash -LiteralPath "$qa/portable/$game").Hash) {throw 'Installer and portable differ'}
    } finally {
        $uninstall=Start-Process -FilePath "$qa/installed/unins000.exe" -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -PassThru -Wait -WindowStyle Hidden
        if ($uninstall.ExitCode -ne 0 -or (Test-Path $key) -or (Test-Path "$qa/installed/$game")) {throw 'Uninstall failed'}
    }
    Write-Host 'Installer consent, overwrite refusal, install, smoke test and uninstall passed.'
}
Write-Host 'Release verification passed.'
