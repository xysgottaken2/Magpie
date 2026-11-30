param(
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'ANR'),
    [string]$ArchivePath
)
$ErrorActionPreference = 'Stop'
$version = 'FG-V.B20'
$asset = 'anr-fg-V.B20-addon.zip'
$sha256 = '750885d982b0e58e815004da698999f3b85f20c84a28c33cc15ae54e555f70ae'
$bytes = 4130422
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
if (Test-Path -LiteralPath $OutputDirectory) {
    throw "ANR directory already exists: $OutputDirectory. Close Magpie and move the old directory aside before installing."
}
$work = Join-Path ([IO.Path]::GetTempPath()) ('magpie-anr-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
try {
    if (!$ArchivePath) {
        $ArchivePath = Join-Path $work $asset
        Invoke-WebRequest -Uri "https://github.com/apex-compute/ANR/releases/download/$version/$asset" -OutFile $ArchivePath
    }
    if ((Get-Item -LiteralPath $ArchivePath).Length -ne $bytes -or
        (Get-FileHash -LiteralPath $ArchivePath -Algorithm SHA256).Hash -ne $sha256) {
        throw 'Official ANR release archive identity mismatch.'
    }
    $extract = Join-Path $work 'extracted'
    Expand-Archive -LiteralPath $ArchivePath -DestinationPath $extract
    $providers = @(Get-ChildItem -LiteralPath $extract -Recurse -File -Filter 'nvngx_dlssg.dll' |
        Where-Object { $_.Directory.Name -eq 'dlssg' -and $_.Directory.Parent.Name -eq 'Apex Neural Rendering FG' })
    if ($providers.Count -ne 1) { throw 'Unexpected ANR release layout: expected one Apex Neural Rendering FG/dlssg/nvngx_dlssg.dll.' }
    $source = $providers[0].Directory.Parent.FullName
    $parent = Split-Path -Parent $OutputDirectory
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    $stage = $OutputDirectory + '.staging.' + [guid]::NewGuid().ToString('N')
    try {
        Copy-Item -LiteralPath $source -Destination $stage -Recurse
        if (!(Test-Path -LiteralPath (Join-Path $stage 'dlssg/nvngx_dlssg.dll') -PathType Leaf)) { throw 'ANR staging failed.' }
        Move-Item -LiteralPath $stage -Destination $OutputDirectory
    } finally {
        if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
    }
    Write-Host "Verified official ANR $version installed: $OutputDirectory"
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force
}
