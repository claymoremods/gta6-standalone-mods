// AllWeapons.asi (0.3) — Native weapon-wheel all-weapons mod.
// Original open-source ViceHook + ModMenu (Kerosene ABI) add-on. Contains no game files.
// Reads weapon hashes & names from mods\AllWeapons\weapons.txt (falls back to mods\ModMenu\weapons.txt).
#define NOMINMAX
#include "kerosene_addon.h"
#include "nativecaller.h"
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace ids {
constexpr uint64_t PLAYER = 0x6471F11FF69D8A77ull;
constexpr uint64_t EXISTS = 0xD1F0E9882BD42914ull;
constexpr uint64_t IS_DEAD = 0x18AFB44582A4E077ull;
constexpr uint64_t IS_WEAPON_VALID = 0xA30CCB4C6C838EE9ull;
constexpr uint64_t IS_CARRYING = 0x2BD74AAD0D65E791ull;
constexpr uint64_t FADED_IN = 0x0430B50DC8065BD9ull;
}

constexpr uint32_t kGameBuild = 1794606036u;
constexpr uintptr_t kSlotCheckRva = 0x08F77FFu;  // test r15, r15 -> jmp 0x08F784C (cleanup & return full requested count)
constexpr uint8_t kSlotOrig[3] = {0x4D, 0x85, 0xFF};
constexpr uint8_t kSlotPatch[3] = {0xEB, 0x4B, 0x90};

static bool g_patchOn = false;
static bool g_bypassWanted = true;

static bool writeBytes(uintptr_t addr, const uint8_t* bytes, size_t n) {
    DWORD oldProt = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(addr), n, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    std::memcpy(reinterpret_cast<void*>(addr), bytes, n);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), n);
    DWORD unused = 0;
    VirtualProtect(reinterpret_cast<void*>(addr), n, oldProt, &unused);
    return true;
}

static bool setSlotBypass(bool enable) {
    if (enable == g_patchOn) return true;
    if (getGameVersion() != kGameBuild) return false;
    const uintptr_t base = reinterpret_cast<uintptr_t>(getGameBase());
    if (!base) return false;
    const uintptr_t addr = base + kSlotCheckRva;
    const uint8_t* expect = enable ? kSlotOrig : kSlotPatch;
    const uint8_t* target = enable ? kSlotPatch : kSlotOrig;
    __try {
        if (std::memcmp(reinterpret_cast<const void*>(addr), expect, 3) != 0) return false;
        if (!writeBytes(addr, target, 3)) return false;
        g_patchOn = enable;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static const KeroseneApiV1* g_api = nullptr;
static HMODULE g_self = nullptr;
static KeroItem g_keepRow{};
static bool g_keepAll = true;
static bool g_giveNow = false;
static bool g_keepSig = true;
static bool g_giveSigNow = false;
static std::vector<uint32_t> g_weapons;
static std::vector<uint32_t> g_signatures;
static size_t g_cursor = 0;
static size_t g_sigCursor = 0;
static double g_now = 0.0;
static double g_nextSweep = 2.0;
static std::wstring g_modsDir;
static int g_givenCount = 0;

static void logf(const char* f, ...) {
    if (!g_api) return;
    char s[300];
    va_list a;
    va_start(a, f);
    vsnprintf(s, sizeof s, f, a);
    va_end(a);
    g_api->log(g_api->context, 0, s);
}

static bool yes(uint64_t id) { return (vh::invoke<uint64_t>(id) & 0xFF) != 0; }
static bool yes(uint64_t id, const Entity& e) { return (vh::invoke<uint64_t>(id, e) & 0xFF) != 0; }
static bool exists(const Entity& e) { return e.valid() && yes(ids::EXISTS, e); }

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

static std::vector<uint32_t> loadWeaponList(const std::wstring& path) {
    std::vector<uint32_t> out;
    std::ifstream in(path);
    if (!in) return out;
    std::string line;
    while (std::getline(in, line)) {
        const std::string t = trim(line);
        if (t.empty() || t[0] == '#' || t[0] == ';') continue;
        const size_t bar = t.find('|');
        const std::string htok = trim(t.substr(0, bar));
        char* end = nullptr;
        const unsigned long val = std::strtoul(htok.c_str(), &end, 16);
        if (!end || end == htok.c_str() || val == 0) continue;
        const uint32_t h = static_cast<uint32_t>(val);
        if (std::find(out.begin(), out.end(), h) == out.end()) out.push_back(h);
    }
    return out;
}

static void reloadList() {
    g_weapons = loadWeaponList(g_modsDir + L"\\AllWeapons\\weapons.txt");
    if (g_weapons.empty()) {
        g_weapons = loadWeaponList(g_modsDir + L"\\ModMenu\\weapons.txt");
        if (!g_weapons.empty()) logf("[AllWeapons] loaded %u hashes from ModMenu\\weapons.txt", uint32_t(g_weapons.size()));
    } else {
        logf("[AllWeapons] loaded %u hashes from AllWeapons\\weapons.txt", uint32_t(g_weapons.size()));
    }
    g_signatures = loadWeaponList(g_modsDir + L"\\AllWeapons\\signatures.txt");
    const auto special = loadWeaponList(g_modsDir + L"\\ModMenu\\weapons_special.txt");
    for (uint32_t h : special) {
        if (std::find(g_signatures.begin(), g_signatures.end(), h) == g_signatures.end()) g_signatures.push_back(h);
        if (std::find(g_weapons.begin(), g_weapons.end(), h) == g_weapons.end()) g_weapons.push_back(h);
    }
    logf("[AllWeapons] signature tier: %u entries", uint32_t(g_signatures.size()));
    g_cursor = 0;
    g_sigCursor = 0;
}

static void KEROSENE_CALL onBypass(void*, int32_t v) {
    g_bypassWanted = (v != 0);
    const bool ok = setSlotBypass(g_bypassWanted);
    logf("[AllWeapons] slot-limit bypass %s (%s)", g_bypassWanted ? "ON" : "OFF", ok ? "applied" : "skipped");
}

static void KEROSENE_CALL onKeep(void*, int32_t v) {
    g_keepAll = (v != 0);
    if (g_keepAll) { g_cursor = 0; g_nextSweep = g_now; }
    logf("[AllWeapons] keep all weapons: %s", g_keepAll ? "ON" : "OFF");
}

static void KEROSENE_CALL onKeepSig(void*, int32_t v) {
    g_keepSig = (v != 0);
    if (g_keepSig) { g_sigCursor = 0; g_nextSweep = g_now; }
    logf("[AllWeapons] keep signature weapons: %s", g_keepSig ? "ON" : "OFF");
}

static void KEROSENE_CALL onGiveSig(void*) {
    if (g_signatures.empty()) reloadList();
    g_giveSigNow = true;
    g_sigCursor = 0;
    g_nextSweep = g_now;
    logf("[AllWeapons] giving signature weapons (%u entries)", uint32_t(g_signatures.size()));
}

static void KEROSENE_CALL onGiveAll(void*) {
    if (g_weapons.empty()) reloadList();
    g_giveNow = true;
    g_cursor = 0;
    g_nextSweep = g_now;
    logf("[AllWeapons] giving all valid weapons (%u entries)", uint32_t(g_weapons.size()));
}

static void KEROSENE_CALL onReload(void*) {
    reloadList();
    if (g_api) g_api->notify(g_api->context, "All Weapons list reloaded");
}

static void KEROSENE_CALL onTick(void*, double dt) {
    if (!g_api || !KEROSENE_API_HAS(g_api, give_weapon)) return;
    g_now += std::clamp(dt, 0.0, 0.25);
    if (!g_keepAll && !g_giveNow && !g_keepSig && !g_giveSigNow) return;

    const Entity me = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(me) || yes(ids::IS_DEAD, me) || !yes(ids::FADED_IN)) return;

    // Rate-limit: check up to 4 weapons per tick so frames never stall
    if (g_cursor == 0 && g_sigCursor == 0 && g_now < g_nextSweep && !g_giveNow && !g_giveSigNow) return;
    int checked = 0;
    if ((g_keepSig || g_giveSigNow) && !g_signatures.empty()) {
        while (g_sigCursor < g_signatures.size() && checked < 4) {
            const uint32_t h = g_signatures[g_sigCursor++];
            ++checked;
            if ((vh::invoke<uint64_t>(ids::IS_WEAPON_VALID, h) & 0xFF) == 0) continue;
            if ((vh::invoke<uint64_t>(ids::IS_CARRYING, me, h) & 0xFF) != 0) continue;
            if (g_api->give_weapon(g_api->context, h) == KEROSENE_OK) ++g_givenCount;
        }
        if (g_sigCursor >= g_signatures.size()) {
            if (g_giveSigNow) { logf("[AllWeapons] signature sweep complete (%d given)", g_givenCount); g_giveSigNow = false; }
            g_sigCursor = 0;
        }
    }
    if ((g_keepAll || g_giveNow) && !g_weapons.empty()) {
        while (g_cursor < g_weapons.size() && checked < 4) {
            const uint32_t h = g_weapons[g_cursor++];
            ++checked;
            if ((vh::invoke<uint64_t>(ids::IS_WEAPON_VALID, h) & 0xFF) == 0) continue;
            if ((vh::invoke<uint64_t>(ids::IS_CARRYING, me, h) & 0xFF) != 0) continue;
            if (g_api->give_weapon(g_api->context, h) == KEROSENE_OK) ++g_givenCount;
        }
        if (g_cursor >= g_weapons.size()) {
            if (g_giveNow) {
                logf("[AllWeapons] sweep complete (%d given this session)", g_givenCount);
                g_giveNow = false;
            }
            g_cursor = 0;
            g_nextSweep = g_now + 3.0;
        }
    } else if (g_sigCursor == 0) {
        g_nextSweep = g_now + 3.0;
    }
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.all-weapons");
    snprintf(out->name, sizeof out->name, "All Weapons Wheel");
    snprintf(out->version, sizeof out->version, "0.3");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    wchar_t path[1024]{};
    GetModuleFileNameW(g_self, path, 1024);
    g_modsDir = std::wstring(path);
    const auto slash = g_modsDir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) g_modsDir = g_modsDir.substr(0, slash);

    reloadList();
    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "All Weapons");
    const KeroItem bRow = api->add_toggle(c, page, "Bypass Slot Limit", "Lifts the inventory slot-capacity gate so extra weapons stay in the wheel.", 1, onBypass, nullptr);
    api->item_set_saved(c, bRow, 1);
    g_keepRow = api->add_toggle(c, page, "Keep All Weapons", "Periodically re-gives missing valid weapons and melees from your weapon list.", 1, onKeep, nullptr);
    api->item_set_saved(c, g_keepRow, 1);
    const KeroItem sRow = api->add_toggle(c, page, "Keep Signature Weapons", "Keeps custom/signature weapons from signatures.txt and weapons_special.txt.", 1, onKeepSig, nullptr);
    api->item_set_saved(c, sRow, 1);
    api->add_action(c, page, "Give Signature Weapons Now", "", onGiveSig, nullptr);
    api->add_action(c, page, "Give All Weapons Now", "", onGiveAll, nullptr);
    api->add_action(c, page, "Reload Weapon List", "", onReload, nullptr);
    if (g_bypassWanted) {
        const bool ok = setSlotBypass(true);
        logf("[AllWeapons] startup slot-limit bypass: %s", ok ? "applied" : "skipped (bytes/build mismatch)");
    }
    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { g_keepAll = false; g_giveNow = false; g_keepSig = false; g_giveSigNow = false; setSlotBypass(false); }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_self = h; DisableThreadLibraryCalls(h); }
    return TRUE;
}
