// cmd_logset.cpp - logset 命令：设置日志模块级别
#include <cstdio>
#include <cstring>

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/common/Logger.h"

namespace orcabox {

ErrCode cmd_logset(int argc, char** argv) {
    // 用法: logset <moduleName> <levelName>
    if (argc != 3) {
        printf("用法: logset <moduleName> <levelName>\n");
        return kErrParam;
    }
    uint16_t id;
    if (!Logger::Instance().FindModuleByName(argv[1], id)) {
        printf("未知模块: %s\n", argv[1]);
        return kErrNotFound;
    }
    LogLevel lv;
    if (!Logger::LevelNameToType(argv[2], lv)) {
        printf("未知级别: %s\n", argv[2]);
        return kErrParam;
    }
    Logger::Instance().SetLevel(id, lv);
    printf("模块 %s 级别设为 %s\n", argv[1], argv[2]);
    return kOk;
}

void help_cmd_logset(void) {
    printf("exec: logset <moduleName> <levelName>\n");
    printf("example: logset RECORD note\n");
}

} // namespace orcabox