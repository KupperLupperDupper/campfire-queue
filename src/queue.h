// The queue logic, free of game calls so it can be tested without RDR2.
// Facts about the prompts come from the decompiled 1.0.1491.50 scripts; see docs/ARCHITECTURE.md.
#pragma once
#include <cstdint>
#include <vector>

namespace cq {

namespace control {
constexpr uint32_t ContextA = 0x5181713D;       // craft faster / craft another
constexpr uint32_t ContextB = 0x3B24C470;       // back
constexpr uint32_t ContextX = 0xE3BF959B;       // stow
constexpr uint32_t CraftingEat = 0xB99A9CAD;    // eat / use
constexpr uint32_t MenuAccept = 0x43DBF61F;     // craft (recipe menu and ammo)
constexpr uint32_t MenuCancel = 0x308588E6;     // back (recipe menu and ammo)
constexpr uint32_t MenuOption = 0xFBD7B3E6;     // only in the recipe menu
constexpr uint32_t MenuExtra = 0xD596CFB0;      // only in the recipe menu
constexpr uint32_t OpenSatchel = 0x4CC0E2FE;    // only when idle by the fire
}

struct Prompt {
    uint32_t control;
    int priority;
    bool enabled;
    bool autoFill;   // the "craft faster" prompt that fills by itself
    bool active = false;   // the game shows it now
};

enum class Phase { None, Idle, Menu, Working, StowReady, StowBlocked, AgainReady, AgainBlocked, AmmoReady, AmmoBlocked };

inline const char* Name(Phase p) {
    static const char* n[] = {"None", "Idle", "Menu", "Working", "StowReady", "StowBlocked",
                              "AgainReady", "AgainBlocked", "AmmoReady", "AmmoBlocked"};
    return n[static_cast<int>(p)];
}

// Turns the prompts of the crafting scripts into a phase. Unknown combinations give None, and None never presses.
class PhaseTracker {
public:
    Phase Update(const std::vector<Prompt>& prompts) {
        bool menu = false, satchel = false, eat = false, filling = false;
        const Prompt *stow = nullptr, *again = nullptr, *accept = nullptr, *cancel = nullptr;
        int backs = 0;
        bool backEnabled = false;
        for (const Prompt& p : prompts) {
            switch (p.control) {
            case control::MenuOption:
            case control::MenuExtra: menu = true; break;
            case control::OpenSatchel: satchel |= p.enabled; break;
            case control::CraftingEat: eat = true; break;
            case control::ContextX: if (p.priority == 1) stow = &p; break;
            case control::ContextB: if (p.priority == 1) { ++backs; backEnabled |= p.enabled; } break;
            case control::ContextA: if (p.autoFill) filling = true; else if (p.priority == 2) again = &p; break;
            case control::MenuAccept: accept = &p; break;
            case control::MenuCancel: if (p.priority == 1) cancel = &p; break;
            }
        }
        if (menu) { cycleSeen_ = false; return Phase::Menu; }
        if (filling) { cycleSeen_ = true; return Phase::Working; }
        if (stow && eat) { cycleSeen_ = true; return stow->enabled ? Phase::StowReady : Phase::StowBlocked; }
        // Coffee has the same prompts but never a filling one, so it needs a cycle first.
        if (again && backs >= 2 && cycleSeen_) {
            if (again->enabled) return Phase::AgainReady;
            return backEnabled ? Phase::AgainBlocked : Phase::Working;
        }
        if (cancel) {
            if (accept && accept->enabled) return Phase::AmmoReady;
            return accept && cancel->enabled ? Phase::AmmoBlocked : Phase::Working;
        }
        if (satchel) { cycleSeen_ = false; return Phase::Idle; }
        return Phase::None;
    }

private:
    bool cycleSeen_ = false;
};

enum class Action { None, Stow, Again, AmmoAgain };
enum class Stop { None, Done, Asked, LeftCrafting, OutOfMaterials, SatchelFull, NotResponding, TimedOut };

inline const char* Text(Stop s) {
    static const char* n[] = {"", "Done", "Stopped after this one", "Stopped: left crafting", "Stopped: no materials or satchel full",
                              "Stopped: satchel full", "Stopped: the game did not react", "Stopped: timed out"};
    return n[static_cast<int>(s)];
}

class Queue {
public:
    static constexpr int kSettleMs = 300;       // let a prompt appear before pressing
    static constexpr int kPressLimitMs = 6000;
    static constexpr int kBlockedMs = 2500;
    static constexpr int kStowBlockedMs = 5000;
    static constexpr int kIdleMs = 1500;
    static constexpr int kPhaseLimitMs = 45000;

    static constexpr int kMaxUnknown = 99;      // the highest amount when the game's own limit cannot be read

    bool Active() const { return active_; }
    int Target() const { return target_; }
    int Current() const { return target_ - remaining_; }   // the item being made now
    Stop LastStop() const { return stop_; }
    int PressingMs(int now) const { return pressing_ ? now - phaseSince_ - kSettleMs : 0; }

    void Start(int count, Phase phase, int now) {
        target_ = count < 1 ? 1 : count;
        // When an item has just been finished, nothing is being made, so all of them remain.
        bool finished = phase == Phase::AgainReady || phase == Phase::AgainBlocked;
        remaining_ = finished ? target_ : target_ - 1;
        active_ = true;
        stop_ = Stop::None;
        phase_ = phase;
        phaseSince_ = now;
        pressing_ = againShown_ = false;
    }

    // That many have been made in another way.
    void Skip(int count) { remaining_ = count < remaining_ ? remaining_ - count : 0; }

    void End(Stop reason) { active_ = false; stop_ = reason; pressing_ = false; }

    Action Tick(Phase phase, int now) {
        if (!active_) return Action::None;
        if (phase != phase_) { phase_ = phase; phaseSince_ = now; pressing_ = false; }
        const int held = now - phaseSince_;

        // Another item started: by our press or by the player's own.
        if (againShown_ && phase == Phase::Working) {
            againShown_ = false;
            if (remaining_ > 0) --remaining_;
        }

        switch (phase) {
        case Phase::Menu:
            End(Finished(Stop::LeftCrafting));
            return Action::None;
        case Phase::Idle:
            if (held > kIdleMs) End(Finished(Stop::LeftCrafting));
            return Action::None;
        case Phase::StowReady:
            return Press(Action::Stow, held);
        case Phase::StowBlocked:
            if (held > kStowBlockedMs) End(Stop::SatchelFull);
            return Action::None;
        case Phase::AgainReady:
        case Phase::AmmoReady:
            if (remaining_ == 0) { if (held > kSettleMs) End(Stop::Done); return Action::None; }
            againShown_ = true;
            return Press(phase == Phase::AgainReady ? Action::Again : Action::AmmoAgain, held);
        case Phase::AgainBlocked:
        case Phase::AmmoBlocked:
            if (held > kBlockedMs) End(Finished(Stop::OutOfMaterials));
            return Action::None;
        default:
            if (held > kPhaseLimitMs) End(Finished(Stop::TimedOut));
            return Action::None;
        }
    }

private:
    Stop Finished(Stop otherwise) const { return remaining_ == 0 ? Stop::Done : otherwise; }
    Action Press(Action a, int held) {
        if (held < kSettleMs) return Action::None;
        if (held > kSettleMs + kPressLimitMs) { End(Stop::NotResponding); return Action::None; }
        pressing_ = true;
        return a;
    }

    bool active_ = false;
    Stop stop_ = Stop::None;
    Phase phase_ = Phase::None;
    int target_ = 0, remaining_ = 0, phaseSince_ = 0;
    bool pressing_ = false, againShown_ = false;
};

}  // namespace cq
