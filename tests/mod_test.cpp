// Runs the built CampfireQueue.asi against the fake ScriptHook.
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "fake.h"

#pragma comment(lib, "user32.lib")

extern "C" __declspec(dllimport) void FakeRun(const FakeScenario*, FakeResult*);
static int failures;
static bool bulk;                       // the Bulk version is being tested

// The mod asks Windows whether Shift is held. The test answers in its place, through the mod's import table.
static bool g_shift;
static SHORT WINAPI FakeKeyState(int key) { return key == VK_SHIFT ? static_cast<SHORT>(g_shift ? 0x8000 : 0) : GetAsyncKeyState(key); }
static bool FakeShift(HMODULE mod, bool held) {
    g_shift = held;
    auto* base = reinterpret_cast<BYTE*>(mod);
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* import = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    const auto real = reinterpret_cast<ULONGLONG>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetAsyncKeyState"));
    for (; import->Name; ++import)
        for (auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + import->FirstThunk); thunk->u1.Function; ++thunk) {
            DWORD old;
            if (thunk->u1.Function != real || !VirtualProtect(thunk, sizeof(*thunk), PAGE_READWRITE, &old)) continue;
            thunk->u1.Function = reinterpret_cast<ULONGLONG>(&FakeKeyState);
            VirtualProtect(thunk, sizeof(*thunk), old, &old);
            return true;
        }
    printf("FAIL the mod does not ask for Shift\n");
    ++failures;
    return false;
}

// made: how many the player ends with, and the last one if it was begun and not finished.
static FakeResult Run(const char* name, const FakeScenario& s, int made, const char* text, bool version = false) {
    char ini[MAX_PATH];
    GetFullPathNameA("CampfireQueue.ini", MAX_PATH, ini, nullptr);
    WritePrivateProfileStringA("General", "check_version", version ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "text_style", s.textStyle, ini);
    WritePrivateProfileStringA("General", "pad_buttons", s.playStation ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "less_key", std::to_string(s.keyLess).c_str(), ini);
    WritePrivateProfileStringA("General", "more_key", std::to_string(s.keyMore).c_str(), ini);
    WritePrivateProfileStringA("General", "shift_step", s.shiftStep, ini);
    WritePrivateProfileStringA("General", "pad_less", s.padLess, ini);
    WritePrivateProfileStringA("General", "pad_more", s.padMore, ini);
    WritePrivateProfileStringA("General", "pad_stop", s.padStop, ini);
    WritePrivateProfileStringA("General", "fast_craft", s.fast ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "language", s.iniLanguage, ini);
    WritePrivateProfileStringA("General", "key_fallback", "0", ini);   // the test must never send real keys
    char asi[MAX_PATH];
    GetFullPathNameA("CampfireQueue.asi", MAX_PATH, asi, nullptr);
    HMODULE mod = LoadLibraryA(asi);
    FakeResult r{};
    const std::string done = text;
    if (mod && FakeShift(mod, s.shift)) { FakeRun(&s, &r); }
    if (mod) FreeLibrary(mod);
    // In the default version the game makes every one. In the Bulk version it may make fewer, but the player gets as many.
    const int total = bulk ? (std::max)(r.items, r.made) : r.made;
    // Made at once: the game's notice says how many, and there is no count, no stop line and no "Done".
    const bool atOnce = bulk && r.items > r.made;
    if (atOnce && (done == "Done" || done == "Готово")) text = "";
    char notice[64] = "";
    if (atOnce) sprintf_s(notice, "%dx Item", r.items);
    if (strcmp(r.notice, notice) || r.notices != (atOnce ? 1 : 0) || r.cleared != r.notices || (atOnce && total == made && r.stops)) {
        printf("FAIL notice \"%s\" (%d, cleared %d), wanted \"%s\", stop lines %d\n", r.notice, r.notices, r.cleared, notice, r.stops);
        ++failures;
    }
    const bool ok = mod && total == made && r.stray == 0 && r.free == 0 && r.items <= r.counted && r.materials == 2 * (s.materials - total) && r.posts <= made + 5 && strcmp(r.text, text) == 0;
    printf("%s %-34s made %d/%d (%d by the game), presses %d, stray %d, \"%s\", line \"%s\"\n", ok ? "ok  " : "FAIL", name, total, made, r.made, r.presses, r.stray, r.text, r.line);
    if (!ok) ++failures;
    return r;
}

// What the Bulk version logged in the last run.
static void Logged(const char* text) {
    if (!bulk) return;
    FILE* f = nullptr;
    std::string log;
    char part[512];
    if (!fopen_s(&f, "CampfireQueue.log", "r") && f) {
        while (fgets(part, sizeof(part), f)) log += part;
        fclose(f);
    }
    if (log.find(text) != std::string::npos) return;
    printf("FAIL the log does not say: %s\n", text);
    ++failures;
}

static void Check(bool ok, const char* what) {
    if (ok) return;
    printf("FAIL %s\n", what);
    ++failures;
}

// Only the Bulk version: one craft by the game, and the rest at once.
static void BulkRuns() {
    FakeScenario s;
    FakeResult r = Run("bulk: food, 5", s, 5, "Done");
    Check(r.made == 1 && r.items == 5 && r.counted == 5 && r.presses == 1, "not one craft for all five, or not counted");
    Check(r.experience == 25, "the experience is not that of five");
    Logged("bulk: 4 more in one go, experience +4");
    s.experience = 1097; r = Run("bulk: the last level is near", s, 5, "Done");
    Check(r.experience == 1100, "more experience than the game gives");
    s.experience = 1132; r = Run("bulk: the last level is reached", s, 5, "Done");
    Check(r.experience == 1132, "experience after the last level");
    s = {}; s.recipe = FakeAmmo; r = Run("bulk: ammo, 5", s, 5, "Done");
    Check(r.made == 1 && r.items == 5 && r.counted == 5 && !r.presses && r.experience == 20, "ammo: not one craft for all five, or experience");
    s.noFire = true; s.more = 19; r = Run("bulk: no fire, 20", s, 20, "Done");
    Check(r.made == 1 && r.items == 20 && r.counted == 20, "no fire: not one craft for all twenty");
    s = {}; s.recipe = FakeBait; r = Run("bulk: recipe without stow", s, 5, "Done");
    Check(r.made == 1 && r.items == 5, "without stow: not one craft for all five");
    // The game has decided that another can be made before the mod takes the materials.
    s = {}; s.materials = 5; s.count = "5"; s.greedy = true; r = Run("bulk: nothing for free, food", s, 5, "Done");
    Check(r.made == 1, "another was made");
    s.recipe = FakeAmmo; r = Run("bulk: nothing for free, ammo", s, 5, "Done");
    Check(r.made == 1, "another was made");
    s.noFire = true; r = Run("bulk: nothing for free, no fire", s, 5, "Done");
    Check(r.made == 1, "another was made");
    // What cannot be made in one go is made one by one, and nothing is lost.
    s = {}; s.eaten = true; r = Run("bulk: the player eats them", s, 5, "Done");
    Check(r.made == 5 && r.items == 0 && r.counted == 5, "eaten: not one by one");
    s = {}; s.refuseAdd = true; r = Run("bulk: the game refuses to add", s, 5, "Done");
    Check(r.made == 5 && r.counted == 5 && r.experience == 25, "refused: not one by one");
    s = {}; s.refuseTake = true; r = Run("bulk: the game refuses to take", s, 5, "Done");
    Check(r.made == 5 && r.counted == 5, "nothing taken: not put back, or not one by one");
    s = {}; s.cargo = true; r = Run("bulk: the materials are on the horse", s, 5, "Done");
    Check(r.made == 5 && r.counted == 5, "on the horse: not one by one");
    Logged("bulk: one by one: the materials did not come from the satchel");
    s = {}; s.stopAt = 5000; r = Run("bulk: F does nothing during the one", s, 5, "Done");
    Check(r.made == 1, "F stopped it");
    // Made one by one, the count and the stop line are back.
    s = {}; s.cargo = true; s.stopAt = 25000; r = Run("bulk: one by one, stopped during item 2", s, 2, "Stopped after this one");
    Check(r.stops && r.made == 2, "no stop line, or not stopped");
}

// arguments: which half of the runs, 0 or 1 (both without), and "bulk"
int main(int argc, char** argv) {
    bulk = argc > 2;
    const int half = argc > 1 ? atoi(argv[1]) : -1;
    // Runs with s.cargo = bulk are about the count and the stop line, which the Bulk version only has when it makes them one by one.
    FakeScenario s;
    FakeResult r;
  if (half != 1) {
    if (bulk) BulkRuns();
    r = Run("food, 5", s, 5, "Done");
    Logged("takes 2 of 00000384");
    Logged("in all: made 5, item +5, as expected for cost 0000004D, Dead Eye experience +5 (+1 each by the script)");
    if (r.stowed != (bulk ? 1 : 5)) { printf("FAIL stowed %d\n", r.stowed); ++failures; }
    const int slow = r.firstStow;
    s = {}; s.fast = true; r = Run("craft faster", s, 5, "Done");
    if (r.firstStow > slow - 5000) { printf("FAIL not faster: %d, was %d\n", r.firstStow, slow); ++failures; }
    s = {}; s.fast = true; s.more = 0; Run("craft faster, one item", s, 1, "");
    s = {}; s.cargo = bulk; s.pad = true; r = Run("the lines on a controller", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.rings || !r.discs || r.pressed) { printf("FAIL controller icons\n"); ++failures; }
    s.playStation = true; r = Run("the lines on PlayStation", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.rings) { printf("FAIL PlayStation icons\n"); ++failures; }
    s = {}; s.cargo = bulk; s.pad = true; s.padLess = "LB"; s.padMore = "RS"; s.padStop = "Y"; r = Run("other controller buttons", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.padKeys || !r.discs) { printf("FAIL other controller buttons\n"); ++failures; }
    // Without the game's icons the mod draws its own.
    s = {}; s.cargo = bulk; s.pad = true; s.noIcons = true; r = Run("a controller, no game icons", s, 5, "Done");
    if (!r.padKeys || r.rings || r.amountIcons || r.discs) { printf("FAIL drawn controller buttons\n"); ++failures; }
    s.playStation = true; r = Run("PlayStation, no game icons", s, 5, "Done");
    if (!r.padKeys || !r.rings || r.amountIcons) { printf("FAIL drawn PlayStation buttons\n"); ++failures; }
    s = {}; s.keyLess = VK_SUBTRACT; s.keyMore = VK_ADD; s.nameLess = "Num -"; s.nameMore = "Num +"; Run("numpad keys", s, 5, "Done");
    s = {}; s.keyLess = VK_XBUTTON1; s.keyMore = VK_XBUTTON2; s.nameLess = "M4"; s.nameMore = "M5"; r = Run("the side buttons of a mouse", s, 5, "Done");
    if (!r.amountIcons) { printf("FAIL mouse icons\n"); ++failures; }
    s.noIcons = true; r = Run("a mouse, no game icons", s, 5, "Done");
    if (r.amountIcons) { printf("FAIL mouse icons that cannot be loaded\n"); ++failures; }
    s = {}; s.keyLess = VK_SPACE; s.keyMore = 999; s.nameLess = "Space"; Run("space, and a number that is no key", s, 5, "Done");
    s = {}; s.shift = true; s.more = 1; Run("one press with Shift", s, 11, "Done");
    s = {}; s.shift = true; s.more = -1; Run("Shift never goes below 1", s, 1, "");
    s = {}; s.shift = true; s.more = 2; s.count = "15"; Run("Shift stops at the room", s, 15, "Done");
    s = {}; s.shift = true; s.shiftStep = "5"; s.more = 2; s.lateFocus = true; Run("shift_step=5, right after a move", s, 11, "Done");
    s = {}; s.shift = true; s.keyLess = VK_SHIFT; s.nameLess = "Shift"; Run("Shift as an amount key does not jump", s, 5, "Done");
    s = {}; s.more = 9; Run("food, 10", s, 10, "Done");
    s = {}; s.materials = 3; Run("food, only 3 materials", s, 3, "Stopped: no materials or satchel full");
    s = {}; s.recipe = FakeBait; Run("recipe without stow", s, 5, "Done");
    s = {}; s.recipe = FakeAmmo; Run("ammo, 5", s, 5, "Done");
    Logged("in all: made 5, item +5, as expected for cost 0000004D, Dead Eye experience +0");
    s = {}; s.recipe = FakeAmmo; s.ammoWindow = 150; Run("ammo, short window", s, 5, "Done");
    s = {}; s.recipe = FakeAmmo; s.materials = 2; Run("ammo, only 2 materials", s, 2, "Stopped: no materials or satchel full");
  }
  if (half != 0) {
    // Crafting without a fire: another script with the same menu, and the same course as ammo at the fire.
    s = {}; s.noFire = true; s.recipe = FakeAmmo; r = Run("no fire, 5", s, 5, "Done");
    if (strcmp(r.line, "Amount: 5")) { printf("FAIL line %s\n", r.line); ++failures; }
    s.materials = 2; Run("no fire, only 2 materials", s, 2, "Stopped: no materials or satchel full");
    s = {}; s.noFire = true; s.recipe = FakeAmmo; s.more = 0; r = Run("no fire, amount left at 1", s, 1, "");
    Logged("in all: made 1, item +1, as expected");
    if (r.presses) ++failures;
    s = {}; s.noFire = true; s.recipe = FakeAmmo; s.cargo = bulk; s.leaveAt = 8500; Run("no fire, left during item 2", s, 2, "Stopped: left crafting");
    s = {}; s.noFire = s.needsFire = true; s.clicksMore = 2; r = Run("no fire, the recipe needs one", s, 0, "");
    if (r.line[0] || r.presses || r.boxes || r.sounds) { printf("FAIL the amount shows for a recipe that needs a fire\n"); ++failures; }
    s.count = "0"; r = Run("no fire, and no materials either", s, 0, "");
    if (r.line[0] || r.presses || r.boxes || r.sounds) { printf("FAIL the amount shows without materials\n"); ++failures; }
    s = {}; s.cargo = bulk; s.stopAt = 25000; r = Run("stopped during item 2", s, 2, "Stopped after this one");
    if (!r.stops || r.presses != 2) { printf("FAIL no stop line\n"); ++failures; }
    s = {}; s.changeAt = 25000; Run("D while crafting does nothing", s, 5, "Done");
    s = {}; s.more = 9; s.count = "3"; r = Run("room for 3, asked for 10", s, 3, "Done");
    if (strcmp(r.line, "Amount: 3")) { printf("FAIL line %s\n", r.line); ++failures; }
    s = {}; s.count = reinterpret_cast<const char*>(16); Run("count cannot be read", s, 5, "Done");
    // The game's own limit is the only one, also above 99. The mod's 99 is for when it cannot be read.
    s = {}; s.recipe = FakeAmmo; s.materials = 200; s.more = 199; s.count = "150"; s.endAt = 900000; r = Run("room for 150, asked for 200", s, 150, "Done");
    if (strcmp(r.line, "Amount: 150")) { printf("FAIL line %s\n", r.line); ++failures; }
    s.count = reinterpret_cast<const char*>(16); r = Run("no count, asked for 200", s, 99, "Done");
    if (strcmp(r.line, "Amount: 99")) { printf("FAIL line %s\n", r.line); ++failures; }
    // With the mod Crafting Stock the menu's number is how many the player has. The limit is still the materials and the room.
    s = {}; s.stock = true; s.owned = 0; r = Run("Crafting Stock, none owned", s, 5, "Done");
    Check(!strcmp(r.line, "Amount: 5"), "Crafting Stock: the amount");
    s.materials = 3; r = Run("Crafting Stock, 3 materials", s, 3, "Done");
    Check(!strcmp(r.line, "Amount: 3"), "Crafting Stock: more than the materials");
    s = {}; s.stock = true; s.owned = 8; s.most = 10; s.more = 9; r = Run("Crafting Stock, room for 2", s, 2, "Done");
    Check(!strcmp(r.line, "Amount: 2"), "Crafting Stock: more than the room");
    s = {}; s.stock = true; s.owned = 0; s.recipe = FakeAmmo; Run("Crafting Stock, ammo", s, 5, "Done");
    s = {}; s.stock = true; s.owned = 0; s.most = 4; s.tip = "Poor quality meat can't be seasoned"; Run("Crafting Stock, a text without a number", s, 4, "Done");
    s = {}; s.stock = s.needsFire = true; s.owned = 0; s.tip = "You do not have enough ingredients"; r = Run("Crafting Stock, not enough ingredients", s, 0, "No materials or satchel room for more");
    Check(!strcmp(r.line, "Amount: 1") && !r.presses, "Crafting Stock: the amount goes up without ingredients");
    s = {}; s.cargo = bulk; s.hintsUnknown = true; r = Run("hints not reported", s, 5, "Done");
    if (!r.stops) { printf("FAIL no stop line\n"); ++failures; }
    s = {}; s.lateFocus = true; Run("amount set right after a move", s, 5, "Done");
    s = {}; s.cargo = bulk; s.textStyle = "1"; r = Run("the game's own messages", s, 5, "Done");
    if (!r.posts) { printf("FAIL no posts\n"); ++failures; }
    s = {}; s.more = -3; r = Run("never below 1", s, 1, "");
    if (r.presses) ++failures;
    s = {}; s.cargo = bulk; s.leaveAt = 25000; Run("left the fire during item 2", s, 2, "Stopped: left crafting");
    s = {}; s.ignoreControls = true; Run("game ignores the presses", s, 1, "Stopped: the game did not react");
    s = {}; s.more = 0; r = Run("amount left at 1", s, 1, "");
    if (r.stops) ++failures;
    if (r.presses) ++failures;
    s = {}; s.recipe = FakeCoffee; r = Run("coffee is left alone", s, 0, "");
    if (r.presses) ++failures;
    s = {}; s.badTable = true; r = Run("unexpected prompt table", s, 1, "");
    if (r.presses) ++failures;
    // Left clicks on the A and D keys count as the keys; clicks beside them, and clicks with a controller in use, do nothing.
    s = {}; s.more = 0; s.clicksMore = 3; r = Run("three clicks on D", s, 4, "Done");
    if (strcmp(r.line, "Amount: 4")) { printf("FAIL line %s\n", r.line); ++failures; }
    if (!r.pressed) { printf("FAIL the clicked key is never shown pressed\n"); ++failures; }
    if (r.sounds != 3) { printf("FAIL %d sounds for three clicks\n", r.sounds); ++failures; }
    s = {}; s.clicksLess = 2; r = Run("keys to 5, two clicks on A", s, 3, "Done");
    s = {}; s.more = 0; s.clicksOff = 4; r = Run("clicks beside the keys", s, 1, "");
    if (r.presses || r.pressed || r.sounds) ++failures;
    s = {}; s.more = 0; s.clicksMore = 3; s.count = "2"; r = Run("clicks stop at the room", s, 2, bulk ? "No materials or satchel room for more" : "Done");
    if (r.sounds != 1) { printf("FAIL %d sounds; only the click that moved the amount should sound\n", r.sounds); ++failures; }
    s = {}; s.pad = true; s.more = 0; s.clicksMore = 3; r = Run("clicks with a controller in use", s, 1, "");
    if (r.presses) ++failures;
    // The texts follow the game's language, and language= in the ini wins over it.
    s = {}; s.language = 2; s.stopWord = "Stopp"; s.amountWord = "Menge"; s.cargo = bulk; s.stopAt = 25000;
    r = Run("German", s, 2, "Stopp nach diesem");
    if (strcmp(r.line, "Menge: 5") || !r.stops) { printf("FAIL German line %s\n", r.line); ++failures; }
    s = {}; s.language = 10; s.stopWord = "中止"; s.amountWord = "数量"; s.cargo = bulk; s.stopAt = 25000;
    r = Run("Japanese", s, 2, "これで中止します");
    if (strcmp(r.line, "数量: 5") || !r.stops) { printf("FAIL Japanese line %s\n", r.line); ++failures; }
    s = {}; s.language = 12; s.stopWord = "停止"; s.amountWord = "数量"; s.materials = 3; Run("Simplified Chinese", s, 3, "已停止：材料不足或背包已满");
    s = {}; s.language = 7; s.iniLanguage = "en"; Run("language=en on a Russian game", s, 5, "Done");
    s = {}; s.iniLanguage = "ru"; s.stopWord = "Стоп"; s.amountWord = "Количество"; r = Run("language=ru on an English game", s, 5, "Готово");
    if (strcmp(r.line, "Количество: 5")) { printf("FAIL Russian line %s\n", r.line); ++failures; }
    s = {}; r = Run("wrong game version", s, 1, "", true);
    if (r.presses) ++failures;
  }
    printf(failures ? "%d FAILED\n" : "mod test: all passed\n", failures);
    return failures != 0;
}
