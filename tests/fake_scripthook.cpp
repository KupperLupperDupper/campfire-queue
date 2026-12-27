// A stand-in for ScriptHookRDR2.dll: the prompt table and the crafting states as the 1.0.1491.50 scripts run them.
// It lets the built .asi run without the game. It is a model of the scripts, not proof that the real game reacts.
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "fake.h"

#define API __declspec(dllexport)
typedef void (*KeyboardHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);

namespace {
constexpr UINT32 kPlayerCamp = 954940763u, kSimpleCrafting = 3686409115u;
constexpr int kTable = 1945188, kStride = 18, kCampThread = 7, kOtherThread = 9;
constexpr UINT32 A = 0x5181713D, B = 0x3B24C470, X = 0xE3BF959B, EAT = 0xB99A9CAD, ACCEPT = 0x43DBF61F,
                 CANCEL = 0x308588E6, OPTION = 0xFBD7B3E6, EXTRA = 0xD596CFB0, SATCHEL = 0x4CC0E2FE;
enum State { Idle, Menu, Work, Stow, AgainWait, Again, AmmoLoop, AmmoAgain, Coffee };

UINT64 g[1000];
std::map<int, bool> fill;               // prompt handle -> fills by itself
void (*scriptMain)();
KeyboardHandler keyboard;
FakeScenario sc;
FakeResult res;
int now, since, handles, loopPressed, heldMs;
float cursorX = 0.5f, cursorY = 0.5f;
bool asked;                              // for the icon dictionary
bool clickNow;                          // the cursor button went down this frame
State state;
std::vector<UINT64> args;
UINT64 hash, result;
std::map<UINT32, bool> pressedNow, pressedBefore;
std::map<UINT32, bool> disabledNow, disabledBefore;              // DISABLE_CONTROL_ACTION, for one frame

UINT64& F(int i, int f) { return g[1 + i * kStride + f]; }
int Add(UINT32 control, int priority, bool enabled, bool fills = false, int thread = kCampThread) {
    for (int i = 1; i < 48; ++i) {
        if (F(i, 1) & 2) continue;
        F(i, 0) = priority; F(i, 1) = 2 | 128 | (enabled ? 0 : 4); F(i, 3) = ++handles; F(i, 4) = control; F(i, 16) = thread;
        fill[handles] = fills;
        return i;
    }
    return 0;
}
void Clear() { for (int i = 1; i < 48; ++i) if (F(i, 16) == kCampThread) for (int f = 0; f < kStride; ++f) F(i, f) = 0; }
void Enable(UINT32 c, int priority, bool on) {
    for (int i = 1; i < 48; ++i)
        if ((F(i, 1) & 2) && F(i, 4) == c && static_cast<int>(F(i, 0)) == priority && F(i, 16) == kCampThread) F(i, 1) = on ? F(i, 1) & ~4ull : F(i, 1) | 4;
}
bool On(UINT32 c) {
    for (int i = 1; i < 48; ++i) if ((F(i, 1) & 6) == 2 && F(i, 4) == c && F(i, 16) == kCampThread) return true;
    return false;
}
bool Held(UINT32 c) { return On(c) && pressedNow[c] && !disabledBefore[c]; }
bool Just(UINT32 c) { return Held(c) && !pressedBefore[c]; }
bool HintsShow() { return now - since > 900; }      // the hints come a little after the state
constexpr int kItem = 41, kMaterial = 900, kFireCost = 77;       // each item takes 2 of the material
UINT64 xpSize = 23, xp, xpBonus, xpFactor = 1;                   // the game's experience for Dead Eye: 1 for food, none for ammo
int points;                                                      // the same, as the attribute
int materials, items;                                            // in the satchel, or on the horse with sc.cargo
std::map<std::pair<UINT64, UINT64>, int> stats;
bool more;                                                       // decided by the script right after its own craft, and not again
bool Left() { return more; }
float& Xp() { return *reinterpret_cast<float*>(&xp); }
void Take() { if (materials >= 2) materials -= 2; else ++res.free; }
// The game gives one: food when it is stowed, bait when it is done, ammo and everything without a fire at once.
void Give(bool satchel = true) {
    items += satchel;
    ++stats[{1, kItem}];
    if (sc.recipe != FakeAmmo && Xp() < 1100) points = static_cast<int>(++Xp());
}
void Look() { more = materials >= 2; }

void Go(State s) {
    state = s; since = now;
    if (s == Idle) { Clear(); if (sc.noFire) return; Add(SATCHEL, 3, true); Add(A, 2, true); Add(X, 2, true); Add(B, 1, true); Add(B, 2, true); }
    if (s == Menu) { Clear(); Add(CANCEL, 3, true); Add(ACCEPT, 3, !sc.needsFire); Add(EXTRA, 1, true); Add(OPTION, 1, true); }
    if (s == Work) { heldMs = 0; Clear(); ++res.made; Take(); Add(A, 2, false, true); }
    if (s == Stow) { Clear(); Add(EAT, 1, true); Add(X, 1, true); }
    if (s == AgainWait) { Clear(); Add(A, 2, false); Add(B, 1, false); Add(B, 1, false); }
    if (s == Again) { Enable(A, 2, Left()); Enable(B, 1, true); }
    if (s == AmmoLoop) { Clear(); Add(CANCEL, 3, false); Add(CANCEL, 1, false); Add(ACCEPT, 3, false); loopPressed = 0; }
    if (s == AmmoAgain) { Clear(); Add(CANCEL, 3, true); Add(CANCEL, 1, true); Add(ACCEPT, 3, Left()); }
    if (s == Coffee) { Clear(); Add(A, 2, true); Add(B, 1, true); Add(B, 1, true); }
}

void Step() {
    const int t = now - since;
    switch (state) {
    case Idle: if (now >= 1000 && now < 1100) Go(Menu); break;
    case Menu: if (t > 2000 && !res.made && !sc.needsFire) Go(sc.recipe == FakeAmmo ? AmmoLoop : sc.recipe == FakeCoffee ? Coffee : Work); break;
    case Work:
        if (t > 800) Enable(A, 2, true);
        if (Held(A)) heldMs += 32;
        if (t + heldMs > 10800) { if (sc.recipe == FakeBait) { Give(); Look(); } Go(sc.recipe == FakeBait ? AgainWait : Stow); }
        break;
    case Stow: if (t > 200 && (sc.eaten || Held(X))) { if (!res.stowed++) res.firstStow = now; Give(!sc.eaten); Look(); Go(AgainWait); } break;
    case AgainWait: if (t > 2500) Go(Again); break;
    case Again: if (Just(A)) { ++res.again; Go(Work); } break;
    case AmmoLoop:
        if (t >= 2000 && t < 2016) { ++res.made; Take(); Give(); Look(); }
        if (t >= 2000 && t < 2016 && !Left()) { Go(AmmoAgain); break; }
        if (t >= 3000 - sc.ammoWindow && !loopPressed) {
            Enable(ACCEPT, 3, true); Enable(CANCEL, 1, true);
            if (Held(ACCEPT)) { loopPressed = 1; ++res.again; Enable(ACCEPT, 3, false); Enable(CANCEL, 1, false); }
        }
        if (t >= 3000) { if (loopPressed) { since = now; loopPressed = 0; } else Go(AmmoAgain); }
        break;
    case AmmoAgain: if (Just(ACCEPT)) { ++res.again; Go(AmmoLoop); } break;
    case Coffee: if (Just(A)) ++res.stray; break;
    }
    if (sc.leaveAt && now >= sc.leaveAt) { sc.leaveAt = 0; Go(Idle); }
}

UINT32 Hash(const char* text) {          // as the game's joaat
    UINT32 h = 0;
    for (; *text; ++text) { h += static_cast<unsigned char>(*text >= 'A' && *text <= 'Z' ? *text + 32 : *text); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11;
    return h + (h << 15);
}
void Changed() { if (materials < 0 || items < 0 || state == Menu || state == Idle || state == Coffee) ++res.stray; }

void Key(int vk) { keyboard(vk, 1, 0, FALSE, FALSE, FALSE, FALSE); keyboard(vk, 1, 0, FALSE, FALSE, TRUE, TRUE); }
DWORD WINAPI Thread(void*) { scriptMain(); return 0; }
}  // namespace

API void keyboardHandlerRegister(KeyboardHandler h) { keyboard = h; }
API void keyboardHandlerUnregister(KeyboardHandler) {}
API void scriptRegister(HMODULE, void (*main)()) { scriptMain = main; }
API void scriptUnregister(HMODULE) {}
// Three recipes. The second is selected; the others have other counts.
static UINT64 recipes[1577];
API UINT64* getGlobalPtr(int id) {
    if (id >= 1911914 && id < 1911914 + 1577) {
        recipes[0] = 175;
        recipes[1576] = 3;
        for (int i = 0; i < 3; ++i) recipes[1 + i * 9 + 1] = 700 + i;
        return &recipes[id - 1911914];
    }
    if (id == 11146) return &xpSize;
    if (id == 11149) return &xp;
    if (id == 11191) return &xpBonus;
    if (id == 1347659) return &xpFactor;
    return id >= kTable && id < kTable + 1000 ? &g[id - kTable] : nullptr; }
API void nativeInit(UINT64 h) { hash = h; args.clear(); }
API void nativePush64(UINT64 v) { args.push_back(v); }
API PUINT64 nativeCall() {
    result = 0;
    switch (hash) {
    case 0x4F67E8ECA7D3F667: result = now; break;
    case 0x8E34C953364A76DD: result = sc.noFire ? state != Idle && static_cast<UINT32>(args[0]) == kSimpleCrafting : static_cast<UINT32>(args[0]) == kPlayerCamp; break;
    case 0x724CB89D35B283D0: result = args[0] == kCampThread ? sc.noFire ? kSimpleCrafting : kPlayerCamp : 1u; break;
    case 0x347469FBDD1589A9: result = args[0] != 0; break;
    case 0x8010BEBD0D5ED5BC: result = fill[static_cast<int>(args[0])]; break;
    case 0xE8A25867FBA3B05E: {
        const UINT32 c = static_cast<UINT32>(args[1]);
        ++res.presses;
        if (!On(c) || state == Menu || state == Idle || state == Coffee) ++res.stray;
        if (!sc.ignoreControls) pressedNow[c] = true;
        break;
    }
    case 0xA571D46727E2B718: result = !sc.pad; break;
    case 0x580417101DDB492F: result = static_cast<UINT32>(args[1]) == 0x9D2AEA88u && clickNow; break;   // IS_CONTROL_JUST_PRESSED
    case 0x91AEF906BCA88877: result = 0; break;                                                         // IS_DISABLED_CONTROL_JUST_PRESSED
    case 0x11E65974A982637C: {                                                                          // GET_DISABLED_CONTROL_NORMAL
        const float v = static_cast<UINT32>(args[1]) == 0xD6C4ECDCu ? cursorX : static_cast<UINT32>(args[1]) == 0xE4130778u ? cursorY : 0;
        memcpy(&result, &v, sizeof(v));
        break;
    }
    case 0xCE5D0FFE83939AF1: ++res.sounds; break;                                                     // _PLAY_SOUND_FRONTEND_WITH_SOUND_ID
    case 0x84848E1C0FC67DBB: result = 1; break;                                                       // _HAS_SOUND_ID_FINISHED
    case 0xDB917DA5C6835FCC: result = static_cast<UINT64>(sc.language); break;
    case 0x0C827D175F1292F2: result = 600; break;
    case 0x9B535990B01B62DE: result = args[0] != 600 ? 0 : sc.lateFocus && now - since < 700 ? 9000 : 9001; break;
    case 0x1E7130793AAAAB8D: result = args[0] >= 700 && args[0] < 703; break;
    case 0xFFC566A4801F6B40:                                                    // _READ_DATA_INT_FROM_PARENT
        if (!strcmp(reinterpret_cast<const char*>(args[1]), "enabled")) { result = !sc.needsFire; break; }
        result = !strcmp(reinterpret_cast<const char*>(args[1]), "eCost") ? kFireCost : args[0] - 700 + 40;
        break;
    // The inventory and the stats, only read by the Bulk version.
    case 0x74F7928816E4E181: {                                                  // _ITEMDATABASE_FILLOUT_ACQUIRE_COST
        auto* cost = reinterpret_cast<UINT64*>(args[2]);
        if (args[0] != kItem || args[1] != kFireCost || cost[4] != 15 || cost[36] != 10) break;
        cost[3] = 1; cost[5] = kMaterial; cost[6] = 2;
        result = 1;
        break;
    }
    case 0xFE90ABBCBFDC13B2: reinterpret_cast<UINT64*>(args[1])[2] = Hash(sc.recipe == FakeAmmo ? "AMMO" : "CONSUMABLE"); result = 1; break;                                 // ITEMDATABASE_FILLOUT_ITEM_INFO
    case 0x1F7977C9101F807F: result = args[0] == kItem && sc.recipe == FakeAmmo; break;                 // _IS_AMMO_VALID
    case 0xE787F05DFC977BDE: result = args[1] == kMaterial ? sc.cargo ? 0 : materials : items; break;
    case 0x39D22031557946C1: result = args[1] == kItem ? items : 0; break;                              // GET_PED_AMMO_BY_TYPE
    case 0x780C5B9AE2819807: result = 1; break;                                                         // _INVENTORY_FITS_SLOT_ID
    case 0xB881CA836CC4B6D4: result = 1; break;                                                         // _INVENTORY_IS_GUID_VALID
    case 0x219DA04BAA9CB065: result = args[1] == 2 ? points : 0; break;                                 // GET_ATTRIBUTE_POINTS
    case 0x767FBC2AC802EF3E: {
        const auto* id = reinterpret_cast<UINT64*>(args[0]);
        *reinterpret_cast<UINT64*>(args[1]) = stats[{id[1] == kItem, id[1]}];
        result = 1;
        break;
    }
    // Changing the inventory, the ammunition, a stat or the experience: only the Bulk version, and only while crafting.
    case 0xCB5D11F9508A928D:                                                                            // _INVENTORY_ADD_ITEM_WITH_GUID
        if (sc.recipe == FakeAmmo && args[3] == kItem) { ++res.stray; break; }
        if (!sc.refuseAdd || args[3] != kItem) (args[3] == kItem ? items : materials) += static_cast<int>(args[5]);
        result = !sc.refuseAdd;
        Changed();
        break;
    case 0x106A811C6D3035F3: if (!sc.refuseAdd) items += static_cast<int>(args[2]); Changed(); break;   // _ADD_AMMO_TO_PED_BY_TYPE
    case 0xB4158C8C9A3B5DCE:                                                                            // _INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID
        if (args[1] == kItem) items -= static_cast<int>(args[2]);
        else if (!sc.refuseTake) materials -= static_cast<int>(args[2]);
        Changed();
        break;
    case 0xB6CFEC32E3742779: items -= static_cast<int>(args[2]); Changed(); break;                      // _REMOVE_AMMO_FROM_PED_BY_TYPE
    case 0x6A0184E904CDF25E: case 0xBD861AE8A5181ED7: {                                                 // _STAT_ID_INCREMENT_INT, _DECREMENT_INT
        const auto* id = reinterpret_cast<UINT64*>(args[0]);
        stats[{id[1] == kItem, id[1]}] += static_cast<int>(args[1]) * (hash == 0x6A0184E904CDF25E ? 1 : -1);
        Changed();
        break;
    }
    case 0x09A59688C26D88DF: points = static_cast<int>(args[2]); Changed(); break;                      // SET_ATTRIBUTE_POINTS
    case 0x8A0FB4D03A630D21: break;                                                                     // _UI_PROMPT_SET_ENABLED
    case 0xFE99B66D079CF6BC: disabledNow[static_cast<UINT32>(args[1])] = true; if (state == Menu || state == Idle) ++res.stray; break;    // DISABLE_CONTROL_ACTION
    case 0xB86F7CC2DC67AC60: {                                                  // _ITEMDATABASE_FILLOUT_UI_DATA: the text and the pictures
        auto* ui = reinterpret_cast<UINT64*>(args[1]);
        ui[1] = args[0] - 40 + 9000;
        ui[3] = reinterpret_cast<UINT64>("viewer"); ui[4] = reinterpret_cast<UINT64>("ui_itemviewer"); ui[5] = Hash("INVENTORY");
        ui[6] = reinterpret_cast<UINT64>("apple"); ui[7] = reinterpret_cast<UINT64>("inventory_items"); ui[8] = Hash(sc.recipe == FakeAmmo ? "AMMO_TYPES" : "INVENTORY");
        result = 1;
        break;
    }
    case 0xC17F69E1418CD11F: if (args[0] != 7) ++res.stray; result = res.notices ? 0x70005 + res.notices : 0; break;     // the notice on the screen
    case 0xDD1232B332CBB9E7: if (args[0] == 7) ++res.cleared; break;                       // UI_FEED_CLEAR_CHANNEL
    case 0xBCC2CFADEA1AEA6C: result = reinterpret_cast<UINT64>("0x1"); break;                           // _CREATE_COLOR_STRING
    case 0xB249EBCB30DD88E0: {                                                  // the notice at the right
        const auto* data = reinterpret_cast<UINT64*>(args[1]);
        if (data[3] != Hash("apple") || data[5] != Hash("COLOR_PURE_WHITE") || strcmp(reinterpret_cast<const char*>(data[2]), "inventory_items")) ++res.stray;
        strncpy_s(res.notice, reinterpret_cast<const char*>(data[1]), _TRUNCATE);
        result = 0x70005 + ++res.notices;
        break;
    }
    case 0x6323AD277C4A2AFB: {                                                  // _READ_DATA_STRING_FROM_PARENT
        static char tip[64], owned[16];
        if (!strcmp(reinterpret_cast<const char*>(args[1]), "tipText")) {
            sprintf_s(tip, "You can craft %d of this item", materials / 2);
            result = args[0] != 600 ? 0 : reinterpret_cast<UINT64>(sc.tip ? sc.tip : tip);
            break;
        }
        sprintf_s(owned, "%d", items);
        result = reinterpret_cast<UINT64>(args[0] != 701 ? "1" : sc.stock ? owned : sc.count);
        break;
    }
    case 0xA8EDE09FE07BD77F: result = sc.stock && !strcmp(reinterpret_cast<const char*>(args[1]), "visible"); break;    // _READ_DATA_BOOL_FROM_PARENT
    case 0xE80E50BEE276A54A: result = args[0] == kItem ? sc.most : 0; break;    // _GET_ITEM_SLOT_MAX_COUNT
    case 0x546E342E01DE71CF: result = !sc.hintsUnknown && HintsShow(); break;
    case 0x7332461FC59EB7EC: result = 1; break;                                 // DOES_STREAMED_TEXTURE_DICT_EXIST
    case 0xC1BA29DF5631B0F8: asked = true; break;                               // REQUEST_STREAMED_TEXTURE_DICT
    case 0x54D6900929CCF162: result = asked && !sc.noIcons; break;              // HAS_STREAMED_TEXTURE_DICT_LOADED
    case 0xC9884ECADE94CB34: {                                                  // DRAW_SPRITE
        const std::string dict = reinterpret_cast<const char*>(args[0]), icon = reinterpret_cast<const char*>(args[1]);
        if (!sc.pad && !sc.noIcons && dict == "gamepad_icons_pc" && args.size() == 12 && state == Menu && sc.keyLess == VK_XBUTTON1 &&
            (icon == "button_103_img" || icon == "button_104_img")) { ++res.amountIcons; break; }       // the side buttons of a mouse
        const std::string set = sc.playStation ? "ps4_" : "";
        const bool own = !strcmp(sc.padLess, "LT");                             // else LB, RS and Y
        const bool amount = icon == set + (own ? "button_35_img" : "button_34_img") || icon == set + (own ? "button_37_img" : "button_25_img");
        const bool stop = icon == set + (own ? "button_31_img" : "button_33_img");
        if (!sc.pad || sc.noIcons || dict != "gamepad_icons_pc" || args.size() != 12 || (state == Menu ? !amount : !stop)) ++res.stray;
        ++(amount ? res.amountIcons : res.stopIcons);
        break;
    }
    case 0x405224591DF02025: ++res.boxes; if (args[7] < 255) ++res.discs; if (args[4] == 129) ++res.pressed; if (!args[4]) ++res.rings; if (state == Idle || state == Coffee) ++res.stray; break;
    case 0xFA925AC00EB830B9: {
        if (args[0] == 0) { if (args[1] != kItem) ++res.stray; result = reinterpret_cast<UINT64>("Item"); break; }
        if (!strcmp(reinterpret_cast<const char*>(args[1]), "COLOR_STRING")) { result = args[3]; break; }
        if (!strcmp(reinterpret_cast<const char*>(args[1]), "ITEM_GET_PUMP_MULT")) {
            static char several[64];
            sprintf_s(several, "%dx %s", static_cast<int>(args[3]), reinterpret_cast<const char*>(args[2]));
            result = reinterpret_cast<UINT64>(several);
            break;
        }
        // Like the game, hand out a copy: the caller's buffer may be gone when the text is used.
        static char copies[16][1024];
        static int at;
        at = (at + 1) % 16;
        strncpy_s(copies[at], reinterpret_cast<const char*>(args[2]), _TRUNCATE);
        result = reinterpret_cast<UINT64>(copies[at]);
        break;
    }
    case 0xCEDBF17EFCC0E4A4:
        ++res.posts;
        strncpy_s(res.text, reinterpret_cast<const char*>(reinterpret_cast<UINT64*>(args[1])[1]), _TRUNCATE);
        break;
    case 0x16794E044C9EFB58: {       // the number and the key letters of the amount line
        const std::string styled = reinterpret_cast<const char*>(args[0]);
        const size_t from = styled.find("~s~") + 3;
        const std::string text = styled.substr(from, styled.find("</FONT>") - from);
        if (styled.find("$body") != std::string::npos) strncpy_s(res.text, text.c_str(), _TRUNCATE);
        else if (styled.find("$title") != std::string::npos && text.find(sc.amountWord) == 0) strncpy_s(res.line, text.c_str(), _TRUNCATE);
        else if (text == sc.stopWord) { ++res.stops; if (!sc.hintsUnknown && !HintsShow()) ++res.stray; }
        else if (sc.pad && (sc.playStation ? text == "L2" || text == "R2" : text == "LT" || text == "RT" || text == "B")) ++res.padKeys;
        else if (sc.pad || (text != sc.nameLess && text != sc.nameMore && text != "F")) ++res.stray;
        break;
    }
    }
    return &result;
}
API void scriptWait(DWORD) {
    disabledBefore = disabledNow;
    disabledNow.clear();
    if (sc.greedy && state != Menu && state != Idle) pressedNow[A] = pressedNow[ACCEPT] = (now / 16) % 4 < 3;
    Step();
    pressedBefore = pressedNow;
    pressedNow.clear();
    now += 16;
    if (state == Menu && now - since > (sc.lateFocus ? 550 : 800) && !res.made)
        for (; sc.more; sc.more += sc.more > 0 ? -1 : 1) Key(sc.more < 0 ? sc.keyLess : sc.keyMore > 254 ? 'D' : sc.keyMore);     // no such key: the usual one
    // Clicks in the menu, one every third frame after the keys: on D and A of the amount line (1920x1080), and beside them.
    clickNow = false;
    if (state == Menu && now - since > 900 && !res.made && (now / 16) % 3 == 0) {
        if (sc.clicksMore) { --sc.clicksMore; clickNow = true; cursorX = 1847.5f / 1920; cursorY = 777.0f / 1080; }
        else if (sc.clicksLess) { --sc.clicksLess; clickNow = true; cursorX = 1811.5f / 1920; cursorY = 777.0f / 1080; }
        else if (sc.clicksOff) { --sc.clicksOff; clickNow = true; cursorX = sc.clicksOff % 2 ? 1700.0f / 1920 : 1847.5f / 1920; cursorY = sc.clicksOff % 2 ? 777.0f / 1080 : 830.0f / 1080; }
    }
    if (sc.changeAt && now >= sc.changeAt) { sc.changeAt = 0; Key('D'); }
    if (sc.lateFocus && state == Menu && now - since > 500 && now - since <= 516) Key(VK_DOWN);
    if (sc.stopAt && now >= sc.stopAt) { sc.stopAt = 0; Key('F'); }
    if (now > sc.endAt) ExitThread(0);
}
extern "C" API void FakeRun(const FakeScenario* scenario, FakeResult* out) {
    sc = *scenario; res = {}; now = 16; handles = 0; memset(g, 0, sizeof(g));
    asked = more = false;
    materials = 2 * sc.materials; items = sc.owned; stats.clear(); xp = 0; Xp() = sc.experience; points = static_cast<int>(sc.experience);
    disabledNow.clear(); disabledBefore.clear();
    pressedNow.clear(); pressedBefore.clear(); fill.clear();
    g[0] = sc.badTable ? 3 : 49;
    Add(ACCEPT, 3, true, false, kOtherThread);      // another script's prompt that must be ignored
    Go(Idle);
    HANDLE thread = CreateThread(nullptr, 0, Thread, nullptr, 0, nullptr);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    res.items = items - sc.owned; if (items > sc.most) ++res.stray; res.materials = materials; res.counted = stats[{1, kItem}]; res.experience = static_cast<int>(Xp());
    if (points != res.experience) ++res.stray;
    *out = res;
}
