$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."

$manifest = Get-Content -Raw package.blood
if ($manifest -cnotmatch '(?m)^\s*version:\s*"([0-9]+\.[0-9]+\.[0-9]+)"\s*$') {
    throw 'Expected a numeric release version in package.blood'
}
$version = $Matches[1]
$name = 'Eargasm-windows-x86_64'
$source = (Get-Item -LiteralPath "dist/$name").FullName
foreach ($file in 'Eargasm.exe', 'eargasm-update.exe') {
    if (!(Test-Path -LiteralPath "$source/$file" -PathType Leaf)) { throw "Missing $file" }
}
if (!(Get-ChildItem -LiteralPath "$source/assets" -File -Recurse)) { throw 'Empty assets folder' }
$files = Get-ChildItem -LiteralPath $source -Recurse -File -Force | Get-FileHash

# Use the hosted runner's installation, never a compiler resolved through PATH.
# The preprocessor checks the compiler version before producing the installer.
$compiler = Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'
if (!(Test-Path -LiteralPath $compiler -PathType Leaf)) { throw "Missing compiler at $compiler" }
& $compiler "/DPackageVersion=$version" 'packaging\windows.iss'
if ($LASTEXITCODE) { throw "ISCC exited with $LASTEXITCODE" }
$setup = (Get-Item -LiteralPath "dist/$name-setup.exe").FullName

function Invoke-Unattended([string]$Executable, [string]$Options = '') {
    $arguments = "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART $Options"
    $process = Start-Process -FilePath $Executable -ArgumentList $arguments -Wait -PassThru
    if ($process.ExitCode) { throw "$Executable exited with $($process.ExitCode)" }
}

# The production installer owns these per-user entries even with /DIR overridden.
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\bloodylab.Eargasm_is1'
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs', 'DoNotVerify')) 'Eargasm.lnk'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory', 'DoNotVerify')) 'Eargasm.lnk'
foreach ($entry in $key, $shortcut, $desktop) {
    if (Test-Path -LiteralPath $entry) { throw "Refusing to overwrite $entry during installer tests" }
}

$root = Join-Path ([IO.Path]::GetTempPath()) "Eargasm test $([guid]::NewGuid())"
$payload = Join-Path $root $name
$uninstall = Join-Path $root 'unins000.exe'
$marker = Join-Path $root 'unrelated.txt'
$extra = Join-Path $payload 'unrelated.txt'
New-Item -ItemType Directory -Path $root | Out-Null
$previousHome = $env:EARGASM_HOME
try {
    $env:EARGASM_HOME = Join-Path $root 'test profile'
    Set-Content -LiteralPath $marker -Value 'preserve'
    foreach ($pass in 1, 2) {
        Invoke-Unattended $setup "/DIR=`"$root`" /SP-"
        if (!(Test-Path -LiteralPath $uninstall -PathType Leaf)) { throw 'Missing outer uninstaller' }
        if ((Get-ItemProperty -LiteralPath $key).DisplayVersion -ne $version) { throw 'Wrong installed version' }
        $link = (New-Object -ComObject WScript.Shell).CreateShortcut($shortcut)
        if ($link.TargetPath -ne "$payload\Eargasm.exe" -or (Test-Path -LiteralPath $desktop)) {
            throw 'Unexpected Start menu target or desktop shortcut'
        }
        foreach ($file in $files) {
            $relative = $file.Path.Substring($source.Length + 1)
            if ((Get-FileHash -LiteralPath (Join-Path $payload $relative)).Hash -ne $file.Hash) {
                throw "Installed file mismatch on pass $pass - $relative"
            }
        }
        if ($pass -eq 1) {
            Set-Content -LiteralPath $extra -Value 'preserve'
            Remove-Item -LiteralPath "$payload/eargasm-update.exe"
        }
    }
} finally {
    $env:EARGASM_HOME = $previousHome
    if (Test-Path -LiteralPath $uninstall -PathType Leaf) { Invoke-Unattended $uninstall }
}
foreach ($entry in $marker, $extra) {
    if ((Get-Content -LiteralPath $entry -Raw).Trim() -ne 'preserve') { throw "Modified $entry" }
}
foreach ($entry in $key, $shortcut, $desktop) {
    if (Test-Path -LiteralPath $entry) { throw "Uninstall left $entry" }
}
Remove-Item -LiteralPath $marker, $extra
if (Get-ChildItem -LiteralPath $root -File -Recurse -Force) { throw "Uninstall left files in $root" }
Remove-Item -LiteralPath $root -Recurse -Force
Write-Host "Verified Eargasm $version install, repair and uninstall"
