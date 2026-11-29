#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

#include "core/Types.h"
#include "infra/Log.h"

namespace starterkit::infra {

// config/config.json：手写解析（工程 set_exceptions("none")，不能用会抛异常的 JSON 库路径），
// 字段缺失/类型不对一律回退默认并记 warning，坏配置不会拖垮服务器。
class ConfigFile {
public:
    ConfigFile(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    [[nodiscard]] core::NormalizedConfig load();

    // 首次运行写出一份带注释式字段的默认配置，方便直接改。
    void save(core::NormalizedConfig const& config);

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

} // namespace starterkit::infra
