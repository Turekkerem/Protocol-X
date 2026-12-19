#include "px.hpp"
using namespace px;
namespace {

void values_under(HKEY root, const wchar_t* base, const Config& c, Stats& st) {
    HKEY b = nullptr;
    if (RegOpenKeyExW(root, base, 0, KEY_READ, &b) != ERROR_SUCCESS) return;
    wchar_t sub[512];
    for (DWORD i = 0;; ++i) {
        DWORD sz = 512;
        if (RegEnumKeyExW(b, i, sub, &sz, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;
        std::wstring p = std::wstring(base) + L"\\" + sub;
        if (c.dry_run) { ++st.keys; continue; }
        HKEY k = nullptr;
        if (RegOpenKeyExW(root, p.c_str(), 0, KEY_READ | KEY_SET_VALUE, &k) != ERROR_SUCCESS)
            continue;
        wchar_t v[512];
        for (DWORD j = 0;; ++j) {
            DWORD vs = 512;
            if (RegEnumValueW(k, j, v, &vs, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                break;
            RegDeleteValueW(k, v);
        }
        RegCloseKey(k);
        ++st.keys;
    }
    RegCloseKey(b);
}

void clear_logs(const Config& c, Stats& st) {
    if (c.dry_run) { log::info(L"[logs] would clear all channels"); return; }
    auto list = sh::capture(L"wevtutil el");
    size_t p = 0;
    unsigned n = 0;
    while (p < list.size()) {
        size_t e = list.find(L'\n', p);
        std::wstring ch = list.substr(p, e == std::wstring::npos ? std::wstring::npos : e - p);
        p = (e == std::wstring::npos) ? list.size() : e + 1;
        while (!ch.empty() && (ch.back() == L'\r' || ch.back() == L' ')) ch.pop_back();
        if (ch.empty()) continue;
        if (sh::run(L"wevtutil cl \"" + ch + L"\"") == 0) ++n;
        else ++st.skipped;
    }
    log::info(L"[logs] cleared " + std::to_wstring(n) + L" channel(s)");

    auto dir = util::expand(L"%SystemRoot%\\System32\\winevt\\Logs");
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\Archive-*.evtx").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            files::one(dir + L"\\" + fd.cFileName, c, st, L"evtx");
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
}

} // namespace

namespace px::forensic {

void all(const Config& c, Stats& st) {
    auto win = util::expand(L"%SystemRoot%");
    auto pd = util::expand(L"%ProgramData%");

    // ---- registry: proof that a file was opened ----
    values_under(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\Shell\\BagMRU", c, st);
    values_under(HKEY_CURRENT_USER,
        L"Software\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\Shell\\BagMRU", c, st);
    values_under(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\UserAssist", c, st);
    values_under(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Services\\bam\\State\\UserSettings", c, st);

    if (!c.dry_run) {
        // AppCompatCache: binary blob of every executed image
        HKEY k = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                L"SYSTEM\\CurrentControlSet\\Control\\Session Manager", 0,
                KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
            RegDeleteValueW(k, L"AppCompatCache");
            RegDeleteValueW(k, L"AppCompatFlags");
            RegCloseKey(k);
            ++st.keys;
        }
        // shim cache, execution aliases, powershell script block store
        for (auto kk : { L"Software\\Microsoft\\Windows\\CurrentVersion\\AppModel\\Repository\\Packages",
                         L"Software\\Microsoft\\Windows\\CurrentVersion\\CloudStore\\Store\\DefaultAccount" })
            RegDeleteTreeW(HKEY_CURRENT_USER, kk);
    }

    // ---- files ----
    files::tree(win + L"\\Prefetch", c, st, L"prefetch");
    files::tree(win + L"\\Prefetch\\ReadyBoot", c, st, L"prefetch");
    files::tree(win + L"\\System32\\LogFiles", c, st, L"log");
    files::tree(win + L"\\AppCompat\\Programs", c, st, L"amcache");
    files::names(win + L"\\AppCompat\\Programs",
                 { L"Amcache.hve", L"Amcache.hve.LOG1", L"Amcache.hve.LOG2" }, c, st, L"amcache");
    files::names(win + L"\\System32\\sru", { L"SRUDB.dat", L"SRUDB.dat.jrs" }, c, st, L"srum");
    files::names(pd + L"\\Microsoft\\Search\\Data\\Applications\\Windows",
                 { L"Windows.edb" }, c, st, L"search");

    clear_logs(c, st);

    if (c.deep) {
        files::tree(win + L"\\System32\\wbem\\Repository", c, st, L"wmi");
        files::tree(pd + L"\\Microsoft\\Diagnosis\\SR", c, st, L"diag");
        files::tree(win + L"\\System32\\config\\systemprofile\\AppData\\Local\\Microsoft\\Windows",
                    c, st, L"sysprof");
        files::tree(util::expand(L"%SystemDrive%\\PerfLogs"), c, st, L"perflog");
    }
}

} // namespace px::forensic