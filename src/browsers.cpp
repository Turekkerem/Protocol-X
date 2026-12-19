#include "px.hpp"
using namespace px;
#include <filesystem>

namespace fs = std::filesystem;

namespace {

const std::vector<std::wstring> kFiles = {
    L"History", L"History Provider Cache", L"History-journal", L"Login Data",
    L"Login Data For Account", L"Login Data-journal", L"Web Data", L"Web Data-journal",
    L"Top Sites", L"Shortcuts", L"Bookmarks", L"Preferences", L"Secure Preferences",
    L"Favicons", L"Current Session", L"Current Tabs", L"Last Session", L"Last Tabs",
    L"Visited Links", L"Network Action Predictor", L"Media History",
    L"Network Persistent State", L"Reporting and NEL", L"TransportSecurity",
    L"QuotaManager", L"QuotaManager-journal", L"Affiliation Database" };

const std::vector<std::wstring> kDirs = {
    L"Sessions", L"Session Storage", L"Local Storage", L"IndexedDB", L"Service Worker",
    L"Cache", L"Code Cache", L"GPUCache", L"Network", L"blob_storage", L"WebStorage",
    L"File System", L"Shared Dictionary", L"Extension State", L"Extensions" };

const std::vector<std::wstring> kFf = {
    L"logins.json", L"key4.db", L"key3.db", L"signons.sqlite", L"places.sqlite",
    L"cookies.sqlite", L"formhistory.sqlite", L"permissions.sqlite",
    L"content-prefs.sqlite", L"downloads.sqlite", L"sessionstore.jsonlz4",
    L"sessionstore.bak", L"prefs.js", L"favicons.sqlite", L"webappsstore.sqlite",
    L"storage.sqlite", L"addons.json", L"handlers.json", L"times.json" };

void chromium_profile(const std::wstring& p, const Config& c, Stats& st) {
    if (!util::is_dir(p)) return;
    files::names(p, kFiles, c, st, L"browser");
    for (auto& d : kDirs) files::tree(util::join(p, d), c, st, L"browser");
}

void chromium_root(const std::wstring& root, const Config& c, Stats& st) {
    if (!util::is_dir(root)) return;
    chromium_profile(util::join(root, L"Default"), c, st);
    std::error_code ec;
    for (auto& e : fs::directory_iterator(root,
            fs::directory_options::skip_permission_denied, ec)) {
        if (!e.is_directory(ec)) continue;
        auto n = e.path().filename().wstring();
        if (n.rfind(L"Profile ", 0) == 0 || n == L"Guest Profile" || n == L"System Profile")
            chromium_profile(e.path().wstring(), c, st);
    }
}

void firefox_root(const std::wstring& root, const Config& c, Stats& st) {
    if (!util::is_dir(root)) return;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(root,
            fs::directory_options::skip_permission_denied, ec)) {
        if (!e.is_directory(ec)) continue;
        auto p = e.path().wstring();
        files::names(p, kFf, c, st, L"browser");
        for (auto d : { L"sessionstore-backups", L"storage", L"cache2", L"startupCache",
                        L"datareporting", L"saved-telemetry-pings" })
            files::tree(util::join(p, d), c, st, L"browser");
    }
}

} // namespace

namespace px::browsers {

void all(const Config& c, Stats& st) {
    auto la = util::expand(L"%LOCALAPPDATA%");
    auto ad = util::expand(L"%APPDATA%");
    auto pf = util::expand(L"%ProgramFiles%");
    auto pf86 = util::expand(L"%ProgramFiles(x86)%");

    const std::wstring roots[] = {
        la + L"\\Google\\Chrome\\User Data",
        la + L"\\Microsoft\\Edge\\User Data",
        la + L"\\BraveSoftware\\Brave-Browser\\User Data",
        la + L"\\Vivaldi\\User Data",
        la + L"\\Chromium\\User Data",
        la + L"\\Yandex\\YandexBrowser\\User Data",
        la + L"\\Opera Software\\Opera Stable",
        la + L"\\Opera Software\\Opera GX Stable",
        pf + L"\\Mozilla Firefox",
        pf86 + L"\\Mozilla Firefox" };
    for (auto& r : roots) chromium_root(r, c, st);

    firefox_root(ad + L"\\Mozilla\\Firefox\\Profiles", c, st);

    // portable / per-profile leftovers
    files::tree(ad + L"\\Opera Software", c, st, L"browser");
    files::names(la, { L"Google", L"Microsoft" }, c, st, L"browser");

    if (c.scorched) {
        files::tree(util::expand(L"%PUBLIC%\\..\\AppData\\Roaming\\Mozilla"), c, st, L"browser");
        files::tree(util::expand(L"%PUBLIC%\\..\\AppData\\Local\\Google"), c, st, L"browser");
    }
}

} // namespace px::browsers