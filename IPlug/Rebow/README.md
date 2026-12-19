# Rebow VST3

This is a C++/iPlug2 implementation of the MIDI-envelope engine in
`Sequencers/Rebow.jsfx`. The engine is independent of iPlug2 and has a small
native test executable. The plugin exposes the parameters to the host and
provides a custom graph and controls.

The iPlug2 framework is pinned as a Git submodule at `IPlug/iPlug2`.

## Requirements

- Visual Studio 2022 with **Desktop development with C++** (MSVC and Windows
  SDK).
- CMake 3.14 or newer.
- The iPlug2 VST3 SDK, downloaded by the framework setup script if it is not
  already present.

VS Code is the editor; it does not include a C++ compiler. Install the Visual
Studio C++ workload separately. The CMake Tools VS Code extension is optional.

## Build on Windows

Run the build script from the repository root:

```powershell
.\IPlug\Rebow\build.ps1
```

The script locates Visual Studio and CMake, initializes iPlug2 and the VST3 SDK,
builds the VST3, runs the engine tests, and prints the exact REAPER scan path
and newest versioned bundle. Before building, it removes prior versioned bundles
when possible. Bundles that remain locked by REAPER are left in place without
stopping the build.

Use `-Clean` for a fresh configure:

```powershell
.\IPlug\Rebow\build.ps1 -Clean
```

On Windows, each successful plugin link is published in
`IPlug\Rebow\build\out` as a versioned bundle such as
`Rebow-1.0.0-b1.vst3`. The DLL inside the bundle receives the same name, so a
loaded build does not share a file path with the next build. The same build
number is included in the product name shown by the DAW, for example
`Rebow 1.0.0 b1`. Add this `build\out` directory to REAPER's VST plug-in scan
paths. REAPER can keep the old DLL loaded while a new build is published;
rescan plugins and restart REAPER to use the new build.

The temporary fixed-name `Rebow.vst3` staging bundle is removed after each
successful versioned publish. Set `-DREBOW_VERSION_VST3=OFF` to keep only the
fixed-name build output. System plug-in deployment is disabled for this project.

The custom UI uses the same 860 by 410 design as the JSFX while scaling to fit
the editor size supplied by the host. Host-selected window dimensions and the
corner resize handle relayout the interface without changing the control
coordinates or parameter values. Note Length and Retrigger use in-UI dropdown
lists, so opening, selecting, and dismissing them behaves consistently across
platforms without depending on native popup menus.

The shared UI widgets live in `Controls/` and in the `Rebow::Controls` C++
namespace. `RebowVelocityBarControl` displays a velocity-dependent amount
relative to a neutral value; `RebowValueBoxControl` displays a numeric or time
parameter; `RebowToggleButtonControl` toggles a boolean parameter;
`RebowTabButtonControl` switches a page through callbacks;
`RebowShapeBoxControl` previews an envelope shape; and `RebowMenuBoxControl`
displays an enum parameter or callback-backed value and opens a selectable list.
Page-specific containers and controls remain alongside the plugin.

Expression and Dynamics each have latching Mute (M) and Solo (S) buttons.
If any output is soloed, only soloed outputs can generate CCs; mute always
takes precedence. Incoming MIDI is unaffected. Envelopes continue running
while muted, and resume output at the next scheduled tick when enabled.
The graph shows the most recently played MIDI channel's curves, including
velocity and soft-retrigger blending; dots show active channels. Before the
first note, the graph previews the curves at zero velocity.

To run the host-independent engine tests:

```powershell
ctest --test-dir IPlug\Rebow\build -C Release --output-on-failure
```

If only testing the engine, configure without the plugin target:

```powershell
cmake -S IPlug\Rebow -B IPlug\Rebow\build-tests -DREBOW_BUILD_PLUGIN=OFF
cmake --build IPlug\Rebow\build-tests --config Release
ctest --test-dir IPlug\Rebow\build-tests -C Release --output-on-failure
```

The VST3 wrapper currently relies on iPlug2's MIDI event callbacks. Validate
note routing and generated CC output in REAPER. In the pinned iPlug2 adapter,
note-on, note-off, poly-pressure, and SysEx events reach the plugin callbacks;
incoming CC, program-change, and pitch-wheel pass-through is not implemented
by that adapter yet.
