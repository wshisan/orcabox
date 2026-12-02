// cmd_list.h - 命令注册表（表驱动聚合）
//
// 借鉴原工程 app_cmd_list.h 的 CMD_LIST 宏聚合方式：
// 每个命令一个独立文件（cmd_xxx.cpp），在这里通过宏统一登记。
// 本文件只定义纯命令列表 ORCABOX_CMD_LIST，由使用方定义 ORCABOX_CMD 宏
// 来展开（用于生成 extern 声明或 CmdEntry 表项）。
//
// 注意：列表项不带尾逗号，由使用方宏自行决定（数组表项加逗号、声明不加）。
//
// 新增命令步骤：
//   1. 新建 cmd/cmd_xxx.cpp，定义 cmd_xxx() 与 help_cmd_xxx()
//   2. 在下方 ORCABOX_CMD_LIST 中追加一行
//      ORCABOX_CMD(xxx, cmd_xxx, help_cmd_xxx, "描述")
//   3. 在 CMakeLists.txt 的 ORCABOX_CMD_SRCS 中追加 cmd_xxx.cpp
#pragma once

#define ORCABOX_CMD_LIST \
    ORCABOX_CMD(echo,    cmd_echo,    help_cmd_echo,    "原样回显参数") \
    ORCABOX_CMD(status,  cmd_status,  help_cmd_status,  "打印系统状态") \
    ORCABOX_CMD(logset,  cmd_logset,  help_cmd_logset,  "设置日志模块级别") \
    ORCABOX_CMD(logdump, cmd_logdump, help_cmd_logdump, "打印日志模块表") \
    ORCABOX_CMD(capa,    cmd_capa,    help_cmd_capa,    "打印能力集") \
    ORCABOX_CMD(capsum,  cmd_capsum,  help_cmd_capsum, "能力集资源汇总") \
    ORCABOX_CMD(opts,    cmd_opts,    help_cmd_opts,    "演示参数解析")
