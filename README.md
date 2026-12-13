# IRIE

Hardware-independent audio engine playground. First milestone: deterministic mono PCM16 synthesis on the NULL target.

```sh
sh build.sh
```

C++11, no external dependencies, no device output. The build runs tests and a NULL demo that reports sample count, peak and checksum.

## Contract

See [irie.h](include/irie.h). Single engine instance; calls must be serialized by the caller. Valid sample rates: 8000–192000 Hz; 1–16 voices. Invalid init leaves the current state intact. Before initialization render produces silence. Notes and velocities are MIDI 0–127, velocity zero means note off. Patch 0 = triangle, 1 = square, 2 = saw; other patches ignored. Patch changes affect future notes only. Repeated note-on retriggers the same note. When full, voices are stolen round-robin (releasing voices preferred). Notes at or above Nyquist are ignored. Volume defaults to 127, patch to 0; reset clears voices and restores defaults without changing configuration.

Rendering is fixed-point, allocation-free, nonblocking and deterministic. Attack/release ramps are 128 samples; oscillators are intentionally not band-limited (aliasing expected). Voice mix is normalized by configured polyphony. Mono PCM16 only. No concurrency guarantees, real audio driver, PocketOS integration or performance qualification yet.

## Nightshift handover

- Single-voice DSP separated from the mixer; public API and fixed-point math unchanged.
- Block-partition regression covers all three patches, releases and retriggers.
- Spectral/reference waveform and longer-duration tests remain open.
- Measure render cost and RAM on future targets, before selecting optimizations.
- Keep hardware backends outside the DSP core.

First sound before first noise. — SID
