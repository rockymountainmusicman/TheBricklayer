# The Bricklayer

A true-peak brick wall limiter. Put it last: nothing comes out louder than the ceiling, not even between the samples. A foreman on the
panel watches how hard the wall is working and says how far to turn down before the music goes flat. VST3, Audio Unit and standalone
app. Mono, stereo, and mono in to stereo out.

This is an independent design and is not affiliated with or endorsed by any hardware or software maker.

![The Bricklayer](docs/TheBricklayer.png)

## Controls

| Control | What it does |
|---|---|
| Input | -12 to +24 dB into the wall. Further up is louder |
| Ceiling | The highest level that comes out, -12 to 0 dBTP (default -1.0) |
| Release | 10 ms to 1 s. How quickly the level comes back after a peak |
| Clean / Punch / Thick | Three characters. Clean: 4 ms look-ahead, for masters. Punch: 1.2 ms and half the release time, lets drums snap. Thick: 5 ms and double the release time, dense and held together |
| On | Off passes the sound through untouched with the same delay |
| True Peak | Measures and limits the curve between the samples. Off = the samples only |
| Link | Both channels come down together |
| Auto Release | Single peaks recover quickly, long loud passages slowly |
| Match Loudness | Turns the result down by the Input gain, for a fair comparison. Switch it off before you bounce |
| Hear the Rest | Plays only what the wall takes off. Never written into an offline bounce, and never on when a session opens |

The display: dark is what comes out, grey is how high it was, and the bricks light up where a peak went over the ceiling. Click it to
reset *Highest out*.

**The foreman:** above about 6 dB of average limiting the sign turns yellow and says how many dB to come down, which is back to about 3 dB.

## How it works

See `docs/circuit-notes.md`. The engine is `Source/dsp/WallLimiter.h`, which needs no framework, so the DAWs' master output can use it as it is.

## Build

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release

Every push builds the Windows, Mac and Linux installers on GitHub. Download them from the run under **Actions**: `TheBricklayer-Setup.exe`,
`TheBricklayer-Mac.pkg`, `TheBricklayer-Linux.tar.gz`. They are not signed, so Windows and macOS warn the first time.

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor and a Fetzer Valve JFET stage ahead of the limiter, so the ceiling still holds, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
