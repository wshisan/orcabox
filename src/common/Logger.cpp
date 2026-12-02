// Logger.cpp - 日志分级开关框架实现
#include "orcabox/common/Logger.h"

#include <cstdarg>
#include <cstring>
#include <cstdlib>

namespace orcabox {

Logger& Logger::Instance() {
    static Logger inst;
    return inst;
}

void Logger::RegisterModule(const LogModule& mod, LogLevel level) {
    ModCfg cfg;
    cfg.name  = mod.name ? mod.name : "";
    cfg.level = level;
    modules_[mod.id] = cfg;
}

void Logger::RegisterModules(const LogModule* mods, size_t count, LogLevel level) {
    if (mods == nullptr) return;
    for (size_t i = 0; i < count; ++i) {
        RegisterModule(mods[i], level);
    }
}

void Logger::UnregisterModule(uint16_t id) {
    modules_.erase(id);
}

void Logger::UnregisterAll() {
    modules_.clear();
}

bool Logger::SetLevel(uint16_t id, LogLevel level) {
    auto it = modules_.find(id);
    if (it == modules_.end()) return false;
    it->second.level = level;
    return true;
}

void Logger::SetAllLevel(LogLevel level) {
    for (auto& kv : modules_) kv.second.level = level;
}

bool Logger::FindModuleByName(const char* name, uint16_t& outId, LogLevel* outLevel) const {
    if (name == nullptr) return false;
    for (const auto& kv : modules_) {
        if (strcasecmp(kv.second.name.c_str(), name) == 0) {
            outId = kv.first;
            if (outLevel) *outLevel = kv.second.level;
            return true;
        }
    }
    return false;
}

bool Logger::GetLevel(uint16_t id, LogLevel& outLevel) const {
    auto it = modules_.find(id);
    if (it == modules_.end()) return false;
    outLevel = it->second.level;
    return true;
}

bool Logger::LevelNameToType(const char* name, LogLevel& outLevel) {
    if (name == nullptr) return false;
    struct { const char* n; LogLevel l; } table[] = {
        {"fatal", LogLevel::Fatal},
        {"error", LogLevel::Error},
        {"warn",  LogLevel::Warn},
        {"note",  LogLevel::Note},
        {"info",  LogLevel::Info},
    };
    for (const auto& e : table) {
        if (strcasecmp(e.n, name) == 0) { outLevel = e.l; return true; }
    }
    return false;
}

const char* Logger::LevelTypeToName(LogLevel level) {
    switch (level) {
        case LogLevel::Fatal: return "fatal";
        case LogLevel::Error: return "error";
        case LogLevel::Warn:  return "warn";
        case LogLevel::Note:  return "note";
        case LogLevel::Info:  return "info";
        default:              return "?";
    }
}

void Logger::SetFormat(uint8_t formatBits) {
    formatBits_ = formatBits;
}

void Logger::Print(uint16_t id, LogLevel level, const char* file, int line,
                   const char* func, const char* fmt, ...) {
    auto it = modules_.find(id);
    if (it == modules_.end()) return;        // 未注册模块不输出
    if ((uint8_t)level > (uint8_t)it->second.level) return;  // 未达级别不输出

    char buf[512] = {0};
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    const char* modName = it->second.name.empty() ? "?" : it->second.name.c_str();

    if (formatBits_ & kFmtFileLine) {
        fprintf(stderr, "[%s][%s][%s:%d] %s\n",
                modName, LevelTypeToName(level), file ? file : "?", line, buf);
    } else if (formatBits_ & kFmtFuncLine) {
        fprintf(stderr, "[%s][%s][%s():%d] %s\n",
                modName, LevelTypeToName(level), func ? func : "?", line, buf);
    } else {
        fprintf(stderr, "[%s][%s] %s\n", modName, LevelTypeToName(level), buf);
    }
}

void Logger::DumpModules() const {
    for (const auto& kv : modules_) {
        fprintf(stderr, "  %-16s id=%d level=%s\n",
                kv.second.name.c_str(), kv.first, LevelTypeToName(kv.second.level));
    }
}

} // namespace orcabox