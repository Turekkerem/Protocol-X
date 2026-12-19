#pragma once
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cwchar>
#include <cwctype>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <filesystem>
#include <system_error>

namespace px {

struct Config {
    bool dry_run = false, scorched = false, deep = false, assume_yes = false;
    bool keep_manifest = true, keep_downloads = false;
    bool xor_stream = true;
    int  passes = 1;
    bool rename = true, truncate = true, del = true;
    bool media_only = false;
    bool m_images = true, m_traces = true, m_pinned = true, m_wallpaper = true;
    bool m_history = true, m_browsers = true, m_creds = true, m_shells = true;
    bool m_registry = true, m_forensic = true, m_prefetch = true;
    bool m_tasks = true, m_users = true, m_shadows = true, m_services = true;
    bool m_explorer = true;

    bool users_given = false;
    std::vector<std::wstring> users;
    std::vector<std::wstring> extra_roots;
};

struct Stats {
    unsigned long long files = 0, bytes = 0, keys = 0, errors = 0, skipped = 0;
    unsigned long long users = 0;
};

struct Result { bool ok = false; std::wstring final_path; DWORD err = 0; };

} // namespace px

namespace px::util {
std::wstring expand(const std::wstring& in);
std::wstring known(REFKNOWNFOLDERID id);
std::wstring join(const std::wstring& a, const std::wstring& b);
std::wstring parent(const std::wstring& p);
std::wstring filename(const std::wstring& p);
std::wstring lower_ext(const std::wstring& p);
std::wstring sysdrive();
bool exists(const std::wstring& p);
bool is_dir(const std::wstring& p);
void clear_attrs(const std::wstring& p);
bool admin();
void privileges();
void elevate_self();
std::wstring human(unsigned long long n);
std::wstring sid_of(const std::wstring& user);
}

namespace px::sh {
int run(const std::wstring& cmdline, bool hidden = true);
std::wstring capture(const std::wstring& cmdline);
}

namespace px::log {
bool open(const std::wstring& dir);
void close();
void info(const std::wstring& s);
void warn(const std::wstring& s);
void err (const std::wstring& s);
void manifest(const wchar_t* tag, const std::wstring& a, const std::wstring& b);
}

namespace px::ui {
enum Color { DEF = 7, RED = 12, YEL = 14, CYN = 11, GRN = 10 };
void init();
void color(Color c);
void w(const std::wstring& s);
void wl(const std::wstring& s = L"");
void banner();
bool gate1();
bool gate2();
std::wstring read_line();
}

namespace px::ow {                 // overwrite_file.cpp — the only transform dep
void stream(uint8_t* b, size_t n);
std::wstring hex(size_t n);
std::wstring alpha(size_t n);
std::wstring ext();
uint32_t rnd(uint32_t bound);
Result process(const std::wstring& path, const Config& c, unsigned long long* bytes);
}

namespace px::files {
bool once(const std::wstring& path);
void one(const std::wstring& path, const Config&, Stats&, const wchar_t* tag);
void tree(const std::wstring& root, const Config&, Stats&, const wchar_t* tag,
          const std::vector<std::wstring>& exts = {}, int max_depth = -1);
void names(const std::wstring& dir, const std::vector<std::wstring>& list,
           const Config&, Stats&, const wchar_t* tag);
void images(const Config&, Stats&);
void traces(const Config&, Stats&);
void pinned(const Config&, Stats&);
void wallpaper(const Config&, Stats&);
void prune(const std::wstring& root);
void extras(const Config&, Stats&);
}

namespace px::history  { void all(const Config&, Stats&); }
namespace px::browsers { void all(const Config&, Stats&); }
namespace px::registry { void all(const Config&, Stats&); }
namespace px::forensic { void all(const Config&, Stats&); }
namespace px::creds    { void all(const Config&, Stats&); }
namespace px::users    { void all(const Config&, Stats&); }
namespace px::shadow   { void all(const Config&, Stats&); }
namespace px::tasks    { void all(const Config&, Stats&); }
namespace px::services { void stop(const Config&, Stats&); void start(const Config&, Stats&); }
namespace px::shellui  { void restart(const Config&, Stats&); }