// Runs the built CampfireQueue.asi against the fake ScriptHook.
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "fake.h"

extern "C" __declspec(dllimport) void FakeRun(const FakeScenario*, FakeResult*);
static int failures;

static FakeResult Run(const char* name, const FakeScenario& s, int made, const char* text, bool version = false) {
    char ini[MAX_PATH];
    GetFullPathNameA("CampfireQueue.ini", MAX_PATH, ini, nullptr);
    WritePrivateProfileStringA("General", "check_version", version ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "text_style", s.textStyle, ini);
    WritePrivateProfileStringA("General", "pad_buttons", s.playStation ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "less_key", std::to_string(s.keyLess).c_str(), ini);
    WritePrivateProfileStringA("General", "more_key", std::to_string(s.keyMore).c_str(), ini);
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
    if (mod) { FakeRun(&s, &r); FreeLibrary(mod); }
    const bool ok = mod && r.made == made && r.stray == 0 && r.posts <= made + 5 && strcmp(r.text, text) == 0;
    printf("%s %-34s made %d/%d, presses %d, stray %d, \"%s\", line \"%s\"\n", ok ? "ok  " : "FAIL", name, r.made, made, r.presses, r.stray, r.text, r.line);
    if (!ok) ++failures;
    return r;
}

int main() {
    FakeScenario s;
    FakeResult r = Run("food, 5", s, 5, "Done");
    if (r.stowed != 5) { printf("FAIL stowed %d\n", r.stowed); ++failures; }
    const int slow = r.firstStow;
    s = {}; s.fast = true; r = Run("craft faster", s, 5, "Done");
    if (r.firstStow > slow - 5000) { printf("FAIL not faster: %d, was %d\n", r.firstStow, slow); ++failures; }
    s = {}; s.fast = true; s.more = 0; Run("craft faster, one item", s, 1, "");
    s = {}; s.pad = true; r = Run("the lines on a controller", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.rings) { printf("FAIL controller icons\n"); ++failures; }
    s.playStation = true; r = Run("the lines on PlayStation", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.rings) { printf("FAIL PlayStation icons\n"); ++failures; }
    s = {}; s.pad = true; s.padLess = "LB"; s.padMore = "RS"; s.padStop = "Y"; r = Run("other controller buttons", s, 5, "Done");
    if (!r.amountIcons || !r.stopIcons || r.padKeys) { printf("FAIL other controller buttons\n"); ++failures; }
    // Without the game's icons the mod draws its own.
    s = {}; s.pad = true; s.noIcons = true; r = Run("a controller, no game icons", s, 5, "Done");
    if (!r.padKeys || r.rings || r.amountIcons) { printf("FAIL drawn controller buttons\n"); ++failures; }
    s.playStation = true; r = Run("PlayStation, no game icons", s, 5, "Done");
    if (!r.padKeys || !r.rings || r.amountIcons) { printf("FAIL drawn PlayStation buttons\n"); ++failures; }
    s = {}; s.keyLess = VK_SUBTRACT; s.keyMore = VK_ADD; s.nameLess = "Num -"; s.nameMore = "Num +"; Run("numpad keys", s, 5, "Done");
    s = {}; s.keyLess = VK_SPACE; s.keyMore = 999; s.nameLess = "Space"; Run("space, and a number that is no key", s, 5, "Done");
    s = {}; s.more = 9; Run("food, 10", s, 10, "Done");
    s = {}; s.materials = 3; Run("food, only 3 materials", s, 3, "Stopped: no materials or satchel full");
    s = {}; s.recipe = FakeBait; Run("recipe without stow", s, 5, "Done");
    s = {}; s.recipe = FakeAmmo; Run("ammo, 5", s, 5, "Done");
    s = {}; s.recipe = FakeAmmo; s.ammoWindow = 150; Run("ammo, short window", s, 5, "Done");
    s = {}; s.recipe = FakeAmmo; s.materials = 2; Run("ammo, only 2 materials", s, 2, "Stopped: no materials or satchel full");
    s = {}; s.stopAt = 25000; r = Run("stopped during item 2", s, 2, "Stopped after this one");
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
    s = {}; s.hintsUnknown = true; r = Run("hints not reported", s, 5, "Done");
    if (!r.stops) { printf("FAIL no stop line\n"); ++failures; }
    s = {}; s.lateFocus = true; Run("amount set right after a move", s, 5, "Done");
    s = {}; s.textStyle = "1"; r = Run("the game's own messages", s, 5, "Done");
    if (!r.posts) { printf("FAIL no posts\n"); ++failures; }
    s = {}; s.more = -3; r = Run("never below 1", s, 1, "");
    if (r.presses) ++failures;
    s = {}; s.leaveAt = 25000; Run("left the fire during item 2", s, 2, "Stopped: left crafting");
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
    s = {}; s.more = 0; s.clicksMore = 3; s.count = "2"; r = Run("clicks stop at the room", s, 2, "Done");
    if (r.sounds != 1) { printf("FAIL %d sounds; only the click that moved the amount should sound\n", r.sounds); ++failures; }
    s = {}; s.pad = true; s.more = 0; s.clicksMore = 3; r = Run("clicks with a controller in use", s, 1, "");
    if (r.presses) ++failures;
    // The texts follow the game's language, and language= in the ini wins over it.
    s = {}; s.language = 2; s.stopWord = "Stopp"; s.amountWord = "Menge"; s.stopAt = 25000;
    r = Run("German", s, 2, "Stopp nach diesem");
    if (strcmp(r.line, "Menge: 5") || !r.stops) { printf("FAIL German line %s\n", r.line); ++failures; }
    s = {}; s.language = 10; s.stopWord = "中止"; s.amountWord = "数量"; s.stopAt = 25000;
    r = Run("Japanese", s, 2, "これで中止します");
    if (strcmp(r.line, "数量: 5") || !r.stops) { printf("FAIL Japanese line %s\n", r.line); ++failures; }
    s = {}; s.language = 12; s.stopWord = "停止"; s.amountWord = "数量"; s.materials = 3; Run("Simplified Chinese", s, 3, "已停止：材料不足或背包已满");
    s = {}; s.language = 7; s.iniLanguage = "en"; Run("language=en on a Russian game", s, 5, "Done");
    s = {}; s.iniLanguage = "ru"; s.stopWord = "Стоп"; s.amountWord = "Количество"; r = Run("language=ru on an English game", s, 5, "Готово");
    if (strcmp(r.line, "Количество: 5")) { printf("FAIL Russian line %s\n", r.line); ++failures; }
    s = {}; r = Run("wrong game version", s, 1, "", true);
    if (r.presses) ++failures;
    printf(failures ? "%d FAILED\n" : "mod test: all passed\n", failures);
    return failures != 0;
}
