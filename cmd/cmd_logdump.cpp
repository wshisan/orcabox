// cmd_logdump.cpp - logdump 命令：打印所有已注册日志模块及级别
#include <cstdio>

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/common/Logger.h"

namespace orcabox {

ErrCode cmd_logdump(int argc, char** argv) {
    (void)argc; (void)argv;
    Logger::Instance().DumpModules();
    return kOk;
}

void help_cmd_logdump(void) {
    printf("exec: logdump\n");
    printf("desc: 打印所有已注册日志模块及级别\n");
}

} // namespace orcabox