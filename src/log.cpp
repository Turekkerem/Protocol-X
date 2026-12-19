#include "px.hpp"
#include <fstream>
#include <mutex>

namespace {
std::mutex g_m;
std::ofstream g_log, g_man;

std::string u8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}
} // namespace

namespace px::log {

bool open(const std::wstring& d) {
    CreateDirectoryW(d.c_str(), nullptr);
    g_log.open(u8(d + L"\\protocolx.log"), std::ios::app | std::ios::binary);
    g_man.open(u8(d + L"\\manifest.tsv"), std::ios::app | std::ios::binary);
    return g_log.is_open();
}

void close() { std::lock_guard l(g_m); g_log.close(); g_man.close(); }

static void emit(const wchar_t* t, const std::wstring& s) {
    std::lock_guard l(g_m);
    if (!g_log.is_open()) return;
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t ts[16]{};
    swprintf(ts, 16, L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
    g_log << u8(std::wstring(L"[") + ts + L"][" + t + L"] " + s) << '\n';
}

void info(const std::wstring& s) { emit(L"  ", s); }
void warn(const std::wstring& s) { emit(L"!!", s); }
void err (const std::wstring& s) { emit(L"XX", s); }

void manifest(const wchar_t* t, const std::wstring& a, const std::wstring& b) {
    std::lock_guard l(g_m);
    if (g_man.is_open()) g_man << u8(std::wstring(t) + L'\t' + a + L'\t' + b) << '\n';
}

} // namespace px::log