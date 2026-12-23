Mega Man 11 - Boss Rush Unlocker
================================

Unlocks Boss Rush in the Challenges menu right away, on any save (even a
brand-new one), so you can go straight to fighting the Robot Masters.

Install
  Double-click Install.bat.
  (Or by hand: copy dinput8.dll into the folder that contains game.exe,
   e.g. ...\steamapps\common\Mega Man 11\)

Play
  Start Mega Man 11 from Steam as usual, open Challenges, pick Boss Rush.
  To fight buster-only, simply stay on the Mega Buster and don't switch
  weapons.

Uninstall
  Delete dinput8.dll (and bossrush_mod.log) from the game folder.

How it works
  The game loads dinput8.dll for controller input. This one passes that
  straight through to the real Windows DLL and changes two checks in the
  running game's memory so Boss Rush counts as unlocked. No game files are
  modified and your save file is not touched; remove the DLL and everything
  is back to normal.

Troubleshooting
  After starting the game, bossrush_mod.log appears next to game.exe:
    "applied"                      - working.
    "game version not recognised"  - the game was updated and the mod left
                                     it alone; it needs to be rebuilt.
  Stuck on "Loading... Please do not turn off your PC."?
    That is a known problem with the game itself (a bad SYSTEM.bin save
    restored by Steam Cloud), not this mod. Turn Steam Cloud off for
    Mega Man 11, delete the files in
    Steam\userdata\<your id>\742300\remote\, and start the game again.

  Made for the Steam build marked "MasterRelease x64 DX11 Aug 22 2025".
