#include "px.hpp"
using namespace px;
namespace {

void usage() {
    ui::wl(L"usage: protocol_x [--dry-run] [--scorched] [--deep] [--yes]");
    ui::wl(L"                  [--keep-downloads] [--passes N] [--plain]");
    ui::wl(L"                  [--users a,b,c] [--dir PATH]");
    ui::wl(L"  --media-only   only multimedial files");
    ui::wl(L"  --plain   overwrite with raw CSPRNG instead of XOR");
    ui::wl(L"  default   every local account we can touch is renamed, password removed");
}

std::vector<std::wstring> split(const std::wstring& s) {
    std::vector<std::wstring> out;
    size_t p = 0;
    while (p <= s.size()) {
        size_t e = s.find(L',', p);
        std::wstring t = s.substr(p, e == std::wstring::npos ? std::wstring::npos : e - p);
        while (!t.empty() && t.front() == L' ') t.erase(t.begin());
        while (!t.empty() && t.back() == L' ') t.pop_back();
        if (!t.empty()) out.push_back(t);
        if (e == std::wstring::npos) break;
        p = e + 1;
    }
    return out;
}

void plan(const Config& c) {
    auto on = [](bool b) { return b ? L"on" : L"off"; };
    ui::wl(L"");
    ui::color(ui::CYN);
    ui::wl(L"  plan");
    ui::color(ui::DEF);
    ui::wl(std::wstring(L"    transform : ") + (c.xor_stream ? L"xor+cspg" : L"cspg") +
           L" passes=" + std::to_wstring(c.passes) +
           L" rename=" + on(c.rename) + L" truncate=" + on(c.truncate) +
           L" delete=" + on(c.del));
    ui::wl(std::wstring(L"    scope     : media=") + on(c.m_images) + L" traces=" + on(c.m_traces) +
           L" hist=" + on(c.m_history) + L" browser=" + on(c.m_browsers) +
           L" creds=" + on(c.m_creds) + L" reg=" + on(c.m_registry) +
           L" forensic=" + on(c.m_forensic) + L" shadows=" + on(c.m_shadows) +
           L" users=" + on(c.m_users));
    ui::wl(std::wstring(L"    mode      : ") +
           (c.dry_run ? L"DRY RUN" : (c.scorched ? L"SCORCHED" : L"normal")) +
           (c.users_given ? L" / --users" : L" / all accounts"));
    ui::wl(L"");
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    ui::init();
    Config c;

    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--dry-run") c.dry_run = true;
        else if (a == L"--scorched") c.scorched = true;
        else if (a == L"--deep") c.deep = true;
        else if (a == L"--yes") c.assume_yes = true;
        else if (a == L"--keep-downloads") c.keep_downloads = true;
        else if (a == L"--plain") c.xor_stream = false;
        else if (a == L"--passes" && i + 1 < argc) c.passes = _wtoi(argv[++i]);
        else if (a == L"--users" && i + 1 < argc) {
            c.users = split(argv[++i]);
            c.users_given = !c.users.empty();
        }
        else if (a == L"--dir" && i + 1 < argc) c.extra_roots.push_back(argv[++i]);
        else if (a == L"--no-media") c.m_images = false;
        else if (a == L"--no-browsers") c.m_browsers = false;
        else if (a == L"--no-users") c.m_users = false;
        else if (a == L"--no-shadows") c.m_shadows = false;
        else if (a == L"--no-wallpaper") c.m_wallpaper = false;
        else if (a == L"-h" || a == L"--help") { usage(); return 0; }
        else if (a == L"--media-only") c.media_only = true;
        else { usage(); return 2; }
    }
    if (c.passes < 1) c.passes = 1;

    ui::banner();
    ui::wl(L"                 forensic identity destroyer  /  windows  /  gcc");

    if (!util::admin()) {
        ui::color(ui::YEL);
        ui::wl(L"  not elevated - requesting UAC...");
        util::elevate_self();
        return 0;
    }

    if (!c.assume_yes) {
        if (!ui::gate1()) { ui::wl(L"  aborted."); return 0; }
        if (!ui::gate2()) { ui::wl(L"  aborted."); return 0; }
    }
    plan(c);

    auto dir = util::sysdrive() + L"ProtocolX";
    log::open(dir);
    util::privileges();
    log::info(L"protocol x start");

    Stats st;
    if (c.m_services) services::stop(c, st);
    if (c.m_images)   files::images(c, st);
    if (c.m_traces)   { files::traces(c, st); files::pinned(c, st); }
    if (c.m_history)  history::all(c, st);
    if (c.m_browsers) browsers::all(c, st);
    if (c.m_creds)    creds::all(c, st);
    if (c.m_registry) registry::all(c, st);
    if (c.m_forensic) forensic::all(c, st);
    if (c.m_tasks)    tasks::all(c, st);
    if (c.m_users)    users::all(c, st);
    if (c.m_wallpaper) files::wallpaper(c, st);
    files::extras(c, st);
    if (c.m_shadows)  shadow::all(c, st);
    if (c.m_services) services::start(c, st);
    if (c.m_explorer) shellui::restart(c, st);

    log::info(L"protocol x end");
    log::close();

    ui::wl(L"");
    ui::color(ui::GRN);
    ui::wl(L"  done.");
    ui::color(ui::DEF);
    ui::wl(L"  files    : " + std::to_wstring(st.files) + L"  (" + util::human(st.bytes) + L")");
    ui::wl(L"  reg/task : " + std::to_wstring(st.keys));
    ui::wl(L"  accounts : " + std::to_wstring(st.users));
    ui::wl(L"  locked   : " + std::to_wstring(st.skipped));
    ui::wl(L"  errors   : " + std::to_wstring(st.errors));
    ui::wl(L"  manifest : " + dir + L"\\manifest.tsv");
    ui::wl(L"  reboot to finish delete-on-boot files.");
    return st.errors ? 3 : 0;
}