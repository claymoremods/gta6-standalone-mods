// no_hud.cpp: NoHud.asi 0.2. F4, or My Mods > No HUD in the mod menu (so the controller works too), hides the game's whole interface.
// The game hands its interface to Vodka as a picture of its own that is laid over the scene; the Vodka of branch no-hud leaves it out while
// VODKA_HIDE_HUD=1 stands in the process's environment, and lays it down again by itself on the map, in a pause, a shop and on the wheel.
// Vodka writes VODKA_HIDE_HUD=0 at the start: is the name not there, this Vodka cannot do it, and the switch says so. Nothing in the game is touched.
#include "kerosene_addon.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

static const KeroseneApiV1* g_api;
static KeroItem g_row;
static bool g_hidden, g_down;
static const char* const kName = "VODKA_HIDE_HUD";

static bool able() { char b[8]; return GetEnvironmentVariableA(kName, b, sizeof b) != 0; }
static void write(bool hide) { if (able()) SetEnvironmentVariableA(kName, hide ? "1" : "0"); }

static void set(bool hide) {
    void* c = g_api->context;
    if (hide && !able()) {
        g_hidden = false;
        g_api->item_set_toggle(c, g_row, 0);
        g_api->notify(c, "This Vodka can't hide the HUD");
        g_api->log(c, 1, "VODKA_HIDE_HUD is not there: this Vodka cannot leave the interface out");
        return;
    }
    if (hide == g_hidden) return;
    g_hidden = hide;
    write(hide);
    g_api->item_set_toggle(c, g_row, hide ? 1 : 0);
    if (!hide) g_api->notify(c, "HUD back on");  // hiding says nothing: the point is an empty picture
    g_api->log(c, 0, hide ? "HUD hidden" : "HUD shown");
}

static void KEROSENE_CALL onRow(void*, int32_t on) { set(on != 0); }
static void KEROSENE_CALL onOff(void*, const KeroEventV1*) { set(false); }

static void KEROSENE_CALL onTick(void*, double) {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    { char b[8] = ""; const bool is = GetEnvironmentVariableA(kName, b, sizeof b) && b[0] == '1'; if (is != g_hidden && able()) { g_hidden = is; g_api->item_set_toggle(g_api->context, g_row, is ? 1 : 0); } }  // 0.2: the War Mod writes the same word (Clare, 2026-12-24: "can no hud come on auto matically with it"), so F4 always turns round what she sees
    const bool down = pid == GetCurrentProcessId() && (GetAsyncKeyState(VK_F4) & 0x8000) && !(GetAsyncKeyState(VK_MENU) & 0x8000);  // not Alt+F4
    if (down && !g_down) set(!g_hidden);
    g_down = down;
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.no-hud");
    snprintf(out->name, sizeof out->name, "No HUD");
    snprintf(out->version, sizeof out->version, "0.2");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    g_hidden = false;
    g_down = true;  // F4 held while loading does not count
    write(false);
    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "No HUD");
    g_row = api->add_toggle(c, page, "Hide the HUD", "The game's whole interface: map, tips, prompts, sight, subtitles, phone. Also on F4. Pause, map, shops and the weapon wheel still show.", 0, onRow, nullptr);
    api->item_set_saved(c, g_row, 0);  // every start with the HUD on
    api->register_tick(c, onTick, nullptr);
    api->subscribe(c, KEROSENE_EVENT_EFFECTS_OFF, onOff, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { write(false); g_hidden = false; }
}
