$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
New-Item -ItemType Directory -Force target, vendor/include, vendor/lib | Out-Null
$base = 'raylib-6.2_win64_msvc16'
$archive = "target/$base.zip"
if (!(Test-Path $archive)) {
    gh release download 6.2 -R raysan5/raylib -p "$base.zip" -D target
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
if ((Get-FileHash $archive -Algorithm SHA256).Hash -ne '8467b5dd6db4d7ab942f3148a3d30d93be6ed9b2fab88069d177e59604268ebd') {
    throw 'Invalid raylib archive'
}
Expand-Archive $archive target/desktop -Force
Copy-Item "target/desktop/$base/include/raylib.h" vendor/include
Copy-Item "target/desktop/$base/lib/raylib.lib" vendor/lib
$sourceDir = Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
try {
    gh repo clone raysan5/raylib $sourceDir -- --config core.autocrlf=false --branch 6.2 --depth 1 --sparse --filter=blob:none
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    git -C $sourceDir sparse-checkout set src
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    if ((git -C $sourceDir rev-parse HEAD) -ne '02566453880e06bec97f5b8160fa6fe1e98397ca') { throw 'Unexpected revision' }
    git -C $sourceDir apply (Resolve-Path 'packaging/vorbis-offset.patch').Path
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    clang -O2 -Wall -Wextra -Werror -DSUPPORT_FILEFORMAT_FLAC=1 -isystem "$sourceDir/src" -c src/host/audio/device.c -o target/raudio.obj
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    llvm-ar rcs vendor/lib/earaudio.lib target/raudio.obj
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
} finally {
    if (Test-Path $sourceDir) { Remove-Item -Recurse -Force $sourceDir }
}

# Catalog playback extracts with yt-dlp and a JavaScript engine. Neither is
# needed for local files, so a missing tool only warns.
foreach ($tool in 'yt-dlp', 'deno') {
    if (Get-Command $tool -ErrorAction SilentlyContinue) { continue }
    $package = if ($tool -eq 'deno') { 'DenoLand.Deno' } else { 'yt-dlp.yt-dlp' }
    Write-Warning "Install $tool for catalog playback: winget install --id $package"
}
