$ErrorActionPreference = 'Stop'
# 快速冒烟脚本：编译全部示例并验证关键链路。
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null
Push-Location $root

$compiler = 'g++'
# 1) 统一编译所有 lessons
$lessons = Get-ChildItem "$root\lessons\*.cpp" | Sort-Object Name
foreach ($f in $lessons) {
    $out = Join-Path $build ($f.BaseName + '.exe')
    & $compiler $f.FullName -std=c++20 -O2 -Wall -Wextra -pthread -lws2_32 -o $out
}

$codec = & "$build\05_length_prefixed_codec.exe"
# 2) 校验协议编解码样例
if ($codec -notmatch 'decoded: hello-cpp20') { throw 'Lesson 05 failed' }

$server1 = Start-Process -FilePath "$build\01_echo_server_blocking.exe" -ArgumentList '9000' -PassThru
Start-Sleep -Milliseconds 700
# 3) 校验基础 echo 服务
$echo = "hi" | & "$build\02_echo_client_blocking.exe" 127.0.0.1 9000
if ($echo -notmatch 'echo: hi') { throw 'Lesson 01/02 failed' }
Stop-Process -Id $server1.Id -Force

$server9 = Start-Process -FilePath "$build\09_project_server.exe" -PassThru
Start-Sleep -Milliseconds 700
# 4) 校验整合项目链路
$client10 = & "$build\10_project_client.exe" demo
Stop-Process -Id $server9.Id -Force
$client10Text = $client10 | Out-String
if ($client10Text -notmatch 'FROM') { throw 'Lesson 09/10 failed' }

Pop-Location
'All checked: compile + run smoke tests passed.'
