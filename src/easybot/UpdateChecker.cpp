#include "easybot/UpdateChecker.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include <windows.h>
#include <winhttp.h>

#include <nlohmann/json.hpp>

namespace easybot {

namespace {

std::wstring widen(std::string const& text) {
    if (text.empty()) {
        return {};
    }
    int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
    if (length <= 0) {
        return {};
    }
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), wide.data(), length);
    return wide;
}

std::string narrow(std::wstring const& text) {
    if (text.empty()) {
        return {};
    }
    int length = WideCharToMultiByte(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (length <= 0) {
        return {};
    }
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        result.data(),
        length,
        nullptr,
        nullptr
    );
    return result;
}

bool httpGet(std::wstring const& host, std::wstring const& path, std::string& body) {
    HINTERNET session = WinHttpOpen(
        L"EasyBot-LeviLamina",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
    if (!session) {
        session = WinHttpOpen(
            L"EasyBot-LeviLamina",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        );
    }
    if (!session) {
        return false;
    }

    bool ok = false;
    HINTERNET connect = WinHttpConnect(session, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (connect) {
        HINTERNET request = WinHttpOpenRequest(
            connect,
            L"GET",
            path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        );
        if (request) {
            WinHttpAddRequestHeaders(
                request,
                L"User-Agent: EasyBot-LeviLamina\r\nAccept: application/vnd.github+json\r\n",
                static_cast<DWORD>(-1),
                WINHTTP_ADDREQ_FLAG_ADD
            );
            if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
                && WinHttpReceiveResponse(request, nullptr)) {
                DWORD status = 0;
                DWORD size   = sizeof(status);
                WinHttpQueryHeaders(
                    request,
                    WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                    WINHTTP_HEADER_NAME_BY_INDEX,
                    &status,
                    &size,
                    WINHTTP_NO_HEADER_INDEX
                );
                if (status == 200) {
                    DWORD available = 0;
                    do {
                        available = 0;
                        if (!WinHttpQueryDataAvailable(request, &available)) {
                            break;
                        }
                        if (available == 0) {
                            ok = true;
                            break;
                        }
                        std::string chunk(available, '\0');
                        DWORD       read = 0;
                        if (!WinHttpReadData(request, chunk.data(), available, &read)) {
                            break;
                        }
                        chunk.resize(read);
                        body += chunk;
                        if (body.size() > 1024 * 1024) {
                            break;
                        }
                    } while (available > 0);
                }
            }
            WinHttpCloseHandle(request);
        }
        WinHttpCloseHandle(connect);
    }
    WinHttpCloseHandle(session);
    return ok;
}

std::vector<int> parseVersion(std::string version) {
    if (!version.empty() && (version.front() == 'v' || version.front() == 'V')) {
        version.erase(version.begin());
    }
    std::vector<int> parts;
    std::string      current;
    for (char c : version) {
        if (c >= '0' && c <= '9') {
            current.push_back(c);
        } else {
            parts.push_back(current.empty() ? 0 : std::atoi(current.c_str()));
            current.clear();
            if (c == '-') {
                break;
            }
        }
    }
    parts.push_back(current.empty() ? 0 : std::atoi(current.c_str()));
    while (parts.size() < 3) {
        parts.push_back(0);
    }
    return parts;
}

bool isNewer(std::string const& latest, std::string const& current) {
    auto a = parseVersion(latest);
    auto b = parseVersion(current);
    for (std::size_t i = 0; i < 3; ++i) {
        if (a[i] != b[i]) {
            return a[i] > b[i];
        }
    }
    return false;
}

} // namespace

UpdateInfo UpdateChecker::check(std::string const& repository, std::string const& currentVersion) {
    UpdateInfo info;

    std::string body;
    std::wstring path = L"/repos/" + widen(repository) + L"/releases/latest";
    if (!httpGet(L"api.github.com", path, body)) {
        return info;
    }

    auto json = nlohmann::json::parse(body, nullptr, false);
    if (json.is_discarded() || !json.is_object()) {
        return info;
    }

    info.checked = true;
    info.latest  = json.value("tag_name", std::string{});
    info.url     = json.value("html_url", std::string{});
    if (info.latest.empty()) {
        return info;
    }
    if (json.value("draft", false) || json.value("prerelease", false)) {
        return info;
    }
    info.hasUpdate = isNewer(info.latest, currentVersion);
    return info;
}

} // namespace easybot
