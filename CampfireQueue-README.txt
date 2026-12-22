Campfire Queue: how to change the buttons
=========================================

1. Open CampfireQueue.ini in the game folder, next to RDR2.exe, with Notepad.
2. Change the number or name after = and save.
3. The mod reads the file again while its line is on the screen, so there is no need
   to restart the game. The line shows the new buttons.

KEYBOARD AND MOUSE: less_key, more_key and stop_key
  A / D (as it comes)       less_key=65     more_key=68
  Numpad - / +              less_key=109    more_key=107    the game does not use them
  Comma / period            less_key=188    more_key=190    the game does not use them
  Side buttons of a mouse   less_key=5      more_key=6      shown as M4 and M5; some of the
                                                            game's menus use them for back and forward
  Stop                      stop_key=70     (F)

  BIGGER STEPS: hold Shift and press the same key, and the amount changes by 10.
  Set shift_step to another number, such as 100, for bigger steps. It also works with
  the mouse, but not with a controller.

  Other keys: find the number here and write it as a decimal number (0x6B is 107):
  https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes
  The line shows the name of any key you choose; a key without a name shows its number.
  The left and right mouse buttons cannot be used.
  Avoid keys the crafting menu already uses, such as W, S, Q, E, F, Space and Enter.
  Clicking the two buttons on the screen with the left mouse button always works.

CONTROLLER: pad_less, pad_more and pad_stop
  LT / RT (as it comes)     pad_less=LT     pad_more=RT
  Click the sticks          pad_less=LS     pad_more=RS
      LT and RT are free in the crafting menu, so this is only a matter of taste.
  Stop                      pad_stop=B

  Names you can use: LT RT LB RB LS RS A B X Y
  or PlayStation's:  L2 R2 L1 R1 L3 R3 CROSS CIRCLE SQUARE TRIANGLE
  A, B, X, Y, LB, RB and the d-pad already do something in the crafting menu,
  and they keep doing it, so they are best left alone.

INSTALL: close the game and put CampfireQueue.asi and CampfireQueue.ini next to RDR2.exe.
UPDATE:  the CampfireQueue.ini from an older version still works. Add the lines above to it
         yourself, or use the new file and make your changes again.

The full guide and the source code: https://github.com/KupperLupperDupper/campfire-queue
