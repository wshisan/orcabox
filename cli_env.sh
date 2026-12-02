#!/usr/bin/env bash
# cli_env.sh - 在 shell 中启用"直接敲命令"能力
#
# 用法（在任意终端，或写入 ~/.bashrc 后永久生效）:
#   source /path/to/orcabox/cli_env.sh
#
# 效果:
#   - 本终端直接敲 status / capa / logset ... 等已注册命令，
#     会自动作为命令发送给运行中的 orcabox 命令服务器。
#   - 只有 shell 本身不认识的命令才会被转发（内置/外部命令不受影响）。
#   - 提供 cli 命令，可进入命令客户端的交互模式。

# 命令客户端路径（run.sh 会自动 export PRO_CLI，这里留默认兜底）
PRO_CLI="${PRO_CLI:-$(dirname "${BASH_SOURCE[0]}")/build/orcabox_cli}"
export PRO_CLI

# 进入交互式命令客户端
cli() {
    if [ ! -x "$PRO_CLI" ]; then
        echo "[cli_env] 未找到 $PRO_CLI，请先执行 ./autobuild.sh" >&2
        return 1
    fi
    "$PRO_CLI"
}

# command_not_found_handle：Bash 在命令不存在时调用。
command_not_found_handle() {
    local cmd="$1"
    shift
    case "$cmd" in
        quit|exit) return 0 ;;
        help)
            "$PRO_CLI" --help 2>/dev/null
            return 0 ;;
    esac

    if [ -x "$PRO_CLI" ]; then
        "$PRO_CLI" "$cmd" "$@" 2>/dev/null && return 0
    fi

    printf "bash: %s: 未找到命令\n" "$cmd" >&2
    return 127
}

echo "[cli_env] 已启用：直接敲命令(如 status/capa)将发送给 orcabox"
echo "[cli_env] 交互客户端: 敲 cli 进入"