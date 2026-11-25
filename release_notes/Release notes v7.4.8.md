# CsoundQt 7.4.8 Release Notes

CsoundQt 7.4.8 adds per-document widget windows and Kiosk mode, reworks the
virtual keyboard and the widget property dialogs, and removes the obsolete
Python/EventSheet scripting stack. It also refreshes several bundled examples
and fixes launching macOS builds made against a source-installed Csound.

The notes cover the changes since 7.4.7.

The source and binaries can be downloaded from:
<https://github.com/CsoundQt/CsoundQt/releases/tag/v7.4.8>.

## User-facing changes

### Per-document widget windows

* The Widgets panel context menu now offers **Detach as Window**. It moves the
  current document's live widget layout into its own top-level windo. Widget values 
  and channel bindings are preserved.
* A detached widget window stays visible when you switch to another document
  tab, making it possible to interact with multiple windet windows at the same 
  time, route audio and osc between documents, etc.
* The context menu of a detached window offers **Attach as Panel**, which puts
  the same live layout back into the dock.
* Detaching is a per-document, session-only state. Switching the global
  *Show widgets in separate window* mode resets all per-document detachments.
* Playing a document with *Show widgets on run* raises its detached widget
  window instead of the docked panel. The **Widgets** toggle and **Focus
  widgets** action follow the detached window as well.

### Kiosk mode

* **File → Switch to Kiosk mode** (formerly *Open in NoEditor Mode*) converts
  the current editor tab into a widget-only top-level window. It uses the live
  editor buffer, including unsaved changes, then closes the editor tab without
  asking to save. Playback stops during the conversion.
* Kiosk windows remember that the user converted them from the editor and offer
  **File → Switch to Normal Mode**, which recreates the editor tab with the
  current text and modification state. Widget-only windows opened directly from
  the command line or from a file do not offer this action.
* While a Kiosk window is open for a file, opening the same file in the editor
  is refused with a message and the Kiosk window is raised.

### File menu

* Export actions are grouped into an **Export** submenu: *Export without
  widgets*, *Export widgets to QML* and *Export to PDF...*.
* **Close current tab** is now **Close Tab**.
* **Reload** always reloads the document from disk and rescans its included
  files. It no longer refuses to reload an unmodified document. The separate
  *Reload Included Files* action (and its `Ctrl+Shift+B` shortcut) was removed.
* *File Information* is hidden from the File menu. Its action and code remain
  available.

### Virtual keyboard

* The CC controls are now compact flat rotary knobs with the current value in
  the centre and a single shared **CC** caption. The knob track follows the
  window palette in dark mode.
* A layout selector offers US, French, German, Spanish, UK, Italian, Swiss and
  Nordic computer-keyboard layouts. Keys show their mapped letters, and the
  labels keep a fixed size.
* The displayed octave count is chosen from the available width (between two
  and eight octaves, keeping white keys between 12 and 26 pixels where
  possible). MIDI note numbers are shown above every C key.
* Clicking a key or pressing Escape returns keyboard focus to the piano, so the
  computer keyboard keeps playing after using a spin box or knob.
* Shift-click toggles a sustained note that stays on after the mouse leaves the
  key; a normal click releases it. An optional **Click→Velocity** mode derives
  the velocity from the vertical click position (top = 1, bottom = 127).
* Layout, channel, velocity, octave and click-position velocity are remembered
  between sessions.
* Virtual MIDI and CC messages go to the most recently started real-time
  document, including detached widget-only windows, instead of always going to
  the current main-window tab.
* Fixed the CC controls sending the controller number as both the controller
  and the value; the slider value is now transmitted correctly.

### Spectrogram widget

* New **Spectrogram** widget. Its Channel is a Csound audio channel (for
  example `chnset asig, "spec"`) that carries samples from Csound to
  CsoundQt; the FFT runs in CsoundQt on the GUI thread, so the audio thread
  only fills a ring buffer.
* Analysis settings: FFT size (512 to 8192), update frequency (1 to 30
  updates per second), and Hann, Hanning or Kaiser window (with a beta
  parameter).
* Display settings: minimum and maximum frequency, a colormap (Viridis,
  Magma, Inferno, Plasma, Grayscale or Hot) and a min/max amplitude range in
  dB that is mapped to the colormap. The frequency range follows Nyquist by
  default.
* Clicking selects the nearest local peak at that time and frequency,
  highlights it, and shows its frequency with the note name and cent
  deviation, like the Graph widget.
* **History** sets the longest time span the widget can display (1 to 60
  seconds, default 10). The time axis is scaled so the whole history fills
  the widget width: each image column covers `history / width` seconds and
  an FFT update inserts the corresponding number of columns. Memory depends
  on the widget width and FFT size, not on the configured duration.
* Drag to pan both axes. Scrolling pans the frequency axis, horizontal
  scrolling (Shift+scroll with a wheel mouse) pans the time axis, Ctrl+scroll
  zooms the time axis and Ctrl+Shift+scroll zooms the frequency axis.
  Scrolling up pans the view up (the vertical direction can be inverted in
  Settings) and horizontal scrolling pans left. Dragging moves the content
  with the pointer. A **Span** readout in the top right corner shows the
  visible time window.
* The widget does not draw its own channel name; use the Channel Name
  Overlay when a label is wanted. The Graph widget remains available for
  existing documents.

### Spectrograph widget

* New **Spectrograph** widget. Like the Spectrogram it analyzes a named
  Csound audio channel in CsoundQt, but displays the current magnitude
  spectrum instead of a scrolling time/frequency image.
* Background, foreground and axis/grid colours are selectable. The axis
  colour applies to the grid lines, the plot border and the axis labels.
  FFT size, update frequency, window, frequency range, amplitude range and
  rendering mode (`line`, `fill` or `step`) are configurable.
* Drag to pan both axes; a press that turns into a drag cancels the peak
  selection. Scrolling pans the amplitude axis, horizontal scrolling
  (Shift+scroll with a wheel mouse) pans the frequency axis, Ctrl+scroll
  zooms the frequency axis and Ctrl+Shift+scroll zooms the amplitude axis.
  Scrolling up pans the view up (the vertical direction can be inverted in
  Settings) and horizontal scrolling pans left. Dragging moves the content
  with the pointer.
  When the widget has focus, `+`/`-` zoom the frequency axis,
  Ctrl+`+`/Ctrl+`-` zoom the amplitude axis, and the arrow keys pan while
  zoomed. Double-clicking resets the view.
* An optional **Peak Channel** is written by CsoundQt: while the mouse is
  pressed it receives the frequency of the nearest peak (or `0` when there
  is no peak); when the mouse is not pressed it is `-1`. The channel is a
  scalar control channel directed from CsoundQt to Csound.
* The widget does not draw its own channel name; use the Channel Name
  Overlay when a label is wanted.
* The spectrum curve is drawn with a one-pixel pen. Wider pens make Qt
  stroke the whole polyline into a filled, antialiased polygon, which costs
  several milliseconds per frame for a dense spectrum; the one-pixel
  antialiased line rasterizer is roughly 50 times faster.
* Fill mode draws one bar per pixel column instead of a single antialiased
  polygon. Qt's antialiased polygon fill is very slow for the spiky shape of
  a noise spectrum (about 10 ms per frame, more than the whole widget used
  to cost); the bars take well under a millisecond. The height of each bar
  follows the curve between samples, so the fill also stays correct when the
  spectrum points are further apart than a pixel (e.g. after zooming in on
  the frequency axis).
* New **Step Filled** render mode: the area under the spectrum is filled and
  the outline is drawn as a staircase, combining `fill` and `step`.

### Scope widget

* New **Show channel overlay** option (`showoverlay`, on by default) for the
  "ch: <channel>" label in the top left corner, so the text can be hidden for
  a cleaner display.
* New **Foreground** colour for the trace (all three display types) and a
  separate **Grid** colour for the ruler (axis lines, ticks and labels). The
  properties dialog groups them with Background, above Trigger.
* The channel list no longer offers *none*, and new scopes listen to output
  channel 1 by default. The Channel dropdown is disabled while a named Audio
  Channel is set and now explains both ways of choosing what to scope.
* New **Show ruler** option (`showruler`, off by default) for the
  oscilloscope display. The ruler gets its own margins (left and bottom) and
  the trace is drawn inside the remaining plot area, so labels never overlap
  the samples: axis lines along the left and bottom edges with amplitude on
  the left and time in milliseconds along the bottom, 0 on the right (the
  newest sample). The tick density follows the
  available size, like the table display's grid: both extremes are always
  labelled, intermediate values are added where there is room, and labels
  that would overlap are dropped. It is disabled for the other display
  types.
* The oscilloscope trace is drawn as an open polyline. It used to be a closed
  polygon, so a line along the zero level was painted in the trace colour and
  looked like part of the signal. While the ruler is shown, the zero level is
  now drawn as a grid line in the **Grid** colour instead.
* The rising-edge trigger now locks the most recent edge to the right edge
  of the display, matching the right-to-left sample flow. It used to lock the
  oldest edge it found to the left edge, so the displayed trace lagged the
  audio.
* Antialiased drawing is the default for scopes.

### Widget properties and panel defaults

* Widget property dialogs are organised into **Geometry**, **Value**,
  **Appearance**, **Prefix**, **Widget** and **MIDI** groups instead of one
  long grid. Scroll Number reuses the shared Geometry, Widget and MIDI groups.
* Scroll Number has an optional Max/MSP-style triangle prefix with a
  configurable baseline and relative vertical and horizontal size. New scroll
  numbers enable it by default.
* Captioned colour buttons show the colour as a rounded 24 px icon with a thin
  border, leaving the button background untouched. Uncaptioned buttons keep the
  original full-button fill.
* The widget panel has a per-panel **Foreground** default colour, stored in
  `<bsbPanel>` and editable in the panel properties dialog. Labels use it.
  Older panels derive a sensible value from their background. The panel
  background field is now labelled **Background**.
* Knobs are square widgets. The defaults for dark panels use `#f57c00` for the
  text and a 1 px `#f57c00` border.
* Old rectangular knob geometry is converted on load using the smaller side,
  with x/y shifted so the knob stays at the same visual centre. This also
  applies after pasting old widget XML.
* Knobs have a configurable **Background** colour and a **Use background**
  option. When the option is off (the default), the background is still derived
  from the foreground colour; when it is on, the selected colour is used as the
  flat-knob background fill.
* Button dialogs put the font size next to the family, use a placeholder for
  the event text, give the text editor two lines and share a row for Type and
  Value. 
* The Menu widget groups its style controls under **Flat** and gives the Items
  field more room.
* SpinBox, Slider and Knob have a shared **Value** group. Knob and Slider keep
  the exponent control inside it.
* The Controller widget no longer exposes the unused fade-speed and behaviour
  controls, groups its value ranges and puts the vertical channel in the Widget
  group. The border colour is disabled when the border width is zero.
* Newly created VU meters, scopes, graphs, waveforms and table displays now get
  their edit frame at their final position instead of at (0, 0).
* Table display line widths above one pixel no longer cost about a hundred
  times more than width one. Qt strokes a wider pen into an antialiased
  polygon, which is very slow for a dense curve; the curve is now stamped
  several times with the one-pixel rasterizer instead (about 30 times faster
  in the worst case). Very wide lines use a coarser stamp spacing and may
  show slight banding.
* The table display's **Filled Line** and **Bar** plot types no longer fill
  an antialiased polygon either. Filled Line uses one rectangle per pixel
  column between the curve and the baseline, and Bar draws its rectangles
  directly, so both avoid the slow path for dense tables.
* Table plots have a configurable **Axis color** for the tick marks, labels
  and the plot frame (unset follows the background); the **Grid color** is
  used only for the internal lines. The frame is now drawn even when the grid
  is hidden, so the limits of the plot are always visible. Their grid labels
  use the bundled Noto Sans at 8 px, like the other ruler-style widgets.
* Waveform cursor updates no longer rescan and redraw the whole table. The
  waveform, grid, axes and labels are cached in a pixmap and a moving cursor
  only repaints that cache plus the cursor line, which removes the high CPU
  load during playback.
* Waveforms gain a **Shift+drag selection**: the range is shown as a
  translucent overlay with opaque 1 px left and right edges, using the new
  **Selection color** (its alpha controls the fill). The overlay labels the
  start time, the duration and the end time (up to three decimals, each drawn
  only when it fits). The selection stays after the drag and is cleared with
  Escape while the waveform has focus.
  `chnget "<channel>/getselection"` returns `"<start>:<end>"` in seconds.
* Waveforms have a **Selection Changed Instrument** field
  (`selectionchangedinstr`). When set, the named or numbered instrument is
  called on every committed selection change with `p3 = 0`, `p4 = table
  number`, `p5 = start` and `p6 = end` in seconds (0/0 when the selection is
  cleared). The score event goes through the same queue as a button's event
  line.
* The waveform properties dialog arranges its colours in two columns
  (**Waveform**/**Background**, **Cursor**/**Selection**) and always uses the
  configured background colour; the "Use background color" option is gone.
* Opcode Entry help lookups are now case-insensitive, so the new all-lowercase
  opcode names find pages still stored under their old mixed-case spelling
  (e.g. `osclisten` opens `OSClisten.html`) and vice versa.
* Table plots support the same pan/zoom scheme as the other plot widgets:
  drag pans both axes, scrolling pans the value axis, horizontal scrolling
  (Shift+scroll with a wheel mouse) pans the table axis, Ctrl+scroll zooms
  the table axis and Ctrl+Shift+scroll zooms the value axis. Scrolling up
  pans the view up (the vertical direction can be inverted in Settings) and
  horizontal scrolling pans left. Dragging moves the content with the
  pointer. Both axes have their own view state, which is reset when a
  different table is shown.
* The Spectrogram and Spectrograph properties dialogs use integer frequency
  and amplitude fields of equal width, equal-width dropdowns, a shorter
  **Update** label, and hide the Kaiser beta field unless the Kaiser window
  is selected. The Spectrograph's Peak Channel field moved below the colour
  settings.
* Right-clicking the docked **Widgets** tab opens the same menu as right-clicking
  the panel background. Widgets created from that menu are placed at the centre
  of the visible panel.

### Checkboxes

* Checkboxes are square controls. Their properties dialog now has one **Size**
  field instead of separate width and height fields, and both sides stay equal
  when the widget is resized from the edit frame or through geometry updates.
  Existing rectangular checkboxes are normalised to their smaller side when the
  dialog is opened.
* Flat checkboxes have a **Circle** option. It draws the border and the filled
  check state as ellipses and disables the corner-radius control while active.
  The option is stored as `<circle>` in the widget XML and is available as the
  `circle` property.

### Widget presets

* The Widgets context menu's **Presets** submenu now offers **Manage** and
  **New**, followed by the stored presets listed by name.
* **Manage** opens a **Presets** dialog with Name, Index and Description
  columns, a name filter, an **Update** button that stores the current widget
  values in the selected preset, and a **+** button for creating a preset.
* Double-clicking a preset applies it. Enter recalls the selected preset and
  Delete removes it. Clicking a name or description of an already-selected row
  edits it in place (also F2 and the row's **Edit** context-menu action); the
  index is read-only. While the dialog is open, Ctrl+Z (Cmd+Z on macOS)
  restores a deleted preset.
* **New** asks for a required name and an optional description, then stores the
  current widget values. Names must be unique (case-insensitively); indexes are
  assigned automatically and are no longer entered by hand.
* The preset data now includes creation and last-recall timestamps. Older
  presets without a description or timestamps load normally; missing or
  duplicate names are made unique when the document is loaded.
* Saving a document without presets no longer writes an empty `<bsbPresets>`
  section. The bundled examples and templates were cleaned of empty sections
  with `util/dev/remove_empty_presets.py`.

### Editor

* Autocomplete now prefers commonly used opcodes when the completion category
  and output-type match are otherwise equal. Common opcodes such as `schedule`,
  `outvalue`, `init`, `turnoff` and `interp` no longer get buried among many 
  matches. An opcode whose output type matches the typed variable still
  ranks above an unrelated one, and unlisted opcodes keep their previous order.
* Auto-close blocks now also handles CSD XML tags. Pressing Enter after a line
  containing only an opening tag such as `<CsOptions>`, `<CsScore>` or
  `<CsMeta>` inserts the matching closing tag and indents the body, unless a
  matching closing tag already exists later in the document. Self-closing tags
  and lines that mix the tag with other text are left alone.
* The obsolete `<Cabbage>`, `<csLADSPA>` and `<MacOptions>` section tags, and
  the misspelled `<CsLincense>`, are no longer highlighted or auto-closed.

### Settings

* New **Settings → Widgets → Invert vertical scrolling** option (on by
  default). When on, scrolling up pans the plot widgets up; turn it off to
  drag the canvas with the wheel instead (scrolling up pans the view down).
  It applies to the Spectrogram, Spectrograph and table plots.

* The output and input channel spin boxes in *Settings → Audio* have a minimum
  of 1. Values saved as zero by older versions are shown as 1, matching Csound's
  own clamping. To disable an audio side, select the *Disabled* device instead.
  The output channel tooltip now describes `nchnls` rather than `nchnls_i`.
* **Allow simultaneous play** is checked by default in *Settings → General*.
  It can still be disabled to stop other performances before starting a new
  one.
* Settings are no longer written to disk in the middle of loading them, which
  caused **Update Rate** under *Settings → Widgets* to be reset to 30 on the
  next start.
* The **Jack Client Name** field accepts names up to 31 characters instead of
  silently truncating them to 16, and the field itself refuses longer input.
  When the name contains `*`, the current document name is inserted without its
  file extension. 31 characters is the limit imposed by Csound's `rtjack`
  module; longer names would be rejected by Csound.

### Plugin manager

* risset runs in a uv-managed Python by default. CsoundQt now passes its
  Csound version to risset through `LIBCSOUND_VERSION`. From risset 4.1.3 this
  lets risset determine the Csound version without loading `libcsound` through
  `ctypes`, so a missing or mismatched `libffi` no longer prevents risset from
  starting. The interpreter is probed before installing, and the `ctypes`
  result is reported for diagnostics. If the interpreter itself cannot start,
  CsoundQt falls back once to the system `python3` and reports the exact
  errors. It does not scan through Python versions, and a working existing
  risset environment is kept instead of being recreated. CsoundQt now requires
  risset 4.1.3 or newer. An existing environment that cannot produce valid
  `risset info --full` output, or that reports an older risset version (for
  example because the Python interpreter it was created with was removed), is
  removed and recreated. The Plugins window labels this state as *Risset
  could not be started* and offers **Reinstall risset**.
* The Plugins window now has a **Diagnostics** action that reports Qt TLS, uv,
  Python and risset status, including the uv version, whether the risset
  virtualenv's interpreter and base Python still exist, and the error from the
  last risset detection. The same information is included in the risset
  self-test reports, making installation problems easier to diagnose.
* If Qt's TLS backend cannot download the uv installer, for example because
  TLS initialization fails in a packaged Qt build, CsoundQt reports the TLS
  diagnostics and retries the download with `curl`, then `wget`. The AppImage
  bundles the Qt TLS backend and OpenSSL.

### Application and legacy scripting

* The old Python/EventSheet scripting support was removed. This includes the
  Scripts menu, the EventSheet/QuteSheet editor, the PythonQt build
  configuration, the bundled legacy Python scripts and the obsolete
  `qutecsound_*.ts` translation memories. Risset/uv and the Python 3 maintainer
  tools are unaffected.
* Python mode was removed from the syntax highlighter; non-XML text continues
  to fall back to Csound highlighting.
* On Linux, the QML panels (virtual keyboard and table editor) now use Qt
  Quick's software scene graph unless `QT_QUICK_BACKEND` is set explicitly.
  This avoids freezes seen with some Qt 6.9/driver combinations while keeping
  normal widget painting responsive.

### Examples

* Large source materials used by the bundled examples were converted from WAV
  and AIFF to FLAC, reducing the size of the example set. Examples that refer
  to the converted files were updated, and `repluck`/`wgpluck` resolve the
  shared source materials through `SSDIR`.
* *Chowning Stria* and *Kung Xanadu* were refreshed with current widget colours,
  panel backgrounds, fonts and a Markdown label; stale image paths and broken
  borders were removed.
* *Spectrum Analyzer* now uses the current array syntax, drops redundant
  `<CsOptions>` and orchestra defaults, and enables its channel controls based
  on `nchnls`. Its initial check states were corrected.

## Developer-only changes

* Removed the unused `EventSheet`/`QuteSheet` implementation, `liveeventcontrol`,
  `qutedummy`, `util.h`, `scriptsMenu`, `pythonscripts.qrc`, the PythonQt qmake
  configuration and the old translation files.
* Removed the unused Cabbage and LADSPA widget export helpers
  (`getCabbageLine()`, `getCsladspaLine()` and `getCsladspaLines()`).
* Per-document detach and attach signals are connected directly from the widget
  layout to CsoundQt, because `connectActions()` clears document-page
  connections on every tab change.
* The opcode completion priority table is separate from the completion category
  priority, so only the ordering inside the opcode group changed.
* On macOS, the link-time Csound framework root (or the library directory for
  plain dylib builds) is added to `QMAKE_RPATHDIR`. An un-bundled `qmake; make`
  build now launches with a source-installed Csound, which the opt-in Risset CI
  test needs.
* The opt-in Risset CI test now also covers the detected-dependency workflow:
  it starts without risset, detects undeclared plugin opcodes in a CSD, follows
  the banner, installs risset and the plugin through the real windows and runs
  the example. The workflow input is now called *Run risset end-to-end network
  tests*.
* `CsoundEngine::flushQueues()` now emits `passMessages()` instead of appending
  each queued message directly to every console and the widget layout. Queued
  messages follow the same signal path as live messages and are visible to
  additional listeners.
* The embedded-file tests use FLAC names, and `tests/data/dict_get.csd` was added
  as the fixture for the dependency self-test.
