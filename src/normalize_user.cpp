#include "px.hpp"
using namespace px;
#include <lm.h>

namespace {

std::wstring current_user() {
    wchar_t b[256]{};
    DWORD n = 256;
    GetUserNameW(b, &n);
    return b;
}

bool usable(DWORD flags) {
    return !(flags & (UF_INTERDOMAIN_TRUST_ACCOUNT | UF_WORKSTATION_TRUST_ACCOUNT |
                      UF_SERVER_TRUST_ACCOUNT));
}

struct Target { std::wstring name, sid, profile; };

void collect(const Config& c, std::vector<Target>& out, Stats& st) {
    if (c.users_given) {
        for (auto& u : c.users) {
            Target t;
            t.name = u;
            t.sid = util::sid_of(u);
            out.push_back(t);
        }
        return;
    }
    USER_INFO_1* buf = nullptr;
    DWORD read = 0, total = 0, resume = 0;
    do {
        DWORD rc = NetUserEnum(nullptr, 1, FILTER_NORMAL_ACCOUNT, (LPBYTE*)&buf,
                               MAX_PREFERRED_LENGTH, &read, &total, &resume);
        if (rc != NERR_Success && rc != ERROR_MORE_DATA) break;
        for (DWORD i = 0; i < read; ++i) {
            if (!usable(buf[i].usri1_flags)) continue;
            Target t;
            t.name = buf[i].usri1_name;
            t.sid = util::sid_of(t.name);
            if (t.sid.empty()) { ++st.errors; continue; }
            out.push_back(t);
        }
        NetApiBufferFree(buf);
        buf = nullptr;
    } while (resume != 0);
}

void rename_profile(Target& t, const Config& c, Stats& st) {
    const std::wstring base =
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList\\" + t.sid;
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, base.c_str(), 0,
            KEY_READ | KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;

    wchar_t old[MAX_PATH * 2]{};
    DWORD sz = sizeof(old);
    if (RegQueryValueExW(k, L"ProfileImagePath", nullptr, nullptr, (BYTE*)old, &sz)
        != ERROR_SUCCESS) {
        RegCloseKey(k);
        return;
    }
    t.profile = old;

    std::wstring parent = util::parent(t.profile);
    std::wstring leaf = L"px_" + ow::hex(6);
    std::wstring fresh = util::join(parent, leaf);
    if (util::exists(fresh)) fresh = util::join(parent, L"px_" + ow::hex(10));

    if (!c.dry_run) {
        util::clear_attrs(t.profile);
        if (MoveFileExW(t.profile.c_str(), fresh.c_str(), MOVEFILE_COPY_ALLOWED)) {
            RegSetValueExW(k, L"ProfileImagePath", 0, REG_EXPAND_SZ, (const BYTE*)fresh.c_str(),
                (DWORD)((fresh.size() + 1) * sizeof(wchar_t)));
            log::manifest(L"profile-dir", t.profile, fresh);
            t.profile = fresh;
        } else {
            log::warn(L"profile dir locked, kept: " + t.profile);
            ++st.skipped;
        }
    }
    RegCloseKey(k);
}

void one(Target& t, const Config& c, Stats& st) {
    if (t.name.empty()) { ++st.errors; return; }

    rename_profile(t, c, st);

    std::wstring fresh = L"px_" + ow::hex(5);
    if (c.dry_run) {
        log::manifest(L"user-name", t.name, fresh);
        ++st.users;
        return;
    }

    USER_INFO_0 i0{};
    i0.usri0_name = fresh.data();
    if (NetUserSetInfo(nullptr, t.name.c_str(), 0, (LPBYTE)&i0, nullptr) != NERR_Success) {
        ++st.errors;
        log::err(L"rename failed: " + t.name);
        return;
    }
    log::manifest(L"user-name", t.name, fresh);
    t.name = fresh;

    USER_INFO_1011 full{};
    std::wstring fn = L"User " + ow::hex(4);
    full.usri1011_full_name = fn.data();
    NetUserSetInfo(nullptr, t.name.c_str(), 1011, (LPBYTE)&full, nullptr);

    // poziom 1010 to pojedynczy LPWSTR; nazwa pola różni się między toolchainami,
    // więc podajemy wskaźnik bezpośrednio - układ struktury jest identyczny
    std::wstring cm = L"protocol x";
    LPWSTR cmp = cm.data();
    NetUserSetInfo(nullptr, t.name.c_str(), 1010, (LPBYTE)&cmp, nullptr);

    // password removed: empty string, not NULL
    std::wstring empty;
    USER_INFO_1003 pw{};
    pw.usri1003_password = empty.data();
    if (NetUserSetInfo(nullptr, t.name.c_str(), 1003, (LPBYTE)&pw, nullptr) == NERR_Success) {
        log::manifest(L"user-nopass", t.name, L"");
    } else {
        ++st.errors;
        log::err(L"password removal failed: " + t.name);
    }
    ++st.users;
}

} // namespace

namespace px::users {

void all(const Config& c, Stats& st) {
    std::vector<Target> list;
    collect(c, list, st);
    log::info(L"[users] " + std::to_wstring(list.size()) + L" account(s) targeted");

    const std::wstring me = current_user();
    std::wstring me_new;
    for (auto& t : list) {
        bool self = (t.name == me);
        one(t, c, st);
        if (self) me_new = t.name;
    }

    if (c.dry_run || me_new.empty()) return;

    const std::wstring win = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Winlogon";
    wchar_t comp[MAX_COMPUTERNAME_LENGTH + 1]{};
    DWORD cl = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(comp, &cl);

    auto set = [&](const wchar_t* n, const std::wstring& v) {
        HKEY k = nullptr;
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, win.c_str(), 0, nullptr, 0, KEY_SET_VALUE,
                nullptr, &k, nullptr) == ERROR_SUCCESS) {
            RegSetValueExW(k, n, 0, REG_SZ, (const BYTE*)v.c_str(),
                (DWORD)((v.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(k);
        }
    };
    set(L"AutoAdminLogon", L"1");
    set(L"DefaultUserName", me_new);
    set(L"DefaultPassword", L"");
    set(L"DefaultDomainName", comp);
    if (!c.dry_run) RegDeleteValueW(HKEY_LOCAL_MACHINE, L"AutoLogonSID");
}

} // namespace px::users