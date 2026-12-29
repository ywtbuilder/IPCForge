# IPCForge — Windows 进程间通信四机制演示

> 使用 C++ 与 Win32 API 实现的 Windows IPC 四机制对比演示系统，涵盖 Socket、共享内存、命名管道、邮件槽，突出系统编程与通信边界处理能力。

![C++](https://img.shields.io/badge/C++-17-blue?logo=cplusplus)
![Windows](https://img.shields.io/badge/Platform-Windows%2010+-0078D6?logo=windows)
![Winsock2](https://img.shields.io/badge/Network-Winsock2-green)
![Build](https://img.shields.io/badge/Build-MSVC%20Debug%7Cx64-purple)
![License](https://img.shields.io/badge/license-MIT-orange)

---

## 目录

- [✨ 项目展示](#-项目展示)
- [TL;DR](#tldr)
- [📖 项目介绍](#-项目介绍)
- [🚀 快速开始](#-快速开始)
- [🎯 功能概览与技术亮点](#-功能概览与技术亮点)
- [🏗️ 架构设计](#-架构设计)
- [🔧 开发指南](#-开发指南)
- [🧪 测试与质量](#-测试与质量)
- [❓ FAQ & 排错指南](#-faq--排错指南)
- [🤝 贡献指南](#-贡献指南)
- [📄 License](#-license)

---

## ✨ 项目展示

<p align="center">
  <video src="docs/showcase/ywtbuilder-windows-ipc-demo/demo.mp4" width="720" controls>
    你的浏览器不支持 video 标签，<a href="docs/showcase/ywtbuilder-windows-ipc-demo/demo.mp4">点此下载视频</a>。
  </video>
</p>

<p align="center">
  <img src="docs/showcase/ywtbuilder-windows-ipc-demo/shot-01.png" alt="机制选择菜单" width="720"/>
</p>
<p align="center"><i>↑ Receiver 启动后的机制选择菜单（1~4 对应四种 IPC 机制）</i></p>

<p align="center">
  <img src="docs/showcase/ywtbuilder-windows-ipc-demo/shot-02.png" alt="发送与接收消息" width="720"/>
</p>
<p align="center"><i>↑ Sender 发送消息，Receiver 实时接收并打印——同一套框架覆盖四种机制</i></p>

<p align="center">
  <img src="docs/showcase/ywtbuilder-windows-ipc-demo/shot-03.png" alt="构建产物" width="720"/>
</p>
<p align="center"><i>↑ Debug|x64 构建产物：comm.lib、sender.exe、receiver.exe 全部生成成功</i></p>

---

## TL;DR

- ✅ 可以用它来：对比 Socket / 共享内存 / 命名管道 / 邮件槽四种 Windows IPC 机制的行为差异
- 🚀 1 分钟上手：VS2022 打开 `Test_v3.sln` → 切换 `Debug|x64` → Build Solution → 先启动 Receiver 再启动 Sender
- 📚 完整技术设计：见 [架构设计](#-架构设计)

---

## 📖 项目介绍

### 背景与问题

Windows 系统编程课程中，Socket、共享内存、命名管道、邮件槽四种 IPC 机制通常分散在不同章节讲授，缺乏横向对比；直接参考 MSDN 示例时，代码各自独立，边界情况（竞态、空读、连接错误码）需要逐一踩坑才能发现。

因此本项目将四种机制统一封装进 `comm.lib` 静态库，通过同一套 Sender/Receiver 二进制框架暴露交互菜单，使得"在同一个会话内切换机制、发同一条消息"成为可能，差异清晰可见。

四种机制每轮发送一条文本消息。接收端先选择机制并等待，发送端随后选择相同机制。菜单遇到非法输入会提示重试，输入流结束时退出。

### 适用场景

✅ 适合：
- Windows 系统编程（Win32 API / IPC 机制）课程实验参考
- 对比四种 IPC 机制在实现复杂度、同步需求、通信方向上差异的演示材料
- C++ 静态库（`.lib`）与多项目解决方案组织方式参考

❌ 不适合：
- 跨平台场景（项目深度依赖 Win32 API，无 POSIX 版本）
- 高吞吐生产场景（演示级实现，无性能调优）

### 核心概念（术语表）

| 术语 | 含义 | 备注 |
|------|------|------|
| IPC | Inter-Process Communication，进程间通信 | 本项目实现四种 Windows IPC |
| Mailslot | 邮件槽，Windows 单向广播无连接机制 | 不保证可靠，支持局域网广播 |
| Named Pipe | 命名管道，有序半双工字节流 | 支持同机父子/无关进程 |
| Shared Memory | 同机进程共享一块内存映射 | 本例只保留一个消息槽 |
| Named Mutex / Named Event | Windows 同步原语 | 互斥量保护读写，事件通知接收端 |
| comm.lib | 本项目抽离的通信静态库 | 四机制实现均在此库中 |

---

## 🚀 快速开始

### 环境依赖

| 依赖 | 版本要求 | 必填 | 安装参考 |
|------|----------|------|----------|
| Windows | 10+ | ✅ 必须 | — |
| Visual Studio | 2022（含 MSVC v143 工具链） | ✅ 必须 | [官方下载](https://visualstudio.microsoft.com/downloads/) |
| C++ 桌面开发工作负载 | — | ✅ 必须 | VS Installer 中勾选"使用 C++ 的桌面开发" |

### 第一步：打开解决方案

```
使用 Visual Studio 2022 打开 Test_v3.sln
```

### 第二步：切换构建配置

将解决方案配置切换为 **`Debug | x64`**（顶部工具栏下拉）。

### 第三步：构建

```
Build → Build Solution（或 Ctrl+Shift+B）
```

确认"输出"面板显示：`receiver.exe`、`sender.exe`、`comm.lib` 生成成功，错误数为 0。

<p align="center">
  <img src="docs/showcase/ywtbuilder-windows-ipc-demo/shot-03.png" alt="构建成功截图" width="720"/>
</p>
<p align="center"><i>↑ 看到三个产物成功生成表示构建通过</i></p>

### 第四步：运行

1. 先右键 **Receiver** 项目 → "设为启动项目" → 启动（或直接运行 `x64/Debug/receiver.exe`）
2. 在 Receiver 窗口选择机制编号（1~4）
3. 再启动 **Sender**（`x64/Debug/sender.exe`），选择**相同机制编号**并输入消息
4. Receiver 端输出收到的消息

---

## 🎯 功能概览与技术亮点

### 功能列表

- [x] **Socket 通信**使用 Winsock2 TCP，发送端默认连接 `127.0.0.1:12345`，接收端监听所有 IPv4 接口。
- [x] **共享内存通信**使用命名事件和互斥量。发送端打开接收端创建的对象，未找到时报告失败。
- [x] **命名管道通信**按字节流收发，处理 `ERROR_PIPE_CONNECTED` 和分段读写。
- [x] **邮件槽通信**每次完整写入一条本机消息，接收等待上限为 15 秒。
- [x] **统一交互菜单**：Sender / Receiver 均通过菜单选择机制，每轮通信后可重新选择
- [x] **静态库抽离**：四机制实现封装在 `comm.lib`，主程序与通信逻辑完全解耦
- [ ] **跨主机共享内存**（规划中）：演示远程 IPC 方案选型
- [ ] **性能基准测试**（规划中）：量化四机制吞吐与延迟差异

### 消息边界

四种机制都允许空字符串，以一个 NUL 字节标记文本结束。下面的上限以字节计，已扣除结束符。超过上限时发送端返回失败，接收端仍可等待下一条有效消息。

| 机制 | 最大文本长度 | 接收规则 |
|------|-------------:|----------|
| TCP、命名管道 | 1,048,575 字节 | 循环读取至首个 NUL。提前断开或缓冲区已满仍无 NUL 时报告失败 |
| 共享内存 | 1,023 字节 | 只在 1,024 字节映射内查找 NUL，等待写入事件最多 15 秒 |
| 本机邮件槽 | 1,048,575 字节 | 单次读取完整消息并检查末尾的 NUL |

这些限制适用于通信库。控制台输入长度还受终端和编码影响。共享内存只有一个消息槽，每轮应等待接收端读完再发送下一条。TCP 和命名管道等待连接及读取时没有设置超时。

---

## 🏗️ 架构设计

### 系统总览

```mermaid
graph TB
    subgraph 二进制层
        SND[sender.exe\n发送端交互菜单]
        RCV[receiver.exe\n接收端交互菜单]
    end
    subgraph 通信库层
        LIB[comm.lib\n静态库]
        M1[Socket\nWinsock2 TCP]
        M2[Shared Memory\nCreateFileMapping\n+ 命名事件 + 互斥]
        M3[Named Pipe\nCreateNamedPipe\nERROR_PIPE_CONNECTED]
        M4[Mailslot\nCreateMailslot\n单次接收]
    end

    SND -->|链接| LIB
    RCV -->|链接| LIB
    LIB --> M1
    LIB --> M2
    LIB --> M3
    LIB --> M4
    SND <-->|双向| M1
    SND <-->|双向| M2
    SND <-->|双向| M3
    SND -->|单向| M4
    M1 <-->|双向| RCV
    M2 <-->|双向| RCV
    M3 <-->|双向| RCV
    M4 -->|单向| RCV
```

### 模块职责说明

| 模块 | 职责 | 输入 / 输出 | 主要依赖 |
|------|------|------------|----------|
| `sender/sender.cpp` | 发送端主程序，交互菜单 + 调用 comm 库 | 用户选择 / 发送消息 | `comm.h`、`comm.lib` |
| `Test_v3/receiver.cpp` | 接收端主程序，交互菜单 + 调用 comm 库 | 用户选择 / 接收消息 | `comm.h`、`comm.lib` |
| `comm/comm.c` | 四机制通信实现（核心逻辑） | IPC 操作 / 消息收发 | Win32 API、Winsock2 |
| `comm/comm.h` | 通信库对外接口头文件 | 函数声明 | — |
| `comm/comm.vcxproj` | 解决方案引用的静态库项目 | 构建 `comm.lib` | `comm/comm.c` |

### 关键流程图

#### 流程一：机制选择与消息发送（以共享内存为例）

```mermaid
sequenceDiagram
    participant User as 用户
    participant R as receiver.exe
    participant S as sender.exe
    participant SHM as 共享内存区域

    User->>R: 启动，选择机制 2（Shared Memory）
    R->>SHM: CreateFileMapping + 命名互斥/事件，等待写入事件
    User->>S: 启动，选择机制 2，输入消息
    S->>SHM: AcquireMutex → 写入消息 → SetEvent(写入完成)
    SHM-->>R: WaitForSingleObject 唤醒
    R->>SHM: AcquireMutex → ResetEvent → 检查并读取消息
    R-->>User: 打印 "Received message: ..."
```

#### 流程二：四机制启动顺序对比

```mermaid
flowchart LR
    A[先启动 Receiver\n选择机制 N] --> B{机制类型}
    B -->|Socket| C[bind + listen 等待 connect]
    B -->|共享内存| D[CreateFileMapping\n等待写入事件]
    B -->|命名管道| E[CreateNamedPipe\n等待 ConnectNamedPipe]
    B -->|邮件槽| F[CreateMailslot\n等待消息]
    C --> G[再启动 Sender\n选择相同机制 N]
    D --> G
    E --> G
    F --> G
    G --> H[发送消息]
    H --> I[Receiver 打印并返回菜单]
```

---

## 🔧 开发指南

### 目录结构

```
ywtbuilder-windows-ipc-demo/
├── Test_v3.sln                 # Visual Studio 解决方案文件
├── comm/
│   ├── comm.c                  # 四机制通信实现（核心逻辑）
│   ├── comm.h                  # 对外接口头文件
│   └── comm.vcxproj            # comm 库项目文件
├── StaticLib1/
│   └── StaticLib1.vcxproj      # 历史项目，未加入 Test_v3.sln
├── tests/
│   ├── comm_test.c             # 四种机制的隔离收发测试
│   └── menu_test.cpp           # 菜单输入与 EOF 测试
├── sender/
│   ├── sender.cpp              # 发送端主程序
│   └── sender.vcxproj          # Sender 项目文件
├── Test_v3/
│   ├── receiver.cpp            # 接收端主程序
│   └── Test_v3.vcxproj         # Receiver 项目文件
├── x64/
│   └── Debug/                  # 构建产物（comm.lib / sender.exe / receiver.exe）
└── docs/
    └── showcase/
        └── ywtbuilder-windows-ipc-demo/       # 截图与视频资源
```

### 四机制推荐启动顺序与期望现象

| 机制 | 启动顺序 | Receiver 期望输出 | 说明 |
|------|---------|-----------------|------|
| Socket | Receiver 选 1 → Sender 选 1 | `Bytes received: N` + `Message: ...` | Winsock2 TCP 连接 |
| 共享内存 | Receiver 选 2 → Sender 选 2 | `Received message: ...` | 命名事件唤醒，无空读 |
| 命名管道 | Receiver 选 3 → Sender 选 3 | `Received message: ...` | 处理了 `ERROR_PIPE_CONNECTED` |
| 邮件槽 | Receiver 选 4 → Sender 选 4 | 收到一条消息后返回菜单 | 不再无限循环阻塞 |

### 构建注意事项

- 解决方案提供 `Debug` 和 `Release` 的 `x64`、`x86` 配置，其中 `x86` 对应各项目的 `Win32` 平台。
- 两个控制台项目都引用 `comm/comm.vcxproj`，附加包含目录为 `$(ProjectDir)..\comm`，附加库目录为 `$(OutDir)`。修改通信逻辑请编辑 `comm/comm.c`。

---

## 🧪 测试与质量

在仓库根目录打开 VS 2022 Developer PowerShell，可将两个独立测试编译到临时目录。测试直接包含被测源文件，菜单测试用桩函数隔离通信，无需先生成 `comm.lib`。

```powershell
$out = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
cl /nologo /std:c17 /Fo"$out\comm_test.obj" /Fe"$out\comm_test.exe" tests\comm_test.c ws2_32.lib
if ($LASTEXITCODE) { throw 'comm_test build failed' }
& "$out\comm_test.exe"
if ($LASTEXITCODE) { throw 'comm_test failed' }
cl /nologo /std:c++17 /EHsc /Icomm /Fo"$out\menu_test.obj" /Fe"$out\menu_test.exe" tests\menu_test.cpp /link /NODEFAULTLIB:comm.lib
if ($LASTEXITCODE) { throw 'menu_test build failed' }
& "$out\menu_test.exe"
if ($LASTEXITCODE) { throw 'menu_test failed' }
```

- `comm_test.c` 使用临时回环端口和带进程号的 Win32 对象，逐字节比对空消息、长消息和上限消息。测试还会强制 TCP 和管道分段收发，检查超限、缺少结束符与接收端缺席的错误路径。
- `menu_test.cpp` 检查两个菜单在输入结束、输入无效和发送端缺少消息时能否退出。
- 错误路径会打印预期诊断，两项测试成功时分别输出 `PASS` 并返回 0。以上测试已用 Zig 0.13 的 `cc` 和 `c++` 在 Windows x86、x64 下通过。VS 工程构建和双窗口交互需单独验证。

---

## ❓ FAQ & 排错指南

### FAQ

**Q：`comm.h` 找不到，构建报 `C1083`？**

确认打开的是 `Test_v3.sln`，检查 `sender.vcxproj` 和 `Test_v3.vcxproj` 的附加包含目录是否有 `$(ProjectDir)..\comm`。

**Q：Receiver 长时间无输出（"卡住"）？**

确认 Sender 与 Receiver 选择了**相同**机制编号，且**先启动 Receiver 再启动 Sender**。共享内存和邮件槽在未收到消息前会等待，这是正常行为。

**Q：切换机制后上一轮的消息残留？**

每轮通信结束后，双方都要重新选择机制。共享内存映射会在所有相关句柄和视图关闭后释放。

### 错误排查速查表

| 错误现象 | 可能原因 | 解决方法 |
|----------|---------|---------|
| `error C1083: cannot open 'comm.h'` | 包含目录未配置 | 检查项目属性 → 附加包含目录 → 添加 `$(ProjectDir)..\comm` |
| `LNK1104: comm.lib not found` | 静态库未生成或平台不一致 | 检查对 `comm/comm.vcxproj` 的引用，按同一配置和平台重新生成解决方案 |
| Socket 连接失败 / timeout | Receiver 未先启动 | 先启动 Receiver 选 1，再启动 Sender 选 1 |
| 共享内存无输出（空读） | 缺少同步原语 | 当前实现已修复，若自行修改 comm.c 需保留事件/互斥逻辑 |
| 命名管道 `ERROR_PIPE_BUSY` | 上一个连接未关闭 | 重启 Receiver，重新选择机制 3 |

---

## 🤝 贡献指南

欢迎提 Issue 和 PR！贡献前请先阅读以下内容：

- **提 Issue**：请描述"现象 + 复现步骤 + 期望结果"，附报错截图或 Visual Studio 输出面板日志
- **提 PR**：Fork 后在 `feature/<描述>` 分支开发，提交前确保 `Debug|x64` 构建零错误、四机制均可正常收发消息
- **提交规范**（推荐）：`<type>(<scope>): <描述>`，type 可选 `feat / fix / docs / refactor`

---

## 📄 License

本项目采用 [MIT License](LICENSE) 开源协议。

**维护者：** YWT  
**联系方式：** GitHub Issues


