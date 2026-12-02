// cmd_capa.cpp - capa 命令：打印当前型号能力集
// 并在此定义各型号的能力补丁（对应原工程 app_capability.c 的型号补丁模式）
#include <cstdio>

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/capability/Capability.h"

namespace orcabox {

// 型号补丁：AE_AC3140
static bool s_reg1 = (Capability::Instance().RegisterPatch("AE_AC3140",
    [](DeviceCapability& c) {
        c.hw.memSizeMB = 256; c.hw.flashSizeMB = 128;
        c.hw.sdNum = 2; c.hw.usbNum = 1;
        c.hw.builtinCamNum = 4;
        c.hw.alarmInNum = 2; c.hw.alarmOutNum = 2;
        c.hw.wifiSupport = true; c.hw.cellularSupport = true;
        c.hw.gpsSupport = true; c.hw.boardType = 0x3010;
        c.sw.record = true; c.sw.jt808 = true;
    }), true);

// 型号补丁：AE_AC1130
static bool s_reg2 = (Capability::Instance().RegisterPatch("AE_AC1130",
    [](DeviceCapability& c) {
        c.hw.memSizeMB = 128; c.hw.flashSizeMB = 64;
        c.hw.sdNum = 1; c.hw.usbNum = 0;
        c.hw.builtinCamNum = 1;
        c.hw.alarmInNum = 1; c.hw.alarmOutNum = 0;
        c.hw.wifiSupport = false; c.hw.cellularSupport = false;
        c.hw.gpsSupport = true; c.hw.boardType = 0x1001;
        c.sw.record = true; c.sw.faceDetect = true;
    }), true);

ErrCode cmd_capa(int argc, char** argv) {
    (void)argc; (void)argv;
    auto cap = Capability::Instance().GetCapability();
    printf("型号: %s\n", Capability::Instance().GetModel().c_str());
    printf("  内存 %uMB  Flash %uMB  SD %u  USB %u  内置相机 %u\n",
           cap.hw.memSizeMB, cap.hw.flashSizeMB, cap.hw.sdNum,
           cap.hw.usbNum, cap.hw.builtinCamNum);
    printf("  报警输入 %u  报警输出 %u  板型 0x%04X\n",
           cap.hw.alarmInNum, cap.hw.alarmOutNum, cap.hw.boardType);
    printf("  WiFi=%d 蜂窝=%d 蓝牙=%d GPS=%d\n",
           (int)cap.hw.wifiSupport, (int)cap.hw.cellularSupport,
           (int)cap.hw.bluetoothSupport, (int)cap.hw.gpsSupport);
    printf("  录像=%d 人脸=%d 环视=%d 部标=%d\n",
           (int)cap.sw.record, (int)cap.sw.faceDetect,
           (int)cap.sw.avm, (int)cap.sw.jt808);
    return kOk;
}

void help_cmd_capa(void) {
    printf("exec: capa\n");
    printf("desc: 打印当前型号能力集\n");
}

} // namespace orcabox