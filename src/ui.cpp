#include "px.hpp"

namespace {

const std::vector<std::wstring> kArt = {
L"  ██████╗ ██████╗  ██████╗ ████████╗ ██████╗  ██████╗ ██████╗ ██╗         ██╗  ██╗",
L"  ██╔══██╗██╔══██╗██╔═══██╗╚══██╔══╝██╔═══██╗██╔════╝██╔═══██╗██║         ╚██╗██╔╝",
L"  ██████╔╝██████╔╝██║   ██║   ██║   ██║   ██║██║     ██║   ██║██║          ╚███╔╝ ",
L"  ██╔═══╝ ██╔══██╗██║   ██║   ██║   ██║   ██║██║     ██║   ██║██║          ██╔██╗ ",
L"  ██║     ██║  ██║╚██████╔╝   ██║   ╚██████╔╝╚██████╗╚██████╔╝███████╗    ██╔╝ ██╗",
L"  ╚═╝     ╚═╝  ╚═╝ ╚═════╝    ╚═╝    ╚═════╝  ╚═════╝ ╚═════╝ ╚══════╝    ╚═╝  ╚═╝" };

std::string u8(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string o((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), o.data(), n, nullptr, nullptr);
    return o;
}

} // namespace

namespace px::ui {

void init() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

void color(Color c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)(c == DEF ? 7 : c));
}

void w(const std::wstring& s) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD m = 0;
    if (GetConsoleMode(h, &m)) {
        DWORD n = 0;
        WriteConsoleW(h, s.c_str(), (DWORD)s.size(), &n, nullptr);
    } else {
        auto o = u8(s);
        DWORD n = 0;
        WriteFile(h, o.data(), (DWORD)o.size(), &n, nullptr);
    }
}

void wl(const std::wstring& s) { w(s + L"\r\n"); }

void banner() {
    color(CYN);
    for (auto& l : kArt) wl(l);
    color(DEF);
}

std::wstring read_line() {
    wchar_t b[256]{};
    DWORD got = 0;
    if (!ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), b, 255, &got, nullptr)) return L"";
    std::wstring s(b, got);
    while (!s.empty() && (s.back() == L'\r' || s.back() == L'\n' || s.back() == L' ')) s.pop_back();
    while (!s.empty() && s.front() == L' ') s.erase(s.begin());
    return s;
}

bool gate1() {
    color(RED);
    wl(L"╔══════════════════════════════════════════════════════════════════════════════╗");
    wl(L"║                       W A R N I N G   # 1   O F   2                          ║");
    wl(L"╚══════════════════════════════════════════════════════════════════════════════╝");
    color(DEF);
    wl(L"");
    wl(L"  PROTOCOL X destroys the forensic identity of this machine. IRREVERSIBLE.");
    wl(L"  No undo, no restore point, no key.");
    wl(L"");
    wl(L"    * every targeted file is overwritten with a CSPRNG stream, renamed to random");
    wl(L"      hex + random extension, truncated to 0 bytes and deleted;");
    wl(L"    * Desktop, Downloads, Pictures, Videos and Screenshots go FIRST;");
    wl(L"    * Recent, Jump Lists, thumbnails, icon cache, temp, Recycle Bin,");
    wl(L"      PowerShell and shell histories are erased;");
    wl(L"    * browser profiles are erased entirely: saved logins, passwords, cookies,");
    wl(L"      sessions, pinned tabs, bookmarks, autofill, IndexedDB, Local Storage;");
    wl(L"    * credential stores are erased: .ssh, .aws, .git-credentials, PuTTY, WinSCP,");
    wl(L"      FileZilla, RDP defaults, CredMan/Vault, OpenVPN, shell and webshell files;");
    wl(L"    * every registry key that proves a file was opened is scrubbed:");
    wl(L"      RecentDocs, RunMRU, TypedPaths, ComDlg32, UserAssist, ShellBags, MuiCache,");
    wl(L"      MountPoints2, BAM, AppCompatCache, RDP MRU, Network drive MRU;");
    wl(L"    * Amcache, SRUM, WMI repository, Windows Search index, Prefetch, event logs;");
    wl(L"    * ALL shadow copies and restore points are deleted;");
    wl(L"    * every account we can touch gets a new login name and its password removed;");
    wl(L"    * a random-noise wallpaper replaces the current one.");
    wl(L"");
    color(YEL);
    wl(L"  Needs Administrator, this account logged in, PC on mains power.");
    wl(L"  Documents and Downloads are wiped unless --keep-downloads.");
    color(DEF);
    wl(L"");
    w(L"  Run PROTOCOL X now?  [y/N] ");
    for (int i = 0; i < 3; ++i) {
        auto a = read_line();
        if (a == L"y" || a == L"Y" || a == L"yes") return true;
        if (a == L"n" || a == L"N" || a == L"no" || a.empty()) return false;
        w(L"  y or n: ");
    }
    return false;
}

bool gate2() {
    auto token = ow::alpha(8);
    std::wstring spaced;
    for (wchar_t c : token) { spaced.push_back(c); spaced.push_back(L' '); }

    wl(L"");
    color(RED);
    wl(L"╔══════════════════════════════════════════════════════════════════════════════╗");
    wl(L"║                       W A R N I N G   # 2   O F   2                          ║");
    wl(L"╚══════════════════════════════════════════════════════════════════════════════╝");
    color(DEF);
    wl(L"");
    wl(L"  Last gate. Type these 8 characters EXACTLY. Case sensitive.");
    wl(L"");
    color(CYN);
    wl(L"        ┌────────────────────────────────┐");
    wl(L"        │   " + spaced + L"│");
    wl(L"        └────────────────────────────────┘");
    color(DEF);
    wl(L"");

    for (int i = 1; i <= 3; ++i) {
        w(L"  > ");
        if (read_line() == token) {
            color(GRN);
            wl(L"  accepted.");
            color(DEF);
            return true;
        }
        color(YEL);
        wl(L"  mismatch (" + std::to_wstring(i) + L"/3)");
        color(DEF);
    }
    return false;
}

} // namespace px::ui