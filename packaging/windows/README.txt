GoSRecomp - unofficial Windows port of Castlevania: Grimoire of Souls

You need your own copy of the macOS app, version 1.4.2, as a disk image (.dmg).

SETUP
1. Extract this archive into a new, empty folder.
2. Drag your .dmg onto Setup.bat (or run it and paste the path).
   It copies the game data out of the image and converts it for Windows.
   Needs about 3 GB of free space while it runs.
3. Start the game with Play.bat.

To update: extract the new version into a new folder and run Setup.bat
again. Your save is kept (it is stored outside the game folder).

SETTINGS (gosr.ini)
  [game]       language=    empty = your Windows language
               tpose_fix=0  turns off the T-pose fix
  [display]    fps= vsync= mode= width= height=
  [controller] layout=pc    (mac = the macOS tables)
               dpad_move=0  the d-pad no longer moves your character
               xinput=0     if an Xbox controller misbehaves
               standard=2   if another controller's buttons are wrong
               type=xbox    (or ps4, ps5) forces the button table
               icons=xbox   (or playstation, nintendo) picks the button icons
  [effects]    flip_fix=0   experimental fix for upside-down effects (off)
               cull=0       effects drawn from both sides (1 = as before)
               depth_fix=1  flames stay in front of their torches
  [video]      on_error=skip  a movie Windows can't play is skipped
  [audio]      movie_volume=100  movies follow the music volume, in percent
  [mouse]      buttons=1    mouse buttons in the keyboard options
  [debug]      menu=1 hotkey=F8
Each setting is explained in gosr.ini.

CONTROLS
Keyboard, mouse and controller bindings are set in the game's own settings.
Mouse buttons show up there as Mouse L / R / M / 4 / 5.

DEBUG MENU (F8)
Testing tools: resources, event coins, every item by name, unlocks, quests, summons,
skip the tutorial, invincibility, damage multiplier.
Every action changes your save immediately and cannot be undone, and it
skips the game's progression. Back up your save first:
  %USERPROFILE%\AppData\LocalLow\Konami Digital Entertainment Co_, Ltd_\Castlevania_ Grimoire of Souls

TROUBLESHOOTING
- Setup.bat says "not a GoSRecomp release": you downloaded "Source code".
  Download GoSRecomp-x.y.z.zip from the Releases page instead.
- Setup.bat says the files are not the expected ones: the .dmg must be the
  macOS app, version 1.4.2, unmodified.
- Characters stand in a T-pose in the hub or roster: 1.2.0 gives them their
  animation back. If you still see it, send a crash report.
- Effects missing (water, fog, coins, flames, enemy attacks): fixed in 1.2.0.
  A "set GOSR_SPFX_NOCULL=1" line added to Play.bat is no longer needed.
  Start the game with Play.bat, not GoS.exe directly.
- Attacks don't hit, enemy attacks are invisible, Maria walks oddly: the
  game must run at 60 fps. 1.0.8 does that by default; if you changed fps or
  vsync in gosr.ini, set fps=60 and vsync=0.
- Every attack does 1 damage (Chapter IV and later): the game's own rule
  for a character far under the quest's recommended power, shown in red
  before the quest. Upgrade or pick a stronger character.
- Black screen or "An error happened when reading the video" after the
  Konami logo: since 1.2.0 a movie that can't be played is skipped, and a #
  in the game folder's path no longer stops the game from loading. If movies
  never play, update your graphics driver; on Linux use GE-Proton.
- The language setting in gosr.ini does nothing: it only applies on the very
  first start. Change the language in the game's options.
- Controller buttons or sticks are wrong:
  * PlayStation and Xbox controllers: press Default in the game's controller
    options once.
  * Other controllers (8BitDo, Switch Pro, ...): use their X-input (Xbox) or
    Switch mode. If buttons are still wrong, set standard=2 in gosr.ini.
  * An Xbox controller misbehaves since 1.0.3: set xinput=0 in gosr.ini.
  * Wrong buttons, or the stick does nothing in game (an Xbox controller on
    Bluetooth before 1.2.0, for example): set type=xbox (or ps4, ps5).
  * The cursor moves by itself: another device (a wheel, a virtual pad) is
    interfering. Set standard=2.
  * The d-pad moves your character; dpad_move=0 turns that off.
- Pink screen in Chapter IX, levels 2-2 to 2-5: fixed in 1.1.0. Run
  Setup.bat again from the new version, the fix is in the converted data.
- An effect looks upside down: report it with a crash report (below).
- The game is slow the first time an effect shows: it converts the effect
  once, then keeps it in gosr_spfx_cache.

PROBLEMS
Run "Play with crash log.bat". When the game exits it builds
crash_report.zip: logs, crash dumps, a copy of your save and settings, and
a dxdiag report (Windows version, GPU, drivers). Attach it to your report.

Castlevania is a trademark of Konami. This project is not affiliated with
or endorsed by Konami, Apple or Unity Technologies.
