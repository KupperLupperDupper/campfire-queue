// Edge cases of the queue logic that are awkward to reach through the whole mod.
#include "../src/queue.h"
#include "../src/pad.h"
#include "../src/screen.h"
#include <cstdio>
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
    CHECK(pad.Update(more, 500).steps == 1 && pad.Update(more, 520).steps == 0 && pad.Update(more, 580).steps == 1);
    pad.Update(none, 600);
    CHECK(pad.Update(less, 620).steps == -1);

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

    printf(failures ? "queue test: %d FAILED\n" : "queue test: all passed\n", failures);
    return failures != 0;
}
