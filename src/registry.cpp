#include "px.hpp"
using namespace px;
#include <vector>

namespace {

const wchar_t* kCu[] = {
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RecentDocs",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RunMRU",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\TypedPaths",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\WordWheelQuery",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Map Network Drive MRU",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\ComDlg32",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FileExts",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\UserAssist",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FeatureUsage",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Taskband",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartPage2",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\CabinetState",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MountPoints2",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\JumplistData",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\AutoplayHandlers",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Desktop\\NameSpace",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Search\\History",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Search\\RecentApps",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Search\\JumplistData",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Applets\\Regedit",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Applets\\Paint\\Recent File List",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Applets\\Wordpad\\Recent File List",
    L"Software\\Microsoft\\Windows\\Shell\\BagMRU",
    L"Software\\Microsoft\\Windows\\Shell\\Bags",
    L"Software\\Microsoft\\Windows\\ShellNoRoam",
    L"Software\\Microsoft\\Windows\\Shell\\MuiCache",
    L"Software\\Microsoft\\Clipboard",
    L"Software\\Microsoft\\Terminal Server Client\\Default",
    L"Software\\Microsoft\\Terminal Server Client\\Servers",
    L"Software\\Microsoft\\Internet Explorer\\TypedURLs",
    L"Software\\Microsoft\\Internet Explorer\\TypedURLsTime",
    L"Software\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Compatibility Assistant\\Store",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\BitBucket",
    L"Software\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\Shell\\BagMRU",
    L"Software\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\Shell\\MuiCache",
    L"Network",
    L"Software\\SimonTatham\\PuTTY\\Sessions",
    L"Software\\Martin Prikryl\\WinSCP 2\\Sessions",
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\SyncEngines\\Providers" };

const wchar_t* kLm[] = {
    L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RecentDocs",
    L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RunMRU",
    L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\EMDMgmt",
    L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\NetworkList\\Profiles",
    L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\NetworkList\\Signatures",
    L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Diagnostics\\PerfTrack",
    L"SOFTWARE\\Microsoft\\Windows Search\\Catalog",
    L"SYSTEM\\CurrentControlSet\\Enum\\USBSTOR",
    L"SYSTEM\\CurrentControlSet\\Enum\\SCSI",
    L"SYSTEM\\CurrentControlSet\\Enum\\USB",
    L"SYSTEM\\CurrentControlSet\\Services\\bam\\State\\UserSettings" };

void del_cu(const wchar_t* k, const Config& c, Stats& st) {
    if (c.dry_run) { ++st.keys; return; }
    if (RegDeleteTreeW(HKEY_CURRENT_USER, k) == ERROR_SUCCESS) {
        ++st.keys;
        log::manifest(L"reg", k, L"");
    }
}

void del_lm(const wchar_t* k, const Config& c, Stats& st) {
    if (c.dry_run) { ++st.keys; return; }
    if (RegDeleteTreeW(HKEY_LOCAL_MACHINE, k) == ERROR_SUCCESS) {
        ++st.keys;
        log::manifest(L"reg", k, L"");
    }
}

void clear_values(HKEY root, const std::wstring& sub, const Config& c, Stats& st) {
    if (c.dry_run) return;
    HKEY k = nullptr;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | KEY_SET_VALUE, &k) != ERROR_SUCCESS)
        return;
    std::vector<std::wstring> n;
    wchar_t buf[1024];
    for (DWORD i = 0;; ++i) {
        DWORD sz = 1024;
        LSTATUS s = RegEnumValueW(k, i, buf, &sz, nullptr, nullptr, nullptr, nullptr);
        if (s == ERROR_NO_MORE_ITEMS) break;
        if (s == ERROR_SUCCESS) n.emplace_back(buf);
    }
    for (auto& x : n) RegDeleteValueW(k, x.c_str());
    RegCloseKey(k);
    ++st.keys;
}

void office(const Config& c, Stats& st) {
    if (c.dry_run) return;
    HKEY o = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Office", 0, KEY_READ, &o)
        != ERROR_SUCCESS) return;
    wchar_t app[256];
    for (DWORD i = 0;; ++i) {
        DWORD sz = 256;
        if (RegEnumKeyExW(o, i, app, &sz, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;
        HKEY v = nullptr;
        std::wstring vp = std::wstring(L"Software\\Microsoft\\Office\\") + app;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, vp.c_str(), 0, KEY_READ, &v) != ERROR_SUCCESS)
            continue;
        wchar_t ver[256];
        for (DWORD j = 0;; ++j) {
            DWORD vs = 256;
            if (RegEnumKeyExW(v, j, ver, &vs, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                break;
            std::wstring base = vp + L"\\" + ver;
            for (auto leaf : { L"\\File MRU", L"\\Place MRU", L"\\User MRU" })
                if (RegDeleteTreeW(HKEY_CURRENT_USER, (base + leaf).c_str()) == ERROR_SUCCESS)
                    ++st.keys;
        }
        RegCloseKey(v);
    }
    RegCloseKey(o);
}

} // namespace

namespace px::registry {

void all(const Config& c, Stats& st) {
    for (auto k : kCu) del_cu(k, c, st);
    for (auto k : kLm) del_lm(k, c, st);

    office(c, st);
    clear_values(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\Session Manager", c, st);
    clear_values(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", c, st);

    // credential-bearing keys that are not tree-shaped
    for (auto k : { L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\Connections",
                    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Passwords",
                    L"Software\\Microsoft\\IdentityCRL" })
        del_cu(k, c, st);

    if (c.scorched) {
        del_cu(L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", c, st);
        del_lm(L"SYSTEM\\CurrentControlSet\\Enum\\PCI", c, st);
    }
}

} // namespace px::registry