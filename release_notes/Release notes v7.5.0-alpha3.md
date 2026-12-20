# CsoundQt 7.5.0-alpha3 Release Notes

CsoundQt 7.5.0-alpha3 is the third alpha preview of CsoundQt 7.5.0. It adds
PVS support and new point rendering modes to the Spectrograph, a widget
property browser and widget transforms, opcode-signature lookup and a
reworked Insert Opcode panel, a new Widgets menu with Preset Manager access,
editor channel-name autocompletion for widget properties, live carriage-return
console updates, and numerous widget, help, example and stability fixes.

The source and binaries can be downloaded from:
<https://github.com/CsoundQt/CsoundQt/releases/tag/v7.5.0-alpha3>.

## Changes since 7.5.0-alpha2

### Spectrograph, PVS and rendering

* The **Spectrograph** can now analyse a **PVS (f-signal) channel** as well as
  an audio channel. In PVS mode it reads the PVS frame directly (no audio tap)
  and supports **Points** and **Gaussian Hull** render modes when using real
  frequencies.
* **Gaussian Hull** draws an optimized summed Gaussian outline and fill over
  the spectrum, with configurable **Gaussian Width**. Points are drawn with
  configurable **Point Radius** and **Point Opacity**. Render modes are
  restricted according to whether real frequencies are used.
* **Point Radius**, **Point Opacity** and **Gaussian Width** are disabled for
  the fill, line, step and step-filled render modes.
* Switching between PVS and audio sources no longer attempts to read a PVS
  channel as audio.
* Added the `Spectrograph_PVS_Widget.csd` example.

### Widgets and property editing

* Added a **widget properties browser** (Show Properties) with abbreviated
  types (`int`, `str`, `bool`), the current value of each property and
  editable checkboxes for boolean properties. The obsolete `randomizable`
  metadata is no longer exposed or written.
* Reworked the **Button**, **Slider** and **Knob** property dialogs into more
  compact grouped layouts: Appearance controls are grouped, button Baseline
  moved into Text, the font selector is wider, and the Enabled checkbox is
  hidden while the `CSQT_enabled` property remains functional.
* Added context-menu widget transforms:
  * Spinbox ↔ ScrollNumber
  * Controller → Slider
  * Label → Text Browser
* Copy/paste can remap UUIDs across files, and panel-focused Copy, Cut and
  Paste now use the panel edit history.
* Sliders gain double-click value entry and dedicated Value/Appearance
  controls. ScrollNumber **Step** and **Resolution** are separate, with
  migration of existing panels.
* Spinbox editing improvements: Escape returns focus, arrow keys preserve
  selection, and typing replaces the value cleanly.
* Labels support bold text. VU meter painting is faster through cached
  rulers/gradients and dirty-region updates. Scope and ruler zoom
  calculations were corrected.
* Sliders, spin boxes and other widgets no longer cause shutdown crashes from
  late `stop()` calls; the font database is snapshotted on the GUI thread.
* Latched button state is persisted in the panel XML and restored on reload.

### Console, zoom and panel workflow

* **Console** output is now terminal-like: `\r` returns to column 0, following
  characters overwrite the current line in place, and incomplete lines are
  rendered live. This makes `printsk("\r%03d dB ...", ...)` status updates
  visible without waiting for a newline. Completed lines keep the existing
  analysis and colouring.
* The Console **widget** has configurable font/colours with theme-aware
  defaults and keeps its messages when its style is reapplied or zoomed.
* New **Widgets** menu collects widget-panel actions: Name Overlay, Toolbar,
  Zoom In/Out, Reset Zoom, Properties, **Preset Manager**, Dock / Undock, Edit
  Mode, Add Widget and MIDI Learn. Wrap Lines and Show Line Numbers moved to
  the Edit menu.
* **Dock / Undock Widgets** (`Ctrl+T, D`) detaches the current panel into a
  scroll-area window and docks it back. Widget-Only mode ignores Ctrl+E,
  editing is disabled there, and returning to the editor restores focus and
  the correct read-only/editable state.
* **Zoom In / Zoom Out / Reset Zoom** now apply to the focused target:
  editor, code pad, docked console or widget panel. Editor, code-pad and
  console magnification is session-only and leaves the configured base font
  sizes untouched.
* **Ctrl+wheel** zoom chooses its target (widget plot vs. panel) at gesture
  start and keeps it for the drag; panel zoom stays anchored under the cursor.
  When anchored zoom pushes part of the panel out of reach, scrollbars appear
  with an extended range so the hidden area can be panned back into view.
* **Preset Manager** is available from the Widgets menu and through the new
  reserved button channel `_PresetManager`. The Presets and
  Reserved_Channels examples mention it.
* Widget channel fields now autocomplete literal channel names used in the
  document's Csound code, collected by the code-scanning service. Button
  channel fields additionally suggest reserved channels (`_Browse`,
  `_Browse1`, `_Browse2`, `_SaveBrowse`, `_Locate`, `_Play`, `_Pause`,
  `_Stop`, `_Render`, `_MBrowse` and `_PresetManager`). The common channel
  field is wider.
* Opening a plain `.csd` without widgets no longer creates or saves a default
  `<bsbPanel>` block. The panel is created only when the first widget is added,
  keeping CsoundQt usable as a generic Csound editor without spurious XML.
* The Button Property placeholder now reads `<name>/<boolproperty>` and
  clearer wording explains that it works even when Csound is not running.

### Opcode reference, Insert Opcode and help

* Added **Query Opcode Signatures**, backed by `csoundNewOpcodeList()`, to
  inspect the actual runtime opcode catalogue. Its cache is refreshed when the
  plugin manager changes plugins.
* Improved the **Insert Opcode** panel:
  * opcode descriptions and expandable runtime variants;
  * Full search across descriptions and signatures with relevance sorting;
  * persistent Lines/Full controls;
  * Tab expands one opcode and Shift+Tab folds it;
  * Opcode Help for the selected opcode.
* Added **Settings → General → Focus Help Panel after help action** (default
  on), so help requested from Insert Opcode keeps focus where the user is
  working.
* Generated opcode signatures now flatten all optional arguments into a
  single optional group from the first optional argument onward. For example
  `diskin2` is shown as
  `diskin2(ifilcod[,kpitch, iskiptim, iwrap, iformat, iwsize, ibufsize, iskipinit])`.
  `src/opcodes.xml` was regenerated.
* The Help page loads asynchronously: pages are parsed on a worker thread and
  installed on the GUI thread, pending loads are cancelled on navigation, and
  the manual is only preloaded when the Help dock is active. Startup timing
  can be inspected with the `CSQT_STARTUP_TIMING` environment variable.
* With **risset 4.3.2 or newer**, plugin documentation is generated with
  `risset makedocs --split-index --sidebar hidden` for the new split index and
  hidden sidebar layout. Older risset installations always show the
  **Upgrade risset** button so the documentation generator can be updated.
* **Plugin manager diagnostics** can remove the risset installation managed by
  CsoundQt. Installed plugins and a separately installed user risset are left
  untouched. The Plugins window shows whether the risset in use is managed by
  CsoundQt or is a system installation.
* Fusion-style flat scrollbars are applied consistently through a global
  event filter, with per-widget track backgrounds. The Settings dialog layout
  was tidied up.

### Examples and platform integration

* Broad modernization of bundled examples to Csound 7 syntax and cleaner
  Csound code, including the Live Collection, FLOSS Manual, McCurdy
  Modulation, Reverb and sample examples. Obsolete examples
  `06A06_pdcs_tabset_tabget.csd` and `GatedReverb.csd` were removed.
* Updated `AudioMidiTest.csd`, button templates and widget examples for the
  current widget styling/geometry, and added the `Spectrograph_PVS_Widget`
  example.
* Set the desktop file name on the application so Wayland compositors match
  the window with the desktop entry and show the correct application icon.

### Developer and build fixes

* `CodeScan::Result` now includes `channelNames`, populated from literal
  channel arguments of channel opcodes in the scanned document and its
  included files. `channeltext` gained `findChannelLiterals()` for scanning
  every channel literal on a line.
* Added scanner tests for editor channel names and include-file channels;
  test projects compile the channel-literal helper.
* Fixed CI compatibility with Csound headers where `cs_float32` is not
  declared: PVS frame data is now read through `auto` and converted to
  `float` explicitly.
