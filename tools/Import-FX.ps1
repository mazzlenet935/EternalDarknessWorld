param(
    [string]$GameDir = $PSScriptRoot,
    [string]$Archive,
    [string]$LogFile,
    [switch]$Optional
)
$ErrorActionPreference = 'Stop'
if ($LogFile) { Start-Transcript -LiteralPath $LogFile -Force | Out-Null }
$expected = '41fa5c2c445368e353ddc30c987cbea3631e05975d31fead34e77b7ab9b72b1f'
if (!$Archive) {
    $Archive = Join-Path $GameDir 'fx.rar'
    if (!(Test-Path -LiteralPath $Archive -PathType Leaf) -and $env:USERPROFILE) {
        $download = Join-Path $env:USERPROFILE 'Downloads\fx.rar'
        if (Test-Path -LiteralPath $download -PathType Leaf) { $Archive = $download }
    }
}
if (!(Test-Path -LiteralPath $Archive -PathType Leaf)) {
    if ($Optional) { Write-Warning "FX not imported: place fx.rar in $GameDir then run Import-FX.ps1."; exit 0 }
    throw "Archive not found: $Archive"
}
$Archive = (Resolve-Path -LiteralPath $Archive).Path
if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $expected) { throw 'Wrong fx.rar (SHA256 mismatch). Use the original supplied archive.' }
$manifests = @(Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'fx-manifest-*.tsv' | Sort-Object Name)
$rows = @($manifests | ForEach-Object { Import-Csv -LiteralPath $_.FullName -Delimiter "`t" -Encoding UTF8 })
if ($rows.Count -ne 1113) { throw 'Missing FX manifest entries.' }
$root = [IO.Path]::GetFullPath($GameDir).TrimEnd('\') + '\'
$temp = Join-Path ([IO.Path]::GetTempPath()) ('EDW-FX-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    # The exact, previously inspected archive is verified before extraction.
    Push-Location $temp
    try {
        $extracted = $false
        if (Get-Command cmake -ErrorAction SilentlyContinue) {
            & cmake -E tar xf $Archive
            $extracted = ($LASTEXITCODE -eq 0)
        }
        if (!$extracted -and (Get-Command tar.exe -ErrorAction SilentlyContinue)) {
            & tar.exe -xf $Archive
            $extracted = ($LASTEXITCODE -eq 0)
        }
        if (!$extracted) { throw 'RAR extraction failed (requires CMake/libarchive or Windows tar.exe). ' }
    } finally { Pop-Location }
    # Validate all entries before touching the game library.
    foreach ($row in $rows) {
        $src = Join-Path $temp $row.source
        $dest = [IO.Path]::GetFullPath((Join-Path $root $row.destination))
        if (!$dest.StartsWith($root,[StringComparison]::OrdinalIgnoreCase) -or $row.destination -notmatch '^assets/(library|fx-review)/') { throw 'Unsafe manifest path.' }
        $item = Get-Item -LiteralPath $src
        if ($item.PSIsContainer -or $item.Length -ne [long]$row.bytes) { throw "Invalid archive entry: $($row.source)" }
        if (Test-Path -LiteralPath $dest) {
            if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $dest).Hash) { throw "Existing modified file: $dest. Move it aside before importing." }
        }
    }
    foreach ($row in $rows) {
        $dest = Join-Path $root $row.destination
        if (!(Test-Path -LiteralPath $dest)) {
            [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest)) | Out-Null
            Copy-Item -LiteralPath (Join-Path $temp $row.source) -Destination $dest
        }
    }
    Write-Host "FX-2026 imported: $($rows.Count) resources (review crops are outside the active library)."
} finally { Remove-Item -LiteralPath $temp -Recurse -Force }
