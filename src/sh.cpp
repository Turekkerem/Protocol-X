#include "px.hpp"

namespace {

void widen(const char* b, size_t n, std::wstring& out) {
    if (n >= 2 && (uint8_t)b[0] == 0xFF && (uint8_t)b[1] == 0xFE) {
        out.assign((const wchar_t*)(b + 2), (n - 2) / sizeof(wchar_t));
        return;
    }
    if (!n) return;
    int w = MultiByteToWideChar(CP_OEMCP, 0, b, (int)n, nullptr, 0);
    if (w <= 0) return;
    std::wstring t((size_t)w, L'\0');
    MultiByteToWideChar(CP_OEMCP, 0, b, (int)n, t.data(), w);
    out += t;
}

int spawn(const std::wstring& cmd, bool hidden, std::wstring* out) {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE rd = nullptr, wr = nullptr;
    if (out && !CreatePipe(&rd, &wr, &sa, 1 << 20)) out = nullptr;
    if (out) SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = hidden ? SW_HIDE : SW_SHOW;
    if (out) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdOutput = wr;
        si.hStdError = wr;
    }

    PROCESS_INFORMATION pi{};
    std::wstring c = L"cmd.exe /c " + cmd;
    if (!CreateProcessW(nullptr, c.data(), nullptr, nullptr, out != nullptr,
            CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return -1;

    if (wr) CloseHandle(wr);
    if (out) {
        std::string acc;
        char b[4096];
        DWORD got = 0;
        while (ReadFile(rd, b, sizeof(b), &got, nullptr) && got) acc.append(b, got);
        CloseHandle(rd);
        widen(acc.data(), acc.size(), *out);
    }
    WaitForSingleObject(pi.hProcess, 20 * 60 * 1000);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)code;
}

} // namespace

namespace px::sh {

int run(const std::wstring& c, bool hidden) { return spawn(c, hidden, nullptr); }

std::wstring capture(const std::wstring& c) {
    std::wstring o;
    spawn(c, true, &o);
    return o;
}

} // namespace px::sh