#include "easybot/Placeholders.h"

#include "easybot/EasyBotMod.h"
#include "easybot/Utils.h"
#include "easybot/Version.h"

#include "ll/api/service/Bedrock.h"

#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"
#include "mc/world/level/dimension/DimensionType.h"

#include <psapi.h>

#include <cstdio>
#include <string>
#include <vector>

namespace easybot {

namespace {

std::string formatDouble(double value, int precision) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.*f", precision, value);
    return buffer;
}

std::string formatInt(long long value) { return std::to_string(value); }

std::string dimensionName(DimensionType type) {
    switch (static_cast<int>(type)) {
    case 0:
        return "overworld";
    case 1:
        return "nether";
    case 2:
        return "the_end";
    default:
        return "unknown";
    }
}

long long memoryMb() {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    if (GetProcessMemoryInfo(
            GetCurrentProcess(),
            reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
            sizeof(counters)
        )) {
        return static_cast<long long>(counters.WorkingSetSize / (1024 * 1024));
    }
    return 0;
}

std::string resolveOne(std::string const& token, std::string const& playerName) {
    auto& mod = EasyBotMod::getInstance();

    Player* player = nullptr;
    if (auto level = ll::service::getLevel()) {
        if (!playerName.empty()) {
            player = level->getPlayer(playerName);
        }
    }

    if (token == "player_name") {
        return player ? player->getRealName() : playerName;
    }
    if (token == "player_uuid") {
        return player ? player->getUuid().asString() : "unknown";
    }
    if (token == "player_xuid") {
        return player ? player->getXuid() : "unknown";
    }
    if (token == "player_ip") {
        if (player) {
            auto ip = player->getIPAndPort();
            auto colon = ip.rfind(':');
            return colon == std::string::npos ? ip : ip.substr(0, colon);
        }
        return "unknown";
    }
    if (token == "player_x" || token == "player_y" || token == "player_z") {
        if (!player) {
            return "0";
        }
        auto const& pos = player->getPosition();
        double      value = token == "player_x" ? pos.x : (token == "player_y" ? pos.y : pos.z);
        return formatInt(static_cast<long long>(value));
    }
    if (token == "player_world") {
        return player ? dimensionName(player->getDimensionId()) : "unknown";
    }
    if (token == "server_online") {
        if (auto level = ll::service::getLevel()) {
            return formatInt(level->getActivePlayerCount());
        }
        return "0";
    }
    if (token == "server_tps") {
        return formatDouble(mod.tps(), 2);
    }
    if (token == "server_msp") {
        return formatDouble(mod.msp(), 2);
    }
    if (token == "server_memory") {
        return formatInt(memoryMb());
    }
    if (token == "server_uptime") {
        return formatInt(mod.uptimeSeconds());
    }
    if (token == "easybot_version") {
        return EASYBOT_VERSION;
    }
    if (token == "easybot_connected") {
        return mod.bridge().ready() ? "true" : "false";
    }
    return {};
}

} // namespace

std::string resolvePlaceholders(std::string const& text, std::string const& playerName) {
    std::string result;
    result.reserve(text.size() + 16);

    std::size_t index = 0;
    while (index < text.size()) {
        auto start = text.find('%', index);
        if (start == std::string::npos) {
            result.append(text, index, std::string::npos);
            break;
        }
        auto end = text.find('%', start + 1);
        if (end == std::string::npos) {
            result.append(text, index, std::string::npos);
            break;
        }

        result.append(text, index, start - index);
        std::string token = utils::toLowerAscii(text.substr(start + 1, end - start - 1));
        std::string value = resolveOne(token, playerName);
        if (value.empty()) {
            result.append(text, start, end - start + 1);
        } else {
            result += value;
        }
        index = end + 1;
    }
    return result;
}

} // namespace easybot
