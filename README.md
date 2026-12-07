# Warrior Cat Developer Codes

Brings back the developer button codes in Warrior Cats: Clans of the Forest. The game still contains the codes and the cheats they run, but the part that listened for the buttons was cut from the release build. This ASI listens again.

## Install

1. Copy `version.dll` (the included ASI loader) to `Wrc\Binaries\Win64`, next to `Wrc-Win64-ShippingDRM.exe`.
2. Copy `WarriorCatsDevCodes.asi` and `DevConfiguration.ini` to `Wrc\Binaries\Win64\scripts`.

The loader loads every `.asi` in `Win64`, `Win64\scripts` and `Win64\plugins`. The `scripts` folder in the game's top folder is not used, because the real game exe is in `Wrc\Binaries\Win64`.

## Codes

Enter a code on the controller with less than half a second between presses. A beep confirms it.

| Code | Effect |
| --- | --- |
| LB, RB, LT, RT, LB, RB, LT, RT | Developer cheats menu |
| Y, Y, RB, RB, Y, Y, RB, RB | Hide or show the HUD |
| Up, Down, Up, Down, Up, Down, Up, Down | Performance stats |
| Left, Down, Right, Left, Down, Right | Developer console and quest log |
| Up, Down, Left, Right, X, B | Win the current fight (untested) |
| B, X, Right, Left, Down, Up | Lose the current fight (untested) |

The cheats menu code is new. The game has the menu but never had a code for it. The two DLC entries in the menu are blocked.

## Screenshots

**Developer cheats menu**

![Developer cheats menu](Screenshots/CheatsMenu.png)

**Developer console and quest log**

![Developer console and quest log](Screenshots/Console.png)

**Performance stats**

![Performance stats](Screenshots/Stats.png)

**HUD shown and hidden**

![HUD shown](Screenshots/Normal.png)
![HUD hidden](Screenshots/HideHud.png)

## Number keys

`KeyCheats = True` turns on the developer number keys: 3 and 4 jump between developer points, 5 uses an item, 7 starts a bonding dialogue, 9 changes the language and 0 changes the button icons.

## INI

- `PressWindow`: seconds allowed between presses.
- `[ExtraCodes]`: add your own codes as `cheat tag = buttons`. Buttons: Up, Down, Left, Right, A, B, X, Y, LB, RB, LT, RT, LS, RS, Back, Start (PlayStation names work too).

## Build

`build_WarriorCatsDevCodes_x64_vs.bat` builds the x64 ASI and the `version.dll` loader (`Loader\WrcAsiLoader.vcxproj`) into `Build`.
