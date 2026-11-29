#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

#include "core/Types.h"
#include "infra/Log.h"

namespace starterkit::infra {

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
    bool writeDoc(); // 全量重写：tmp → bak → rename，任何一步失败都不会留下半个文件

    std::filesystem::path                              mPath;
    Log*                                               mLog;
    std::unordered_map<std::string, core::ClaimRecord> mRecords;
};

} // namespace starterkit::infra
