#include "px.hpp"
using namespace px;
#include <filesystem>
#include <unordered_set>
#include <mutex>
#include <algorithm>

namespace fs = std::filesystem;

namespace {
std::mutex g_m;
std::unordered_set<std::wstring> g_seen;

std::wstring key(const std::wstring& p) {
    std::wstring k = p;
    for (auto& c : k) c = (wchar_t)towlower(c);
    return k;
}

void write_bmp(const std::wstring& path) {
    const int W = 1920, H = 1080, row = (W * 3 + 3) & ~3;
    const DWORD total = 54 + (DWORD)row * H;

    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;

    BYTE fh[54]{};
    fh[0] = 'B'; fh[1] = 'M';
    memcpy(fh + 2, &total, 4);
    DWORD off = 54;
    memcpy(fh + 10, &off, 4);
    DWORD ih = 40;
    memcpy(fh + 14, &ih, 4);
    int w = W, hh = H;
    memcpy(fh + 18, &w, 4);
    memcpy(fh + 22, &hh, 4);
    WORD pl = 1, bpp = 24;
    memcpy(fh + 26, &pl, 2);
    memcpy(fh + 28, &bpp, 2);
    DWORD ppm = 2835;
    memcpy(fh + 38, &ppm, 4);
    memcpy(fh + 42, &ppm, 4);
    DWORD n = 0;
    WriteFile(h, fh, 54, &n, nullptr);

    std::vector<BYTE> line((size_t)row);
    for (int y = 0; y < H; ++y) {
        ow::stream(line.data(), (size_t)row);
        for (int x = 0; x < row; ++x) line[(size_t)x] >>= 1;
        WriteFile(h, line.data(), (DWORD)row, &n, nullptr);
    }
    CloseHandle(h);
}
} // namespace

namespace px::files {

bool once(const std::wstring& p) {
    std::lock_guard l(g_m);
    return g_seen.insert(key(p)).second;
}

void one(const std::wstring& path, const Config& c, Stats& st, const wchar_t* tag) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return;
    if (!once(path)) return;
    util::clear_attrs(path);

    unsigned long long bytes = 0;
    auto r = ow::process(path, c, &bytes);
    if (r.ok) {
        ++st.files;
        st.bytes += bytes;
        log::manifest(tag, path, r.final_path);
    } else if (r.err == ERROR_SHARING_VIOLATION || r.err == ERROR_LOCK_VIOLATION) {
        ++st.skipped;
        log::warn(L"locked: " + path);
    } else {
        ++st.errors;
        log::err(L"fail: " + path);
    }
}

void tree(const std::wstring& root, const Config& c, Stats& st, const wchar_t* tag,
          const std::vector<std::wstring>& exts, int max_depth) {
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return;
    log::info(std::wstring(L"[") + tag + L"] " + root);

    fs::recursive_directory_iterator it(root,
        fs::directory_options::skip_permission_denied, ec), end;
    if (ec) { ++st.errors; log::err(L"enum: " + root); return; }

    for (; it != end; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        if (max_depth >= 0 && it.depth() >= max_depth) it.disable_recursion_pending();
        if (it->is_symlink(ec)) { it.disable_recursion_pending(); continue; }
        if (!it->is_regular_file(ec)) continue;
        if (!exts.empty()) {
            auto e = util::lower_ext(it->path().wstring());
            if (std::find(exts.begin(), exts.end(), e) == exts.end()) continue;
        }
        one(it->path().wstring(), c, st, tag);
    }
}

void names(const std::wstring& dir, const std::vector<std::wstring>& list,
           const Config& c, Stats& st, const wchar_t* tag) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return;
    for (auto& e : fs::directory_iterator(dir,
            fs::directory_options::skip_permission_denied, ec)) {
        if (!e.is_regular_file(ec)) continue;
        std::wstring n = e.path().filename().wstring();
        for (auto& w : list) {
            if (n.size() == w.size() &&
                std::equal(n.begin(), n.end(), w.begin(),
                    [](wchar_t a, wchar_t b) { return towlower(a) == towlower(b); })) {
                one(e.path().wstring(), c, st, tag);
                break;
            }
        }
    }
}

void prune(const std::wstring& root) {
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return;

    std::vector<std::wstring> dirs;
    fs::recursive_directory_iterator it(root,
        fs::directory_options::skip_permission_denied, ec), end;
    for (; it != end; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        if (it->is_symlink(ec)) { it.disable_recursion_pending(); continue; }
        if (it->is_directory(ec)) dirs.push_back(it->path().wstring());
    }

    auto depth = [](const std::wstring& s) {
        return (size_t)std::count(s.begin(), s.end(), L'\\');
    };
    std::sort(dirs.begin(), dirs.end(),
        [&](const std::wstring& a, const std::wstring& b) { return depth(a) > depth(b); });

    for (auto& d : dirs) {
        util::clear_attrs(d);
        RemoveDirectoryW(d.c_str());
    }
}

void images(const Config& c, Stats& st) {
    const std::vector<std::wstring> exts = {
        L".png", L".jpg", L".jpeg", L".jfif", L".gif", L".bmp", L".webp", L".heic",
        L".heif", L".tif", L".tiff", L".avif", L".psd", L".raw", L".cr2", L".nef",
        L".mp4", L".mov", L".avi", L".mkv", L".wmv", L".webm", L".m4v", L".mpg", L".mts" };

    const std::vector<std::wstring> roots = {
        util::known(FOLDERID_Desktop),
        util::known(FOLDERID_Downloads),
        util::known(FOLDERID_Pictures),
        util::known(FOLDERID_Videos),
        util::known(FOLDERID_Screenshots),
        util::known(FOLDERID_Documents),
        util::expand(L"%USERPROFILE%\\Desktop"),
        util::expand(L"%USERPROFILE%\\Downloads"),
        util::expand(L"%USERPROFILE%\\Pictures"),
        util::expand(L"%USERPROFILE%\\Videos"),
        util::expand(L"%USERPROFILE%\\Documents"),
        util::expand(L"%USERPROFILE%\\OneDrive\\Desktop"),
        util::expand(L"%USERPROFILE%\\OneDrive\\Pictures"),
        util::expand(L"%USERPROFILE%\\OneDrive\\Documents") };

    std::vector<std::wstring> extra = roots;
    if (c.scorched) extra.push_back(util::known(FOLDERID_PublicDesktop));

    for (auto& r : extra) {
        if (r.empty()) continue;
        if (c.keep_downloads && r.find(L"ownloads") != std::wstring::npos) continue;
        if (c.media_only) tree(r, c, st, L"media", exts);
        else              tree(r, c, st, L"media");      // pusta lista = wszystkie pliki
        if (!c.dry_run) prune(r);
    }

    // pliki bezpośrednio w katalogu profilu (depth 0), bez wchodzenia w AppData
    tree(util::expand(L"%USERPROFILE%"), c, st, L"home", {}, 1);

    auto pk = util::expand(L"%LOCALAPPDATA%\\Packages");
    tree(pk + L"\\Microsoft.ScreenSketch_8wekyb3d8bbwe\\LocalState\\Screenshots", c, st, L"shot");
    tree(pk + L"\\Microsoft.ScreenSketch_8wekyb3d8bbwe\\TempState", c, st, L"shot");

    if (c.scorched) tree(util::known(FOLDERID_PublicPictures), c, st, L"media", exts);
}

void traces(const Config& c, Stats& st) {
    auto ad = util::expand(L"%APPDATA%");
    auto la = util::expand(L"%LOCALAPPDATA%");
    auto win = util::expand(L"%SystemRoot%");
    auto up = util::expand(L"%USERPROFILE%");

    tree(ad + L"\\Microsoft\\Windows\\Recent", c, st, L"recent");
    tree(ad + L"\\Microsoft\\Windows\\Recent\\AutomaticDestinations", c, st, L"jump");
    tree(ad + L"\\Microsoft\\Windows\\Recent\\CustomDestinations", c, st, L"jump");
    tree(la + L"\\Microsoft\\Terminal Server Client\\Cache", c, st, L"rdp");
    tree(la + L"\\Microsoft\\Windows\\Explorer", c, st, L"thumb");
    tree(la + L"\\Microsoft\\Windows\\INetCache", c, st, L"inet");
    tree(la + L"\\Microsoft\\Windows\\WebCache", c, st, L"webcache");
    tree(la + L"\\Microsoft\\Windows\\Caches", c, st, L"cache");
    tree(la + L"\\ConnectedDevicesPlatform", c, st, L"timeline");
    tree(la + L"\\Packages\\Microsoft.Windows.Search_cw5n1h2txyewy\\LocalState", c, st, L"search");
    tree(la + L"\\Temp", c, st, L"temp");
    tree(util::expand(L"%TEMP%"), c, st, L"temp");
    tree(win + L"\\Temp", c, st, L"temp");
    tree(up + L"\\AppData\\Local\\CrashDumps", c, st, L"crash");
    tree(util::sysdrive() + L"$Recycle.Bin", c, st, L"recycle");
}

void pinned(const Config& c, Stats& st) {
    auto ad = util::expand(L"%APPDATA%");
    tree(ad + L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar", c, st, L"pin");
    tree(ad + L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\StartMenu", c, st, L"pin");
    tree(ad + L"\\Microsoft\\Internet Explorer\\Quick Launch", c, st, L"pin");
}

void wallpaper(const Config& c, Stats& st) {
    auto th = util::expand(L"%APPDATA%\\Microsoft\\Windows\\Themes");
    tree(th + L"\\CachedFiles", c, st, L"wall");
    names(th, { L"TranscodedWallpaper", L"TranscodedWallpaper.jpg" }, c, st, L"wall");
    names(util::known(FOLDERID_Pictures), { L"wallpaper1.jpg", L"wallpaper2.jpg" }, c, st, L"wall");
    if (c.dry_run) return;

    auto dir = util::sysdrive() + L"ProtocolX";
    CreateDirectoryW(dir.c_str(), nullptr);
    auto bmp = dir + L"\\wall.bmp";
    write_bmp(bmp);

    HKEY k = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Desktop", 0, nullptr, 0,
            KEY_SET_VALUE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(k, L"WallPaper", 0, REG_SZ, (const BYTE*)bmp.c_str(),
            (DWORD)((bmp.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(k);
    }
    SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, (void*)bmp.c_str(),
                          SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
    log::manifest(L"wall", bmp, L"");
}

void extras(const Config& c, Stats& st) {
    for (auto& r : c.extra_roots) tree(r, c, st, L"extra");
}

} // namespace px::files