# CsoundQt 7.5.0 Release Notes

CsoundQt 7.5.0 is the next major release of CsoundQt, following 7.4.8.
It turns the widget panel into a complete interface toolkit, adds standalone
Widget-Only and Kiosk application windows, brings new Text Browser, Tab
Container, Spectrogram and Spectrograph widgets, makes panel editing and
performance keyboard-friendly, and unifies offline rendering and recording
under Render History. (The 7.4.9 tag was a packaging/version update without a
separate feature set; this release covers all changes since 7.4.8.)

The source and binaries can be downloaded from:
<https://github.com/CsoundQt/CsoundQt/releases/tag/v7.5.0>.

## Highlights

* **Kiosk mode** runs a `.csd` as an independent, one-file widget application.
* **Widget-Only mode** shows a document's widget panel in its own window while
  keeping its editor available.
* The new **Tab Container** widget organizes a panel into tabbed pages.
* Widget panels have logical units, global **widget scale**, per-panel **zoom**
  and smooth zoom gestures.
* The new **Spectrogram** and **Spectrograph** widgets display scrolling
  spectra and live magnitude spectra; the Spectrograph shows **PVS (f-signal)**
  channels directly as exact partial data.
* Sliders and VU meters have **rulers as part of the widget body**, with compact
  and full modes that scale with magnification.
* Flat buttons gain configurable **drop shadows** and press/latch animation.
* The **widget name overlay** shows names, channels and keyboard shortcuts in
  edit mode, during the configured peek chord, and as a shortcut-only overlay.
* Buttons can be triggered by **keyboard shortcuts**; panel widgets support
  configurable **keyboard navigation, resizing, directional jumps and focus**.
* The **Preset Manager** was rebuilt around stable preset IDs, ordering,
  shortcuts, descriptions, copy/paste and bidirectional reserved channels.
* **Context-sensitive autocomplete** understands widget channels, widget
  properties, include paths, schedules and the document's Csound code.
* **Opcode variants** can be browsed and inserted from the reworked Insert
  Opcode panel and the runtime Opcode Signatures dialog.
* **Render History** collects all offline renders and performances recorded
  from the widget panel, with format/peak/duration details, rename/delete,
  preview playback and Locate actions.
* **Plugin management** is more robust and diagnostic: managed risset
  upgrades, uninstall and dependency workflows work directly from the Plugins
  window and dependency banner.
* Dense spectrograms and spectrographs render much faster thanks to **adaptive
  decimation** that caps the drawn curve at one point per pixel column while
  preserving peaks.

## Standalone window modes

### Kiosk mode

Start one `.csd` as a self-contained application window with the `--kiosk`
command-line option. In this mode there is no editor, help dock, inspector or
file management: only the document's widget panel is shown, together with its
performance toolbar, presets and reset actions. The document's initial widget
state is saved as an internal **Original** preset, so the user can always
restore the factory state; kiosk files also remember their preset state.

### Widget-Only mode

**Switch to Widget-Only mode** converts the current document into a standalone
widget window while keeping its editor tab available. A Widget-Only window uses
the same live layout, presets, performance controls and shortcuts as the
docked panel. Multiple widget windows can run and interact at the same time.
Detached panels and Widget-Only windows can be reopened in the editor with
**Switch to Normal Mode**.

![Widget-Only window showing the Audio/MIDI Test panel](images/v7.5.0-widget-only.png)

## New widgets

### Text Browser widget

A read-only text widget displays **Markdown** or **HTML** with native
scrolling, for documentation, help pages and longer explanations inside a
panel.

![Markdown in a Text Browser](images/textbrowser-markdown.png)

* Per-widget CSS stylesheet and a starting template in the properties dialog.
* Links can be ignored (the default, keeping the panel self-contained) or
  opened externally.
* Content can be replaced at runtime with
  `outvalue "<name>/setmarkdown", "..."` or
  `outvalue "<name>/sethtml", "..."`.
* Fenced `csound` code blocks are syntax highlighted. Inline code and fenced
  blocks have independent styles, so a `code` background no longer paints over
  `pre` content.
* The widget's **Font Size** is the base size for paragraphs, headings, lists,
  code and tables; CSS can still override individual elements.

![Csound code in a Text Browser](images/textbrowser-csound.png)

### Tab Container widget

A container widget groups ordinary panel widgets into tabs. Widgets remain
normal panel members; the container records which tab each one belongs to.

![Tab Container widget](images/tab-container.png)

* Tab styles: **Left Aligned**, **Extend** (fill the container width) and
  **Join** (selected tab joins the body).
* Configurable selected/unselected backgrounds and text colours, bold flags,
  tab padding, border width and a shared border colour.
* Widgets belong at most to the topmost container containing them. Dragging a
  container moves its members.
* In edit mode, clicking a tab switches pages; widgets on inactive tabs do not
  show edit frames. Invisible widgets still reserve their layout space.
* Default colours follow the panel background; containers default to the
  Extend style and 300 × 200 points.

![Tab Container properties](images/tab-container-properties.png)

<video controls preload="metadata" style="width:100%; max-width:960px;">
  <source src="https://csoundqt.github.io/videos/v7.5.0-alpha2-zoom1.mp4" type="video/mp4">
  Your browser does not support the video tag.
</video>

## Widget panel: units, zoom and geometry

Widget geometry, fonts and visual dimensions are stored in one abstract unit,
the **CsoundQt point (`pt`)**; at 100 % scale, one point is one pixel. Legacy
pixel panels are converted once on load so existing layouts keep their size.

* **Settings → Widgets → Widget scale** (25–400 %, default 100 %) scales every
  open panel coherently: positions, sizes, fonts, borders, paddings, rulers,
  plot labels and edit frames.
* Panels can be zoomed in place with **Ctrl++** / **Ctrl+-** (10 % steps) and
  **Ctrl+wheel** (progressive steps anchored under the cursor). Zoom is smooth
  and keeps the view under the pointer.
* Per-panel **Zoom** (25–400 %, default 100 %) is stored in `<bsbPanel>` as the
  startup magnification and multiplies with the global widget scale. The
  current magnification is shown in the edit toolbar; clicking it resets zoom,
  as does **Reset Widget Magnification** (default **Ctrl+Alt+0**).
* **Enable Zoom while playing** (default off) controls whether zoom gestures
  and shortcuts are active during performance, including Kiosk mode.
* Detached widget panels live in a scroll area sized from the unzoomed panel,
  so the window never resizes while zooming; scrollbars appear when the zoomed
  content outgrows it.

![Widget panel zoom setting](images/v7.5.0-panel-zoom.png)

<video controls preload="metadata" style="width:100%; max-width:960px;">
  <source src="https://csoundqt.github.io/videos/v7.5.0-alpha2-zoom2.mp4" type="video/mp4">
  Your browser does not support the video tag.
</video>

### Rulers on sliders and VU meters

Showing a ruler no longer changes the widget's body size. Sliders and VU
meters always reserve room for the ruler; it can be hidden, **compact** or
**full**, and scripted dynamically from Csound. Ruler label gaps, padding,
tick lengths and minimum tick spacing scale with magnification. End ticks
align with the border rows, compact rulers use short ticks, and VU meter
orientation follows the body. Existing files are converted once on load.

![VU Meter widgets with integrated rulers](images/v7.5.0-rulers-vu.png)

![Sliders and flat sliders with integrated rulers](images/v7.5.0-rulers-slider.png)

### Knobs, sliders and spin boxes

* **Knobs** gain a **Step** value that snaps to multiples anchored at the
  minimum and moves exactly one step with the mouse wheel or arrow keys, a
  **Value padding** setting and a **1 Decimal** format. Knob positions are
  snapped before painting/updating to eliminate between-step flicker.
* Knob property dialogs are reorganized into a compact grouped grid.
* Sliders gain discrete **Step** values, double-click direct value entry,
  separate Value/Appearance groups and a flat style with full cache/dirty-region
  repaint support.
* ScrollNumber **Step** and **Resolution** are independent, with migration of
  existing panels. Spin boxes handle Escape, arrow keys and typing more
  predictably.
* Knobs and checkboxes normalize old rectangular geometry on load; checkboxes
  are square by default and gain an optional flat circular style.
* **Labels and displays** support bold text, Markdown/HTML rendering where
  applicable, locking and alpha backgrounds; Label → Text Browser and
  Spinbox ↔ ScrollNumber transformations are available from the context menu.
* **Waveform** and **table plot** displays support pan/zoom gestures,
  configurable axis/grid colours and faster cached painting; waveform Shift+drag
  selections expose `selection`, `getselection` and a selection-changed
  instrument.
* The bundled widget font set includes ProggyClean and ProggyTiny; widget
  properties are grouped consistently into Geometry, Value, Appearance,
  Prefix, Widget and MIDI sections.

### Buttons and shadows

* Flat buttons gain **drop shadow** sizes: **No Shadow**, **Small**, **Medium**,
  **Large** and **XL**. Shadows scale with panel magnification, and pressed or
  latched buttons animate into the shadow while remaining visually pressed.
* Buttons can be Event, Value or **Property** type. A Property button sets a
  boolean property of another widget (for example `docs/visible`) while
  pressed or latched and works even when Csound is not running.
* Buttons gain **Horizontal Align**, **Baseline** adjustment, **Press Time**
  (default 50 ms) and configurable **Shortcut** assignment.
* Reserved channels such as `_Play`, `_Stop`, `_Pause` and `_Render` work for
  any button type.

![Button gallery with drop shadows on light and dark panels](images/v7.5.0-button-shadows.png)

## Keyboard control, overlays and focus

### Widget name and channel overlay

Widget name/channel badges are drawn by a panel-level overlay instead of being
clipped inside tiny widgets. Badges extend outside narrow widgets when there is
room, follow moves, resizes, visibility changes and tab switches, and can be
configured with opacity and **Crisp** ProggyTinyTT rendering.

* **View → Name Overlay** shows names/channels in edit mode.
* Holding the configured **Name Overlay Peek** chord (default **Ctrl+Alt**)
  temporarily shows the badges during performance without entering edit mode.
* **Toggle Keyboard Shortcuts Overlay** (default **Ctrl+T, O**) shows only
  keyboard shortcut badges on top of widgets, hiding names and channels. It is
  available per panel and in the Widget-Only/Kiosk View menu.

![Widget names, channels and shortcut badges shown in edit mode](images/v7.5.0-name-overlay.png)

![Keyboard shortcut-only overlay on the widget panel](images/v7.5.0-shortcuts-overlay.png)

<video controls preload="metadata" style="width:100%; max-width:960px;">
  <source src="https://csoundqt.github.io/videos/v7.5.0-alpha2-name-overlay-peek.mp4" type="video/mp4">
  Your browser does not support the video tag.
</video>

### Keyboard navigation and widget focus

* Buttons and checkboxes can be assigned keyboard shortcuts; pressing the key
  during performance activates the widget as if clicked.
* **Tab** / **Shift+Tab** cycle focus among panel widgets; **Shift+click**
  focuses a widget without activating it. Keyboard focus is resolved from the
  active Widget-Only window, detached window or main window.
* Add **Shift+Arrow** resizing, **Ctrl+Arrow** directional jumps, and
  **Ctrl+Shift+Arrow** add-to-selection while editing the panel.
* In performance, **Ctrl+Arrow** navigates focus using the same projected-band
  rules. Focused widgets respond to keyboard shortcuts such as `+`/`-` zoom,
  arrow-key adjustment and Enter activation.
* Previous/Next Tab are configurable shortcuts (default
  **Alt+PageUp/PageDown**); alignment shortcuts default to
  **Ctrl+Alt+arrows** and are active only in widget edit mode.
* The focus indicator now derives its colour from the panel background,
  scales with panel magnification, and draws as two non-overlapping corner
  brackets. Its settings expose size, line width, offset, colour seed and
  opacity; the obsolete "Use panel's foreground colour" option was removed.

![Widget focus indicator during performance](images/v7.5.0-focus-indicator.png)

## Presets overhaul

The preset system has been rebuilt around stable preset IDs, names and manual
ordering:

* **Preset Manager** has a filter, read-only 0-based **Index** column, Name,
  Shortcut, Description and Attributes columns. Presets can be reordered by
  multi-selection drag and drop, cut/copied/pasted, edited in place, deleted
  with undo, and marked as the startup preset.
* Presets gain optional **Shortcuts** and **Descriptions**. Preset shortcuts
  activate while the document is performing.
* **Preset Manager** is available from the Widgets menu, the Widget-Only/Kiosk
  Presets menu, the `_PresetManager` reserved button channel, and the preset
  selector in widget-window toolbars.
* The reserved preset channels are now bidirectional `_PresetIndex` and
  `_PresetName`; legacy preset channels are migrated with
  `util/dev/migrate-preset-channels.py`, and documents still using old names
  show a notice when loaded.
* `presetinclude` controls whether a widget participates in presets. In Kiosk
  mode the internal **Original** preset provides a factory-reset state.

![Preset Manager with index, shortcuts and descriptions](images/v7.5.0-preset-manager.png)

## Spectrogram, Spectrograph and PVS

### Spectrogram widget

The Spectrogram reads a named Csound audio channel and draws a scrolling
time/frequency image. FFT size, update rate, window, frequency/dB ranges and
colormap (Viridis, Magma, Inferno, Plasma, Grayscale or Hot) are configurable.
Clicking selects a peak and shows frequency, note name and cents. Drag pans
both axes; wheel/Shift+wheel pan and Ctrl+wheel/Ctrl+Shift+wheel zoom. The
**History** span is 1–60 seconds, and the image fills the widget width.

![Spectrogram widget](images/v7.5.0-spectrogram.png)

<video controls preload="metadata" style="width:100%; max-width:960px;">
  <source src="https://csoundqt.github.io/videos/v7.5.0-alpha2-colormap.mp4" type="video/mp4">
  Your browser does not support the video tag.
</video>

### Spectrograph widget and PVS support

The Spectrograph displays the current magnitude spectrum of an audio or
**PVS (f-signal)** channel. In PVS mode it reads the PVS frame directly from
Csound (`pvsout`) without running a second FFT in CsoundQt, and displays the
real frequencies of each bin.

* Rewritten analysis/rendering supports **line**, **fill**, **step**,
  **step-filled**, **Points** and **Gaussian Hull** modes, with configurable
  point radius, point opacity and Gaussian width.
* Real-frequency mode supports exact PVS partial frequencies; Gaussian Hull
  sums optimized Gaussian outlines and fills over the spectrum.
* Background, foreground and axis/grid colours are configurable. Drag pans,
  wheel/shift-wheel pan axes, Ctrl-wheel/Ctrl-Shift-wheel zoom, double-click
  resets, and the optional **Peak Channel** reports the nearest peak frequency
  while the mouse is held.
* Render modes and PVS/audio sources are validated against each other.

![Spectrograph showing a PVS channel in Points mode](images/v7.5.0-spectrograph-pvs.png)

![Spectrograph showing a PVS channel in Gaussian Hull mode](images/v7.5.0-spectrograph-gaussian-hull.png)

### Adaptive decimation and faster drawing

Dense spectrum drawings now use **adaptive decimation**. The fill polygon keeps
at most one point per pixel column and preserves the highest amplitude in each
group, so peaks remain intact while the number of polygon points drops sharply.
The stride automatically returns to one when zoomed in or when real-frequency
mode has fewer points. The behavior is controlled by **Decimate dense spectra**
in the Spectrograph properties dialog and by the `spec/decimate` property.
Together with one-pixel line rendering and cached graphics, this makes dense
spectrum updates much faster and avoids GUI stalls.

![Decimate dense spectra option in Spectrograph properties](images/v7.5.0-decimate.png)

## Editor and opcode tools

### Context-sensitive autocomplete

Autocomplete now uses the document context: it completes opcodes, variables,
widget channels, widget properties, include paths and schedules. Widget
channel fields also suggest literal channels used in the document and reserved
channels such as `_Browse`, `_Play`, `_Render`, `_Locate` and `_PresetManager`.
Property completion works on `<channel>/<property>` paths, and opcode variants
are filtered by type.

![Widget property completion](images/v7.5.0-autocomplete-properties.png)

![Widget channel completion](images/v7.5.0-autocomplete-channels.png)

### Opcode variants and signature help

The **Insert Opcode** panel was reworked with descriptions, expandable runtime
variants, full search across descriptions and signatures, persistent
Lines/Full controls, Tab/Shift+Tab expansion and **Opcode Help**. A new
**Query Opcode Signatures** dialog queries the actual runtime opcode catalogue
via `csoundNewOpcodeList()`; its cache refreshes when plugins change.

![Insert Opcode panel with opcode variants](images/v7.5.0-insert-opcode.png)

![Query Opcode Signatures dialog](images/v7.5.0-opcode-signatures.png)

* Generated signatures flatten optional arguments into one trailing optional
  group, e.g. `diskin2(ifilcod[,kpitch, iskiptim, ...])`.
* Help pages load asynchronously on a worker thread, pending navigations are
  cancelled, and **Focus Help Panel after help action** keeps focus where you
  are working.
* **Go to Source** handles statement-form UDO calls, **Copy Style** keeps value
  ranges, and Escape closes dialogs, find bars and popups without being
  swallowed by banners or the virtual keyboard.
* Editor zoom is session-only and leaves configured base font sizes untouched.

## Rendering, recording and Render History

### Offline rendering

Every render uses the **Render** dialog: file type (WAV, AIFF, FLAC, CAF,
WAV64), sample format, file name, sample rate, ksmps, optional end time and
whether to disable displays. **Disable Sound Output** renders with `--nosound`;
soundless renders appear in Render History without a sound file and never ask
about overwriting. End time is a real stop implemented with a generated score
marker, so indefinite notes cannot run forever.

* The status bar shows per-tab render progress, elapsed score time, file size,
  a Stop button and a Render History button.
* The performed document directory is passed to Csound as `CSQT_CSD_DIR`
  (`--env:CSQT_CSD_DIR=...`), for realtime performance, Widget-Only play and
  renders; it is omitted for unsaved buffers and bundled examples.
* Relative command-line filenames are resolved before handing files to a
  running CsoundQt instance.

### Recording workflow

Recording is a performance action (default shortcut **Ctrl+Shift+R**) and is
ignored outside performance. Recordings are named
`<filename-without-extension>-01.wav`, `-02.wav`, etc., avoiding overwriting
existing takes. In the main window they go to the configured render folder
when set, otherwise next to the `.csd`; in Widget-Only/Kiosk windows they go
to the platform music directory (`XDG_MUSIC_DIR`/`~/Music` on Unix,
`MusicLocation` on Windows).

The status bar shows a red recording indicator and monospaced `MM:SS` elapsed
time next to `ksmps`; Widget-Only/Kiosk toolbars show the same timer beside
Record. Start and finish are announced with transient banners; the **Finished
recording** banner can be clicked to open Render History. Finished recordings
also appear as render-history entries with playback available.

### Render History

Render History is a non-modal window listing source, sound file, format,
measured peak maximum, duration and sample rate. It now records both offline
renders and performances recorded from the widget panel. Each row has a
compact actions column with **Play/Stop** and **Locate**, plus rename, delete,
reveal and copy-path actions. Playback uses an ad-hoc Csound player with
`diskin2` and the current realtime audio settings, so any finished render can
be auditioned immediately.

![Render History with rendered files and playback buttons](images/v7.5.0-render-history.png)

## Plugin management

The Plugins window is more resilient and easier to diagnose:

* risset runs in a uv-managed Python by default. `LIBCSOUND_VERSION` is passed
  so risset can determine the Csound version without loading `libcsound`
  through ctypes; **Reinstall risset** recovers from broken environments.
* **Diagnostics** reports Qt TLS, uv, Python, risset and managed installation
  state. **Uninstall risset** removes only the installation managed by
  CsoundQt, leaving system or user risset and installed plugins untouched.
* The Plugins window checks PyPI for updates and offers **Upgrade risset**;
  failed lookups stay silent. Generated documentation uses the newer split
  index layout with hidden sidebar when supported by the installed risset.
* Dependency detection from `<CsMeta>` `plugins = [...]` or inferred opcode use
  creates a banner that can install the missing plugins directly. A new
  **Plugin source** label shows whether the active risset is system-installed
  or managed by CsoundQt.

![Plugins window](images/v7.5.0-plugin-manager.png)

## Console, widgets menu and application details

* **Console** output now handles carriage returns like a terminal: `\r`
  returns to column 0, overwrites the current line and renders incomplete
  lines live, making `printsk("\r%03d dB ...", ...)` status updates visible.
* The Console widget has configurable font/colours, keeps messages across style
  changes and supports zoom.
* The new **Widgets** menu gathers widget-panel actions: Name Overlay,
  Keyboard Shortcuts Overlay, Toolbar, Zoom In/Out, Reset Zoom, Properties,
  Preset Manager, Dock/Undock, Edit Mode, Add Widget, MIDI Learn and Reset
  Widgets to Original State.
* **Dock / Undock** (`Ctrl+T, D`) detaches the panel into a scroll-area window
  and docks it back; closing a detached window reattaches it.
* Widget properties are now available in a **Show Properties** browser showing
  abbreviated types, current values and editable booleans. Context menus offer
  widget transforms: Spinbox ↔ ScrollNumber, Controller → Slider and Label →
  Text Browser.
* Mouse channels `_MouseX`, `_MouseY`, `_MouseRelX`, `_MouseRelY`, `_MouseBut1`
  and `_MouseBut2` update reliably during performance and over the panel
  viewport. They can be read with `chnget` using the per-panel setting
  **Detect at start / Disabled / Always**, with optional context-menu
  suppression during performance.
* Numeric property reads via `invalue "<widget>/<property>"` are supported.
* Settings → Widgets is tidier, with bounded numeric fields, aligned frame
  colour buttons, configurable tooltip behavior and opaque click-through
  rules: displays with a description can show tooltips, while labels, images
  and displays without a description remain click-through.
* Message Level is now four checkboxes (**Version**, **Info**, **Events**,
  **Benchmarks**) instead of a combobox. Render settings moved into the Render
  dialog; Recording moved to the Audio tab; obsolete Advanced options were
  removed.
* Fusion-style flat scrollbars are applied consistently through a global event
  filter with per-widget track backgrounds. The application desktop filename is
  set for Wayland compositors, matching the desktop entry and application icon.
* Reserved file channels: `outvalue "_Locate", "<file>"` reveals a file in the
  system file manager (relative paths resolve against the current document),
  and `_SaveBrowse` opens a native save-file dialog like `_Browse`/`_MBrowse`.

## Examples and developer tooling

* Added examples for the new widgets and features: **Text Browser**, **Tab
  Container**, **Knob**, **Spectrogram**, **Spectrum Analyzer2**,
  **Spectrograph PVS**, updated button/knob/slider templates and
  **AudioMidiTest**.
* Broad modernization of bundled examples to Csound 7 syntax and cleaner
  code, including the Live Collection, FLOSS Manual, McCurdy Collection
  (Modulation, Filters, Granular, Reverb), Stockhausen *Studie II-2* and the
  *Translations* examples (`bubbles.csd`, `tpzl.csd`).
* Obsolete examples were removed, and large source audio was converted to
  FLAC to reduce the example set size.
* `--debug-ui-script FILE` gained window-delivered key events, widget
  selection, detached-panel targeting, click-target screenshots and selection/
  window logging. `--debug-render-widgets-as-png FILE` renders a panel directly.
* New maintainer tools: `util/dev/migrate-widget-panels.py`,
  `migrate-sliders.py`, `migrate-preset-channels.py`,
  `modernize-syntax.py`, `modernize-loops.py` and `modernize-style.py`, with
  tests for panel migration, preset channels, slider CLI and modernizer rules.
* `src/opcodes.xml` is refreshed from the current Csound 7 opcode catalogue,
  with runtime opcode signatures queryable from the application.
* Command-line additions include `--norecent` (alias for `--no-recent-files`),
  `--kiosk`, `--widgetonly` and **`--no-recovery`** to skip the crash recovery
  prompt. Debug UI scripts and debug widget renders now skip recovery
  automatically, so stale session files cannot interrupt scripted runs.
* Fixed a startup bug where a preset's string value for a Display widget could
  pre-create a string channel before the first performance, causing
  `channel already exists with incompatible type` errors in
  `chnset`/`outvalue`; pre-play queued string updates are now flushed with
  numeric updates.
* CI/build updates: portable Linux Csound build workflow, AppImage revision
  update tooling, Windows artifact download fallback, async UI-script tests
  and official-release CI checks.

## Sound fixes and stability

* Startup parameter reads for `0dbfs` honor a document's `0dbfs = 32768`
  everywhere else it passes `--0dbfs=1`.
* Scopes and spectrographs zoom/pan calculations were corrected; table plots
  and waveforms repaint faster, including wide-line and filled rendering.
* Slider, spin-box and widget shutdown paths no longer crash from late
  `stop()` calls; font metrics are snapshotted on the GUI thread.
* Latched button state, widget visibility, tab membership and active preset
  state survive saving and reloading.
* Waveform `Shift+drag` selections survive stop/restart and geometry changes,
  and selection changes can trigger a Csound instrument.
* **Scope** properties use a Source menu (Output Channel or Named Channel);
  the deprecated Graph widget no longer appears in the edit toolbar, and
  obsolete Lissajou/Poincaré modes load as oscilloscope with a warning.
* Copy/paste can remap widget UUIDs across files, and panel Copy/Cut/Paste use
  the panel edit history.
