#include "px.hpp"
#include <vector>

namespace {

const wchar_t* kKeep[] = {
    L"\\Microsoft\\Windows\\Defrag\\ScheduledDefrag",
    L"\\Microsoft\\Windows\\SystemRestore\\SR",
    L"\\Microsoft\\Windows\\WindowsUpdate\\",
    L"\\Microsoft\\Windows\\UpdateOrchestrator\\Schedule Scan",
    L"\\Microsoft\\Windows\\Registry\\RegIdleBackup",
    L"\\Microsoft\\Windows\\Sysmain\\" };

bool keep(const std::wstring& n, bool scorched) {
    if (!scorched) return n.rfind(L"\\Microsoft\\Windows\\", 0) == 0;
    for (auto k : kKeep)
        if (n.rfind(k, 0) == 0) return true;
    return false;
}

} // namespace

namespace px::tasks {

void all(const Config& c, Stats& st) {
    auto csv = sh::capture(L"schtasks /Query /FO CSV /NH");
    std::vector<std::wstring> list;
    size_t p = 0;
    while (p < csv.size()) {
        size_t e = csv.find(L'\n', p);
        std::wstring line = csv.substr(p, e == std::wstring::npos ? std::wstring::npos : e - p);
        p = (e == std::wstring::npos) ? csv.size() : e + 1;
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' ')) line.pop_back();
        if (line.size() < 3 || line[0] != L'"') continue;
        size_t q = line.find(L"\",\"");
        if (q == std::wstring::npos) continue;
        std::wstring n = line.substr(1, q - 1);
        if (n.empty() || n[0] != L'\\') continue;
        if (!keep(n, c.scorched)) list.push_back(n);
    }
    log::info(L"[tasks] " + std::to_wstring(list.size()) + L" task(s)");

    for (auto& n : list) {
        if (c.dry_run) { ++st.keys; continue; }
        if (sh::run(L"schtasks /Delete /TN \"" + n + L"\" /F") == 0) {
            ++st.keys;
            log::manifest(L"task", n, L"");
        } else {
            ++st.errors;
            log::err(L"task: " + n);
        }
    }
}

} // namespace px::tasks