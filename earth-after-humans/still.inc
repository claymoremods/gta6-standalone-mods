// still.inc: the game's own switches for what it strews about by itself: trains, boats and the places where it parks cars. The same file is in Earth After Humans (earth.cpp) and in Occupied (canadian_army.cpp).
// Needs room::invoke. Read in the game's code before the first use (1.0.2.1, 2026-12-24), as the game's own missions use them:
//  - SET_RANDOM_TRAINS, SET_RANDOM_BOATS: one byte each, 0 off, 1 on
//  - the parked cars' places in a box: its name in the lists says "disabled", but the second cell is "on": 0 puts the box on the game's list of shut places, 1 takes the very same box off again. So the box lives until then.
//    A box is made of its kind's name ("volBox"), middle, turn and size
namespace stillworld {
constexpr uint64_t TRAINS = 0x817D5675EEA93911ull, BOATS = 0xB1C924780BB2BB92ull, NO_TRAINS_LEFT = 0x7A0E80085CEDF5ECull, BOX = 0xE5062379AFDFDD05ull, BOX_IS = 0x124CCD5C6D5872F4ull, BOX_END = 0xA3B9C5ACBC079810ull,
                   PARKING = 0x0F2D2B4ABDB00346ull;
constexpr uint32_t kBox = 0x9FDE1AC6u;
constexpr float kWide = 600.f, kHigh = 400.f, kMoved = 120.f;  // metres; the box goes along with her
struct Hold { bool on = false; int box = 0, boxes = 0, refused = 0; Vector3 at{}; double next = 0, again = 0; };
inline bool boxIs(int b) { return b != 0 && b != -1 && (room::invoke<uint64_t>(BOX_IS, b) & 0xFF) != 0; }
inline void boxEnd(Hold& h) {
    if (boxIs(h.box)) { room::invoke<void>(PARKING, h.box, TRUE, FALSE); room::invoke<void>(BOX_END, h.box); }
    h.box = 0;
}
inline void hold(Hold& h, const Vector3& her, double now) {  // every tick; does something about once a second. Both mods may hold at the same time: each says it again
    if (h.on && now < h.next) return;
    h.on = true;
    h.next = now + .75;
    room::invoke<void>(TRAINS, FALSE);
    room::invoke<void>(BOATS, FALSE);
    if (h.box && std::hypot(her.x - h.at.x, her.y - h.at.y) < kMoved && boxIs(h.box)) {
        if (now >= h.again) { h.again = now + 5; room::invoke<void>(PARKING, h.box, FALSE, FALSE); }
        return;
    }
    if (h.refused >= 3) return;
    boxEnd(h);
    const int b = room::invoke<int>(BOX, kBox, Vector3{her.x, her.y, her.z, 0.f}, Vector3{}, Vector3{kWide, kWide, kHigh, 0.f});
    if (!boxIs(b)) { ++h.refused; return; }
    room::invoke<void>(PARKING, b, FALSE, FALSE);
    h.box = b;
    h.at = her;
    h.again = now + 5;
    ++h.boxes;
}
inline void release(Hold& h) {
    if (!h.on) return;
    boxEnd(h);
    room::invoke<void>(TRAINS, TRUE);
    room::invoke<void>(BOATS, TRUE);
    h = {};
}
}  // namespace stillworld
