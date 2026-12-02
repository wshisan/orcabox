// CommandShell.cpp - 命令注册框架实现
#include "orcabox/cmd/CommandShell.h"

#include <cstring>
#include <sstream>
#include <cstdio>

namespace orcabox {

CommandShell& CommandShell::Instance() {
    static CommandShell inst;
    return inst;
}

void CommandShell::Register(const CmdEntry& entry) {
    if (entry.name.empty()) return;
    cmds_[entry.name] = entry;
}

void CommandShell::RegisterAll(const CmdEntry* entries, size_t count) {
    if (entries == nullptr) return;
    for (size_t i = 0; i < count; ++i) {
        Register(entries[i]);
    }
}

void CommandShell::Unregister(const std::string& name) {
    cmds_.erase(name);
}

bool CommandShell::Has(const std::string& name) const {
    return cmds_.count(name) != 0;
}

size_t CommandShell::Count() const {
    return cmds_.size();
}

void CommandShell::PrintHelpAll() const {
    printf("支持的命令个数 : %zu\n", cmds_.size());
    for (const auto& kv : cmds_) {
        printf("  %-28s %s\n", kv.first.c_str(), kv.second.helpStr.c_str());
    }
}

void CommandShell::PrintHelp(const std::string& name) const {
    auto it = cmds_.find(name);
    if (it == cmds_.end()) {
        printf("no cmd: %s\n", name.c_str());
        return;
    }
    if (it->second.help) {
        it->second.help();
    } else {
        printf("exec: %s\n", it->second.name.c_str());
        printf("desc: %s\n", it->second.helpStr.c_str());
    }
}

std::vector<std::string> CommandShell::SplitLine(const std::string& line) {
    std::vector<std::string> out;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) out.push_back(token);
    return out;
}

ErrCode CommandShell::Execute(const std::string& name, const std::vector<std::string>& args) {
    auto it = cmds_.find(name);
    if (it == cmds_.end()) {
        printf("Unknow cmd : %s\n", name.c_str());
        return kErrNotFound;
    }

    // 构造 argv 数组（argv[0] 为命令名）
    std::vector<char*> argvPtrs;
    argvPtrs.reserve(args.size() + 1);
    std::string cmdName = name;
    argvPtrs.push_back(const_cast<char*>(cmdName.data()));

    // 存储容器保证指针稳定
    std::vector<std::string> argStorage = args;
    for (auto& a : argStorage) argvPtrs.push_back(const_cast<char*>(a.data()));

    int argc = (int)argvPtrs.size();
    char** argv = argvPtrs.data();

    // 触发帮助
    if (argc >= 2 && strncmp(argv[1], "--help", 6) == 0) {
        if (it->second.help) it->second.help();
        else PrintHelp(name);
        return kOk;
    }

    printf("\r\n");
    return it->second.entry(argc, argv);
}

ErrCode CommandShell::Process(const std::string& line) {
    auto tokens = SplitLine(line);
    if (tokens.empty()) return kOk;

    std::string name = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());
    return Execute(name, args);
}

} // namespace orcabox