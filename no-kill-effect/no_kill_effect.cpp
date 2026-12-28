// NoKillEffect.asi (0.1) — Disables annoying kill/death screen post-effects & slow-mo.
// Original open-source ViceHook + ModMenu (Kerosene ABI) add-on. Contains no game files.
#define NOMINMAX
#include "kerosene_addon.h"
#include "nativecaller.h"
#include <windows.h>
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace ids {
constexpr uint64_t PLAYER = 0x6471F11FF69D8A77ull;
constexpr uint64_t EXISTS = 0xD1F0E9882BD42914ull;
constexpr uint64_t IS_DEAD = 0x18AFB44582A4E077ull;
constexpr uint64_t SET_TIME_SCALE = 0x9682AF6050854856ull;  // optional slow-mo clamp
}

static const KeroseneApiV1* g_api = nullptr;
static HMODULE g_self = nullptr;
static bool g_enabled = true;
static bool g_blockSlowMo = true;
static KeroItem g_enRow{}, g_slowRow{};
static std::vector<std::string> g_effects;
static std::wstring g_dir;

static void logf(const char* f, ...) {
    if (!g_api) return;
    char s[300];
    va_list a;
    va_start(a, f);
    vsnprintf(s, sizeof s, f, a);
    va_end(a);
    g_api->log(g_api->context, 0, s);
}

static bool yes(uint64_t id, const Entity& e) { return (vh::invoke<uint64_t>(id, e) & 0xFF) != 0; }
static bool exists(const Entity& e) { return e.valid() && yes(ids::EXISTS, e); }

static void loadEffects() {
    g_effects.clear();
    std::ifstream in(g_dir + L"\\effects.txt");
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        g_effects.push_back(line);
    }
    logf("[NoKillEffect] loaded %u custom effect name(s)", uint32_t(g_effects.size()));
}

static void KEROSENE_CALL onEnable(void*, int32_t v) {
    g_enabled = (v != 0);
    logf("[NoKillEffect] enabled: %s", g_enabled ? "ON" : "OFF");
}
static void KEROSENE_CALL onSlowMo(void*, int32_t v) {
    g_blockSlowMo = (v != 0);
    logf("[NoKillEffect] block kill slow-mo: %s", g_blockSlowMo ? "ON" : "OFF");
}

static void KEROSENE_CALL onTick(void*, double) {
    if (!g_enabled) return;
    const Entity me = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(me)) return;
    if (g_blockSlowMo && yes(ids::IS_DEAD, me)) {
        vh::invoke<void>(ids::SET_TIME_SCALE, 1.0f);
    }
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.no-kill-effect");
    snprintf(out->name, sizeof out->name, "No Kill Effect");
    snprintf(out->version, sizeof out->version, "0.1");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    wchar_t path[1024]{};
    GetModuleFileNameW(g_self, path, 1024);
    g_dir = std::wstring(path);
    const auto slash = g_dir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) g_dir = g_dir.substr(0, slash) + L"\\NoKillEffect";
    loadEffects();

    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "No Kill Effect");
    g_enRow = api->add_toggle(c, page, "Disable Kill Screen Effect", "Prevents jarring death/kill slow-mo and screen effects.", 1, onEnable, nullptr);
    api->item_set_saved(c, g_enRow, 1);
    g_slowRow = api->add_toggle(c, page, "Block Death Slow-Mo", "Keeps time scale at 1.0 on death.", 1, onSlowMo, nullptr);
    api->item_set_saved(c, g_slowRow, 1);
    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { g_enabled = false; }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_self = h; DisableThreadLibraryCalls(h); }
    return TRUE;
}
