$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

# 闯关式测试脚本：逐阶段验证网络能力，并输出分数与总结。
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
$compiler = 'g++'
$score = 0
$maxScore = 80
$startAt = Get-Date
$results = @()

function Write-Banner([string]$title) {
    Write-Host ''
    Write-Host '============================================================' -ForegroundColor DarkCyan
    Write-Host "  $title" -ForegroundColor Cyan
    Write-Host '============================================================' -ForegroundColor DarkCyan
}

function Pass([string]$name, [int]$point, [string]$detail) {
    # 通过时累计得分并记录详情。
    $script:score += $point
    $script:results += [pscustomobject]@{ Test = $name; Status = 'PASS'; Point = "+$point"; Detail = $detail }
    Write-Host "[PASS] $name (+$point)" -ForegroundColor Green
    Write-Host "       $detail" -ForegroundColor DarkGreen
}

function Fail([string]$name, [string]$detail) {
    # 失败即终止，避免误报“全部通过”。
    $script:results += [pscustomobject]@{ Test = $name; Status = 'FAIL'; Point = '+0'; Detail = $detail }
    Write-Host "[FAIL] $name" -ForegroundColor Red
    Write-Host "       $detail" -ForegroundColor DarkRed
    throw "$name failed: $detail"
}

function Read-Ascii([System.Net.Sockets.NetworkStream]$stream, [int]$count = 1024) {
    $buf = New-Object byte[] $count
    $n = $stream.Read($buf, 0, $buf.Length)
    if ($n -le 0) { return '' }
    return [Text.Encoding]::ASCII.GetString($buf, 0, $n)
}

function Send-Ascii([System.Net.Sockets.NetworkStream]$stream, [string]$text) {
    $data = [Text.Encoding]::ASCII.GetBytes($text)
    $stream.Write($data, 0, $data.Length)
    $stream.Flush()
}

function Pack([string]$text) {
    $payload = [Text.Encoding]::ASCII.GetBytes($text)
    $n = [uint32]$payload.Length
    $pkt = New-Object byte[] (4 + $payload.Length)
    $pkt[0] = [byte](($n -shr 24) -band 0xFF)
    $pkt[1] = [byte](($n -shr 16) -band 0xFF)
    $pkt[2] = [byte](($n -shr 8) -band 0xFF)
    $pkt[3] = [byte]($n -band 0xFF)
    [Array]::Copy($payload, 0, $pkt, 4, $payload.Length)
    return $pkt
}

function Read-PacketString([System.Net.Sockets.NetworkStream]$stream) {
    $head = New-Object byte[] 4
    $read = 0
    while ($read -lt 4) {
        $n = $stream.Read($head, $read, 4 - $read)
        if ($n -le 0) { return '' }
        $read += $n
    }
    $len = ([int]$head[0] -shl 24) -bor ([int]$head[1] -shl 16) -bor ([int]$head[2] -shl 8) -bor [int]$head[3]
    if ($len -lt 0 -or $len -gt 65535) { return '' }
    $body = New-Object byte[] $len
    $read = 0
    while ($read -lt $len) {
        $n = $stream.Read($body, $read, $len - $read)
        if ($n -le 0) { return '' }
        $read += $n
    }
    return [Text.Encoding]::ASCII.GetString($body)
}

function Start-Server([string]$exe, [string[]]$args = @()) {
    # 兼容无参数与有参数两种启动方式。
    $p = if ($args -and $args.Count -gt 0) {
        Start-Process -FilePath $exe -ArgumentList $args -PassThru
    } else {
        Start-Process -FilePath $exe -PassThru
    }
    Start-Sleep -Milliseconds 700
    return $p
}

Write-Banner 'C++Socket Progressive Test Module'
New-Item -ItemType Directory -Force -Path $build | Out-Null
Push-Location $root

try {
    Write-Banner 'Stage 1: Build All Lessons'
    $lessons = Get-ChildItem "$root\lessons\*.cpp" | Sort-Object Name
    foreach ($f in $lessons) {
        $out = Join-Path $build ($f.BaseName + '.exe')
        & $compiler $f.FullName -std=c++20 -O2 -Wall -Wextra -pthread -lws2_32 -o $out
        if ($LASTEXITCODE -ne 0) { Fail 'Compile' "failed at $($f.Name)" }
    }
    Pass 'Compile all lessons' 10 "compiled $($lessons.Count) executables"

    Write-Banner 'Stage 2: Codec Protocol'
    $codec = & "$build\05_length_prefixed_codec.exe" | Out-String
    if ($codec -match 'decoded: hello-cpp20') {
        Pass 'Lesson 05 codec decode' 10 'length-prefixed encode/decode matched expected text'
    } else {
        Fail 'Lesson 05 codec decode' "unexpected output: $codec"
    }

    Write-Banner 'Stage 3: Blocking Echo 01/02'
    $s1 = $null
    try {
        $s1 = Start-Server "$build\01_echo_server_blocking.exe" @('9000')
        $echo = "champion" | & "$build\02_echo_client_blocking.exe" 127.0.0.1 9000 | Out-String
        if ($echo -match 'echo: champion') {
            Pass 'Lesson 01/02 echo roundtrip' 10 'client received exact echo payload'
        } else {
            Fail 'Lesson 01/02 echo roundtrip' "unexpected output: $echo"
        }
    } finally {
        if ($s1 -and -not $s1.HasExited) { Stop-Process -Id $s1.Id -Force }
    }

    Write-Banner 'Stage 4: Select Chat Broadcast 03'
    $s3 = $null
    try {
        $s3 = Start-Server "$build\03_select_chat_server.exe"
        $c1 = [System.Net.Sockets.TcpClient]::new('127.0.0.1', 9001)
        $c2 = [System.Net.Sockets.TcpClient]::new('127.0.0.1', 9001)
        $c1.ReceiveTimeout = 2000; $c1.SendTimeout = 2000
        $c2.ReceiveTimeout = 2000; $c2.SendTimeout = 2000
        $n1 = $c1.GetStream(); $n2 = $c2.GetStream()
        Send-Ascii $n1 'chat-wave'
        $broadcast = Read-Ascii $n2
        if ($broadcast -match 'chat-wave') {
            Pass 'Lesson 03 broadcast' 10 'message fan-out reached another client'
        } else {
            Fail 'Lesson 03 broadcast' "receiver got: $broadcast"
        }
        $c1.Close(); $c2.Close()
    } finally {
        if ($s3 -and -not $s3.HasExited) { Stop-Process -Id $s3.Id -Force }
    }

    Write-Banner 'Stage 5: jthread Concurrency 04'
    $s4 = $null
    try {
        $s4 = Start-Server "$build\04_jthread_echo_server.exe"
        $jobA = Start-Job -ScriptBlock { param($exe) "alpha" | & $exe 127.0.0.1 9002 } -ArgumentList "$build\02_echo_client_blocking.exe"
        $jobB = Start-Job -ScriptBlock { param($exe) "beta"  | & $exe 127.0.0.1 9002 } -ArgumentList "$build\02_echo_client_blocking.exe"
        Wait-Job $jobA, $jobB | Out-Null
        $outA = (Receive-Job $jobA | Out-String)
        $outB = (Receive-Job $jobB | Out-String)
        Remove-Job $jobA, $jobB -Force
        if ($outA -match 'echo: alpha' -and $outB -match 'echo: beta') {
            Pass 'Lesson 04 concurrent echo' 10 'two clients completed in parallel and both got echoes'
        } else {
            Fail 'Lesson 04 concurrent echo' "A=[$outA] B=[$outB]"
        }
    } finally {
        if ($s4 -and -not $s4.HasExited) { Stop-Process -Id $s4.Id -Force }
    }

    Write-Banner 'Stage 6: Nonblocking + Heartbeat 06/07'
    $s6 = $null
    try {
        $s6 = Start-Server "$build\06_nonblocking_echo_server.exe"
        $hb = & "$build\07_heartbeat_client.exe" | Out-String
        $okCount = ([regex]::Matches($hb, 'heartbeat ok:')).Count
        if ($okCount -ge 5) {
            Pass 'Lesson 06/07 heartbeat' 10 "heartbeat confirmations: $okCount"
        } else {
            Fail 'Lesson 06/07 heartbeat' "insufficient heartbeat responses: $okCount"
        }
    } finally {
        if ($s6 -and -not $s6.HasExited) { Stop-Process -Id $s6.Id -Force }
    }

    Write-Banner 'Stage 7: HTTP Endpoint 08'
    $s8 = $null
    try {
        $s8 = Start-Server "$build\08_http_server_min.exe"
        $resp = Invoke-WebRequest -Uri 'http://127.0.0.1:8080/' -UseBasicParsing -TimeoutSec 3
        if ($resp.Content -match '"ok":true') {
            Pass 'Lesson 08 HTTP response' 10 "status=$($resp.StatusCode), body=$($resp.Content)"
        } else {
            Fail 'Lesson 08 HTTP response' "unexpected body: $($resp.Content)"
        }
    } finally {
        if ($s8 -and -not $s8.HasExited) { Stop-Process -Id $s8.Id -Force }
    }

    Write-Banner 'Stage 8: Integrated Project 09/10'
    $s9 = $null
    try {
        $s9 = Start-Server "$build\09_project_server.exe"
        $pout = & "$build\10_project_client.exe" hero | Out-String
        $pong = ([regex]::Matches($pout, 'PONG')).Count
        $from = ([regex]::Matches($pout, 'FROM')).Count
        if ($pong -ge 3 -and $from -ge 3) {
            Pass 'Lesson 09/10 integration' 10 "PONG=$pong, FROM=$from"
        } else {
            Fail 'Lesson 09/10 integration' "output too short: $pout"
        }
    } finally {
        if ($s9 -and -not $s9.HasExited) { Stop-Process -Id $s9.Id -Force }
    }

    Write-Banner 'Mission Report'
    # 最终打印关卡清单、总分和完成等级。
    $elapsed = [int]((Get-Date) - $startAt).TotalSeconds
    $results | Format-Table -AutoSize | Out-String | Write-Host
    Write-Host "TOTAL SCORE: $score / $maxScore" -ForegroundColor Yellow
    if ($score -eq $maxScore) {
        Write-Host 'RANK: INDUSTRIAL APPRENTICE -> ENGINEER COMPLETE' -ForegroundColor Green
        Write-Host "TIME: ${elapsed}s | STATUS: ALL STAGES CLEARED" -ForegroundColor Green
    } else {
        Write-Host "TIME: ${elapsed}s | STATUS: PARTIAL" -ForegroundColor Yellow
    }
}
finally {
    Pop-Location
}
