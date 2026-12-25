# How the wall works

    input gain -> divide by the ceiling -> wall 1 -> wall 2 -> safety clamp -> times the ceiling

**True peak.** Each sample's surroundings are rebuilt at 8 times the sample rate (4 times from 100 kHz up) with a 64-tap windowed sinc,
and a parabola through the three highest points finds the top.

**Wall 1.** The gain each sample needs is held for the whole look-ahead (sliding minimum), then averaged twice, with the two averages
together as long as the look-ahead. So the gain moves in a smooth curve and has fully arrived when the peak does. The release sits in
between, in dB: a fast part that recovers from single peaks, and a slow part that follows the average reduction and holds some of it back.
Only the character in use runs. When you switch, the new one starts from where the old one is, runs along unheard until it has seen a full look-ahead (about 10 ms), and is then faded in, so switching never clicks and the ceiling holds during the switch.

To keep the processor load low, the true-peak detector does the full 8x curve only when the samples come near the ceiling, and linked channels share one gain calculation. Compared with 0.1.0, which did everything all the time, the result differs by less than -130 dBFS.

**Wall 2.** A moving gain can lift the curve between two samples by a hair, so the result is measured again and trimmed with 1 ms of look-ahead.

**Latency.** 350 samples at 48 kHz, 7.3 ms, the same for every setting, and reported to the host.

## Measured (tests/DspTest.cpp, with a separate 32 times, 256-tap meter)

- Drums, clipped guitar-like tones and noise with content up to 20 kHz, 8 to 24 dB over, at 44.1, 48, 96 and 192 kHz: true peak within 0.02 dB of the ceiling, samples never over it.
- Digital noise right up to half the sample rate, which no recording contains: true peak up to 0.45 dB over, samples never over.
- 50 Hz tone limited by 6 dB: 0.1% distortion on Clean, 1.2% on Punch, 0.01% on Thick.
- Music under the ceiling comes out unchanged.
