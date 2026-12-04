#pragma once

#include <string>

namespace easybot {

// 兼容 Java 版 PlaceholderAPI 的 %xxx% 变量解析（只支持内置变量）
std::string resolvePlaceholders(std::string const& text, std::string const& playerName);

} // namespace easybot
