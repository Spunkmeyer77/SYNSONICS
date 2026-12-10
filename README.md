# SYNSONICS

**SYNSONICS** by **Transistor Labs** is an AU / VST3 drum machine plugin modelled on the 1981 Mattel Synsonics Drums.
The voices were fitted to recordings of the original hardware: triangle-wave toms with their downward pitch sweep,
the chopped-noise snare with its 73 Hz body, and the open / closed cymbal that share one voice like the original.

- Bass Drum, Snare, Closed Cymbal, Open Cymbal, Tom 1, Tom 2 - Level, Tune / Tone, Decay, Pan, Mute, Solo
- Reverse-style Attack on Snare and Open Cymbal (up to 2 s, cuts off at the peak)
- 16-step host-synced sequencer, 16 patterns, pattern chain (up to 8), drag-and-drop MIDI export (PRINT)
- GM drum map MIDI input, clickable pads with LEDs, velocity sensitivity
- Mac (AU + VST3, macOS 10.13+), Windows (VST3), Linux (VST3)

Downloads are on the [Releases](../../releases) page. Store: https://ticcoross.gumroad.com/ - contact: ticcoross@gmail.com

## Building
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target SYNSONICS_VST3      # SYNSONICS_AU on Mac
```
Releases are built by GitHub Actions when a version tag (`v1.2.3`) is pushed.
`tools/make_resources.py` regenerates the UI resources and `Source/Layout.h` from the artwork.
