# Bloosu

A small osu! client for Mac, written in [Blood](https://github.com/anomalyco/blood). It plays the standard maps you
already have in osu!lazer, with your skins. It only reads the osu! folder and never writes to it.

![Bloosu playing a map with Autoplay](docs/play.png)

> [!NOTE]
> Bloosu is a fan project. It is not affiliated with osu! or ppy Pty Ltd, does not go online and does not submit scores.
> Blood itself is pre-alpha.

## Run

You need a Mac with Apple silicon and macOS 15 or later, and osu!lazer with some maps.

[Download Bloosu](https://github.com/blazee5/bloosu/releases/latest), unzip it and open `Bloosu.app`. It is not notarized
by Apple, so macOS blocks the first launch: open System Settings → Privacy & Security and click Open Anyway.

To build it yourself, install Xcode Command Line Tools and [Blood](https://github.com/anomalyco/blood) 0.0.28, then run:

```sh
./bundle.sh
open build/Bloosu.app
```

### Linux

You need a 64-bit PC with a graphics card that has OpenGL 3.3, and osu!lazer with some maps. The Linux version is new
and was only tried in a virtual machine.

To build it, install Clang 19 or later, SDL 3.4 in `/usr/local` and [Blood](https://github.com/anomalyco/blood) 0.0.28,
then run:

```sh
./bundle-linux.sh
build/bloosu-linux-x64/bloosu
```

If your osu! folder is not in the usual place, start Bloosu with `--library DIR`.

## What works

- circles, sliders and spinners with the rules and the scoring of osu!lazer
- mods: Easy, No Fail, Half Time, Hard Rock, Sudden Death, Perfect, Double Time, Nightcore, Hidden, Flashlight, Autoplay
- health and failing
- skins from your osu! library: pictures, fonts, colours and sounds
- hit sounds from the map
- search, sorting and a random song
- your osu! scores next to each map, and replays you can watch
- your own scores with their replays, kept apart from osu!
- raw mouse input with sensitivity, taken from osu! on the first start

## Keys

| In the song list | |
|---|---|
| typing | search; `stars>4` and `stars<6` work too |
| arrows, Enter | choose a map and play |
| Tab or F1 | mods |
| F2, F3, F4 | random song, sorting, settings |
| click a score | watch the replay |
| ⌃⌘F, on Linux F11 | full screen |

| In the game | |
|---|---|
| Z, X, mouse buttons | hit; the keys can be changed in the settings |
| Space | skip the intro |
| Esc | pause |
| ` | restart |
| − and = | move the notes later or earlier by 5 ms |
| , and . | volume |

Settings, scores and replays are in `~/Library/Application Support/Bloosu`, on Linux in `~/.local/share/Bloosu`.

## Check

```sh
blood test
build/Bloosu.app/Contents/MacOS/bloosu --verify
```

`--verify` plays every replay in your library through Bloosu and compares hits, combo and score with what osu! recorded.
Then it plays every map with Autoplay and expects a perfect score.

`--watch REPLAY` shows a replay, where REPLAY is the start of its file name in `osu/files`.
`--measure` prints frame time and delays when the game closes.
`--shots DIR REPLAY SECOND...` saves pictures of every screen without opening a window.

## Decisions

- **Frames** come from `CADisplayLink` with display sync off in a window and on in full screen.
  `CAMetalDisplayLink` held each frame for 41 ms on an M5 Pro at 120 Hz, this way holds it for 16 to 23 ms.
- **MP3 without an encoder delay** gets 529 samples of silence in front. macOS cuts them off and osu! does not,
  so the music would run 12 ms ahead of the notes.
- **Presses** are judged by the time of the key event, not by the frame they were seen in.
- **Score** may differ from osu! on some replays. They store the cursor about 60 times a second, which is not enough
  to repeat every spinner turn and slider end. Hits always match.
- **Double Time and Half Time** cut and join the song between the drum hits, so none is lost. A hit can still move by
  up to 8 ms, 1 ms on average. Nightcore and normal speed are exact.

- **Linux** draws with OpenGL 3.3 and gets the window, input and sound from SDL. SDL gives raw mouse moves under X11 a
  wrong time, so Bloosu takes the time when it reads them.

## Not here

Playing online, other game modes, the editor, storyboards, video, pictures from the map's own skin, importing `.osz`
files (osu! does that) and star ratings with mods.

## Credits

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
