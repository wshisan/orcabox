// cmd_status.cpp - status 命令：打印系统状态（时间/型号/命令数）
#include <ctime>
#include <cstdio>

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/capability/Capability.h"

namespace orcabox {

ErrCode cmd_status(int argc, char** argv) {
    (void)argc; (void)argv;
    time_t now = time(nullptr);
    struct tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    printf("系统运行状态:\n");
    printf("  时间   : %04d-%02d-%02d %02d:%02d:%02d\n",
           tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
           tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    printf("  型号   : %s\n", Capability::Instance().GetModel().c_str());
    printf("  已注册命令数: %zu\n", CommandShell::Instance().Count());
    return kOk;
}

void help_cmd_status(void) {
    printf("exec: status\n");
    printf("desc: 打印系统时间/型号/命令数\n");
}

} // namespace orcabox