# tools/wordbank/gen_audio.ps1 —— 用 Windows 本机 SAPI 生成单词发音（16 kHz / 16 bit / 单声道）。
#
# 这是 Windows 专用的开发期工具，产物再交给 postprocess.py 做裁剪与归一化。
# 仅用于验证音色与流程；正式分发包要换成许可允许嵌入固件的音源。
#
# 用法：
#   pwsh -File tools/wordbank/gen_audio.ps1 -Tsv tools/wordbank/words.tsv -Out build/tts/raw -Rate 0

param(
    [Parameter(Mandatory = $true)][string]$Tsv,
    [Parameter(Mandatory = $true)][string]$Out,
    [string]$Voice = 'Microsoft Zira Desktop',
    [int]$Rate = 0
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech

New-Item -ItemType Directory -Force -Path $Out | Out-Null
$fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(
    16000,
    [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,
    [System.Speech.AudioFormat.AudioChannel]::Mono)

$synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
try {
    $synth.SelectVoice($Voice)
} catch {
    throw "找不到语音 '$Voice'。可用语音：$((New-Object System.Speech.Synthesis.SpeechSynthesizer).GetInstalledVoices() | ForEach-Object { $_.VoiceInfo.Name })"
}
$synth.Rate = $Rate

$lines = Get-Content -LiteralPath $Tsv -Encoding utf8
if ($lines.Count -lt 2) { throw "词库为空：$Tsv" }

$count = 0
foreach ($line in $lines[1..($lines.Count - 1)]) {
    if ([string]::IsNullOrWhiteSpace($line)) { continue }
    $word = ($line -split "`t")[0].Trim()
    if ($word -notmatch '^[a-z]{4,7}$') { throw "非法单词：$word" }

    $path = Join-Path $Out "$word.wav"
    $synth.SetOutputToWaveFile($path, $fmt)
    $synth.Speak($word)
    $synth.SetOutputToNull()
    $count++
}

$synth.Dispose()
Write-Host "已生成 $count 个 WAV -> $Out（voice=$Voice rate=$Rate）"
