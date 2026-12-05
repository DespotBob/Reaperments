# JSFX reference cache

Checked against the official REAPER JSFX reference on 2026-12-06. This is a
concise, repository-maintained offline summary, not a complete copy. Consult
the linked official pages for full signatures, restrictions, version support
and updates.

## Structure and controls

Source: [JSFX programming and file structure](https://www.reaper.fm/sdk/js/js.php)

- JSFX files contain metadata and optional `@init`, `@slider`, `@block`,
  `@sample`, `@serialize` and `@gfx` sections.
- `@init` runs on load, normally on transport start and sample-rate changes;
  `ext_noinit` changes that lifecycle. `@block` runs before each audio block.
- Sliders can supply enumerated options using `{option1,option2}`; REAPER
  saves slider values and exposes them for automation.
- MIDI-only effects may declare `in_pin:none` and `out_pin:none`.
- `@gfx` runs on a separate thread from audio processing. Coordinate access to
  shared state accordingly.

## Language and functions

Sources: [Language essentials](https://www.reaper.fm/sdk/js/basiccode.php),
[User functions](https://www.reaper.fm/sdk/js/userfunc.php),
[Strings](https://www.reaper.fm/sdk/js/strings.php)

- Variables are floating-point, case-insensitive, and global unless scoped by
  a function. Local memory uses indexed addresses; `gmem[]` is shared memory.
- `===` and `!==` compare exactly; `==` and `!=` use an approximate
  comparison. `&&` and `||` short-circuit but share precedence, so group
  mixed logical expressions explicitly.
- Functions declared in `@init` are available in other sections. Declare
  dependencies before callers; recursion is not supported. The last expression
  supplies the result. `local()` and `instance()` control variable scope.
- String literals are immutable; named `#` strings and numbered string slots
  are mutable. String functions manipulate their contents.

## MIDI

Source: [MIDI functions and buses](https://www.reaper.fm/sdk/js/midi.php)

- Receive MIDI in `@block` with `midirecv(offset, status, data1, data2)` and
  send with `midisend(offset, status, data1, data2)`. Drain the input queue
  and explicitly forward messages that are not consumed.
- Offsets are measured in samples within the current block. A note-on with
  velocity zero is a note-off. `midirecv` automatically passes SysEx through;
  use the buffer or string variants to inspect it.
- By default only bus 0 is processed and other buses pass through. Set
  `ext_midi_bus` in `@init` to receive all buses; `midi_bus` selects the bus
  for received and emitted events.

## Host state, memory and persistence

Sources: [Special variables](https://www.reaper.fm/sdk/js/vars.php),
[Memory and host functions](https://www.reaper.fm/sdk/js/advfunc.php),
[File I/O and serialization](https://www.reaper.fm/sdk/js/file.php)

- `srate`, `samplesblock`, `play_state` and `play_position` describe host
  state. `slider_next_chg` provides sample offsets for automation changes.
- Use `memset`, `memcpy` and `__memtop()` for local memory management. FFT
  and MDCT functions have size and memory-boundary restrictions.
- Slider values are saved automatically. Extended state belongs in
  `@serialize` using `file_var(0, ...)` or `file_mem(0, ...)`; file handle 0
  represents the current serialized state.

## Graphics and preprocessing

Sources: [Graphics](https://www.reaper.fm/sdk/js/gfx.php),
[EEL2 preprocessor](https://www.reaper.fm/sdk/js/preproc.php)

- `gfx_*` drawing and input functions are used in `@gfx`; use `gfx_w` and
  `gfx_h` for the actual available dimensions.
- `<? ... ?>` executes preprocessor code at compile time. `printf()` emits
  generated code, and `_suppress` supports conditional output.
- `config:` entries define compile-time choices; changing a configuration
  may discard state unless the supported preservation option is used.

## ReaScript

Source: [ReaScript overview](https://www.reaper.fm/sdk/reascript/reascript.php)

- ReaScript automates REAPER using EEL2, Lua or Python. EEL2 and Lua are
  built in; Python must be installed and enabled separately.
- Scripts can be created or loaded through REAPER's Actions window, then run
  as actions. REAPER can generate API documentation from its Help menu.
