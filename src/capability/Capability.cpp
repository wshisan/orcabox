// Capability.cpp - 能力集差异化框架实现
#include "orcabox/capability/Capability.h"

namespace orcabox {

Capability& Capability::Instance() {
    static Capability inst;
    return inst;
}

void Capability::SetModel(const std::string& model) {
    model_ = model;
}

const std::string& Capability::GetModel() const {
    return model_;
}

void Capability::RegisterPatch(const std::string& model, CapPatchFunc patch) {
    if (model.empty() || !patch) return;
    patches_[model] = patch;
}

void Capability::SetDefault(const DeviceCapability& cap) {
    defaultCap_ = cap;
}

DeviceCapability Capability::GetCapability() const {
    DeviceCapability cap = defaultCap_;
    if (!model_.empty()) {
        auto it = patches_.find(model_);
        if (it != patches_.end()) {
            it->second(cap);   // 应用型号补丁
        }
    }
    return cap;
}

ErrCode Capability::FillCapability(DeviceCapability& out) const {
    out = GetCapability();
    return kOk;
}

} // namespace orcabox