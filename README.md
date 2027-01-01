# Bloosu

A small osu! client for Windows, Linux and Mac, written in [Blood](https://github.com/anomalyco/blood). It plays the
standard, taiko, catch and mania maps you already have in osu!, with your skins, and the `.osz`, `.olz`, `.osk` and `.osr` files you give it. It only reads the osu!
folder and never writes to it.

![The main menu of Bloosu](docs/menu.png)

![Bloosu playing a map with Autoplay](docs/play.png)

> [!NOTE]
> Bloosu is a fan project. It is not affiliated with osu! or ppy Pty Ltd, does not go online and does not submit scores.
> Blood itself is pre-alpha.

## Run

[Download Bloosu](https://github.com/blazee5/bloosu/releases/latest) for your system and unpack it.

**Windows** 10 or 11, 64-bit: open `bloosu.exe`. It is not signed, so Windows may say that it protected your PC: click
More info → Run anyway.

**Linux** on a 64-bit PC with glibc 2.35 or later: run `bloosu-linux-x64/bloosu`.

**NixOS** on a 64-bit PC: `nix run github:blazee5/bloosu`.

**Mac** with Apple silicon and macOS 15 or later: open the `.dmg` and drag Bloosu to Applications. It is not notarized
by Apple, so macOS blocks the first launch: open System Settings → Privacy & Security and click Open Anyway.

Windows and Linux need a graphics card with OpenGL 3.3. These two versions are new and were mostly tried on
virtual machines, so please open an issue if something is wrong.

### Maps

Bloosu finds the maps and skins of osu!lazer and osu!stable by itself. If you have both, a map is listed once. If your
osu! folder is not in the usual place, drop it on the window or choose it in Settings → Maps.

Without osu!, download a map from [osu.ppy.sh](https://osu.ppy.sh/beatmapsets) and drop the `.osz` file on the window,
press add map in the menu, or open the file with Bloosu. The map is unpacked into the `Songs` folder next to your settings.

Skins (`.osk`) and replays (`.osr`) are opened the same way. A skin is put on at once. A replay of osu!lazer, osu!stable or
Bloosu opens with its results; you need to have its map.

### Build

Every system needs [Blood](https://github.com/anomalyco/blood) 0.0.28.

- Mac: install Xcode Command Line Tools, run `tools/ffmpeg.sh` once, then `tools/bundle.sh`.
- Linux: install Clang 19 or later, git, nasm and SDL 3.4 in `/usr/local`, run `tools/ffmpeg.sh` once,
  then `tools/bundle-linux.sh`.
- Windows: install Clang, git and the MSVC build tools and unpack `SDL3-devel-3.4.12-VC.zip` into `build/sdl`. Run
  `tools/ffmpeg.sh windows` on Linux or in WSL with `gcc-mingw-w64-x86-64` and nasm, copy `build/ffmpeg` over, then run
  `tools/bundle-windows.sh` in Git Bash.

On older x64 processors without AVX2, build with `BLOOD_CPU=x86-64`, as the downloads are.

### Files

- `src/app`: the window loop, settings, input, sounds of the interface and what is kept on the disk
- `src/screens`: the menu, song select, mods, settings, pause and results
- `src/stable`: the same screens in the look of osu!stable
- `src/play`: a map being played, breaks, practice and going through replays
- `src/draw`: shapes, colours, skins and storyboards
- `src/rules`: maps, judgement, score, health, mods, star rating and pp
- `src/mania`: the mania mode and its skins
- `src/taiko`: the taiko mode and its skins
- `src/catch`: the catch mode and its skins
- `src/studio`: the map editor
- `src/cup`: the tournament screens
- `src/files`: reading the libraries of osu!, `.osz` files and replays
- `host`: the window, graphics, sound and video of each system in C and Objective-C, with fonts and sounds
- `tools`: scripts that build FFmpeg, the apps, the icon and the icon font

## What works

- a main menu, song select, mods, pause and results that look like osu!lazer and move to the music
- the whole interface in the layout of osu!stable, from the main menu and the options to the score and the pause during
  play, with the pictures of your skin or two flat colour sets: Settings → Menus
- an intro when the game starts, as in osu!: triangles in the lazer look, the welcome screen in the stable look; any key or
  click goes on to the menu, and Settings → Audio → Interface voices turns the voice off
- animations after those of osu!lazer: cards, scores, numbers and badges come in one after another, and after a fail the
  notes fall while the song slows down
- practice: play one part of a map in a loop, from the pause menu or from the place where you failed
- over 100 settings with a search and a way back to the default for each one
- circles, sliders and spinners with the rules and the scoring of osu!lazer
- osu!mania with 1 to 10 keys, or up to 18 on two stages, with its own hit windows, long notes, health, stars, pp and scroll speed; notes can fall
  down or go up
- osu!taiko, and standard maps played in taiko, with the same notes, stars and pp as in osu!lazer: drum rolls, swells, big notes
  for both hands, its own health and score, all its mods, and the taiko part of a skin with its mascot and sounds
- osu!catch, and standard maps played in catch, with the same fruit, hyper dashes, stars and pp as in osu!lazer: its own
  score and health, all its mods, and the catch part of a skin with its catcher, trails and combo counter
- standard maps played in mania, with the same notes as in osu!lazer, and all its mods there: 1K to 10K, Dual Stages, Invert,
  Hold Off, Cover, Fade In, Constant Speed, No Release and the rest
- all 46 mods of osu!lazer for standard with their settings, from Easy and Double Time to Relax, Classic, Target Practice and
  Barrel Roll; the settings are kept with each score
- mod presets: keep the mods you use together, with their settings, under a name and put them on with one click; the
  presets of osu!lazer are there too
- a layout of your own during play: move, resize or hide the score, accuracy, combo, pp, unstable rate, mods, health,
  progress as a line or a circle, hit errors, pressed keys, hit counts, longest combo, beats per minute, clicks per
  second and the leaderboard. Each skin keeps its own layout. Pause and choose edit layout. It is for the lazer look; the hit errors and the combo of mania stay with the lanes
- a skin editor: text with facts about the map and the score, boxes, pictures (drop one on the window) and second copies of
  the widgets, on the screen, the playfield, the song list or the results. Cmd+Shift+S opens it, Ctrl on a PC; or press Add… in the layout.
  It also exports the skin with your layout, makes a copy to change, renames and deletes. Changed files are read when you come back.
- the layout your skin has in osu!lazer: taken on the first start, and again whenever you press From skin in the layout
- health and failing
- background videos, also in old `.avi`, `.flv`, `.wmv` and `.mpg` files
- storyboards with their animations, triggers and sounds
- maps from osu!lazer, osu!stable and `.osz` files
- skins from your osu! library: pictures, fonts, colours and sounds; in mania too, with the `[Mania]` part of `skin.ini`
- a built-in skin, Blood, with a pool of blood under the mania lanes: hits make waves in it, and its level is your health
- skins from `.osk` files, and a list of skins with a search in the settings
- the skin that comes with a map, over yours; it can be turned off
- hit sounds from the map
- search with the filters of osu!lazer, the same 11 ways to sort, a star range and a random song
- songs in groups: by artist, mapper, stars, BPM, length, rank, last play, collection, source, ranked status and more
- the interface in English, Chinese (简体中文, 繁體中文), German, Spanish, French, Portuguese, Russian, Japanese or Korean: Settings →
  Menus → Language. Names of mods stay English. The words of a language are one text file in `host/tongues`. Chinese, Japanese and
  Korean are for the Mac only, because the fonts of the PC build do not have their letters
- titles and artists in their own language, if you want them so: Settings → Menus
- volume meters that come up when the wheel turns
- screenshots, in the folder `screenshots` next to your settings; on Mac they are copied to the clipboard too
- your collections from osu!, and your own: make, rename and delete them, add and remove maps
- star rating and pp counted as in osu!lazer, with the mods you chose, in song select, in the game and in the results
- a count of plays for each map, from the moment it starts
- sounds for buttons, lists and switches, made for Bloosu, wood or water
- your osu!lazer scores next to each map, and replays you can watch
- your own scores with their replays, kept apart from osu!
- replays from `.osr` files, and any replay saved as one that osu!lazer opens
- pause, speed and going back in a replay
- a button to skip an intro or the rest of a storyboard, and the time that is left in a break
- an audio offset for each map, with advice after a play, or fitted after each play by itself: Settings → Audio
- the visual settings beside a map that is loading or paused
- unstable rate, and frames per second with the delay from a press to the screen
- raw mouse input with sensitivity
- keys and mouse read straight from USB on a Mac, past the event system of macOS
- a map editor for all four modes, after the one of osu!lazer: compose on a timeline with the waveform, timing with a metronome
  and tapping, setup, and a check of the map for mistakes. Maps of osu! stay as they are: a changed one is saved as a map of your own
- the tournament screens of osu!lazer, with the same `bracket.json`: teams, rounds, bracket, schedule, map pool with picks and bans,
  team intro, seeding, match, winner, group drawings and showcase. T in the menu opens them
- a search for new maps: covers, previews and downloads straight into the library, from the menu (add map) or F6 in song
  select
- gamepads, and MIDI keyboards on a Mac: choose their buttons like keys in the settings
- graphics tablets without a driver: 369 models of Wacom, Huion, XP-Pen, Gaomon, Veikk and others, with an area that can keep its shape
  or take that of the window, a turn and the pressure of a press: Settings → Input
- your osu!lazer settings on the first start: keys, skin, volumes, dim, blur, mouse and what is on the screen
- statistics on the results: where you hit the notes, seen from the way that led to them, and the pp of aim, speed,
  accuracy and reading next to what a perfect play gives
- replays that show the presses, the recorded frames and the way of the cursor: Settings → Notes and cursor

## Keys

| Everywhere | |
|---|---|
| Alt (⌥ on Mac) and the wheel, or Alt with ↑ and ↓ | volume; Alt with ← and →, or the pointer, picks another one |
| F12 | screenshot |

| In the menu | |
|---|---|
| click the circle, Enter, Space or P | open the menu, then play |
| O | settings |
| ← and → | previous and next song |
| Esc | close the menu, then ask to quit |

| In song select | |
|---|---|
| typing | search; `stars>4`, `ar<9`, `length>2m`, `artist=name` and the other filters of osu!lazer work too |
| arrows, Enter | choose a map and play |
| Tab or F1 | mods |
| F2, F3, F4 | random song, sorting, settings |
| F5 | the next mode: standard, taiko, catch or mania |
| F6 | look for new maps |
| F7 | edit the chosen map |
| click + or − at a collection | add or remove the chosen difficulty |
| right click there | add or remove the whole song |
| click a score | see its results, and watch the replay from there |
| right click on Mods | turn all mods off |
| drag a list or its bar | scroll; a list let go in motion rolls on |
| drag the right button on the songs | go straight to that place of the list |
| right click on a song, a difficulty or a score | play, edit, hide, export, mark as played, delete what is yours |
| F11, on Mac ⌃⌘F | full screen |

| On the mod screen | |
|---|---|
| Q W E R | Easy, No Fail, Half Time, Daycore |
| A S D F G H J K L | from Hard Rock to Blinds, in order |
| Z X C V B | from Autoplay to Spun Out, in order |
| arrows, Enter | choose any mod |
| presets | put on a preset, save the mods that are on as one, or delete one |
| customise | the settings of the mods that are on |
| Backspace | turn all mods off |

| In the game | |
|---|---|
| Z, X, mouse buttons | hit |
| D F J K | hit in mania with 4 keys; with 7 keys it is S D F Space J K L |
| D F J K | hit in taiko: F and J are the inside of the drum, D and K the edge |
| ← and →, or Z and X; Shift or the left mouse button | walk and dash in catch |
| F3 and F4 | slower or faster notes in mania |
| Space | skip the intro, or the rest of a storyboard after the last note |
| Esc | pause |
| ` | restart |
| Tab | show the interface always, in breaks or never |
| − and = | the audio offset of this map, by 1 ms; in the look of osu!stable by 5 ms, or by 1 ms with Alt |
| , and . | music volume |
| the wheel | overall volume |
| in a replay: ← and →, or drag the bar at the top | go back or forward |
| in a replay: Space, then , and . | pause, then one frame back or forward; the speed is in the panel on the right |
| in a replay, in the look of osu!stable: F, 5, 6 to 9 | next speed, pause, speed from 1x to 4x |
| when paused: E | edit the layout |
| in the layout: arrows, − and =, H, R, T | move by 1 point, resize, hide, put back, turn the hit errors |
| in the skin editor: Cmd+Z, C, X, V, D, A, arrows, Tab, Delete | undo, copy, cut, paste, double, pick all, move, hide the panels, delete |
| on the results: F2 | save the replay as an `.osr` file |
| on the results: S, or click the grade | the statistics |

| In the editor | on Mac ⌘ is the same as Ctrl |
|---|---|
| F1, F2, F3, F4, F5 | compose, setup, timing, check, test from here |
| Space; ← and →, or the wheel | play and stop; one step of the beat grid, with Shift four |
| ↑ and ↓ | the last or next timing line |
| Ctrl with ← and →, Ctrl+B, Ctrl+Shift+B | bookmarks: go to, add, remove. With objects picked Ctrl and the arrows move them by 1 |
| 1, 2, 3, 4 | pick, then the objects of the mode |
| Q; W E R; Shift with Q W E R | new combo; whistle, finish, clap; the sound bank |
| T, G, Y | snap to the grid, its size, snap to the distance |
| J and K | the picked objects one step earlier or later |
| Ctrl and the wheel, Alt and the wheel | beat snap, zoom of the timeline |
| Ctrl+Z, Ctrl+Shift+Z, Ctrl+S, Ctrl+E | undo, redo, save, export as `.osz` |
| Ctrl+A, C, X, V, D, Delete | pick all, copy, cut, paste, clone, delete |
| Ctrl+G, H, J, `,` and `.` | reverse, flip, turn by 90° |
| Ctrl+Shift+F, M, D | slider to stream, merge, polygon |
| Ctrl and a click on a slider, a right click on its point | add a point, change its curve; with Shift remove it |

A song dropped on the window starts a new map, and a picture dropped on the editor becomes the background. If Bloosu closes
before you save, the changes are kept as a difficulty with "(unsaved)" in its name.

### Tournaments

Press T in the menu, or start Bloosu with `--tournament`. Everything is kept in the `tournament` folder next to the settings, as a
`bracket.json` that osu!lazer reads too. Drop a `bracket.json` on the window to use it, or take one of osu!lazer in Setup; the
one you had is kept beside it. Flags are pictures named like `Flags/JP.png` in that folder. Tab hides the controls for a stream. 
While the tournament client of osu!stable runs a match, Bloosu reads the map, the state and the points from its `ipc.txt` files
as osu!lazer does: picks and points are then counted by themselves. The folder is found by itself, or drop `ipc.txt` on the window.
Without it the points are typed in. The chat is not shown.

The keys for hitting, the intro, pause, restart and the interface can be changed in the settings, and hitting can have
two keys on each side. Mania has its own keys for 4 to 10 lanes, taiko its own four, and catch its own six, in Settings → Other modes. The mod screen can use the keys of osu!stable instead.

Settings, scores, replays, skins and maps you added or made, and the `exports` folder with saved replays and maps are in `%APPDATA%\Bloosu` on Windows, `~/.local/share/Bloosu` on Linux and
`~/Library/Application Support/Bloosu` on Mac.

## Check

```sh
blood test
build/Bloosu.app/Contents/MacOS/bloosu --verify
```

`--verify` plays every replay in your library through Bloosu and compares hits, combo and score with what osu! recorded.
Then it plays every map with Autoplay and expects a perfect score.
On Linux run `bloosu --verify`, on Windows `.\bloosu.exe --verify 2>&1 | more`, or the text is not shown.

`--watch REPLAY` shows a replay, where REPLAY is the start of its file name in `osu/files`.
`--measure` prints frame time and delays when the game closes.
`--bench REPLAY` draws the first 40 seconds of a replay without a window, 480 times a second at 2560x1440, and prints the time each frame took.
`--library DIR` uses only the osu! folder DIR this time.
`--shots DIR REPLAY SECOND...` saves pictures of every screen without opening a window.

## Decisions

- **Frames** come from `CADisplayLink` with display sync off in a window and on in full screen.
  `CAMetalDisplayLink` held each frame for 41 ms on an M5 Pro at 120 Hz, this way holds it for 16 to 23 ms.
- **Frame limit** over the rate of the screen works on a Mac in full screen only. The newest of up to 1000 frames a
  second is shown, which brought a frame to the screen in 2.6 ms and not in 8 or more at 120 Hz, and can show a tear. In
  a window macOS queues such frames, which made them 16 ms later, so a window keeps to the screen.
  On a screen on a cable, macOS made every frame wait for a refresh: 340 frames a second on a 480 Hz OLED. An invisible
  speck over the corner makes it pick the newest frame itself: 780 to 870 a second, a new one on most refreshes,
  and 2.5 to 2.9 ms to the screen in place of 3.8. Two frames for each refresh is the most it takes, so 1000 is not
  reached there. Drawing into textures of our own and copying the newest to the screen, as
  [lazer-but-fast](https://github.com/shavitush/lazer-but-fast) does, drew 1000 a second here, but no more of them were
  shown and each was 1.2 ms older, so Bloosu does not do it.
- **Sound** is asked for 32 frames at a time on the speakers of a Mac, 64 on a cable and 128 over the air. 32 in place of
  128 brings a hit sound out about 3 ms sooner. A device that falls behind gets twice as many from then on.
- **Large pictures** of a skin are drawn without their empty parts, which takes a fifth off the work of the GPU.
- **Shaders** are built once for each kind of shape, and a background dimmed to black is not read at all.
- **Refresh rate** on a Mac is that of the screen the window is on. Notes are drawn for the moment the frame will be seen,
  which is measured from the frames before it.
- **MP3 without an encoder delay** gets 529 samples of silence in front. macOS cuts them off and osu! does not,
  so the music would run 12 ms ahead of the notes.
- **Slider ends** count from 36 ms before the end, as in osu!, but their sound waits for the end.
- **Collections** of osu! are only read. The first change to one in Bloosu makes a copy next to your settings, and from
  then on Bloosu shows the copy.
- **New maps** come from [catboy.best](https://catboy.best), a mirror that needs no login, because osu! lets only its own
  game download from its servers. Bloosu tells the mirror its name and this page, loads at most four files at once, waits
  when it is asked to, and has no button to download everything. Maps are kept next to your settings, not in osu!. On
  Windows and Linux `curl` does the loading.
- **Tablets** are found by the list of [OpenTabletDriver](https://github.com/OpenTabletDriver/OpenTabletDriver), as in
  osu!lazer. Bloosu takes the tablet over, so close the driver of its maker. macOS asks for Input Monitoring for some
  models. The pen moves the pointer only while Bloosu is in front. The pen tip is the left mouse button, and its other
  buttons do nothing. `python3 tools/tablets.py FOLDER > host/tablets.h` reads a newer list, and
  `host/tablet_tests.c` checks it.
- **Presses** are judged by the time of the key event, not by the frame they were seen in.
- **Score** may differ from osu! on some replays. They store the cursor about 60 times a second, which is not enough
  to repeat every spinner turn and slider end. Hits always match.
- **Double Time and Half Time** cut and join the song between the drum hits, so none is lost. A hit can still move by
  up to 8 ms, 1 ms on average. Wind Up, Wind Down and Adaptive Speed do the same while the song plays. Nightcore and
  normal speed are exact.
- **Input** on a Mac: with "Read keys and the mouse straight from USB", a real-time thread takes the reports of keyboards
  and mice from IOHID while you play. macOS asks for Input Monitoring for this. The same press also comes through
  macOS; the first of the two counts. Tablets are always read on this thread. `--measure` prints the delays.
- **Windows and Linux** draw with OpenGL 3.3 and get the window, input and sound from SDL. SDL gives raw mouse moves
  under X11 a wrong time, so Bloosu takes the time when it reads them.
- **Sound on Linux** may be asked for in bunches when the sound server uses a big buffer. The song clock follows only the
  first request of a bunch, or it would jump and hit sounds would come before the notes.
- **`flake.nix`** wraps the Linux download instead of building Bloosu, because Blood is not in nixpkgs.
- **Videos** are read by a small build of FFmpeg on every system, because the players in macOS and Windows cannot open
  the `.avi` and `.flv` files that many maps have. A frame is shown by its own time stamp, as in osu!lazer.
- **Storyboards** follow osu!lazer where it differs from osu!stable. All pictures are read on the loading screen, so
  none is late, and restarting a map does not read them again. Each moment has a list of the sprites that are there, so
  one with 18,000 of them takes less than a tenth of a millisecond of each frame.
- **Going back in a replay** plays it again from the first note without showing it, so score, combo and health are
  always those of the replay. This takes about 15 ms.
- **Mods** follow the code of osu!lazer. Most of them were checked by playing the same maps with the same input in both.
- **Mania** was checked the same way: 81 plays with 13 sets of mods gave the same verdicts, score, combo and health in
  osu! 2026.1204 and in Bloosu.
- **A map's skin** replaces your skin piece by piece, as in osu!lazer. A piece that neither has is drawn by Bloosu.
- **Star ratings** come from osu! first. Bloosu then counts them again by the rules of osu!lazer, with your mods, and
  does the same for maps from `.osz` files.
- **Practice** never saves a score and cannot be failed. It starts at a new combo at least four seconds before the chosen
  place, and notes keep the numbers, the colours and the Wind Up speed of the whole map.

## Not here

Playing online, sending maps to osu!, editing storyboards, and the list of scores that osu!stable
keeps. Its replays open from `.osr` files.

## Credits

The list of graphics tablets in `host/tablets.h` comes from
[OpenTabletDriver](https://github.com/OpenTabletDriver/OpenTabletDriver) under the LGPL 3.0, see `host/tablets.txt`.

Videos are decoded by [FFmpeg](https://ffmpeg.org) under the LGPL 2.1. Its source is attached to every release, and
`tools/ffmpeg.sh` builds it.

The rules (hit windows, stacking, sliders, spinners, scoring) and curve maths follow
[osu!](https://github.com/ppy/osu) and [osu!framework](https://github.com/ppy/osu-framework), used under the MIT licence:

> Copyright (c) ppy Pty Ltd <contact@ppy.sh>
>
> Permission is hereby granted, free of charge, to any person obtaining a copy
> of this software and associated documentation files (the "Software"), to deal
> in the Software without restriction, including without limitation the rights
> to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
> copies of the Software, and to permit persons to whom the Software is
> furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all
> copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
> IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
> FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
> AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
> LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
> OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
> SOFTWARE.
