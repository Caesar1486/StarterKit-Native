#include "infra/ClaimStore.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace starterkit::infra {

namespace {

using nlohmann::json;

constexpr int         kSchemaVersion = 1;
constexpr std::size_t kMaxFileBytes  = 8U * 1024U * 1024U;

} // namespace

void ClaimStore::load() {
    mRecords.clear();
    if (!std::filesystem::exists(mPath)) return;

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        if (mLog) mLog->warn("无法读取领取台账，按空表启动：" + mPath.string());
        return;
    }
    std::error_code ec;
    auto const      size = std::filesystem::file_size(mPath, ec);
    if (!ec && size > kMaxFileBytes) {
        if (mLog) mLog->error("台账文件异常大，已拒绝加载：" + mPath.string());
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    json doc = json::parse(buffer.str(), nullptr, false);
    if (doc.is_discarded() || !doc.is_object()) {
        if (mLog) mLog->error("台账损坏，按空表启动（不会误伤玩家，只是可能重复发放）");
        return;
    }
    auto playersIt = doc.find("players");
    if (playersIt == doc.end() || !playersIt->is_object()) return;

    for (auto it = playersIt->begin(); it != playersIt->end(); ++it) {
        if (!it.value().is_object()) continue;
        core::ClaimRecord record;
        auto const& obj = it.value();
        if (auto nameIt = obj.find("name"); nameIt != obj.end() && nameIt->is_string()) {
            record.name = nameIt->get<std::string>();
        }
        if (auto atIt = obj.find("claimedAt"); atIt != obj.end() && atIt->is_number_integer()) {
            record.claimedAt = atIt->get<long long>();
        }
        if (auto timesIt = obj.find("times"); timesIt != obj.end() && timesIt->is_number_integer()) {
            record.times = timesIt->get<int>();
        }
        mRecords.emplace(it.key(), record);
    }
}

core::ClaimRecord const* ClaimStore::find(std::string const& xuid) const {
    auto it = mRecords.find(xuid);
    return it == mRecords.end() ? nullptr : &it->second;
}

bool ClaimStore::put(std::string const& xuid, core::ClaimRecord record) {
    mRecords[xuid] = record;

    json doc;
    doc["schema"]  = kSchemaVersion;
    json players   = json::object();
    for (auto const& [key, value] : mRecords) {
        players[key] = {{"name", value.name}, {"claimedAt", value.claimedAt}, {"times", value.times}};
    }
    doc["players"] = std::move(players);

    std::filesystem::create_directories(mPath.parent_path());
    std::string const text = doc.dump(2);
    auto const        tmp  = std::filesystem::path(mPath.string() + ".tmp");
    auto const        bak  = std::filesystem::path(mPath.string() + ".bak");

    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) {
            if (mLog) mLog->error("写入台账失败（无法创建临时文件）");
            return false;
        }
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out) {
            if (mLog) mLog->error("写入台账失败（磁盘写入中断）");
            return false;
        }
    }

    std::error_code ec;
    if (std::filesystem::exists(mPath)) {
        std::filesystem::copy_file(mPath, bak, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            if (mLog) mLog->warn("备份旧台账失败：" + ec.message());
            ec.clear();
        }
    }
    std::filesystem::rename(tmp, mPath, ec);
    if (ec) {
        if (mLog) mLog->error("替换台账失败：" + ec.message());
        return false;
    }
    return true;
}

void ClaimStore::erase(std::string const& xuid) {
    if (mRecords.erase(xuid) != 0) {
        json doc;
        doc["schema"]  = kSchemaVersion;
        json players   = json::object();
        for (auto const& [key, value] : mRecords) {
            players[key] = {{"name", value.name}, {"claimedAt", value.claimedAt}, {"times", value.times}};
        }
        doc["players"] = std::move(players);
        std::ofstream out(mPath, std::ios::binary | std::ios::trunc);
        if (out) out << doc.dump(2);
        if (mLog) mLog->info("已清除领取记录：" + xuid);
    }
}

void ClaimStore::clear() {
    mRecords.clear();
    std::ofstream out(mPath, std::ios::binary | std::ios::trunc);
    if (out) out << "{\"schema\":1,\"players\":{}}";
}

} // namespace starterkit::infra
