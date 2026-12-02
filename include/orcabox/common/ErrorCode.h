// ErrorCode.h - 通用错误码/返回码体系
//
// 借鉴原工程 SYS_ERRNO_ERROR(模块号, 子码) 的分层错误码设计。
// 每个模块一个错误域，返回码携带模块归属，便于定位与统一处理。
#pragma once

#include <cstdint>
#include <string>

namespace orcabox {

// 错误码生成宏：由模块号(8位) + 子码(8位) 组成一个 16 位错误码
#define ORCABOX_ERR(module, sub) \
    (::orcabox::ErrCode)((((uint16_t)(module)) << 8) | ((uint16_t)(sub)))

// 模块号枚举（错误域）
enum class ErrModule : uint16_t {
    None     = 0x00,
    Common   = 0x01,
    Log      = 0x02,
    Cmd      = 0x03,
    Socket   = 0x04,
    Capability = 0x05,
};

// 错误码类型
using ErrCode = uint16_t;

// 常用错误码
constexpr ErrCode kOk            = 0x0000;
constexpr ErrCode kErrPtrInvalid = ORCABOX_ERR(ErrModule::Common, 0x01);
constexpr ErrCode kErrParam      = ORCABOX_ERR(ErrModule::Common, 0x02);
constexpr ErrCode kErrNotFound   = ORCABOX_ERR(ErrModule::Common, 0x03);
constexpr ErrCode kErrAgain      = ORCABOX_ERR(ErrModule::Common, 0x04);
constexpr ErrCode kErrTimeout    = ORCABOX_ERR(ErrModule::Common, 0x05);
constexpr ErrCode kErrOverflow   = ORCABOX_ERR(ErrModule::Common, 0x06);

// 返回是否成功
inline bool IsOk(ErrCode code) { return code == kOk; }
inline bool IsError(ErrCode code) { return code != kOk; }

// 提取模块号
inline uint16_t ErrModuleOf(ErrCode code) { return (uint16_t)(code >> 8); }

// 提取子码
inline uint16_t ErrSubOf(ErrCode code) { return (uint16_t)(code & 0xFF); }

// 将模块号转换为可读字符串
inline const char* ErrModuleName(ErrModule m) {
    switch (m) {
        case ErrModule::None:       return "NONE";
        case ErrModule::Common:     return "COMMON";
        case ErrModule::Log:        return "LOG";
        case ErrModule::Cmd:        return "CMD";
        case ErrModule::Socket:     return "SOCKET";
        case ErrModule::Capability: return "CAPABILITY";
        default:                    return "UNKNOWN";
    }
}

// 将错误码格式化为 "MODULE:0xXXXX" 字符串
inline std::string ErrCodeStr(ErrCode code) {
    return std::string(ErrModuleName((ErrModule)ErrModuleOf(code)))
         + ":0x" + std::to_string(code);
}

} // namespace orcabox