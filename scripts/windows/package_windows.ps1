param(
    [Parameter(Mandatory = $true)]
    [string]$StageDir,

    [Parameter(Mandatory = $true)]
    [string]$OutDir,

    [string]$Version = '25.03-turbo.1',

    [string]$MinGWDir = '',

    [string]$IsccPath = ''
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$stageResolved = (Resolve-Path $StageDir).Path
New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
$outResolved = (Resolve-Path $OutDir).Path

if (-not $IsccPath) {
    $cands = @(
        'C:\Program Files (x86)\Inno Setup 6\ISCC.exe',
        'C:\Program Files\Inno Setup 6\ISCC.exe',
        (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
    )
    $cmd = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($cmd) { $cands = @($cmd.Source) + $cands }
    foreach ($c in $cands) {
        if ($c -and (Test-Path $c)) { $IsccPath = $c; break }
    }
}

function Copy-CleanStage([string]$src, [string]$dst) {
    if (Test-Path $dst) { Remove-Item $dst -Recurse -Force }
    New-Item -ItemType Directory -Path $dst -Force | Out-Null
    & robocopy $src $dst /E /NFL /NDL /NJH /NJS /NC /NS /NP /XD config .git /XF '*.old' '*.conf' 'portable.flag' '*.log' '*.RPT' | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy failed with exit code $LASTEXITCODE" }
    Copy-Item (Join-Path $repoRoot 'LICENSE') (Join-Path $dst 'LICENSE.txt') -Force
    Copy-Item (Join-Path $repoRoot 'AUTHORS.upstream') (Join-Path $dst 'AUTHORS.upstream.txt') -Force
    Copy-Item (Join-Path $repoRoot 'THIRD_PARTY_LICENSES.txt') (Join-Path $dst 'THIRD_PARTY_LICENSES.txt') -Force
}

function New-ZipPackage([string]$sourceDir, [string]$zipPath) {
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
    [System.IO.Compression.ZipFile]::CreateFromDirectory(
        $sourceDir,
        $zipPath,
        [System.IO.Compression.CompressionLevel]::Optimal,
        $false
    )
}

$tmpRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("cb25_pkg_" + [System.Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmpRoot -Force | Out-Null

$artifacts = @()
try {
    $cleanStage = Join-Path $tmpRoot 'stage_clean'
    Copy-CleanStage $stageResolved $cleanStage

    # 1. Windows Portable (Without Compiler)
    $portNoComp = Join-Path $tmpRoot 'portable_nocomp'
    Copy-CleanStage $cleanStage $portNoComp
    New-Item -ItemType File -Path (Join-Path $portNoComp 'portable.flag') -Force | Out-Null
    Copy-Item (Join-Path $repoRoot 'packaging\windows\Create-Desktop-Shortcut.cmd') (Join-Path $portNoComp 'Create-Desktop-Shortcut.cmd') -Force
    $zipNoComp = Join-Path $outResolved "CodeBlocks-25.03-Turbo-$Version-win64-portable.zip"
    New-ZipPackage $portNoComp $zipNoComp
    $artifacts += $zipNoComp

    $hasMinGW = ($MinGWDir -and (Test-Path $MinGWDir))
    if ($hasMinGW) {
        $mingwResolved = (Resolve-Path $MinGWDir).Path
        $portWithComp = Join-Path $tmpRoot 'portable_mingw'
        Copy-CleanStage $portNoComp $portWithComp
        New-Item -ItemType File -Path (Join-Path $portWithComp 'portable.flag') -Force | Out-Null
        Copy-Item (Join-Path $repoRoot 'packaging\windows\Create-Desktop-Shortcut.cmd') (Join-Path $portWithComp 'Create-Desktop-Shortcut.cmd') -Force
        & robocopy $mingwResolved (Join-Path $portWithComp 'MinGW') /E /NFL /NDL /NJH /NJS /NC /NS /NP | Out-Null
        if ($LASTEXITCODE -ge 8) { throw "robocopy MinGW failed with exit code $LASTEXITCODE" }
        $zipWithComp = Join-Path $outResolved "CodeBlocks-25.03-Turbo-$Version-win64-mingw-portable.zip"
        New-ZipPackage $portWithComp $zipWithComp
        $artifacts += $zipWithComp
    }

    # 2. Windows Setup (Inno Setup)
    if ($IsccPath -and (Test-Path $IsccPath)) {
        $iss = Join-Path $repoRoot 'packaging\windows\installer.iss'
        & $IsccPath "/DAppVersion=$Version" "/DStageDir=$cleanStage" "/DOutputDir=$outResolved" "/DWithMinGW=0" $iss
        if ($LASTEXITCODE -ne 0) { throw "ISCC (WithMinGW=0) failed" }
        $artifacts += Join-Path $outResolved "CodeBlocks-25.03-Turbo-$Version-win64-setup.exe"

        if ($hasMinGW) {
            $mingwResolved = (Resolve-Path $MinGWDir).Path
            & $IsccPath "/DAppVersion=$Version" "/DStageDir=$cleanStage" "/DOutputDir=$outResolved" "/DWithMinGW=1" "/DMinGWDir=$mingwResolved" $iss
            if ($LASTEXITCODE -ne 0) { throw "ISCC (WithMinGW=1) failed" }
            $artifacts += Join-Path $outResolved "CodeBlocks-25.03-Turbo-$Version-win64-mingw-setup.exe"
        }
    } else {
        Write-Warning "ISCC.exe not found; skipped Windows Setup .exe generation."
    }

    $sumFile = Join-Path $outResolved 'SHA256SUMS-windows.txt'
    $lines = foreach ($a in $artifacts) {
        $h = (Get-FileHash $a -Algorithm SHA256).Hash.ToLowerInvariant()
        "$h  $([System.IO.Path]::GetFileName($a))"
    }
    Set-Content -Path $sumFile -Value $lines -Encoding ASCII
    Write-Output "Created packages:"
    $artifacts | ForEach-Object { Write-Output "  $_" }
    Write-Output "Checksums: $sumFile"
}
finally {
    if (Test-Path $tmpRoot) { Remove-Item $tmpRoot -Recurse -Force }
}
