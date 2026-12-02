# orcabox

嵌入式 / Linux PC 通用抽象层（工具集）。

orcabox 从车载监控固件中提炼的一组跨平台基础组件，用 C++17 编写，面向 **Linux PC 与嵌入式 Linux** 环境。目标是提供一套可长期演进、可复用、易裁剪的通用中间件。

## 特性

- **跨平台**：Linux / 嵌入式 Linux 为主，兼顾 Windows（winsock）便于本地调试。
- **模块化**：拆分为 `common` / `cmd` / `net` / `capability` 四个独立库，可按需链接。
- **命令框架**：表驱动命令注册，命令与实现独立成文件，增删命令只需加/删一个 `.cpp` + 登记一行。
- **跨进程命令注入**：后台命令服务器（Unix socket），任意终端直接敲命令即可查看状态。
- **多线程友好**：后台心跳 + 本地交互，模拟嵌入式多任务环境。

## 目录结构

```
orcabox/
├── CMakeLists.txt           # 构建配置（公共 include 目录在 include/）
├── autobuild.sh             # 一键编译
├── run.sh                   # 启动脚本（所有运行配置集中于此）
├── cli_env.sh               # 让任意终端"直接敲命令"的 shell 钩子
├── README.md
├── include/                 # PUBLIC 公共头文件（对外暴露的接口）
│   └── orcabox/
│       ├── common/          #   ErrorCode.h, Logger.h
│       ├── cmd/             #   CommandShell.h, CmdServer.h
│       ├── net/             #   Socket.h
│       └── capability/      #   Capability.h
├── src/                     # 实现（不对外）
│   ├── common/              #   Logger.cpp
│   ├── cmd/                 #   CommandShell.cpp, CmdServer.cpp, CmdClient.cpp
│   ├── net/                 #   Socket.cpp
│   └── capability/          #   Capability.cpp
├── cmd/                     # 命令，每个命令独立一个文件
│   ├── cmd_echo.cpp
│   ├── cmd_status.cpp
│   ├── cmd_logset.cpp
│   ├── cmd_logdump.cpp
│   ├── cmd_capa.cpp
│   ├── cmd_capsum.cpp
│   ├── cmd_opts.cpp
│   └── cmd_list.h           # 命令登记表（宏聚合，对应原 app_cmd_list.h）
├── app/
│   └── main.cpp             # 程序入口
└── public/                  # 发布目录（编译后自动生成，可整体分发）
    ├── bin/                 #   orcabox, orcabox_cli
    ├── lib/                 #   liborcabox_*.a
    ├── include/orcabox/     #   对外公共头文件
    ├── README.md
    └── run.sh / autobuild.sh / cli_env.sh
```

## 编译

```bash
./autobuild.sh          # Debug：编译并安装到 public/
./autobuild.sh Release
./autobuild.sh clean    # 清理
```

构建产物在 `build/`，并自动安装到 `public/` 发布目录。

## 发布

编译完成后 `public/` 目录即包含可运行产物，可整体拷贝分发给他人直接使用：

```
public/
├── bin/orcabox          # 主程序
├── bin/orcabox_cli      # 命令客户端
├── lib/liborcabox_*.a   # 静态库
├── include/orcabox/     # 对外公共头文件（供二次开发链接）
├── README.md
└── run.sh               # 启动脚本（配置集中在顶部）
```

他人拿到 `public/` 后：

```bash
./bin/orcabox            # 直接运行（或 ./run.sh）
./bin/orcabox_cli status # 发命令
```

若用 CMake 集成本库，可 `add_subdirectory` 或链接 `include/` + `lib/`；头文件用 `#include "orcabox/xxx.h"`。

## 运行

```bash
./run.sh                 # 启动（自动加载配置、安装命令钩子）
```

新开任意终端直接敲命令查看状态：

```bash
status
capa
logset RECORD info
```

也可用客户端显式发命令：

```bash
./run.sh --cli status
./run.sh --cli            # 进入交互式客户端
```

## 命令列表

| 命令 | 说明 |
|------|------|
| `echo <words...>` | 原样回显参数 |
| `status` | 打印系统时间/型号/命令数 |
| `logset <module> <level>` | 设置日志模块级别 |
| `logdump` | 打印日志模块表 |
| `capa` | 打印当前型号能力集 |
| `capsum <model>` | 能力集资源汇总 |
| `opts -n <name> -c <n> [-v]` | 演示参数解析 |

## 配置（run.sh 顶部配置区）

| 变量 | 默认值 | 说明 |
|------|--------|------|
| `PRO_ROOT` | 脚本目录 | 工程根目录 |
| `PRO_BUILD` | `$PRO_ROOT/build` | 构建输出目录 |
| `PRO_SOCK_PATH` | `/tmp/orcabox.sock` | 命令 socket 路径 |
| `PRO_LOG_LEVEL` | `note` | 日志级别 |
| `PRO_LOG_FORMAT` | `fileline` | 打印格式 |

## 新增命令

1. 新建 `cmd/cmd_xxx.cpp`，定义 `cmd_xxx()` 与 `help_cmd_xxx()`。
2. 在 `cmd/cmd_list.h` 的 `CMD_LIST` 追加一行 `ORCABOX_CMD_ENTRY_FUNC(xxx, cmd_xxx, "描述")`。
3. 在 `CMakeLists.txt` 的 `ORCABOX_CMD_SRCS` 追加 `cmd/cmd_xxx.cpp`。

## 组件说明

- **ErrorCode**：分层错误码（模块号 + 子码），统一返回码。
- **Logger**：表驱动日志分级开关，运行期可调级别。
- **CommandShell**：命令注册 / 分发 / 帮助框架。
- **CmdServer**：Unix socket 后台命令服务器，跨进程注入命令。
- **Socket**：跨平台套接字工具层（TCP/UDP/Unix 域/服务器框架）。
- **Capability**：能力集差异化（默认值 + 型号补丁）。

## 平台与移植性

- 目标：Linux PC + 嵌入式 Linux（ARM）。
- 已做平台隔离：`_WIN32` 分支使用 winsock，POSIX 使用原生 socket API。
- 无第三方依赖，仅依赖 C++ 标准库 + pthread。
- 交叉编译时通过 `-DCMAKE_C_COMPILER` / `-DCMAKE_CXX_COMPILER` 指定交叉工具链即可。