# Proteus

A WCLAP port of [Proteus](https://github.com/GuitarML/Proteus) by GuitarML (GPL-3.0, version 1.2). It is not an official build.

Build: `scripts/build-port.sh ../proteus` in `circuit-forge`, after
`git submodule update --init modules/{RTNeural,json,libsamplerate}` and the same for `modules/xsimd` in `modules/RTNeural`.

## Models

As the original, it comes without a model and passes its input on until one is loaded. LOAD MODEL asks for files, not for a folder: they are
copied into the plugin and stay in the menu until it is removed from the session. The session itself keeps the model that is loaded, not
the others. A second model of the same name gets a number. Sessions of the original open, but their model has to be loaded again: they
only have its path. Models are LSTM networks of size 40 as a snapshot or with one knob, which the editor shows in blue and orange.

## The cabinet is another one

`cabinet/default_ir.wav` takes the place of `resources/default_ir.wav`: neither the repository nor its history says whose recording that is.
The one here is calculated by `cabinet/make_cabinet.py`, so with the IR switch on, the port doesn't sound like the original. To go back to
the original's, change `CABINET` in `CMakeLists.txt`.

## What works

Tried by script in the kit's test page: the knobs, the IR switch, the menu, LOAD MODEL with one and several files, states with the editor
open and after reopening, with the audio running and suspended. 15 files that are no models, or damaged ones, change nothing.

The sound was compared with the unchanged original, built natively with its own JUCE, both with the original's impulse response: 68 renders
with snapshots, a model with a knob, the cabinet on and off, loading models while playing, at 44.1 to 192 kHz with blocks of 1 to 1000
samples. These sources, also built natively, gave the same samples before the resampler was changed. With it they are one sample later at
44.1 and 48 kHz and differ by -92 dB. At 96 and 192 kHz the original drops blocks. `module.wasm` differs by rounding, and as much as the original from
itself when its input changes in the last bit: these networks feed their output back.

## What was changed

- A state has the model itself (`model_data`) beside the original's attributes. In the original a session without its file lost the sound.
  A state without a model unloads the one that plays.
- New networks are built while the old ones play. The original loaded into the ones it was playing, in silence. The short fade is the same.
  Loading a state with the same model doesn't interrupt the sound.
- A file that is no model, or a damaged one, is refused. In the original it could crash the plugin. Models with two knobs are refused, too:
  the original offered them and played them with the wrong network.
- The equaliser follows its knobs and the model plays with the editor closed, too. Opening the editor doesn't load another model; the
  original loaded the first one of the folder if the session had none.
- A parameter in a state that isn't a number gets its default.
- `Eq4Band` is written anew. The original's is based on 4BandEQ by Michael Gruhn, whose terms are no free licence. The same three
  filters and gains, and the same samples.
- `myLookAndFeel`, which draws the knobs, is written anew: it named another author and no licence.
- Input samples that are no numbers become 0, and the rest is limited to +40 dBFS. In the original one such sample silenced the plugin for good.
  A reset clears networks, filters and resampler.
- `Resampler.h` takes the place of `chowdsp::ResampledProcess`, which runs the network at 44.1 kHz: at 88.2 kHz and more that one dropped whole
  blocks. The converter is the same, libsamplerate. The delay is constant now, reported to the host (41 samples at 44.1, 44 at 48, 87 at 96 and 173 at 192 kHz),
  and the same when switched off.
- With `PROTEUS_HEADLESS` there is no editor: `module.wasm` plays, `ui.wasm` holds a second processor that is only edited and shown.

xsimd's SSE code runs on WebAssembly's 128 bit SIMD through Emscripten's headers.
