param(
    [string]$Port = "COM9",
    [int]$Baud = 115200,
    [string]$Out = "shot.txt",
    [int]$TimeoutSec = 30
)
$ErrorActionPreference = "Stop"
$sp = New-Object System.IO.Ports.SerialPort($Port, $Baud)
$sp.ReadTimeout = 300
$sp.ReadBufferSize = 65536
$sp.WriteTimeout = 3000
$sp.Open()
try {
    $sp.DtrEnable = $true
    $sp.RtsEnable = $false
    Start-Sleep -Milliseconds 2500        # 等启动日志走完
    [void]$sp.ReadExisting()
    $sp.Write("SHOT`n")
    $lines = New-Object System.Collections.Generic.List[string]
    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    $buf = ""
    while ((Get-Date) -lt $deadline) {
        $buf += $sp.ReadExisting()
        while ($buf.Contains("`n")) {
            $idx = $buf.IndexOf("`n")
            $line = $buf.Substring(0, $idx).TrimEnd("`r")
            $buf = $buf.Substring($idx + 1)
            if ($line.StartsWith("SHOT1") -or $line.StartsWith("T ") -or $line.StartsWith("D ")) {
                $lines.Add($line)
            }
            if ($line.StartsWith("SHOT1-END")) { break }
        }
        if ($lines.Count -gt 0 -and $lines[$lines.Count-1].StartsWith("SHOT1-END")) { break }
        Start-Sleep -Milliseconds 1
    }
    if ($lines.Count -eq 0 -or -not $lines[$lines.Count-1].StartsWith("SHOT1-END")) {
        throw "未收到完整帧（超时）"
    }
    Set-Content -Path $Out -Value $lines -Encoding ascii
    Write-Host ("已保存 {0} 行 -> {1}" -f $lines.Count, $Out)
} finally {
    $sp.Close()
}
