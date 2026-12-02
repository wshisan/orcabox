// cmd_capsum.cpp - capsum 命令：能力集资源汇总（带参）
#include <cstdio>

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/capability/Capability.h"

namespace orcabox {

ErrCode cmd_capsum(int argc, char** argv) {
    // 用法: capsum <model>
    if (argc != 2) {
        printf("用法: capsum <model>\n");
        return kErrParam;
    }
    Capability::Instance().SetModel(argv[1]);
    auto cap = Capability::Instance().GetCapability();
    uint32_t total = cap.hw.memSizeMB + cap.hw.flashSizeMB
                   + cap.hw.sdNum + cap.hw.usbNum + cap.hw.builtinCamNum;
    printf("型号 %s 资源合计 = %u\n", argv[1], total);
    return kOk;
}

void help_cmd_capsum(void) {
    printf("exec: capsum <model>\n");
    printf("example: capsum AE_AC3140\n");
}

} // namespace orcabox