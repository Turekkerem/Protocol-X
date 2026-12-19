#include "px.hpp"
using namespace px;

namespace px::shellui {

void restart(const Config& c, Stats&) {
    if (c.dry_run) return;
    log::info(L"[explorer] restart");
    sh::run(L"taskkill /f /im explorer.exe");
    Sleep(1500);
    sh::run(L"start \"\" explorer.exe");
}

} // namespace px::shellui