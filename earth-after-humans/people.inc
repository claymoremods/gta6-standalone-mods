// people.inc (0.10): one person at a time, then orders. Clare, 2026-12-26: "add people into the matches and control every single one", "One at a time".
// She places one where she looks; he is ours (on g_mine, so the empty world spares him) and hears nothing of the game's own events. Orders go to the chosen one: the last placed, or the one she picks.
namespace who {
constexpr uint64_t CAM_AT = 0x13D4BE90ACAD1FDAull, CAM_ROT = 0x7A22D9359FD97A42ull, LINE = 0x5CE1AA79C886F927ull, LINE_HIT = 0xAEF704E212175383ull,  // Occupied's, tried in the game
                   REQUEST_MODEL = 0x9DB903CF05D701C5ull, LOADED = 0x622A2E49ED7C4747ull, RELEASE_MODEL = 0xD742B065B5269106ull, BLOCK_EVENTS = 0x9268240B607556B2ull, SET_SIDE = 0x7D62226D37F58B53ull,
                   PUT_IN_HAND = 0xAB6883F352096D4Dull, VISIBLE = 0x37B27ED0E86B4B03ull, GO_TO = 0x3024E436E22BA061ull, FIGHT = 0xF8453B7B0E991B7Bull, STAND = 0x126CE6A66E641EC1ull /* TASK_STAND_STILL: person, ms; only read in the code */;
constexpr uint64_t kModel = 0x87FE8B4EE0272D71ull;  // canada_soldier
constexpr uint32_t kGun = 0xFB105D24u;              // the C7A2
constexpr size_t kMost = 20;
enum Order { Stay, Follow, Go, Attack };
struct Man { Entity e, foe; int order; Vector3 to; double next; int number; };
static std::vector<Man> g_men;
static int g_chosen = -1, g_count;
static bool g_busy;

static void tell(const char* t) { g_api->notify(g_api->context, t); }
static void list() { g_mine.clear(); for (const Man& m : g_men) g_mine.push_back(m.e); }  // what clear() spares
static void prune() {  // whoever is gone is forgotten
    for (size_t i = g_men.size(); i-- > 0;) if (!exists(g_men[i].e)) { g_men.erase(g_men.begin() + i); if (g_chosen == int(i)) g_chosen = -1; else if (g_chosen > int(i)) --g_chosen; }
    if (g_chosen < 0) g_chosen = int(g_men.size()) - 1;
    list();
}
struct Look { Vector3 from, dir; };
static Look look() {
    const Vector3 from = vh::invoke<Vector3>(CAM_AT), rot = vh::invoke<Vector3>(CAM_ROT, 2);  // radians
    return {from, {-std::sin(rot.z) * std::cos(rot.x), std::cos(rot.z) * std::cos(rot.x), std::sin(rot.x), 0.f}};
}
static bool spot(const Entity& her, Vector3& out) {  // where the middle of her screen meets the world
    const Look l = look();
    const Vector3 to{l.from.x + l.dir.x * 200.f, l.from.y + l.dir.y * 200.f, l.from.z + l.dir.z * 200.f, 0.f};
    const int h = vh::invoke<int>(LINE, l.from, to, -1, her, 7);
    alignas(16) uint64_t hit[2] = {}, end[2] = {}, normal[2] = {}, what[2] = {};
    const uint32_t state = vh::invoke<uint32_t>(LINE_HIT, h, reinterpret_cast<uint64_t>(hit), reinterpret_cast<uint64_t>(end), reinterpret_cast<uint64_t>(normal), reinterpret_cast<uint64_t>(what), FALSE);
    if (state != 2 || !(hit[0] & 0xFF)) return false;
    memcpy(&out, end, sizeof out);
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}
// how far off the middle of her screen somebody is: 1 is dead centre; within 6 degrees counts
static float centred(const Look& l, const Entity& e) {
    const Vector3 q = vh::invoke<Vector3>(ids::WHERE, e, FALSE);
    const float x = q.x - l.from.x, y = q.y - l.from.y, z = q.z - l.from.z, n = std::sqrt(x * x + y * y + z * z);
    return n > 0.1f ? (x * l.dir.x + y * l.dir.y + z * l.dir.z) / n : -1.f;
}
constexpr float kNear = 0.9945f;

static void give_order(Man& m) {
    if (m.order == Stay) vh::invoke<void>(STAND, m.e, 600000);
    else if (m.order == Go) vh::invoke<void>(GO_TO, m.e, m.to, 2.f, Entity{}, FALSE, 0u, -1.f, 9999.f, 20.f, 0, 50.f);
    else if (m.order == Attack && exists(m.foe)) vh::invoke<void>(FIGHT, m.e, m.foe, 0u, 0, 0, 0);
}
static void KEROSENE_CALL placeJob(void*) {
    Entity her = vh::invoke<Entity>(ids::PLAYER);
    Vector3 at;
    if (!exists(her) || !spot(her, at)) { tell("Look at the ground where the person should stand"); g_busy = false; return; }
    vh::invoke<void>(REQUEST_MODEL, kModel, FALSE);
    for (int f = 0; f < 300 && !(vh::invoke<uint64_t>(LOADED, kModel) & 0xFF); ++f) WAIT(0);
    const Vector3 p = vh::invoke<Vector3>(ids::WHERE, her, FALSE);
    int status = -1;
    Entity e;
    if (vh::invoke<uint64_t>(LOADED, kModel) & 0xFF) e = spawn::ped(kModel, {at.x, at.y, at.z + 1.f, 0.f}, std::atan2(-(p.x - at.x), p.y - at.y) * 57.29578f, &status);
    vh::invoke<void>(RELEASE_MODEL, kModel);
    if (!exists(e)) { logf("place: nobody was made (status %d)", status); tell("Nobody could be placed there"); g_busy = false; return; }
    vh::invoke<void>(VISIBLE, e, TRUE);  // the game's async create leaves people invisible (Occupied; her try of 2026-12-26 13:54: three placed, none to be seen)
    vh::invoke<void>(ids::MINE, e, TRUE, TRUE);
    g_men.push_back({e, Entity{}, Stay, at, 0, ++g_count});  // on the list at once: the empty world looks while we wait for the gun
    g_chosen = int(g_men.size()) - 1;
    list();
    vh::invoke<void>(BLOCK_EVENTS, e, TRUE);
    vh::invoke<void>(SET_SIDE, e, vh::invoke<uint32_t>(ids::GROUP, her));
    const int gun = spawn::give(e, kGun, false);
    if (exists(e)) { vh::invoke<void>(PUT_IN_HAND, e, kGun, TRUE, 0, FALSE, FALSE, 0); for (Man& m : g_men) if (m.e == e) give_order(m); }
    logf("placed person %d (gun status %d)", g_count, gun);
    g_busy = false;
}
static void KEROSENE_CALL onPlace(void*) {
    if (g_busy) return tell("One moment");
    prune();
    if (g_men.size() >= kMost) return tell("That is as many as one by one goes: send some away first");
    g_busy = g_api->post_job(g_api->context, "Place a person", placeJob, nullptr) == KEROSENE_OK;
    if (!g_busy) tell("One moment");
}
static Man* chosen() {
    prune();
    if (g_chosen < 0) { tell("Place a person first"); return nullptr; }
    return &g_men[size_t(g_chosen)];
}
static void say(const Man& m, const char* what) { char s[80]; snprintf(s, sizeof s, "Person %d: %s", m.number, what); tell(s); }
static void KEROSENE_CALL onPick(void*) {
    prune();
    const Look l = look();
    int best = -1; float most = kNear;
    for (size_t i = 0; i < g_men.size(); ++i) if (const float c = centred(l, g_men[i].e); c > most) { most = c; best = int(i); }
    if (best < 0) return tell("Look straight at one of your people");
    g_chosen = best;
    say(g_men[size_t(best)], "chosen");
}
static void set_order(int order, const char* what) { if (Man* m = chosen()) { m->order = order; m->next = 0; give_order(*m); say(*m, what); } }
static void KEROSENE_CALL onStay(void*) { set_order(Stay, "stay"); }
static void KEROSENE_CALL onFollow(void*) { if (Man* m = chosen()) { m->order = Follow; m->next = 0; m->to = {0, 0, 0, 0}; say(*m, "follow me"); } }
static void KEROSENE_CALL onGo(void*) {
    Man* m = chosen();
    if (!m) return;
    Vector3 at;
    if (!spot(vh::invoke<Entity>(ids::PLAYER), at)) return tell("Look at the place to go to");
    m->to = at;
    set_order(Go, "go there");
}
static void KEROSENE_CALL onAttack(void*) {
    Man* m = chosen();
    if (!m) return;
    const Entity her = vh::invoke<Entity>(ids::PLAYER);
    const Look l = look();
    Entity best; float most = kNear;
    for (const Entity& e : about(vh::invoke<Vector3>(ids::WHERE, her, FALSE), 1))
        if (!(e == her) && !(e == m->e) && exists(e) && yes(ids::IS_A_PED, e) && !partner(e)) if (const float c = centred(l, e); c > most) { most = c; best = e; }
    if (!best.valid()) return tell("Look straight at the one to attack");
    m->foe = best;
    set_order(Attack, "attack");
}
static void KEROSENE_CALL onAway(void*) {
    if (g_busy) return tell("One moment");
    prune();
    for (const Man& m : g_men) take(ids::DELETE_PED, m.e);
    g_men.clear(); g_chosen = -1; g_count = 0;
    list();
}
static void tick(double now) {  // follow: told again when she has moved
    if (g_men.empty()) return;
    const Entity her = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(her)) return;
    for (Man& m : g_men) {
        if (m.order != Follow || now < m.next || !exists(m.e)) continue;
        m.next = now + 1;
        const Vector3 p = vh::invoke<Vector3>(ids::WHERE, her, FALSE), q = vh::invoke<Vector3>(ids::WHERE, m.e, FALSE);
        const float away = std::hypot(p.x - q.x, p.y - q.y);
        if (away < 4.f || std::hypot(p.x - m.to.x, p.y - m.to.y) < 3.f) continue;
        m.to = p;
        vh::invoke<void>(GO_TO, m.e, p, away > 12.f ? 3.f : 2.f, Entity{}, FALSE, 0u, -1.f, 9999.f, 20.f, 0, 50.f);
    }
}
static void menu(const KeroseneApiV1* api, KeroMenu page) {
    void* c = api->context;
    api->add_action(c, page, "Place a Person", "", onPlace, nullptr);
    api->add_action(c, page, "Choose Who I Look At", "", onPick, nullptr);
    api->add_action(c, page, "Stay", "", onStay, nullptr);
    api->add_action(c, page, "Follow Me", "", onFollow, nullptr);
    api->add_action(c, page, "Go Where I Look", "", onGo, nullptr);
    api->add_action(c, page, "Attack Who I Look At", "", onAttack, nullptr);
    api->add_action(c, page, "Send Them All Away", "", onAway, nullptr);
}
}  // namespace who
