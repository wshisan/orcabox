// Capability.h - 能力集差异化框架
//
// 借鉴原工程 app_capability.c 的"能力集结构体 + 默认值 + 型号覆盖"模式，
// 将产品型号的能力描述做成注册表，支持默认能力 + 按型号补丁覆盖。
#pragma once

#include <cstdint>
#include <string>
#include <map>
#include <functional>

#include "orcabox/common/ErrorCode.h"

namespace orcabox {

// 硬件能力集结构体（示例字段，可扩展）
struct HardwareCapability {
    uint32_t memSizeMB    = 0;   // 内存大小 MB
    uint32_t flashSizeMB  = 0;   // Flash 大小 MB
    uint32_t usbNum       = 0;   // USB 数量
    uint32_t sdNum        = 0;   // SD 卡数量
    uint32_t hddNum       = 0;   // 硬盘数量
    uint32_t builtinCamNum = 0;  // 内置相机数量
    uint32_t alarmInNum   = 0;   // 报警输入个数
    uint32_t alarmOutNum  = 0;   // 报警输出个数
    bool     wifiSupport  = false;
    bool     cellularSupport = false;
    bool     bluetoothSupport = false;
    bool     gpsSupport   = false;
    uint32_t boardType    = 0;
};

// 软件能力集结构体
struct SoftwareCapability {
    bool   record       = false;  // 是否支持录像
    bool   faceDetect   = false;  // 是否支持人脸检测
    bool   avm          = false;  // 是否支持环视
    bool   gb19056      = false;  // 是否支持行驶记录仪
    bool   jt808        = false;  // 是否支持部标平台
    uint32_t smartType  = 0;      // 智能算法类型位
};

// 设备能力集 = 硬件 + 软件
struct DeviceCapability {
    HardwareCapability hw;
    SoftwareCapability sw;
};

// 能力补丁函数：对能力集做覆盖
using CapPatchFunc = std::function<void(DeviceCapability& cap)>;

// 能力集差异化框架（单例）
class Capability {
public:
    static Capability& Instance();

    // 设置当前设备型号
    void SetModel(const std::string& model);

    // 获取当前型号（未设置返回空）
    const std::string& GetModel() const;

    // 注册一个型号的能力补丁（可在编译期声明式注册）
    void RegisterPatch(const std::string& model, CapPatchFunc patch);

    // 注册默认能力
    void SetDefault(const DeviceCapability& cap);

    // 获取当前型号完整能力集（先默认，再套用型号补丁）
    DeviceCapability GetCapability() const;

    // 获取当前型号完整能力集（就地更新）
    ErrCode FillCapability(DeviceCapability& out) const;

private:
    Capability() = default;
    Capability(const Capability&) = delete;
    Capability& operator=(const Capability&) = delete;

    std::string model_;
    DeviceCapability defaultCap_;
    std::map<std::string, CapPatchFunc> patches_;
};

// 内部：拼接标识符
#define ORCABOX_JOIN_INNER(a, b) a##b
#define ORCABOX_JOIN(a, b) ORCABOX_JOIN_INNER(a, b)

// 声明式注册宏：静态注册一个型号补丁
// 用法: ORCABOX_CAP_PATCH("AE_AC3140", [](DeviceCapability& c){ c.hw.sdNum=2; });
#define ORCABOX_CAP_PATCH(model, body) \
    static bool ORCABOX_JOIN(_cap_reg_, __LINE__) = \
        (::orcabox::Capability::Instance().RegisterPatch((model), (body)), true)

// 便捷宏：获取能力集
#define ORCABOX_CAP_GET() ::orcabox::Capability::Instance().GetCapability()

} // namespace orcabox