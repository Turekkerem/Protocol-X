#include "px.hpp"
#include "px.hpp"

namespace {
const std::vector<std::wstring> kShellHist = {
    L"ConsoleHost_history.txt", L".bash_history", L".zsh_history", L".sh_history",
    L".python_history", L".node_repl_history", L".lesshst", L".viminfo",
    L".mysql_history", L".psql_history", L".sqlite_history", L".wget-hsts",
    L".irb_history", L".gdb_history", L".Rhistory" };
}

namespace px::history {

void all(const Config& c, Stats& st) {
    auto ad = util::expand(L"%APPDATA%");
    auto la = util::expand(L"%LOCALAPPDATA%");
    auto up = util::expand(L"%USERPROFILE%");

    files::tree(ad + L"\\Microsoft\\Windows\\PowerShell\\PSReadLine", c, st, L"psh");
    files::names(ad + L"\\Microsoft\\Windows\\PowerShell\\PSReadLine", kShellHist, c, st, L"psh");
    files::names(up, kShellHist, c, st, L"shellhist");
    files::names(up + L"\\Documents", kShellHist, c, st, L"shellhist");
    files::tree(up + L"\\AppData\\Roaming\\Microsoft\\Windows\\PowerShell", c, st, L"psh");

    // Windows Terminal recent state and shell integration
    auto pk = la + L"\\Packages";
    std::error_code ec;
    if (util::is_dir(pk)) {
        for (auto& e : std::filesystem::directory_iterator(pk,
                std::filesystem::directory_options::skip_permission_denied, ec)) {
            auto n = e.path().filename().wstring();
            if (n.rfind(L"Microsoft.WindowsTerminal_", 0) == 0 ||
                n.rfind(L"Microsoft.WindowsTerminalPreview_", 0) == 0) {
                files::names(e.path().wstring() + L"\\LocalState",
                             { L"state.json", L"settings.json" }, c, st, L"wt");
            }
        }
    }

    files::tree(la + L"\\Microsoft\\Windows\\Terminal Server Client\\Cache", c, st, L"rdp");
    files::names(la + L"\\Microsoft\\Windows\\Terminal Server Client\\Cache", {}, c, st, L"rdp");

    // VS Code / JetBrains recent workspaces
    files::tree(ad + L"\\Code\\User\\workspaceStorage", c, st, L"vscode");
    files::tree(ad + L"\\Code\\CachedData", c, st, L"vscode");
    files::tree(ad + L"\\JetBrains", c, st, L"jetbrains", {}, 3);
}

} // namespace px::history