#pragma once
enum FakeRecipe { FakeFood, FakeBait, FakeAmmo, FakeCoffee };
struct FakeScenario {
    FakeRecipe recipe = FakeFood;
    bool noFire = false;         // the game's script for crafting without a fire, which starts with the menu
    bool needsFire = false;      // the selected recipe needs a fire, so the game turns off Craft
    int materials = 50;
    int more = 4;                // presses of D in the recipe menu
    int stopAt = 0;              // F is pressed
    int changeAt = 0;            // D is pressed while crafting, which must do nothing
    int leaveAt = 0;
    int endAt = 300000;          // when the run ends, in game time
    int ammoWindow = 800;        // how long ammo crafting offers "again" inside its loop
    bool pad = false;            // a controller is in use
    bool playStation = false;    // pad_buttons=1
    const char *padLess = "LT", *padMore = "RT", *padStop = "B";     // the ini's controller buttons
    int keyLess = 'A', keyMore = 'D';     // the ini's keys, and what the line shows for them
    const char *nameLess = "A", *nameMore = "D";
    bool noIcons = false;        // the game's icon dictionary does not load
    bool shift = false;          // Shift is held while D is pressed
    const char* shiftStep = "10";
    bool fast = false;           // the mod holds "craft faster"
    const char* textStyle = "2";
    bool lateFocus = false;      // another recipe is selected, and the game takes a moment to notice
    bool hintsUnknown = false;   // the game never says its hints are active
    const char* count = "99";    // what the menu says there are materials and room for
    bool stock = false;          // the mod Crafting Stock is there: the menu's number is how many the player has, and it is shown
    int owned = 10, most = 1000; // of the item before crafting, and what the player can carry
    const char* tip = nullptr;   // the text under the recipe, when it is not how many the materials give
    bool ignoreControls = false, badTable = false;
    int clicksMore = 0, clicksLess = 0, clicksOff = 0;     // left clicks on D, on A, and beside them, in the recipe menu
    // Only for the Bulk version.
    bool cargo = false;          // the materials are on the horse, not in the satchel
    bool eaten = false;          // the player eats the food by the fire
    bool refuseAdd = false, refuseTake = false;      // the game says no
    bool greedy = false;         // the player holds "craft another" all the time
    float experience = 20;       // Dead Eye, before crafting
    int language = 0;            // what the game says its language is
    const char* iniLanguage = "auto";
    const char* stopWord = "Stop";        // the line while crafting, in that language
    const char* amountWord = "Amount";    // how the line in the menu starts
};
struct FakeResult { char notice[64]; int notices, cleared; int items, materials, counted, free, experience; int made, stowed, firstStow, padKeys, rings, again, presses, stray, posts, boxes, stops, pressed, sounds, amountIcons, stopIcons, discs; char text[256], line[96]; };
