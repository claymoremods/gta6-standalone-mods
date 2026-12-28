// StreetRace.asi (0.1) — Community standalone street race mod (solo time trials + shareable tracks + UDP lobby).
// Original open-source ViceHook + ModMenu (Kerosene ABI) add-on. Contains no game files.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "kerosene_addon.h"
#include "nativecaller.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

namespace ids {
constexpr uint64_t PLAYER = 0x6471F11FF69D8A77ull;
constexpr uint64_t EXISTS = 0xD1F0E9882BD42914ull;
constexpr uint64_t WHERE = 0x64E27BA58B6597BBull;
}

struct CP { float x, y, z; };

enum RaceState { Idle, Countdown, Racing, Finished };

static const KeroseneApiV1* g_api = nullptr;
static HMODULE g_self = nullptr;
static std::wstring g_dir;
static std::vector<CP> g_cps;
static int g_cpIdx = 0;
static int g_lap = 1;
static int g_laps = 3;
static RaceState g_state = Idle;
static double g_now = 0.0;
static double g_countdownEnd = 0.0;
static double g_raceStart = 0.0;
static double g_finishTime = 0.0;
static double g_bestTime = 0.0;
static float g_cpRadius = 12.0f;

// Minimal non-blocking UDP lobby (host/join race start + finish broadcasts)
static SOCKET g_sock = INVALID_SOCKET;
static bool g_wsaInit = false;
static bool g_hosting = false;
static bool g_joined = false;
static int g_port = 29450;
static sockaddr_in g_hostAddr{};
static std::vector<sockaddr_in> g_peers;
static std::vector<std::string> g_results;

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

static void closeNet() {
    if (g_sock != INVALID_SOCKET) { closesocket(g_sock); g_sock = INVALID_SOCKET; }
    g_hosting = false;
    g_joined = false;
    g_peers.clear();
}

static void initWsa() {
    if (g_wsaInit) return;
    WSADATA w{};
    if (WSAStartup(MAKEWORD(2, 2), &w) == 0) g_wsaInit = true;
}

static bool openUdp(int bindPort) {
    initWsa();
    if (!g_wsaInit) return false;
    closeNet();
    g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_sock == INVALID_SOCKET) return false;
    u_long nb = 1;
    ioctlsocket(g_sock, FIONBIO, &nb);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<u_short>(bindPort));
    if (bind(g_sock, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == SOCKET_ERROR) {
        closeNet();
        return false;
    }
    return true;
}

static void sendPacket(const sockaddr_in& to, const char* msg) {
    if (g_sock == INVALID_SOCKET) return;
    sendto(g_sock, msg, int(std::strlen(msg)), 0, reinterpret_cast<const sockaddr*>(&to), sizeof to);
}

static void broadcast(const char* msg) {
    if (g_hosting) {
        for (const auto& p : g_peers) sendPacket(p, msg);
    } else if (g_joined) {
        sendPacket(g_hostAddr, msg);
    }
}

static bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

static void startLocalCountdown() {
    if (g_cps.size() < 2) {
        if (g_api) g_api->notify(g_api->context, "Add at least 2 checkpoints first");
        return;
    }
    g_cpIdx = 0;
    g_lap = 1;
    g_finishTime = 0.0;
    g_results.clear();
    g_state = Countdown;
    g_countdownEnd = g_now + 3.0;
}

static void pollNet() {
    if (g_sock == INVALID_SOCKET) return;
    char buf[256]{};
    sockaddr_in from{};
    int flen = sizeof from;
    while (true) {
        const int r = recvfrom(g_sock, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr*>(&from), &flen);
        if (r <= 0) break;
        buf[r] = 0;
        if (g_hosting && std::strncmp(buf, "JOIN", 4) == 0) {
            if (!std::any_of(g_peers.begin(), g_peers.end(), [&](const sockaddr_in& p) { return sameAddr(p, from); })) {
                g_peers.push_back(from);
                logf("[StreetRace] peer joined (%u total)", uint32_t(g_peers.size()));
            }
            sendPacket(from, "OK");
        } else if (std::strncmp(buf, "START", 5) == 0) {
            startLocalCountdown();
        } else if (std::strncmp(buf, "FIN ", 4) == 0) {
            g_results.emplace_back(buf + 4);
            if (g_hosting) broadcast(buf);
        }
    }
}

static void loadTrack(const std::wstring& path) {
    g_cps.clear();
    std::ifstream in(path);
    if (!in) { logf("[StreetRace] no track file found"); return; }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        CP c{};
        if (ss >> c.x >> c.y >> c.z) g_cps.push_back(c);
    }
    logf("[StreetRace] loaded %u checkpoints", uint32_t(g_cps.size()));
}

static void saveTrack(const std::wstring& path) {
    CreateDirectoryW(g_dir.c_str(), nullptr);
    const std::wstring tdir = g_dir + L"\\tracks";
    CreateDirectoryW(tdir.c_str(), nullptr);
    std::ofstream out(path);
    if (!out) return;
    out << "# StreetRace track: x y z per line\n";
    for (const auto& c : g_cps) out << c.x << " " << c.y << " " << c.z << "\n";
    logf("[StreetRace] saved %u checkpoints", uint32_t(g_cps.size()));
}

static void KEROSENE_CALL onDropCp(void*) {
    const Entity me = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(me)) return;
    const Vector3 p = vh::invoke<Vector3>(ids::WHERE, me, FALSE);
    g_cps.push_back({p.x, p.y, p.z});
    logf("[StreetRace] checkpoint %u at %.1f %.1f %.1f", uint32_t(g_cps.size()), p.x, p.y, p.z);
    if (g_api) g_api->notify(g_api->context, "Checkpoint added");
}
static void KEROSENE_CALL onSaveTrack(void*) { saveTrack(g_dir + L"\\tracks\\default.txt"); if (g_api) g_api->notify(g_api->context, "Track saved"); }
static void KEROSENE_CALL onLoadTrack(void*) { loadTrack(g_dir + L"\\tracks\\default.txt"); if (g_api) g_api->notify(g_api->context, "Track loaded"); }
static void KEROSENE_CALL onClear(void*) { g_cps.clear(); g_state = Idle; g_results.clear(); }
static void KEROSENE_CALL onStart(void*) {
    startLocalCountdown();
    if (g_hosting) broadcast("START");
}
static void KEROSENE_CALL onStop(void*) { g_state = Idle; }
static void KEROSENE_CALL onHost(void*) {
    if (openUdp(g_port)) { g_hosting = true; logf("[StreetRace] hosting UDP on port %d", g_port); if (g_api) g_api->notify(g_api->context, "Hosting race lobby"); }
    else if (g_api) g_api->notify(g_api->context, "Failed to bind UDP port");
}
static void KEROSENE_CALL onJoin(void*) {
    // Reads host IP from mods\StreetRace\host.txt (e.g. 127.0.0.1)
    std::string ip = "127.0.0.1";
    std::ifstream in(g_dir + L"\\host.txt");
    if (in) std::getline(in, ip);
    if (!openUdp(0)) { if (g_api) g_api->notify(g_api->context, "UDP socket failed"); return; }
    g_hostAddr = {};
    g_hostAddr.sin_family = AF_INET;
    g_hostAddr.sin_port = htons(static_cast<u_short>(g_port));
    inet_pton(AF_INET, ip.c_str(), &g_hostAddr.sin_addr);
    g_joined = true;
    sendPacket(g_hostAddr, "JOIN");
    logf("[StreetRace] joining %s:%d", ip.c_str(), g_port);
}
static void KEROSENE_CALL onLaps(void*, int32_t v) { g_laps = std::clamp<int>(v + 1, 1, 10); }

static void drawHud(const Vector3& p) {
    char buf[128]{};
    if (g_state == Countdown) {
        const int left = std::max(1, int(std::ceil(g_countdownEnd - g_now)));
        snprintf(buf, sizeof buf, "%d", left);
        drawText(buf, 0.50f, 0.38f, 0.065f, 0x73EBFFFFu, 1);
    } else if (g_state == Racing && g_cpIdx < int(g_cps.size())) {
        const auto& c = g_cps[g_cpIdx];
        const float dist = std::hypot(c.x - p.x, c.y - p.y);
        const double t = g_now - g_raceStart;
        snprintf(buf, sizeof buf, "LAP %d/%d   CP %d/%d   %.0fM   %.2FS", g_lap, g_laps, g_cpIdx + 1, int(g_cps.size()), dist, t);
        drawRect(0.32f, 0.025f, 0.36f, 0.036f, 0x0D121AD0u);
        drawRect(0.32f, 0.025f, 0.36f, 0.002f, 0x59D9FFB0u);
        drawText(buf, 0.50f, 0.033f, 0.015f, 0xEBFAFFFFu, 1);
    } else if (g_state == Finished) {
        snprintf(buf, sizeof buf, "FINISH  %.2FS%s", g_finishTime, (g_bestTime > 0 && g_finishTime <= g_bestTime) ? "  BEST" : "");
        drawRect(0.38f, 0.030f, 0.24f, 0.042f, 0x0D121AD8u);
        drawRect(0.38f, 0.030f, 0.24f, 0.002f, 0x59D9FFCCu);
        drawText(buf, 0.50f, 0.040f, 0.018f, 0x73EBFFFFu, 1);
    }
}

static void KEROSENE_CALL onTick(void*, double dt) {
    g_now += std::clamp(dt, 0.0, 0.25);
    pollNet();
    if (g_state == Idle) return;

    const Entity me = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(me)) return;
    const Vector3 p = vh::invoke<Vector3>(ids::WHERE, me, FALSE);

    if (g_state == Countdown && g_now >= g_countdownEnd) {
        g_state = Racing;
        g_raceStart = g_now;
    } else if (g_state == Racing && g_cpIdx < int(g_cps.size())) {
        const auto& c = g_cps[g_cpIdx];
        if (std::hypot(c.x - p.x, c.y - p.y) <= g_cpRadius) {
            ++g_cpIdx;
            if (g_cpIdx >= int(g_cps.size())) {
                if (g_lap < g_laps) {
                    ++g_lap;
                    g_cpIdx = 0;
                } else {
                    g_finishTime = g_now - g_raceStart;
                    if (g_bestTime == 0.0 || g_finishTime < g_bestTime) g_bestTime = g_finishTime;
                    g_state = Finished;
                    char msg[64]{};
                    snprintf(msg, sizeof msg, "FIN %.2f", g_finishTime);
                    broadcast(msg);
                    logf("[StreetRace] finished in %.2f s", g_finishTime);
                }
            }
        }
    }
    drawHud(p);
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.street-race");
    snprintf(out->name, sizeof out->name, "Street Race");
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
    if (slash != std::wstring::npos) g_dir = g_dir.substr(0, slash) + L"\\StreetRace";
    loadTrack(g_dir + L"\\tracks\\default.txt");

    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "Street Race");
    static const char* const laps[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
    api->add_list(c, page, "Laps", "", laps, 10, 2, onLaps, nullptr);
    api->add_action(c, page, "Start Race", "", onStart, nullptr);
    api->add_action(c, page, "Stop Race", "", onStop, nullptr);
    api->add_action(c, page, "Drop Checkpoint", "", onDropCp, nullptr);
    api->add_action(c, page, "Save Track", "", onSaveTrack, nullptr);
    api->add_action(c, page, "Load Track", "", onLoadTrack, nullptr);
    api->add_action(c, page, "Clear Checkpoints", "", onClear, nullptr);
    api->add_action(c, page, "Host UDP Lobby", "", onHost, nullptr);
    api->add_action(c, page, "Join UDP Lobby", "", onJoin, nullptr);
    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { closeNet(); if (g_wsaInit) { WSACleanup(); g_wsaInit = false; } }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_self = h; DisableThreadLibraryCalls(h); }
    return TRUE;
}
