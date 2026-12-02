// cmd_echo.cpp - echo 命令：原样回显参数
#include "orcabox/cmd/CommandShell.h"

namespace orcabox {

ErrCode cmd_echo(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        printf("%s ", argv[i]);
    }
    printf("\n");
    return kOk;
}

void help_cmd_echo(void) {
    printf("exec: echo <words...>\n");
    printf("desc: 原样回显输入参数\n");
}

} // namespace orcabox