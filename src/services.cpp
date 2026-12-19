#include "px.hpp"
using namespace px;
namespace {
void svc(const wchar_t* s, bool start) {
    sh::run(std::wstring(L"sc ") + (start ? L"start " : L"stop ") + s);
}
} // namespace

namespace px::services {

void stop(const Config& c, Stats&) {
    log::info(L"[services] stopping writers");
    for (auto s : { L"wsearch", L"sysmain", L"diagtrack", L"dosvc", L"dps", L"cryptsvc" })
        svc(s, false);
    if (c.deep) svc(L"winmgmt", false);
}

void start(const Config& c, Stats&) {
    log::info(L"[services] restarting");
    if (c.deep) svc(L"winmgmt", true);
    for (auto s : { L"cryptsvc", L"wsearch", L"sysmain" }) svc(s, true);
}

} // namespace px::services