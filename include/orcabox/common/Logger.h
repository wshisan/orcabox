// Logger.h - 可配置的日志分级开关框架
//
// 借鉴原工程 debug_param_register / g_logname2type 的设计，
// 将"模块名 -> 模块ID -> 打印级别"做成表驱动注册，可在运行期开关。
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <map>
#include <vector>

namespace orcabox {

// 日志级别（与原工程 DEBUG_LEVEL_* 对齐）
enum class LogLevel : uint8_t {
    Fatal = 0,
    Error = 1,
    Warn  = 2,
    Note  = 3,
    Info  = 4,
};

// 日志模块描述：模块名 + 模块ID
struct LogModule {
    const char* name;      // 模块名，用于命令解析
    uint16_t    id;        // 模块ID
};

// 打印格式位
enum LogFormatBit : uint8_t {
    kFmtFileLine = 0x01,   // 显示文件名和行号
    kFmtFuncLine = 0x02,   // 显示函数名和行号
};

// 日志模块注册宏：自动构造 LogModule
#define ORCABOX_LOG_MODULE(name, id) { name, id }

// 日志分级开关框架（单例）
class Logger {
public:
    static Logger& Instance();

    // 注册一个日志模块（重复注册会更新级别）
    void RegisterModule(const LogModule& mod, LogLevel level = LogLevel::Note);

    // 批量注册模块表（表驱动）
    void RegisterModules(const LogModule* mods, size_t count, LogLevel level = LogLevel::Note);

    // 反注册一个模块
    void UnregisterModule(uint16_t id);

    // 反注册所有模块
    void UnregisterAll();

    // 设置某模块打印级别
    bool SetLevel(uint16_t id, LogLevel level);

    // 设置全部模块打印级别
    void SetAllLevel(LogLevel level);

    // 按模块名查级别（用于命令解析）
    bool FindModuleByName(const char* name, uint16_t& outId, LogLevel* outLevel = nullptr) const;

    // 按模块ID查级别
    bool GetLevel(uint16_t id, LogLevel& outLevel) const;

    // 级别名 -> 级别（"fatal"/"error"/...）
    static bool LevelNameToType(const char* name, LogLevel& outLevel);
    static const char* LevelTypeToName(LogLevel level);

    // 设置打印格式（组合 LogFormatBit）
    void SetFormat(uint8_t formatBits);

    // 打印一条日志。若该模块未注册或未达到级别则不输出。
    void Print(uint16_t id, LogLevel level, const char* file, int line,
               const char* func, const char* fmt, ...);

    // 打印所有已注册模块（调试用）
    void DumpModules() const;

private:
    Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    struct ModCfg {
        std::string name;
        LogLevel    level = LogLevel::Note;
    };

    std::map<uint16_t, ModCfg> modules_;
    uint8_t formatBits_ = kFmtFileLine;
};

// 便捷日志宏：自动填充 文件/行号/函数名
#define ORCABOX_LOG(id, level, fmt, ...) \
    ::orcabox::Logger::Instance().Print((id), (level), __FILE__, __LINE__, __func__, (fmt), ##__VA_ARGS__)

#define LOG_FATAL(id, ...) ORCABOX_LOG((id), ::orcabox::LogLevel::Fatal, __VA_ARGS__)
#define LOG_ERROR(id, ...) ORCABOX_LOG((id), ::orcabox::LogLevel::Error, __VA_ARGS__)
#define LOG_WARN(id, ...)  ORCABOX_LOG((id), ::orcabox::LogLevel::Warn,  __VA_ARGS__)
#define LOG_NOTE(id, ...)  ORCABOX_LOG((id), ::orcabox::LogLevel::Note,  __VA_ARGS__)
#define LOG_INFO(id, ...)  ORCABOX_LOG((id), ::orcabox::LogLevel::Info,  __VA_ARGS__)

} // namespace orcabox