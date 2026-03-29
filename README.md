# C++Socket: C++20 网络编程渐进式实战教程

本仓库目标不是“堆功能”，而是把网络编程核心能力拆成可理解、可运行、可组合的学习台阶。你会从最小 Echo 开始，逐步走到一个可维护的小型整合项目。

## 这个项目解决什么问题

很多网络教程要么太碎（看完不知道如何组合），要么太大（新手一上来被工程细节淹没）。

本项目采用“短代码 + 强连接”的教学策略：

- 短代码：每个示例文件尽量控制在 100 行内，便于逐行理解。
- 强连接：每一课都为下一课服务，最终在 09/10 课合流。
- 强验证：配套自动化脚本，确保每个阶段都能本地复现。
- 统一封装：共享 `net_win.hpp` 与 `tutorial_codec.hpp`，减少样板重复。

## 目录说明

- `include/net_win.hpp`：WinSock 的最小 RAII 封装（初始化、关闭、地址构造、非阻塞开关）。
- `include/tutorial_codec.hpp`：长度前缀协议（4 字节长度 + payload）封装。
- `lessons/01_echo_server_blocking.cpp`：阻塞式 Echo 服务端。
- `lessons/02_echo_client_blocking.cpp`：阻塞式 Echo 客户端。
- `lessons/03_select_chat_server.cpp`：select 多连接聊天室。
- `lessons/04_jthread_echo_server.cpp`：`std::jthread` 并发回显。
- `lessons/05_length_prefixed_codec.cpp`：协议编解码最小样例。
- `lessons/06_nonblocking_echo_server.cpp`：非阻塞轮询回显。
- `lessons/07_heartbeat_client.cpp`：心跳与链路存活检测。
- `lessons/08_http_server_min.cpp`：最小 HTTP 服务端。
- `lessons/09_project_server.cpp`：整合版服务端（连接管理、解包、心跳、广播）。
- `lessons/10_project_client.cpp`：整合版客户端（读写分离、心跳、聊天消息）。
- `scripts/build_and_run.ps1`：快速编译 + 冒烟验证。
- `tests/run_progressive_tests.ps1`：闯关式分阶段测试与成绩报告。

## 学习路线（从入门到工程意识）

### 阶段 A：建立最小网络闭环

1. Lesson 01/02
2. 目标：理解 socket、bind、listen、accept、connect、recv、send 的基本调用关系。
3. 成果：可手工启动服务端与客户端，完成双向收发。

### 阶段 B：单连接到多连接

1. Lesson 03
2. 目标：理解多路复用，学会在一个线程内管理多个连接。
3. 成果：一个客户端发消息，其他客户端可收到广播。

### 阶段 C：并发模型与可取消线程

1. Lesson 04
2. 目标：理解“主线程接入 + 工作线程处理”的职责分离。
3. 成果：多个客户端可并发回显，线程生命周期可控。

### 阶段 D：应用层协议意识

1. Lesson 05
2. 目标：理解 TCP 字节流的粘包/半包本质，掌握长度前缀方案。
3. 成果：可以把“字节流”稳定还原为“消息流”。

### 阶段 E：可维护性与健壮性

1. Lesson 06/07
2. 目标：理解非阻塞 I/O、心跳探测、断链识别。
3. 成果：系统不再依赖单次 recv 成功，具备基础容错能力。

### 阶段 F：应用协议入口

1. Lesson 08
2. 目标：理解 socket 服务如何映射为 HTTP 接口。
3. 成果：浏览器或 HTTP 客户端可直接访问你的服务。

### 阶段 G：整合成一个小项目

1. Lesson 09/10
2. 目标：把连接管理、协议、并发、心跳组合成一个完整链路。
3. 成果：形成“可运行、可验证、可扩展”的原型架构。

## 为什么可以在本地同时模拟服务器和客户端

核心原因：服务端进程和客户端进程是由操作系统调度的独立实体，即使在同一台机器上也互不冲突。

### 1. 回环地址隔离网络路径

- 客户端连接 `127.0.0.1`（loopback）。
- 数据包不会经过外网网卡，只在本机 TCP/IP 协议栈内流转。
- 好处：稳定、低延迟、无外部网络依赖，适合教学与测试。

### 2. 端口区分角色

- 服务端监听固定端口（如 9000/9001/9010）。
- 客户端使用系统分配的临时端口发起连接。
- 因此同机可同时存在“监听端 + 多个连接端”。

### 3. 进程与线程并发由 OS 保证

- 服务端和客户端是不同进程。
- 服务端内部可继续使用 `select` 或 `jthread` 并发处理连接。
- 同机运行本质上是“多进程 + 多线程”的正常调度场景。

### 4. 测试脚本可自动编排生命周期

- 脚本先启动服务端，再延时等待监听完成。
- 随后启动客户端发送请求。
- 最后回收服务端进程并校验输出。

这套顺序让你在一台机器上也能稳定复现实战中的“多角色联动”。

## 构建与运行

### 方式 1：使用 CMake

```powershell
cmake -S . -B build -G "Ninja"
cmake --build build -j
```

### 方式 2：无 CMake，直接 PowerShell 脚本

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_and_run.ps1
```

该脚本会执行：

1. 编译全部 lessons。
2. 验证 05 协议样例输出。
3. 验证 01/02 Echo 闭环。
4. 验证 09/10 整合链路。

## 分阶段测试（推荐）

```powershell
powershell -ExecutionPolicy Bypass -File .\tests\run_progressive_tests.ps1
```

测试脚本会逐关输出：

- 当前阶段名。
- PASS/FAIL。
- 关键指标（如心跳次数、PONG/FROM 计数、HTTP 响应体）。
- 总分、等级、耗时总结。

这让学习过程从“只看代码”变成“可验证的闯关体验”。

## 进阶建议

1. 将 `select` 迁移到 IOCP（Windows）或 `epoll`（Linux）。
2. 引入日志、配置、指标、错误码与重试策略。
3. 为协议层加单测、模糊测试与压力测试。
4. 增加 TLS、认证、限流、熔断等生产能力。
