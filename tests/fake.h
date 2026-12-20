#pragma once
enum FakeRecipe { FakeFood, FakeBait, FakeAmmo, FakeCoffee };
struct FakeScenario {
    FakeRecipe recipe = FakeFood;
    int materials = 50;
    int more = 4;                // presses of D in the recipe menu
    int stopAt = 0;              // F is pressed
    int changeAt = 0;            // D is pressed while crafting, which must do nothing
    int leaveAt = 0;
    int ammoWindow = 800;        // how long ammo crafting offers "again" inside its loop
    bool pad = false;            // a controller is in use
    bool playStation = false;    // pad_buttons=1
    bool fast = false;           // the mod holds "craft faster"
    const char* textStyle = "2";
    bool lateFocus = false;      // another recipe is selected, and the game takes a moment to notice
    bool hintsUnknown = false;   // the game never says its hints are active
    const char* count = "99";    // what the menu says there are materials and room for
    bool ignoreControls = false, badTable = false;
};
struct FakeResult { int made, stowed, firstStow, padKeys, rings, again, presses, stray, posts, boxes, stops; char text[96], line[32]; };
