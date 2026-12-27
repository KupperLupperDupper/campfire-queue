// Edge cases of the queue logic that are awkward to reach through the whole mod.
#include "../src/keynames.h"
#include "../src/lang.h"
#include "../src/queue.h"
#include "../src/pad.h"
#include "../src/screen.h"
#include <cstdio>
#include <cstring>
#include <string>
#pragma comment(lib, "user32.lib")
using namespace cq;
static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

int main() {
    const Prompt back{control::ContextB, 1, true, false}, again{control::ContextA, 2, true, false}, filling{control::ContextA, 2, true, true};
    PhaseTracker t;
    CHECK(t.Update({}) == Phase::None);
    CHECK(t.Update({again, back, back}) == Phase::None);                 // no cycle seen: may be coffee
    CHECK(t.Update({filling}) == Phase::Working);
    CHECK(t.Update({again, back}) == Phase::None);                       // fast travel by the fire
    CHECK(t.Update({again, back, back}) == Phase::AgainReady);
    CHECK(t.Update({{control::ContextX, 1, true, false}}) == Phase::None);  // a sleep choice, not stow

    Queue q;                                                              // started on the "another" screen
    q.Start(2, Phase::AgainReady, 0);
    CHECK(q.Tick(Phase::AgainReady, 100) == Action::None);
    CHECK(q.Tick(Phase::AgainReady, 400) == Action::Again);
    q.Tick(Phase::Working, 500);
    CHECK(q.Current() == 1);
    q.Tick(Phase::AgainReady, 9000);
    q.Tick(Phase::Working, 9500);
    CHECK(q.Current() == 2);
    q.Tick(Phase::AgainReady, 20000);
    q.Tick(Phase::AgainReady, 20400);
    CHECK(!q.Active() && q.LastStop() == Stop::Done);

    q.Start(5, Phase::Working, 0);                                        // three made in another way
    q.Skip(3);
    CHECK(q.Current() == 4 && q.Target() == 5);
    q.Skip(9);
    CHECK(q.Current() == 5);
    q.Start(5, Phase::Working, 0);                                        // the menu ends it without a press
    CHECK(q.Tick(Phase::Menu, 100) == Action::None && q.LastStop() == Stop::LeftCrafting);

    q.Start(5, Phase::Working, 0);
    q.End(Stop::Asked);                                                   // no stow after the player stopped it
    CHECK(!q.Active() && q.Tick(Phase::StowReady, 5000) == Action::None);

    q.Start(5, Phase::Working, 0);                                        // a full satchel offers no stow
    q.Tick(Phase::StowBlocked, 100);
    CHECK(q.Tick(Phase::StowBlocked, 5200) == Action::None && q.LastStop() == Stop::SatchelFull);

    // Controller
    PadReader pad;
    PadState none, less, more, b, up;
    less.leftTrigger = more.rightTrigger = 255;
    b.buttons = 0x2000;
    up.buttons = 0x0001;
    CHECK(pad.Update(b, 0).stop == false);                              // already held when reading began
    pad.Update(none, 16);
    CHECK(pad.Update(b, 32).stop && !pad.Update(b, 48).stop);
    CHECK(pad.Update(up, 64).moved && !pad.Update(up, 80).moved);
    CHECK(pad.Update(more, 100).steps == 1 && pad.Update(more, 200).steps == 0);
    CHECK(pad.Update(more, 500).steps == 1 && pad.Update(more, 520).steps == 0 && pad.Update(more, 550).steps == 1);
    CHECK(pad.Update(more, 560).holding == 1);
    pad.Update(none, 600);
    CHECK(pad.Update(less, 620).steps == -1);
    // Other buttons from the ini
    const PadChoice sticks = ChoosePad("ls", "R3", "Y");
    PadState ls, rs, y;
    ls.buttons = 0x0040; rs.buttons = 0x0080; y.buttons = 0x8000;
    pad.Update(none, 1000, sticks);
    CHECK(pad.Update(ls, 1016, sticks).steps == -1 && pad.Update(rs, 1032, sticks).steps == 1 && pad.Update(rs, 1500, sticks).steps == 1);
    CHECK(pad.Update(y, 1516, sticks).stop && !pad.Update(y, 1532, sticks).stop);
    CHECK(!pad.Update(b, 1548, sticks).stop && pad.Update(more, 1564, sticks).steps == 0);
    CHECK(!sticks.Uses(kRT) && ChoosePad("LT", "RT", "B").Uses(kRT));
    CHECK(ChoosePad("nonsense", "", "?").less == kLT && ChoosePad("nonsense", "", "?").more == kRT && ChoosePad("", "", "?").stop == kB);
    CHECK(ChoosePad("RB", "rb", "B").less == kLT && ChoosePad("RB", "rb", "B").more == kRT);

    // The name on the key: every key has one, nothing the game's text would read as a code, and the ones people know are right.
    for (int key = 1; key < 255; ++key) {
        const std::string name = keynames::Name(key);
        const bool escaped = name == "&lt;" || name == "&gt;" || name == "&amp;";
        bool ok = !name.empty() && name.size() <= 7 && name.find('~') == std::string::npos && (escaped || name.find_first_of("<>&") == std::string::npos);
        for (const char c : name) ok = ok && static_cast<unsigned char>(c) >= ' ' && c != 127;
        ok = ok && name != " " && keynames::Width(key, 31) >= 31 && keynames::Width(key, 31) < 90;
        CHECK(ok);
    }
    CHECK(keynames::Name('A') == "A" && keynames::Name('7') == "7" && keynames::Name(VK_F12) == "F12" && keynames::Name(VK_ADD) == "Num +");
    CHECK(keynames::Name(VK_SPACE) == "Space" && keynames::Name(VK_RETURN) == "Enter" && keynames::Name(VK_LEFT) == "Left" && keynames::Name(5) == "M4");
    CHECK(keynames::Usable(VK_RSHIFT, 'A') == VK_SHIFT && keynames::Usable(0, 'A') == 'A' && keynames::Usable(1, 'A') == 'A' && keynames::Usable(999, 'D') == 'D' && keynames::Usable(5, 'A') == 5);
    CHECK(keynames::Width('A', 31) == 31 && keynames::Width(5, 31) == 31 && keynames::Width(VK_SPACE, 31) > 55);
    const Screen wide;
    CHECK(AmountKeyAt(wide, 1833, 777, 1863, 777, 80, 60) == 1 && AmountKeyAt(wide, 1804, 777, 1863, 777, 80, 60) == 1 && AmountKeyAt(wide, 1725, 777, 1863, 777, 80, 60) == -1 && AmountKeyAt(wide, 1715, 777, 1863, 777, 80, 60) == 0);

    // Resolution
    auto close = [](float a, float b) { return a - b < 0.6f && b - a < 0.6f; };
    Screen screen;
    CHECK(close(screen.X(1863), 1863) && close(screen.Y(777), 777) && screen.Font(27) == 27);
    screen.width = 1280; screen.height = 720;
    CHECK(close(screen.X(1863), 1242) && close(screen.Y(777), 518) && screen.Font(27) == 18);
    screen.width = 3840; screen.height = 2160;
    CHECK(close(screen.X(1863), 3726) && close(screen.Y(777), 1554) && screen.Font(27) == 54);
    screen.width = 3440; screen.height = 1440;                           // 21:9
    CHECK(close(screen.X(1863), 3364) && screen.Font(27) == 36);
    screen.edges = false;
    CHECK(close(screen.X(960), 1720) && close(screen.X(1863), 2924));
    screen = {}; screen.width = 1920; screen.height = 1200;              // 16:10
    CHECK(close(screen.X(1863), 1863) && close(screen.Y(777), 897) && screen.Font(27) == 27);

    // The keys of the amount line under the mouse, at 1920x1080 and at 2560x1440.
    {
        Screen hd;
        CHECK(AmountKeyAt(hd, 1847.5f, 777, 1863, 777) == 1 && AmountKeyAt(hd, 1811.5f, 777, 1863, 777) == -1);
        CHECK(AmountKeyAt(hd, 1863, 790, 1863, 777) == 1 && AmountKeyAt(hd, 1829.5f, 777, 1863, 777) == 0);   // edge of D; the gap between
        CHECK(AmountKeyAt(hd, 1700, 777, 1863, 777) == 0 && AmountKeyAt(hd, 1847.5f, 830, 1863, 777) == 0);
        Screen qhd; qhd.width = 2560; qhd.height = 1440;
        CHECK(AmountKeyAt(qhd, qhd.X(1847.5f), qhd.Y(777), 1863, 777) == 1 && AmountKeyAt(qhd, 1847.5f, 777, 1863, 777) == 0);
    }

    // Every language has every text, valid UTF-8, and the same numbers as English.
    auto utf8 = [](const char* s) {
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p;) {
            const int n = *p < 0x80 ? 0 : (*p >> 5) == 6 ? 1 : (*p >> 4) == 14 ? 2 : (*p >> 3) == 30 ? 3 : -1;
            if (n < 0) return false;
            ++p;
            for (int i = 0; i < n; ++i, ++p) if ((*p >> 6) != 2) return false;
        }
        return true;
    };
    for (int l = 0; l < kLanguages; ++l) {
        for (int m = 0; m < kMsgs; ++m) {
            const char* text = Tr(l, static_cast<Msg>(m));
            const bool one = strstr(text, "{1}") != nullptr, two = strstr(text, "{2}") != nullptr;
            const bool wantOne = m == static_cast<int>(Msg::Amount) || m == static_cast<int>(Msg::Crafting), wantTwo = m == static_cast<int>(Msg::Crafting);
            if (!*text || !utf8(text) || one != wantOne || two != wantTwo || strlen(text) > 120) { printf("FAIL language %s text %d\n", LanguageCode(l), m); ++failures; }
        }
        CHECK(LanguageFromCode(LanguageCode(l)) == l);
    }
    CHECK(LanguageFromCode("auto") == -1 && LanguageFromCode("RU") == 7 && Tr(99, Msg::Done) == std::string("Done"));
    CHECK(Format("Crafting {1} of {2}", 2, 3) == "Crafting 2 of 3" && Format("{2}/{1}", 1, 12) == "12/1" && Format("{3}", 1) == "{3}");

    printf(failures ? "queue test: %d FAILED\n" : "queue test: all passed\n", failures);
    return failures != 0;
}
