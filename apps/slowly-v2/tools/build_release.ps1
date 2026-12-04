# tools/build_release.ps1 —— 构建 Slowly 的可发布固件与清单。
#
# 用法（先激活 ESP-IDF 5.5.3 环境）：
#   pwsh -File tools/build_release.ps1 -Edition v2 -Revision 0
#
# 产物（dist/）：
#   slowly-v2.0-app.bin      只刷 app 分区（0x10000），保留 NVS/进度；不含中文语音
#   slowly-v2.0-full.bin     整片镜像（0x0），含 bootloader/分区表/app/storage 中文语音
#   slowly-v2.0-storage.bin  storage 分区镜像（0x400000），配合 app-only 使用
#   slowly-v2.0.json         版本、词数、音频、大小、SHA-256、偏移
#
# 说明：storage 已在 main/CMakeLists.txt 里注册为 flash 镜像，所以
# `idf.py merge-bin` 产出的 full 镜像天然包含中文语音包。

[CmdletBinding()]
param(
    [string]$Edition = "v2",
    [string]$Revision = "0",
    [string]$OutDir = ""
)

$ErrorActionPreference = "Stop"

$sourceEdition = "v2"
if ($Edition -ne $sourceEdition) {
    throw "当前源码只有 $sourceEdition 的词表；做 $Edition 需要先替换词表、音频和进度键。"
}

if ($Edition -notmatch '^v\d+$') {
    throw "Edition 必须形如 v1、v2，收到：$Edition"
}
if ($Revision -notmatch '^\d+$') {
    throw "Revision 必须是非负整数，收到：$Revision"
}
if (-not $env:IDF_PATH) {
    throw "请先激活 ESP-IDF 5.5.3 环境（IDF_PATH 为空）"
}

function Get-Partition([string]$path, [string]$name) {
    $line = Get-Content -LiteralPath $path |
        Where-Object { $_ -match ("^\s*" + [regex]::Escape($name) + "\s*,") } |
        Select-Object -First 1
    if (-not $line) { throw "partitions.csv 里没有 $name 分区" }
    $fields = ($line -split '#', 2)[0] -split ',' | ForEach-Object { $_.Trim() }
    if ($fields.Count -lt 5) { throw "无法解析分区行：$line" }
    return [pscustomobject]@{
        Offset = [Convert]::ToInt64(($fields[3] -replace '^0x', ''), 16)
        Size   = [Convert]::ToInt64(($fields[4] -replace '^0x', ''), 16)
    }
}

$version = "$Edition.$Revision"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$build = Join-Path $root "build"
$app = Join-Path $build "FoloToy-AI-Passport.bin"
$wordsTsv = Join-Path $root "tools\wordbank\words.tsv"
$zhPack = Join-Path $root "main\audio\slowly_zh.pack"
$partitions = Join-Path $root "partitions.csv"
if (-not $OutDir) {
    $OutDir = Join-Path $root "dist"
}
$dist = [System.IO.Path]::GetFullPath($OutDir)
New-Item -ItemType Directory -Force -Path $dist | Out-Null

$wordCount = (Get-Content -LiteralPath $wordsTsv | Measure-Object -Line).Lines - 1
if ($wordCount -le 0) { throw "词表为空：$wordsTsv" }
$appPart = Get-Partition $partitions "factory"
$storagePart = Get-Partition $partitions "storage"
$idf = Join-Path $env:IDF_PATH "tools\idf.py"
$python = (Get-Command python -ErrorAction Stop).Source

# 词表 / C 词库 / 两个音频包必须一致，且中文包放得进 storage。
Push-Location $root
try {
    & $python "tools\check_wordbank.py" 2>&1
    if ($LASTEXITCODE -ne 0) { throw "词表/词库/音频包一致性检查失败" }

    Write-Host "构建 $version（edition=$Edition revision=$Revision，$wordCount 词）..."
    & $python $idf "-DSLOWLY_EDITION=$Edition" "-DSLOWLY_REVISION=$Revision" build
    if ($LASTEXITCODE -ne 0) { throw "idf.py build 失败，退出码 $LASTEXITCODE" }
} finally {
    Pop-Location
}

if (-not (Test-Path $app)) { throw "没有找到 app 镜像：$app" }
if (-not (Test-Path $zhPack)) { throw "没有找到中文语音包：$zhPack" }

$appSize = (Get-Item -LiteralPath $app).Length
if ($appSize -gt $appPart.Size) {
    throw "app 镜像 $appSize 字节超过分区 $($appPart.Size) 字节"
}

$appOut = Join-Path $dist "slowly-$version-app.bin"
$fullOut = Join-Path $dist "slowly-$version-full.bin"
$storageOut = Join-Path $dist "slowly-$version-storage.bin"
Copy-Item -LiteralPath $app -Destination $appOut -Force
Copy-Item -LiteralPath $zhPack -Destination $storageOut -Force

Push-Location $root
try {
    & $python $idf merge-bin -o $fullOut
    if ($LASTEXITCODE -ne 0) { throw "idf.py merge-bin 失败，退出码 $LASTEXITCODE" }
} finally {
    Pop-Location
}

$fullSize = (Get-Item -LiteralPath $fullOut).Length
if ($fullSize -gt 8MB) { throw "full 镜像 $fullSize 字节超过 8 MB" }

# 核对 full 镜像里的 storage 区与 slowly_zh.pack 完全一致。
$fullBytes = [System.IO.File]::ReadAllBytes($fullOut)
$zhBytes = [System.IO.File]::ReadAllBytes($storageOut)
if ($fullBytes.Length -lt ($storagePart.Offset + $zhBytes.Length)) {
    throw "full 镜像没有覆盖 storage 分区末尾"
}
$sha = [System.Security.Cryptography.SHA256]::Create()
$sliceHash = [Convert]::ToHexString($sha.ComputeHash($fullBytes, [int]$storagePart.Offset, $zhBytes.Length))
$zhHash = (Get-FileHash -LiteralPath $storageOut -Algorithm SHA256).Hash
if ($sliceHash -ne $zhHash) {
    throw "full 镜像 storage 区与 slowly_zh.pack 不一致"
}

$appHash = (Get-FileHash -LiteralPath $appOut -Algorithm SHA256).Hash
$fullHash = (Get-FileHash -LiteralPath $fullOut -Algorithm SHA256).Hash
$storageHash = (Get-FileHash -LiteralPath $storageOut -Algorithm SHA256).Hash

$manifest = [ordered]@{
    app = "Slowly"
    edition = $Edition
    revision = $Revision
    version = $version
    word_count = $wordCount
    built_at = (Get-Date).ToString("o")
    audio = [ordered]@{
        english = "en-US-GuyNeural +0%, 16 kHz IMA ADPCM"
        chinese = "zh-CN-YunyangNeural -10%, 16 kHz IMA ADPCM"
    }
    app_only = [ordered]@{
        file = [System.IO.Path]::GetFileName($appOut)
        flash_offset = "0x10000"
        size = $appSize
        sha256 = $appHash
        note = "只刷 app 分区，保留 NVS/进度；不包含中文语音，需 storage 已刷"
    }
    full = [ordered]@{
        file = [System.IO.Path]::GetFileName($fullOut)
        flash_offset = "0x0"
        size = $fullSize
        sha256 = $fullHash
        note = "社区发布使用；首次安装或语音更新刷这个，包含中文语音"
    }
    storage = [ordered]@{
        file = [System.IO.Path]::GetFileName($storageOut)
        flash_offset = ("0x{0:X}" -f $storagePart.Offset)
        size = $zhBytes.Length
        sha256 = $storageHash
        note = "仅配合 app-only；单独刷不会让 app 启动"
    }
}
$manifestPath = Join-Path $dist "slowly-$version.json"
$manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifestPath -Encoding utf8NoBOM

Write-Host ""
Write-Host "完成：$version（$wordCount 词）"
Write-Host "  app-only : $appOut ($appSize bytes, SHA-256 $appHash)"
Write-Host "  full     : $fullOut ($fullSize bytes, SHA-256 $fullHash)"
Write-Host "  storage  : $storageOut ($($zhBytes.Length) bytes, SHA-256 $storageHash)"
Write-Host "  manifest : $manifestPath"
