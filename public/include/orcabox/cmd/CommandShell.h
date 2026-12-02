// CommandShell.h - 命令注册框架（表驱动）
//
// 借鉴原工程 CMD_CTRL_T + CMD_LIST/CMD_ENTRY_FUNC + cmd_param_prase 的分发机制，
// 用注册表 + 分发器实现命令的声明式注册与统一解析。
// 支持：注册/反注册、--help 自动帮助、参数分割、统一返回码。
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <map>

#include "orcabox/common/ErrorCode.h"

namespace orcabox {

// 命令处理函数签名
using CmdFunc = std::function<ErrCode(int argc, char** argv)>;
// 帮助函数签名（无参）
using CmdHelpFunc = std::function<void()>;

// 命令表项
struct CmdEntry {
    std::string name;      // 命令名
    CmdFunc     entry;     // 处理函数
    std::string helpStr;   // 帮助字符串
    CmdHelpFunc help;      // 自定义帮助函数（可空）
};

// 命令项定义宏：与命令表配合实现声明式注册
#define ORCABOX_CMD_ENTRY(cmdName, func) \
    ::orcabox::CmdEntry { #cmdName, func, "", nullptr }
#define ORCABOX_CMD_ENTRY_FUNC(cmdName, func, helpStr) \
    ::orcabox::CmdEntry { #cmdName, func, helpStr, help_##func }

// 命令注册框架（单例）
class CommandShell {
public:
    static CommandShell& Instance();

    // 注册一个命令
    void Register(const CmdEntry& entry);

    // 批量注册命令表（声明式）
    void RegisterAll(const CmdEntry* entries, size_t count);

    // 反注册命令
    void Unregister(const std::string& name);

    // 命令是否已存在
    bool Has(const std::string& name) const;

    // 已注册命令数量
    size_t Count() const;

    // 打印所有命令及帮助
    void PrintHelpAll() const;

    // 打印单个命令帮助
    void PrintHelp(const std::string& name) const;

    // 解析一行命令字符串（按空白分割）并执行。
    // 支持 "--help" 触发帮助。
    // 返回执行结果错误码；若命令未知返回 kErrNotFound。
    ErrCode Process(const std::string& line);

    // 以 (argc, argv) 方式执行一个已解析的命令
    ErrCode Execute(const std::string& name, const std::vector<std::string>& args);

    // 将一行按空白分割为参数列表
    static std::vector<std::string> SplitLine(const std::string& line);

private:
    CommandShell() = default;
    CommandShell(const CommandShell&) = delete;
    CommandShell& operator=(const CommandShell&) = delete;

    std::map<std::string, CmdEntry> cmds_;
};

// 便捷宏：执行一行命令
#define ORCABOX_CMD_PROCESS(line) ::orcabox::CommandShell::Instance().Process(line)

} // namespace orcabox