#include "px.hpp"
#include <lm.h>
#include <sddl.h>

namespace px::util {

std::wstring expand(const std::wstring& in) {
    wchar_t b[32768]{};
    ExpandEnvironmentStringsW(in.c_str(), b, 32768);
    return b;
}

std::wstring known(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    if (FAILED(SHGetKnownFolderPath(id, 0, nullptr, &p))) return L"";
    std::wstring s(p);
    CoTaskMemFree(p);
    return s;
}

std::wstring join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (a.back() == L'\\' || a.back() == L'/') return a + b;
    return a + L"\\" + b;
}

std::wstring parent(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? L"" : p.substr(0, i);
}

std::wstring filename(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? p : p.substr(i + 1);
}

std::wstring lower_ext(const std::wstring& p) {
    size_t i = p.find_last_of(L'.');
    if (i == std::wstring::npos || i + 1 >= p.size()) return L"";
    std::wstring e = p.substr(i);
    for (auto& c : e) c = (wchar_t)towlower(c);
    return e;
}

std::wstring sysdrive() {
    wchar_t b[MAX_PATH]{};
    GetEnvironmentVariableW(L"SystemDrive", b, MAX_PATH);
    return b[0] ? std::wstring(b) + L"\\" : L"C:\\";
}

bool exists(const std::wstring& p) {
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
bool is_dir(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

void clear_attrs(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return;
    a &= ~(FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
           FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE);
    SetFileAttributesW(p.c_str(), a);
}

bool admin() {
    HANDLE t = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) return false;
    TOKEN_ELEVATION e{};
    DWORD s = sizeof(e);
    bool ok = GetTokenInformation(t, TokenElevation, &e, s, &s) && e.TokenIsElevated;
    CloseHandle(t);
    return ok;
}

static void priv(const wchar_t* n) {
    HANDLE t = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return;
    LUID l{};
    if (LookupPrivilegeValueW(nullptr, n, &l)) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = l;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        AdjustTokenPrivileges(t, FALSE, &tp, sizeof(tp), nullptr, nullptr);
    }
    CloseHandle(t);
}

void privileges() {
    const wchar_t* p[] = { SE_BACKUP_NAME, SE_RESTORE_NAME, SE_TAKE_OWNERSHIP_NAME,
                           SE_DEBUG_NAME, SE_SECURITY_NAME };
    for (auto x : p) priv(x);
}

void elevate_self() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring args = GetCommandLineW();
    size_t q = args.find(L'"', args.find(L'"') + 1);
    std::wstring tail = (q == std::wstring::npos) ? L"" : args.substr(q + 1);

    SHELLEXECUTEINFOW si{};
    si.cbSize = sizeof(si);
    si.lpVerb = L"runas";
    si.lpFile = exe;
    si.lpParameters = tail.c_str();
    si.nShow = SW_SHOWNORMAL;
    ShellExecuteExW(&si);
}

std::wstring human(unsigned long long n) {
    const wchar_t* u[] = { L"B", L"KB", L"MB", L"GB", L"TB" };
    double v = (double)n;
    int i = 0;
    while (v >= 1024.0 && i < 4) { v /= 1024.0; ++i; }
    wchar_t b[64]{};
    swprintf(b, 64, L"%.2f %s", v, u[i]);
    return b;
}

std::wstring sid_of(const std::wstring& user) {
    std::wstring out;
    USER_INFO_4* u = nullptr;
    if (NetUserGetInfo(nullptr, user.c_str(), 4, (LPBYTE*)&u) != NERR_Success) return out;
    LPWSTR s = nullptr;
    if (ConvertSidToStringSidW(u->usri4_user_sid, &s)) {
        out = s;
        LocalFree(s);
    }
    NetApiBufferFree(u);
    return out;
}

} // namespace px::util