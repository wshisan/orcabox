#!/usr/bin/env bash
# run.sh - orcabox 启动脚本（所有配置都在这里）
#
# 用法:
#   ./run.sh                启动 orcabox（自动配置环境 + 安装命令钩子）
#   ./run.sh -c             仅清理 socket 文件，不启动
#   ./run.sh --cli <cmd>    向运行中的程序发送一条命令
#   ./run.sh --cli          进入命令客户端交互模式
#
# 之后，开任意新终端直接敲 status / capa / logset ... 即可查看状态。
# （run.sh 首次启动时会自动把命令钩子写入 ~/.bashrc，所有新终端永久生效）

set -e

# ===========================================================================
# 配置区：集中管理所有环境变量，直接在这里改即可
# ===========================================================================
# 工程根目录（默认自动探测脚本所在目录，一般无需改）
PRO_ROOT="${PRO_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)}"
# 构建输出目录
PRO_BUILD="${PRO_BUILD:-$PRO_ROOT/build}"
# Unix 命令 socket 路径（主程序与客户端必须一致）
PRO_SOCK_PATH="${PRO_SOCK_PATH:-/tmp/orcabox.sock}"
# 日志级别: fatal|error|warn|note|info
PRO_LOG_LEVEL="${PRO_LOG_LEVEL:-note}"
# 打印格式: fileline|funcline|plain
PRO_LOG_FORMAT="${PRO_LOG_FORMAT:-fileline}"

# 主程序与客户端可执行文件：优先 bin/（发布目录），其次 build/（源码树）
if [ -x "$PRO_ROOT/bin/orcabox" ]; then
    PRO_MAIN="$PRO_ROOT/bin/orcabox"
    PRO_CLI="$PRO_ROOT/bin/orcabox_cli"
else
    PRO_MAIN="$PRO_BUILD/orcabox"
    PRO_CLI="$PRO_BUILD/orcabox_cli"
fi
# ===========================================================================

# ---- 导出环境变量 ----
export PRO_ROOT
export PRO_BUILD
export PRO_SOCK_PATH
export PRO_LOG_LEVEL
export PRO_LOG_FORMAT
export LD_LIBRARY_PATH="$PRO_BUILD${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# 显示运行配置
show_config() {
    echo "============================================"
    echo " PRO_ROOT       : $PRO_ROOT"
    echo " PRO_BUILD      : $PRO_BUILD"
    echo " PRO_SOCK_PATH  : $PRO_SOCK_PATH"
    echo " PRO_LOG_LEVEL  : $PRO_LOG_LEVEL"
    echo " PRO_LOG_FORMAT : $PRO_LOG_FORMAT"
    echo "============================================"
}

# 清理残留 socket 文件
clean_socket() {
    if [ -n "$PRO_SOCK_PATH" ] && [ -e "$PRO_SOCK_PATH" ]; then
        echo "[run] 清理残留 socket: $PRO_SOCK_PATH"
        rm -f "$PRO_SOCK_PATH"
    fi
}

# 把命令钩子安装到 ~/.bashrc，使所有新终端能直接敲命令。
# 使用带起止标记的块；若工程路径变更，会更新旧的钩子。
install_bash_hook() {
    local BASHRC="${HOME:-$HOME}/.bashrc"
    local BEGIN_MARK="# >>> orcabox cli_env begin >>>"
    local END_MARK="# <<< orcabox cli_env end <<<"

    local block
    block=""
    block+="$BEGIN_MARK\n"
    block+="export PRO_CLI=\"$PRO_CLI\"\n"
    block+="source \"$PRO_ROOT/cli_env.sh\"\n"
    block+="$END_MARK"

    # 若已存在块：路径变化则替换，否则跳过
    if [ -f "$BASHRC" ] && grep -qF "$BEGIN_MARK" "$BASHRC"; then
        # 用 awk 删除旧块
        awk -v b="$BEGIN_MARK" -v e="$END_MARK" '
            $0==b {skip=1; next}
            $0==e {skip=0; next}
            !skip {print}
        ' "$BASHRC" > "$BASHRC.tmp" && mv "$BASHRC.tmp" "$BASHRC"
    fi

    echo "" >> "$BASHRC"
    printf '%b\n' "$block" >> "$BASHRC"
    echo "[run] 已在 $BASHRC 安装/更新命令钩子，新开终端即可直接敲命令(如 status)"
    echo "[run] 当前终端如需立即生效，请执行: source cli_env.sh"
}

# ---- 子命令分发 ----
case "$1" in
    -c|--clean)
        clean_socket
        exit 0
        ;;
    --cli)
        shift
        if [ ! -x "$PRO_CLI" ]; then
            echo "[run] 未找到 $PRO_CLI，请先执行 ./autobuild.sh"
            exit 1
        fi
        if [ $# -eq 0 ]; then
            echo "[run] 进入命令客户端交互模式（直接敲命令发送）"
            "$PRO_CLI" -s "$PRO_SOCK_PATH"
        else
            "$PRO_CLI" -s "$PRO_SOCK_PATH" "$@"
        fi
        exit $?
        ;;
    *)
        ;;
esac

# ---- 检查可执行文件 ----
if [ ! -x "$PRO_MAIN" ]; then
    echo "[run] 未找到 $PRO_MAIN，请先执行 ./autobuild.sh"
    exit 1
fi

show_config
clean_socket
install_bash_hook

echo "[run] 启动 orcabox ..."
echo "[run] 新终端直接敲: status  查看状态（也可用: capa/logset/...）"
echo "[run] 退出请按 Ctrl+C 或输入 quit"
exec "$PRO_MAIN"