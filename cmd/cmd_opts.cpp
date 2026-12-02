// cmd_opts.cpp - opts 命令：演示参数解析（getopt 风格）
#include <cstdio>
#include <cstring>
#include <string>
#include <cstdlib>

#include "orcabox/cmd/CommandShell.h"

namespace orcabox {

ErrCode cmd_opts(int argc, char** argv) {
    // 用法: opts -n <name> -c <count> [-v]
    std::string name;
    int count = 0;
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) name = argv[++i];
        else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) count = atoi(argv[++i]);
        else if (strcmp(argv[i], "-v") == 0) verbose = true;
        else {
            printf("未知参数: %s (可用 -n/-c/-v)\n", argv[i]);
            return kErrParam;
        }
    }
    printf("解析结果: name=%s count=%d verbose=%d\n",
           name.empty() ? "(空)" : name.c_str(), count, (int)verbose);
    return kOk;
}

void help_cmd_opts(void) {
    printf("exec: opts -n <name> -c <count> [-v]\n");
    printf("example: opts -n hello -c 3 -v\n");
}

} // namespace orcabox