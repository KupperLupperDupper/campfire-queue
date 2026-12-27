// Campfire Queue: repeats the game's own crafting a chosen number of times.
// It reads the game's prompt table and presses prompts. It never hooks code, writes globals or touches the inventory.
// CQ_BULK builds the separate Bulk version, see bulk.h.
#include "keynames.h"
#include "lang.h"
#include "pad.h"
#include "queue.h"
#include "screen.h"
#include "scripthook.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <cstdio>
#include <cstdarg>
#include <share.h>
#include <string>
#include <vector>

#pragma comment(lib, "version.lib")
#pragma comment(lib, "user32.lib")

namespace {

// Global_1945188 in the 1.0.1491.50 scripts: an array (count first) of 48 prompts with 18 slots each.
constexpr int kTable = 1945188, kSlots = 48, kStride = 18;
constexpr int kPriority = 0, kFlags = 1, kHandle = 3, kControl = 4, kThread = 16;
constexpr int kInUse = 2, kDisabled = 4;
constexpr UINT32 kPlayerCamp = 954940763u, kInteractiveCampfire = 2790161247u, kSimpleCrafting = 3686409115u;     // the last one is crafting without a fire

#ifdef CQ_BULK
constexpr const char* kVersionName = " Bulk";
#else
constexpr const char* kVersionName = "";
#endif

HMODULE g_module;
std::string g_base;                  // path without extension, next to the .asi
std::atomic<int> g_steps{0};         // how far the amount keys went since the last frame: up minus down
std::atomic<bool> g_stop{false}, g_moved{false};     // the stop key, and a key that selects another recipe
int g_keyLess = 'A', g_keyMore = 'D', g_keyStop = 'F';

struct Config {
    bool checkVersion = true, keyFallback = true;
    int textStyle = 2;               // 0 none, 1 the game's objective message, 2 drawn the same way
    // Right edge, middle of the amount line in the menu and of the stop line while crafting, in 1920x1080 pixels.
    float lineRight = 1863, lineY = 777, stopY = 914;
    int messageSize = 29;
    float messageY = 1010;
    int stopDelay = 2000;            // ms before "Stop" shows, if the game does not tell when its own hints show
    int keySize = 17, textSize = 27;
    float keyDrop = 1, textDrop = 2;         // moves the letters down
    char keyFont[32] = "gamername";
    int keyStow = 'R', keyAgain = VK_RETURN;
    bool fastCraft = true, playStation = false;      // which controller buttons the lines show
    cq::PadChoice pad;               // the controller buttons that change the amount and stop
    int shiftStep = 10;              // how far an amount key goes with Shift held
    int language = -1;               // -1 follows the game; else a language number, from language= in the ini
} g_cfg;
cq::Screen g_screen;
HWND g_window;                       // the game's window, for the mouse
int g_lang = 0;                      // the language the texts are shown in

FILE* g_log;
void Log(int now, const char* format, ...) {
    if (!g_log) return;
    fprintf(g_log, "[%8d] ", now);
    va_list args;
    va_start(args, format);
    vfprintf(g_log, format, args);
    va_end(args);
    fputc('\n', g_log);
    fflush(g_log);
}

// How far one press of an amount key goes: one, or shift_step with Shift held, unless Shift is an amount key itself.
// Asked from Windows, so letting go of Shift is never missed.
int Step() {
    const bool shift = g_keyLess != VK_SHIFT && g_keyMore != VK_SHIFT && (GetAsyncKeyState(VK_SHIFT) & 0x8000);
    return shift ? g_cfg.shiftStep : 1;
}

int Int(const char* key, int fallback) {
    return static_cast<int>(GetPrivateProfileIntA("General", key, fallback, (g_base + ".ini").c_str()));
}

void LoadConfig() {
    g_cfg.checkVersion = Int("check_version", 1) != 0;
    g_cfg.keyFallback = Int("key_fallback", 1) != 0;
    g_cfg.keyStow = Int("stow_key", 'R');
    g_cfg.keyAgain = Int("again_key", VK_RETURN);
}

// Read again twice a second while the line is shown, so the keys and looks can be changed without a restart.
void LoadLooks() {
    g_keyLess = keynames::Usable(Int("less_key", 'A'), 'A');
    g_keyMore = keynames::Usable(Int("more_key", 'D'), 'D');
    g_cfg.shiftStep = std::clamp(Int("shift_step", 10), 1, 10000);
    g_keyStop = keynames::Usable(Int("stop_key", 'F'), 'F');
    char less[16], more[16], stop[16];
    const std::string ini = g_base + ".ini";
    GetPrivateProfileStringA("General", "pad_less", "LT", less, sizeof(less), ini.c_str());
    GetPrivateProfileStringA("General", "pad_more", "RT", more, sizeof(more), ini.c_str());
    GetPrivateProfileStringA("General", "pad_stop", "B", stop, sizeof(stop), ini.c_str());
    g_cfg.pad = cq::ChoosePad(less, more, stop);
    g_cfg.textStyle = Int("text_style", 2);
    g_cfg.messageSize = std::clamp(Int("message_size", 29), 8, 60);
    g_cfg.messageY = static_cast<float>(Int("message_y", 1010));
    g_cfg.fastCraft = Int("fast_craft", 1) != 0;
    g_cfg.playStation = Int("pad_buttons", 0) == 1;
    g_screen.edges = Int("hints_at_edge", 1) != 0;
    g_cfg.stopDelay = Int("stop_delay", 2000);
    g_cfg.lineRight = static_cast<float>(Int("line_right", 1863));
    g_cfg.lineY = static_cast<float>(Int("line_y", 777));
    g_cfg.stopY = static_cast<float>(Int("stop_y", 914));
    g_cfg.keySize = std::clamp(Int("key_size", 17), 8, 40);
    g_cfg.keyDrop = static_cast<float>(Int("key_drop", 1));
    g_cfg.textSize = std::clamp(Int("text_size", 27), 8, 40);
    g_cfg.textDrop = static_cast<float>(Int("text_drop", 2));
    char code[16];
    GetPrivateProfileStringA("General", "language", "auto", code, sizeof(code), (g_base + ".ini").c_str());
    g_cfg.language = cq::LanguageFromCode(code);
    GetPrivateProfileStringA("General", "key_font", "gamername", g_cfg.keyFont, sizeof(g_cfg.keyFont), (g_base + ".ini").c_str());
}

std::string GameVersion() {
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    DWORD ignored, size = GetFileVersionInfoSizeA(path, &ignored);
    std::vector<char> data(size);
    VS_FIXEDFILEINFO* info = nullptr;
    UINT length = 0;
    if (!size || !GetFileVersionInfoA(path, 0, size, data.data()) ||
        !VerQueryValueA(data.data(), "\\", reinterpret_cast<void**>(&info), &length) || !info) return "unknown";
    char out[64];
    snprintf(out, sizeof(out), "%u.%u.%u.%u", HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
             HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS));
    return out;
}

// Natives
int GameTimer() { return Invoke<int>(0x4F67E8ECA7D3F667); }
bool ScriptRuns(UINT32 hash) { return Invoke<int>(0x8E34C953364A76DD, hash) > 0; }
UINT32 ThreadHash(int thread) { return Invoke<UINT32>(0x724CB89D35B283D0, thread); }
bool PromptValid(int prompt) { return Invoke<int>(0x347469FBDD1589A9, prompt) != 0; }
bool PromptFillsItself(int prompt) { return Invoke<int>(0x8010BEBD0D5ED5BC, prompt) != 0; }
void SetControl(UINT32 control) { Invoke<int>(0xE8A25867FBA3B05E, 0, control, 1.0f); }

// The game's language, unless the ini names one.
int Language() {
    if (g_cfg.language >= 0) return g_cfg.language;
    const int game = Invoke<int>(0xDB917DA5C6835FCC);                         // GET_CURRENT_LANGUAGE
    return game >= 0 && game < cq::kLanguages ? game : 0;
}
const char* Tr(cq::Msg msg) { return cq::Tr(g_lang, msg); }

// The message for how a queue ended, in the same order as cq::Stop.
const char* StopText(cq::Stop stop) {
    const int s = static_cast<int>(stop);
    return s <= 0 ? "" : Tr(static_cast<cq::Msg>(static_cast<int>(cq::Msg::Done) + s - 1));
}

const char* Literal(const char* text) { return Invoke<const char*>(0xFA925AC00EB830B9, 10, "LITERAL_STRING", text); }

// Shows short messages at the bottom. Style 2 draws them the way the game's objective message looks. Style 1 hands them to the
// game, which shows them one after the other and so falls behind when ammo is made.
class Messages {
public:
    void Show(const char* text, int now, int ms) {
        if (g_cfg.textStyle == 1) {
            if (now < until_) Invoke<void>(0xDD1232B332CBB9E7, 3, 1, 0);        // UI_FEED_CLEAR_CHANNEL: objectives
            UINT64 options[13] = {}, content[2] = {};
            options[0] = static_cast<UINT64>(ms);
            content[1] = reinterpret_cast<UINT64>(Literal(text));
            Invoke<int>(0xCEDBF17EFCC0E4A4, options, content, 1);               // _UI_FEED_POST_OBJECTIVE
        }
        snprintf(text_, sizeof(text_), "%s", text);
        until_ = now + ms;
    }
    void Update(int now) const {
        if (g_cfg.textStyle != 2 || now >= until_) return;
        const int alpha = (std::min)(255, (until_ - now) * 255 / 400);          // fades out at the end
        char styled[640];
        snprintf(styled, sizeof(styled), "<TEXTFORMAT RIGHTMARGIN='0'><P ALIGN='Center'><FONT FACE='$body' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
                 g_screen.Font(g_cfg.messageSize), text_);
        for (int shadow = 2; shadow >= 0; shadow -= 2) {
            const int shade = shadow ? 0 : 255;
            Invoke<void>(0x16FA5CE47F184F1E, shade, shade, shade, alpha);       // _BG_SET_TEXT_COLOR
            Invoke<void>(0x16794E044C9EFB58, Literal(styled), g_screen.Px(static_cast<float>(shadow)) * 2 / g_screen.width,   // _BG_DISPLAY_TEXT
                         (g_screen.Y(g_cfg.messageY + static_cast<float>(shadow)) - g_screen.Px(static_cast<float>(g_cfg.messageSize) * 0.73f)) / g_screen.height);
        }
    }

private:
    char text_[256] = "";
    int until_ = 0;
};

int Slot(int entry, int field) {
    UINT64* p = getGlobalPtr(kTable + 1 + entry * kStride + field);
    return p ? static_cast<int>(*p) : 0;
}

bool TableLooksRight(int& header) {
    UINT64* p = getGlobalPtr(kTable);
    header = p ? static_cast<int>(*p) : -1;
    return header >= kSlots && header <= kSlots + 2;
}

std::vector<cq::Prompt> ReadPrompts() {
    std::vector<cq::Prompt> prompts;
    for (int i = 0; i < kSlots; ++i) {
        const int flags = Slot(i, kFlags);
        if (!(flags & kInUse)) continue;
        const UINT32 owner = ThreadHash(Slot(i, kThread));
        if (owner != kPlayerCamp && owner != kInteractiveCampfire && owner != kSimpleCrafting) continue;
        const int handle = Slot(i, kHandle);
        if (!PromptValid(handle)) continue;
        const UINT32 control = static_cast<UINT32>(Slot(i, kControl));
        prompts.push_back({control, Slot(i, kPriority), !(flags & kDisabled),
                           control == cq::control::ContextA && PromptFillsItself(handle),
                           Invoke<int>(0x546E342E01DE71CF, handle) != 0});         // _UI_PROMPT_IS_ACTIVE
    }
    return prompts;
}

#ifdef CQ_BULK
// Turns "craft another" off, or back on where the game has it on. The game decides whether another can be made before the mod
// takes the materials, and never looks again, so a press would give one for nothing.
void BlockAnother(bool block) {
    for (int i = 0; i < kSlots; ++i) {
        const int flags = Slot(i, kFlags), handle = Slot(i, kHandle);
        const UINT32 control = static_cast<UINT32>(Slot(i, kControl));
        if (!(flags & kInUse) || (flags & kDisabled) || (control != cq::control::MenuAccept && control != cq::control::ContextA)) continue;
        const UINT32 owner = ThreadHash(Slot(i, kThread));
        if (owner != kPlayerCamp && owner != kInteractiveCampfire && owner != kSimpleCrafting) continue;
        if (!PromptValid(handle) || (control == cq::control::ContextA && PromptFillsItself(handle))) continue;       // not "craft faster"
        Invoke<void>(0x8A0FB4D03A630D21, handle, !block);                                // _UI_PROMPT_SET_ENABLED
        if (block) Invoke<void>(0xFE99B66D079CF6BC, 0, control, false);                  // DISABLE_CONTROL_ACTION
    }
    // Ammunition is asked for with the control alone, so it is off even before the prompt shows.
    if (block) Invoke<void>(0xFE99B66D079CF6BC, 0, cq::control::MenuAccept, false);
}
#endif

// The size of the game's picture, from its window. Kept as it was while the game is minimized.
void ReadScreen(int now) {
    struct Found { RECT rect; HWND window; } found{};
    EnumWindows([](HWND window, LPARAM result) -> BOOL {
        DWORD process = 0;
        GetWindowThreadProcessId(window, &process);
        RECT r{};
        Found& most = *reinterpret_cast<Found*>(result);
        if (process == GetCurrentProcessId() && IsWindowVisible(window) && GetClientRect(window, &r) && r.right * r.bottom > most.rect.right * most.rect.bottom) most = {r, window};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&found));
    const RECT best = found.rect;
    if (best.right < 320 || best.bottom < 200) return;
    g_window = found.window;
    const float width = static_cast<float>(best.right), height = static_cast<float>(best.bottom);
    if (width == g_screen.width && height == g_screen.height) return;
    g_screen.width = width;
    g_screen.height = height;
    Log(now, "resolution %ld x %ld", best.right, best.bottom);
}

bool GameInFront() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// The controller, read through Windows' XInput, since the game has no control for LT in the crafting menu.
class Pad {
public:
    // The game decides whether the keyboard or a controller is in use.
    static bool InUse() { return Invoke<int>(0xA571D46727E2B718, 0) == 0; }     // IS_USING_KEYBOARD_AND_MOUSE

    cq::PadInput Read(bool inUse, int now) {
        if (!inUse || !GameInFront() || !Load()) { reader_.Reset(); return {}; }
        State s{};
        if (index_ < 0 || get_(index_, &s) != ERROR_SUCCESS) {
            index_ = -1;
            reader_.Reset();
            if (now < nextSearch_) return {};       // asking for a controller that is not there is slow
            nextSearch_ = now + 2000;
            for (DWORD i = 0; i < 4 && index_ < 0; ++i) if (get_(i, &s) == ERROR_SUCCESS) index_ = static_cast<int>(i);
            Log(GameTimer(), index_ < 0 ? "a controller is in use, but Windows' XInput does not see it" : "controller %d found", index_);
            if (index_ < 0) return {};
        }
        return reader_.Update({s.buttons, s.leftTrigger, s.rightTrigger, s.leftY}, now, g_cfg.pad);
    }

private:
    struct State { DWORD packet; WORD buttons; BYTE leftTrigger, rightTrigger; SHORT leftX, leftY, rightX, rightY; };     // XINPUT_STATE
    using Get = DWORD(WINAPI*)(DWORD, State*);
    bool Load() {
        if (!tried_) {
            tried_ = true;
            if (HMODULE dll = LoadLibraryExA("xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
                get_ = reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(dll, "XInputGetState")));
        }
        return get_ != nullptr;
    }
    cq::PadReader reader_;
    Get get_ = nullptr;
    bool tried_ = false;
    int index_ = -1, nextSearch_ = 0;
};

// Presses: first through the game's control system, then as a real key if the game does not react.
class Presser {
public:
    void Update(cq::Action action, int pressingMs, int now) {
        if (action == cq::Action::None) { Release(); return; }
        const bool down = pressingMs % 350 < 100;
        if (!down) { Release(); return; }
        if (pressingMs < 1800 || !g_cfg.keyFallback) {
            SetControl(action == cq::Action::Stow ? cq::control::ContextX
                       : action == cq::Action::Again ? cq::control::ContextA : cq::control::MenuAccept);
            return;
        }
        if (key_) return;
        if (!GameInFront()) return;      // never type into another program
        key_ = action == cq::Action::Stow ? g_cfg.keyStow : g_cfg.keyAgain;
        Log(now, "control press had no effect, using key %d", key_);
        Send(key_, true);
    }
    void Release() { if (key_) { Send(key_, false); key_ = 0; } }

private:
    static void Send(int key, bool down) {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = static_cast<WORD>(MapVirtualKeyA(key, MAPVK_VK_TO_VSC));
        input.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
        SendInput(1, &input, sizeof(input));
    }
    int key_ = 0;
};

// A count the game wrote as text. The pointer comes from the game, so a bad one must not crash it.
int ParseCount(const char* text) {
    __try {
        if (!text || !*text) return -1;
        if (*text == '-') return 0;
        int value = 0;
        for (int i = 0; i < 6 && text[i]; ++i) {
            if (text[i] < '0' || text[i] > '9') return -1;
            value = value * 10 + (text[i] - '0');
        }
        return value;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

// The first number in one of the menu's texts, such as "You can craft 4 of this item". -1 without one.
int FirstNumber(const char* text) {
    __try {
        for (int i = 0; text && i < 500 && text[i]; ++i) {
            if (text[i] < '0' || text[i] > '9') continue;
            int value = 0;
            for (int digits = 0; digits < 6 && text[i] >= '0' && text[i] <= '9'; ++digits, ++i) value = value * 10 + (text[i] - '0');
            return value;
        }
        return -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

constexpr UINT32 Hash(const char* text) {       // the game's joaat
    UINT32 h = 0;
    for (; *text; ++text) {
        h += static_cast<unsigned char>(*text >= 'A' && *text <= 'Z' ? *text + 32 : *text);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    return h + (h << 15);
}

// How many more of an item the player can carry, worked out as the crafting script does. It only reads. -1 when it is not known.
int Room(int item) {
    UINT64 info[16] = {};
    if (!Invoke<int>(0xFE90ABBCBFDC13B2, item, &info[0])) return -1;                    // ITEMDATABASE_FILLOUT_ITEM_INFO
    const UINT32 type = static_cast<UINT32>(info[2]);
    if (type == Hash("WEAPON")) return -1;                                              // thrown weapons are counted in another way
    const int inventory = Invoke<int>(0x7C7E4AB748EA3B07) ? 5 : 1;                      // _INVENTORY_IS_USING_BACKUP_INVENTORY
    const int have = type == Hash("AMMO") ? Invoke<int>(0x39D22031557946C1, Invoke<int>(0x096275889B8E0EE0), item)     // GET_PED_AMMO_BY_TYPE, PLAYER_PED_ID
                                          : Invoke<int>(0xE787F05DFC977BDE, inventory, item, false);                   // _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID
    int most;
    if (Invoke<int>(0xF4452CE83118C738, item, Hash("DEFAULT"))) {
        most = Invoke<int>(0xADDD1E7C0ECF7D95, inventory, item);                        // _GET_ITEM_ROLE_MAX_LEVEL_COUNT
    } else {
        const UINT32 satchel = Hash("SLOTID_SATCHEL");
        const UINT32 slot = Invoke<int>(0x780C5B9AE2819807, item, satchel) ? satchel    // _INVENTORY_FITS_SLOT_ID
                                                                           : Invoke<UINT32>(0x6452B1D357D81742, item, Hash("CHARACTER"));  // _GET_DEFAULT_ITEM_SLOT_INFO
        most = Invoke<int>(0xE80E50BEE276A54A, item, slot);                             // _GET_ITEM_SLOT_MAX_COUNT
    }
    return most > 0 ? (std::max)(0, most - have) : -1;
}

// How many of the selected recipe can be made. The crafting menu keeps a "count" for each recipe: the smaller of what
// the materials give and what the satchel has room for. The selected recipe is the one whose description is shown.
// The game never shows that number. Where it is shown, another mod has put its own there: Crafting Stock (Nexus 12090) writes how
// many the player has. Then the number comes from the text under the recipe, which is about the materials, and from the room.
class RecipeLimit {
public:
    void Reset() { next_ = 0; limit_ = -1; }
    int Item() const { return item_; }
#ifdef CQ_BULK
    const std::vector<int>& Costs() const { return costs_; }     // the cost variants the menu lists for the item
#endif
    // -1 when it is not known
    int Read(int now) {
        const int shown = Shown();
        if (shown == shown_ && now < next_) return limit_;
        shown_ = shown;
        next_ = now + 100;
        int item = 0;
        bool replaced = false, enabled = false;
        int found = Find(shown, item, replaced, enabled);
        if (replaced) {
            const int count = found, room = Room(item);
            int materials = FirstNumber(Invoke<const char*>(0x6323AD277C4A2AFB, Menu(), "tipText"));
            if (materials < 0 && !enabled) materials = 0;                               // "You do not have enough ingredients"
            found = materials < 0 || room < 0 ? (std::max)(materials, room) : (std::min)(materials, room);
            if (found != limit_ || item != item_) Log(now, "another mod shows %d for the recipe; materials for %d, room for %d", count, materials, room);
        }
        if (found != limit_ || item != item_) Log(now, "recipe %08X: room and materials for %d", item, found);
        item_ = item;
        return limit_ = found;
    }

private:
    static constexpr int kRecipes = 1911914, kRecipeStride = 9, kMostRecipes = 175, kRecipeCount = 1576, kEntry = 1;

    static int Menu() { return Invoke<int>(0x0C827D175F1292F2, "CraftingDatastore"); }   // _DATABINDING_GET_DATA_CONTAINER_FROM_PATH
    static int Shown() {
        const int menu = Menu();
        return menu ? Invoke<int>(0x9B535990B01B62DE, menu, "RPGDescription") : 0;      // _READ_DATA_HASH_STRING_FROM_PARENT
    }
    int Find(int shown, int& item, bool& replaced, bool& enabled) {
        UINT64* size = getGlobalPtr(kRecipes);
        UINT64* used = getGlobalPtr(kRecipes + kRecipeCount);
        if (!shown || !size || static_cast<int>(*size) != kMostRecipes || !used) return -1;
        int most = -1;
        const int count = std::clamp(static_cast<int>(*used), 0, kMostRecipes);
#ifdef CQ_BULK
        costs_.clear();
#endif
        for (int i = 0; i < count; ++i) {
            const int entry = static_cast<int>(*getGlobalPtr(kRecipes + 1 + i * kRecipeStride + kEntry));
            if (!entry || !Invoke<int>(0x1E7130793AAAAB8D, entry)) continue;            // DATABINDING_IS_ENTRY_VALID
            const int output = Invoke<int>(0xFFC566A4801F6B40, entry, "eOutputItem");   // _READ_DATA_INT_FROM_PARENT
            if (Description(output) != shown) continue;
            item = output;
#ifdef CQ_BULK
            costs_.push_back(Invoke<int>(0xFFC566A4801F6B40, entry, "eCost"));
#endif
            enabled |= Invoke<int>(0xFFC566A4801F6B40, entry, "enabled") == 1;
            replaced |= Invoke<int>(0xA8EDE09FE07BD77F, entry, "visible") != 0;         // _READ_DATA_BOOL_FROM_PARENT: is the number shown
            // The same item can be listed twice with different materials. Take the larger; the game itself stops earlier.
            most = (std::max)(most, ParseCount(Invoke<const char*>(0x6323AD277C4A2AFB, entry, "count")));   // _READ_DATA_STRING_FROM_PARENT
        }
        return most;
    }
    int Description(int item) {
        const auto known = descriptions_.find(item);
        if (known != descriptions_.end()) return known->second;
        UINT64 data[64] = {};
        data[2] = 5;            // array sizes the scripts set before the call
        data[18] = 8;
        const bool ok = Invoke<int>(0xB86F7CC2DC67AC60, item, &data[0]) != 0;           // _ITEMDATABASE_FILLOUT_UI_DATA
        return descriptions_[item] = ok ? static_cast<int>(data[1]) : 0;
    }

#ifdef CQ_BULK
    std::vector<int> costs_;
#endif
    std::map<int, int> descriptions_;
    int next_ = 0, limit_ = -1, item_ = 0, shown_ = 0;
};

// Lines in the style of the game's key hints: "Amount: 5 [A][D]" in the menu and "Stop [F]" while crafting. They are drawn by
// hand: the game hides a real prompt on A and D in the crafting menu. The keys are read from the keyboard.
namespace keys {
constexpr float kKey = cq::kKeySize, kDistance = cq::kKeyDistance, kGap = 10, kRow = 48.6f;     // measured in a 1920x1080 screenshot
enum class Shape { Key, Trigger, Button };                              // square, a flat plate, round

// All places are in 1920x1080 pixels; g_screen turns them into the current resolution. Text sizes are real pixels.
void Label(const char* styled, float x, float centerY, int size, int shade) {
    Invoke<void>(0x16FA5CE47F184F1E, shade, shade, shade, 255);             // _BG_SET_TEXT_COLOR
    Invoke<void>(0x16794E044C9EFB58, Literal(styled), x,                    // _BG_DISPLAY_TEXT
                 (g_screen.Y(centerY) - g_screen.Px(static_cast<float>(size) * 0.73f)) / g_screen.height);
}

void Box(float x, float y, float width, float height, int shade = 255) {
    Invoke<void>(0x405224591DF02025, g_screen.X(x) / g_screen.width, g_screen.Y(y) / g_screen.height,           // DRAW_RECT
                 g_screen.Px(width) / g_screen.width, g_screen.Px(height) / g_screen.height, shade, shade, shade, 255, 0, 0);
}

#include "icons.h"

void Plate(float x, float y, float width, float height, float radius, int shade) {
    float row = 0.5f;
    for (; row < radius; row += 1) {                                        // the rounded top and bottom, a line at a time
        const float up = radius - row, inset = radius - std::sqrt(radius * radius - up * up);
        Box(x, y - height / 2 + row, width - 2 * inset, 1.05f, shade);
        Box(x, y + height / 2 - row, width - 2 * inset, 1.05f, shade);
    }
    const float middle = height - 2 * (row - 0.5f);
    if (middle > 0) Box(x, y, width, middle + 0.05f, shade);
}

void Rounded(float x, float y, float size, float radius, int shade) { Plate(x, y, size, size, radius, shade); }

// Used only when the game's own icons cannot be loaded.
// The game's controller icons, measured in 1920x1080 screenshots (2026-12-21): round buttons are 27.5 across, LT and RT (in the
// item wheel) are square-cornered plates of 26 x 24, the letters are the hints' own font, and a soft shadow falls down to the right.
constexpr float kButton = 27.5f, kPlateWidth = 26, kPlateHeight = 24, kPlateDistance = 31, kShadow = 1.5f;
constexpr int kShadowShade = 12;

// PlayStation's circle button: a ring on a round button.
void Circle(float x, float y) {
    Rounded(x + kShadow, y + kShadow, kButton, kButton / 2, kShadowShade);
    Rounded(x, y, kButton, kButton / 2, 255);
    Rounded(x, y, 16, 8, 0);
    Rounded(x, y, 11, 5.5f, 255);
}

// pressed: the game's own press look, measured in screenshots: a grey frame round the key and a dimmer key.
void Key(const char* text, Shape shape, float x, float y, bool pressed = false, float keyWidth = kKey) {
    const bool key = shape == Shape::Key, trigger = shape == Shape::Trigger;
    const float width = key ? keyWidth : trigger ? kPlateWidth : kButton, height = key ? kKey : trigger ? kPlateHeight : width;
    const float radius = shape == Shape::Button ? kButton / 2 : 0;
    if (pressed) Plate(x, y, width + 12, height + 12, radius ? radius + 6 : 0, 129);
    else if (!key) Plate(x + kShadow, y + kShadow, width, height, radius, kShadowShade);
    Plate(x, y, width, height, radius, pressed ? 228 : 255);
    const int size = key ? g_cfg.keySize : trigger ? 17 : 19;
    char letter[200];
    snprintf(letter, sizeof(letter), "<TEXTFORMAT RIGHTMARGIN='0'><P ALIGN='Center'><FONT FACE='$%s' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
             key ? g_cfg.keyFont : "title", g_screen.Font(size), text);
    Label(letter, g_screen.X(x) / g_screen.width * 2 - 1, y + (key ? g_cfg.keyDrop : 1.4f), size, 0);
}
void Key(int key, float x, float y, bool pressed = false) {
    if (!icons::DrawMouse(key, x, y, pressed)) Key(keynames::Name(key).c_str(), Shape::Key, x, y, pressed, keynames::Width(key, kKey));
}
// A controller button: the game's own icon, or drawn when the icons cannot be loaded.
void PadKey(int button, float x, float y, bool pressed = false) {
    const cq::PadButton& b = cq::kPadButtons[button];
    const char* name = g_cfg.playStation ? b.playStation : b.name;
    if (icons::Loaded()) icons::Draw(b.icon, g_cfg.playStation, x, y, pressed);
    else if (g_cfg.playStation && button == cq::kB) Circle(x, y);
    else if (b.plate || strlen(name) > 1) Key(name, Shape::Trigger, x, y, pressed);
    else Key(name, Shape::Button, x, y, pressed);
}

// ScriptHook only tells the mod about the keyboard, so the wheel and side buttons of a mouse are read from Windows.
class MouseButton {
public:
    // How many presses this frame: one when it goes down, and more while it is held, as with the keys.
    int Presses(int key) {
        const bool down = key >= VK_MBUTTON && key <= VK_XBUTTON2 && GameInFront() && (GetAsyncKeyState(key) & 0x8000);
        const ULONGLONG now = GetTickCount64();
        const bool press = down && (!down_ || now >= repeatAt_);
        if (press) repeatAt_ = now + (down_ ? 50 : 400);
        down_ = down;
        return press;
    }

private:
    bool down_ = false;
    ULONGLONG repeatAt_ = 0;
};

// The text ends at the given place, with the shadow the game's own hints have.
void Text(const char* text, float right, float y) {
    char styled[512];
    for (int shadow = 2; shadow >= 0; shadow -= 2) {
        const float margin = g_screen.width - g_screen.X(right + static_cast<float>(shadow));
        snprintf(styled, sizeof(styled), "<TEXTFORMAT RIGHTMARGIN='%d'><P ALIGN='Right'><FONT FACE='$title' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
                 static_cast<int>(margin + 0.5f), g_screen.Font(g_cfg.textSize), text);
        Label(styled, 0, y + g_cfg.textDrop + static_cast<float>(shadow), g_cfg.textSize, shadow ? 0 : 255);
    }
}

// Which key of the amount line is at a place in pixels.
int KeyAt(float x, float y) {
    return cq::AmountKeyAt(g_screen, x, y, g_cfg.lineRight, g_cfg.lineY, keynames::Width(g_keyLess, kKey), keynames::Width(g_keyMore, kKey));
}

// A left click on the A or D key of the amount line: -1, +1, or 0. The game shows its own cursor in the crafting menu, but its
// click control does not reach the mod (seen 2026-12-21), so the button and the place are read from Windows, in the game's window.
// The game's own cursor controls are a second way in.
int Clicked(int now) {
    constexpr UINT32 kCursorX = 0xD6C4ECDC, kCursorY = 0xE4130778, kCursorAccept = 0x9D2AEA88;
    static bool wasDown = false;
    static ULONGLONG lastPress = 0;
    const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;      // the primary button
    const SHORT state = GameInFront() ? GetAsyncKeyState(button) : 0;
    const ULONGLONG real = GetTickCount64();
    // Bit 0 catches a click that went down and up between two frames. One click was seen counted twice, a frame apart, so a
    // new press within 80 ms of the last one is left out; no hand clicks that fast.
    const bool windows = (state & 0x8001) && !wasDown && real - lastPress > 80;
    if (windows) lastPress = real;
    wasDown = (state & 0x8000) != 0;
    float x = 0, y = 0;
    POINT p{};
    if (windows && g_window && GetCursorPos(&p) && ScreenToClient(g_window, &p)) {
        x = static_cast<float>(p.x);
        y = static_cast<float>(p.y);
    } else if (Invoke<int>(0x580417101DDB492F, 0, kCursorAccept) || Invoke<int>(0x91AEF906BCA88877, 0, kCursorAccept)) {   // IS_(DISABLED_)CONTROL_JUST_PRESSED
        x = Invoke<float>(0x11E65974A982637C, 0, kCursorX) * g_screen.width;            // GET_DISABLED_CONTROL_NORMAL
        y = Invoke<float>(0x11E65974A982637C, 0, kCursorY) * g_screen.height;
    } else {
        return 0;
    }
    const int key = KeyAt(x, y);
    Log(now, "click at %.0f, %.0f (%s, %llu ms): %d", x, y, windows ? "windows" : "game", real % 100000, key);
    return key;
}

// Plays menu sounds the way the crafting script does: each with its own sound id, so quick clicks overlap instead of
// cutting each other off. Ids are given back when their sound has ended; the oldest is stopped if all are in use.
class Sounds {
public:
    void Play(const char* name) {
        Update();
        if (count_ == kMost) { Invoke<void>(0x3210BCB36AF7621B, ids_[0]); Free(0); }                  // _STOP_SOUND_WITH_ID
        const int id = Invoke<int>(0x430386FE9BF80B45);                                                  // GET_SOUND_ID
        if (id == -1) return;
        Invoke<void>(0xCE5D0FFE83939AF1, id, name, "SSCRFT_Sounds", true);                              // _PLAY_SOUND_FRONTEND_WITH_SOUND_ID
        ids_[count_++] = id;
    }
    void Update() {
        for (int i = count_ - 1; i >= 0; --i)
            if (Invoke<int>(0x84848E1C0FC67DBB, ids_[i])) Free(i);                                     // _HAS_SOUND_ID_FINISHED
    }
private:
    static constexpr int kMost = 8;
    void Free(int i) {
        Invoke<void>(0x353FC880830B88FA, ids_[i]);                                                     // RELEASE_SOUND_ID
        for (int j = i + 1; j < count_; ++j) ids_[j - 1] = ids_[j];
        --count_;
    }
    int ids_[kMost] = {}, count_ = 0;
};

// The key of the amount line under the game's cursor (-1, 1 or 0), read from Windows like the clicks.
int Hovered() {
    POINT p{};
    if (!g_window || !GameInFront() || !GetCursorPos(&p) || !ScreenToClient(g_window, &p)) return 0;
    return KeyAt(static_cast<float>(p.x), static_cast<float>(p.y));
}

// The amount key held down now: the mouse button on A or D, or the key itself. The game shows its own hints pressed for as
// long as they are held (measured in a 60 FPS recording, 2026-12-21).
int Holding() {
    if (!GameInFront()) return 0;
    const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
    if (GetAsyncKeyState(button) & 0x8000) { if (const int key = Hovered()) return key; }
    if (GetAsyncKeyState(g_keyMore) & 0x8000) return 1;
    if (GetAsyncKeyState(g_keyLess) & 0x8000) return -1;
    return 0;
}

// pressed: -1 or 1 shows that key pressed for a moment, as the game does with its own hints.
void DrawAmount(int amount, bool pad, int pressed) {
    const bool own = pad && icons::Loaded();
    static int logged = -1;
    if (pad && logged != static_cast<int>(own)) { logged = own; Log(GameTimer(), "controller icons: %s", own ? "the game's own" : "drawn by the mod"); }
    float width = own ? kKey : pad ? kPlateWidth : keynames::Width(g_keyLess, kKey);          // of the left one; the game gives its icons the room of a key
    float more = g_cfg.lineRight - width / 2, less = more - (pad && !own ? kPlateDistance : kDistance);
    if (!pad) {                                                             // the keys can be wider than a square, each on its own
        const float moreWidth = keynames::Width(g_keyMore, kKey);
        more = g_cfg.lineRight - moreWidth / 2;
        less = g_cfg.lineRight - moreWidth - (kDistance - kKey) - width / 2;
    }
    if (pad) {
        PadKey(g_cfg.pad.less, less, g_cfg.lineY, pressed < 0);
        PadKey(g_cfg.pad.more, more, g_cfg.lineY, pressed > 0);
    } else {
        Key(g_keyLess, less, g_cfg.lineY, pressed < 0);
        Key(g_keyMore, more, g_cfg.lineY, pressed > 0);
    }
    const std::string text = cq::Format(Tr(cq::Msg::Amount), amount);
    Text(text.c_str(), less - width / 2 - kGap, g_cfg.lineY);
}

// Stands above the game's own hints, which take one or two rows.
void DrawStop(int rows, bool pad) {
    const float y = g_cfg.stopY - static_cast<float>(rows - 1) * kRow, width = pad ? kKey : keynames::Width(g_keyStop, kKey), x = g_cfg.lineRight - width / 2;
    if (pad) PadKey(g_cfg.pad.stop, x, y);
    else Key(g_keyStop, x, y);
    Text(Tr(cq::Msg::Stop), x - width / 2 - kGap, y);
}

}  // namespace keys

#ifdef CQ_BULK
#include "bulk.h"
#endif

void ScriptMain() {
    LoadConfig();
    LoadLooks();
    g_log = _fsopen((g_base + ".log").c_str(), "w", _SH_DENYWR);     // readable while the game runs
    const std::string version = GameVersion();
    Log(GameTimer(), "Campfire Queue 0.10.0%s, game %s, amount keys %d and %d, controller %s, %s and %s", kVersionName, version.c_str(), g_keyLess, g_keyMore,
        cq::kPadButtons[g_cfg.pad.less].name, cq::kPadButtons[g_cfg.pad.more].name, cq::kPadButtons[g_cfg.pad.stop].name);
#ifdef CQ_BULK
    Log(GameTimer(), "The Bulk version: the game makes the first one, and the mod adds the rest at once");
    bulk::Watch watch;
    int menuCount = -1;                          // what the menu says there is room and materials for
    bool blocked = false, allMade = false;       // "craft another" is off; everything there was room and materials for has been made
    bool inOneGo = false;                        // the whole amount was made at once
#endif
    if (g_cfg.checkVersion && version != "1.0.1491.50") {
        Log(GameTimer(), "OFF: built for 1.0.1491.50. The prompt table may have moved.");
        while (true) scriptWait(1000);      // a script's main must never return to ScriptHook
    }

    cq::PhaseTracker tracker;
    cq::Queue queue;
    Presser presser;
    Messages messages;
    RecipeLimit limit;
    Pad pad;
    keys::Sounds sounds;
    keys::MouseButton mouseLess, mouseMore, mouseStop;
    cq::Phase last = cq::Phase::None;
    bool canCraft = false, noFire = false, craftOff = false, tableOk = false, tableLogged = false, fromMenu = false, hintsWork = false, wasFaster = false, languageLogged = false;
    int held = 0, waitUntil = 0, waitItem = 0;      // presses right after a move wait for the game to select the new recipe
    int queueStart = 0, nextCheck = 0, amount = 1, most = cq::Queue::kMaxUnknown;
    ULONGLONG nextRealCheck = 0;

    while (true) {
        scriptWait(0);
        const int now = GameTimer();
        // The game's timer runs ten times slower in the crafting menu (measured 2026-12-21), so what the player waits for is real time.
        const int real = static_cast<int>(GetTickCount64() & 0x3FFFFFFF);
        static int pressKey = 0;                     // the amount key last pressed, shown pressed until pressUntil
        static ULONGLONG pressUntil = 0;             // Windows time: the game's timer runs slow in the crafting menu
        int steps = g_steps.exchange(0);
        bool stop = g_stop.exchange(false), moved = g_moved.exchange(false);
        auto say = [&](const char* text) { messages.Show(text, real, 4000); };

        // Without a fire the script starts together with the menu, where the game's timer is slow, so real time counts too.
        if (now >= nextCheck || GetTickCount64() >= nextRealCheck) {
            nextCheck = now + 500;
            nextRealCheck = GetTickCount64() + 250;
            if (last == cq::Phase::Menu || queue.Active()) { LoadLooks(); ReadScreen(now); }
            const int language = Language();
            if (language != g_lang || !languageLogged) { Log(now, "language %s", cq::LanguageCode(language)); languageLogged = true; }
            g_lang = language;
            const bool simple = ScriptRuns(kSimpleCrafting);
            if (simple != noFire) Log(now, simple ? "crafting without a fire: begins" : "crafting without a fire: ends");
            noFire = simple;
            canCraft = noFire || ScriptRuns(kPlayerCamp) || ScriptRuns(kInteractiveCampfire);
            if (canCraft && !tableOk) {
                int header;
                tableOk = TableLooksRight(header);
                if (tableOk || !tableLogged) Log(now, "prompt table header %d: %s", header, tableOk ? "ok" : "unexpected, staying off");
                tableLogged = true;
            }
        }
#ifdef CQ_BULK
        if (!canCraft || !tableOk) {
            watch.Cancel();
            watch.Frame(false, true, "crafting ended", now);
            blocked = allMade = false;
        }
#endif
        if (!canCraft || !tableOk) {
            if (queue.Active()) {
                queue.End(cq::Stop::LeftCrafting);
                Log(now, "%s", cq::Text(queue.LastStop()));
                say(StopText(queue.LastStop()));
            }
            last = tracker.Update({});
            presser.Release();
            amount = 1;
            fromMenu = false;
            messages.Update(real);
            continue;
        }

        const bool usingPad = Pad::InUse();
        const cq::PadInput input = pad.Read(usingPad, real);
        steps += input.steps;
        stop |= input.stop;
        moved |= input.moved;
        steps += (mouseMore.Presses(g_keyMore) - mouseLess.Presses(g_keyLess)) * Step();
        stop |= mouseStop.Presses(g_keyStop) > 0;

        const std::vector<cq::Prompt> prompts = ReadPrompts();
        const cq::Phase phase = tracker.Update(prompts);
        if (phase != last) {
            std::string detail;
            char part[48];
            for (const cq::Prompt& p : prompts) {
                snprintf(part, sizeof(part), " %08X/p%d%s%s", p.control, p.priority, p.enabled ? "" : "/off", p.autoFill ? "/fill" : "");
                detail += part;
            }
            Log(now, "phase %s -> %s |%s", cq::Name(last), cq::Name(phase), detail.c_str());
            last = phase;
            if (phase == cq::Phase::Menu) limit.Reset();
        }

        if (phase == cq::Phase::Idle) { amount = 1; fromMenu = false; }
        if (phase == cq::Phase::Menu) {
            fromMenu = true;
            if (moved) { waitUntil = real + 400; waitItem = limit.Item(); }
            const int possible = limit.Read(now);
#ifdef CQ_BULK
            menuCount = possible;
#endif
            most = possible < 0 ? cq::Queue::kMaxUnknown : (std::max)(possible, 1);
            // Without a fire the menu also lists recipes that need one, with or without the materials. The amount hides when the game's Craft is off.
            craftOff = noFire && std::none_of(prompts.begin(), prompts.end(), [](const cq::Prompt& p) { return p.control == cq::control::MenuAccept && p.enabled; });
            if (!usingPad && !craftOff) {
                steps += keys::Clicked(now) * Step();            // a click on A or D counts as the key
                if (keys::Hovered()) Invoke<void>(0x7F5858AAB5A58CCE, 11);   // SET_MOUSE_CURSOR_STYLE: the pointing hand, as on the game's hints
            }
            if (steps) {
                pressKey = steps > 0 ? 1 : -1;
                pressUntil = GetTickCount64() + 50;      // a quick tap still shows; short, so fast clicks pulse like the game's hints
            }
            const int before = amount;
            int applied = 0;                                  // steps the player gave that reach the amount this frame
            held += steps;
            if (real >= waitUntil || limit.Item() != waitItem) {
                waitUntil = 0;
                if (craftOff) held = 0;
                if (held > 0 && amount >= most) say(Tr(cq::Msg::NoRoom));
                applied = held;
                amount += held;
                held = 0;
            }
            amount = craftOff ? 1 : std::clamp(amount, 1, most);
#ifdef CQ_BULK
            watch.Menu(limit.Item(), limit.Costs(), now, real);
#endif
            if (applied && amount != before) sounds.Play(amount > before ? "Nav_Right" : "Nav_Left");   // the recipe arrows' sound, only when the amount moves
        } else {
            held = waitUntil = 0;
        }

#ifdef CQ_BULK
        if (phase != cq::Phase::Menu) watch.Frame(phase == cq::Phase::Working || phase == cq::Phase::StowReady, false, cq::Name(phase), now);
#endif

        const bool hints = std::any_of(prompts.begin(), prompts.end(), [](const cq::Prompt& p) { return p.active; });
        if (hints && phase == cq::Phase::Working) hintsWork = true;

        const bool wasActive = queue.Active();
        int before = wasActive ? queue.Current() : 0;
        // The recipe was started from the menu. Coffee gives no phase, so it never gets here.
        if (fromMenu && phase == cq::Phase::Working) {
            fromMenu = false;
#ifdef CQ_BULK
            // Only when the menu says how many there is room for.
            watch.Start(now, amount, amount > 1 && !wasActive && menuCount >= amount);
#endif
            if (amount > 1 && !wasActive) { queue.Start(amount, phase, now); queueStart = now; Log(now, "queue of %d", amount); }
        }
#ifdef CQ_BULK
        if (watch.Pending()) stop = false;       // one animation, so there is nothing to stop. It is back when they are made one by one
#endif
        if (wasActive && stop && queue.Current() < queue.Target()) {
            queue.End(cq::Stop::Asked);      // the player puts the item away or uses it
        }

        cq::Phase seen = phase;                  // what the queue is told
        bool quiet = false;                      // all in one go: no count, no stop line and no "Done"
#ifdef CQ_BULK
        if (phase == cq::Phase::Menu || phase == cq::Phase::Idle) allMade = false;
        if (!queue.Active()) watch.Cancel();
        else if (const int made = watch.MakeRest(queue.Target() - queue.Current(), now, [] { BlockAnother(true); scriptWait(0); })) {
            queue.Skip(made);
            before = queue.Current();
            allMade = before >= most;
            inOneGo = before == queue.Target();
        }
        if (watch.Pending() || phase == cq::Phase::Menu) inOneGo = false;
        quiet = watch.Pending() || inOneGo;
        const bool block = phase > cq::Phase::Menu && (watch.Pending() || allMade || watch.UsedUp());
        if (block || blocked) BlockAnother(block);
        if (block != blocked) Log(now, block ? "craft another: off" : "craft another: on");
        blocked = block;
        if (watch.Pending()) {
            if (phase >= cq::Phase::AgainReady) seen = cq::Phase::Working;       // nothing to press before the rest are made
        } else if (block && queue.Current() < queue.Target()) {
            quiet = true;
            if (phase == cq::Phase::AgainReady) seen = cq::Phase::AgainBlocked;
            if (phase == cq::Phase::AmmoReady) seen = cq::Phase::AmmoBlocked;
        }
#endif

        // Holds the game's own "craft faster" button down for as long as it can be held.
        const bool faster = g_cfg.fastCraft && phase == cq::Phase::Working &&
                            std::any_of(prompts.begin(), prompts.end(), [](const cq::Prompt& p) { return p.autoFill && p.enabled; });
        if (faster) SetControl(cq::control::ContextA);
        if (faster != wasFaster) Log(now, faster ? "craft faster: held" : "craft faster: released");
        wasFaster = faster;

        const cq::Action action = queue.Tick(seen, now);
        presser.Update(action, queue.PressingMs(now), now);
        if (queue.Active() && queue.Current() != before) {
            Log(now, "crafting %d of %d", queue.Current(), queue.Target());
            if (!quiet) say(cq::Format(Tr(cq::Msg::Crafting), queue.Current(), queue.Target()).c_str());
        }
        if (wasActive && !queue.Active()) {
            Log(now, "%s (%d of %d)", cq::Text(queue.LastStop()), queue.Current(), queue.Target());
            if (!quiet || queue.LastStop() != cq::Stop::Done) say(StopText(queue.LastStop()));
        }

        if (phase == cq::Phase::Menu && !craftOff) {
            const int holding = usingPad ? input.holding : keys::Holding();
            keys::DrawAmount(amount, usingPad, holding ? holding : GetTickCount64() < pressUntil ? pressKey : 0);
        } else if (phase != cq::Phase::Menu && phase != cq::Phase::Idle && phase != cq::Phase::None && !quiet && queue.Active() && queue.Current() < queue.Target() &&
                   (hints || (!hintsWork && now - queueStart >= g_cfg.stopDelay))) {      // together with the game's own hints
            keys::DrawStop(prompts.size() > 1 ? 2 : 1, usingPad);
        }
        messages.Update(real);
    }
}

void OnKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUp) {
    if (isUp) return;       // repeats while the key is held count too, so a large number is quick to set
    if (static_cast<int>(key) == g_keyMore) g_steps += Step();
    else if (static_cast<int>(key) == g_keyLess) g_steps -= Step();
    else if (static_cast<int>(key) == g_keyStop) g_stop = true;
    else if (key == VK_UP || key == VK_DOWN || key == 'W' || key == 'S' || key == 'Q' || key == 'E') g_moved = true;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        char path[MAX_PATH];
        GetModuleFileNameA(module, path, MAX_PATH);
        g_base = path;
        g_base.resize(g_base.find_last_of('.'));
        DisableThreadLibraryCalls(module);
        scriptRegister(module, ScriptMain);
        keyboardHandlerRegister(OnKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKey);
        scriptUnregister(module);
    }
    return TRUE;
}
