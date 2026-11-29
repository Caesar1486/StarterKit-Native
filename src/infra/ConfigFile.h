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

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

// data/claims.json：XUID -> 领取记录。写入走 tmp + 备份两步替换，断电不会写出半个文件。
class ClaimStore {
public:
    ClaimStore(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    void load();
    [[nodiscard]] core::ClaimRecord const* find(std::string const& xuid) const;
    bool                                   put(std::string const& xuid, core::ClaimRecord record); // 立即落盘
    void                                   erase(std::string const& xuid);
    void                                   clear();
    [[nodiscard]] std::size_t              size() const { return mRecords.size(); }

private:
    std::filesystem::path                          mPath;
    Log*                                           mLog;
    std::unordered_map<std::string, core::ClaimRecord> mRecords;
};

} // namespace starterkit::infra
