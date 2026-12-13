# CsoundQt 7.5.0-alpha Release Notes

CsoundQt 7.5.0 adds two new widget types: a scrollable **Text Browser** for
Markdown and HTML documentation, and a **Tab Container** for organising widget
panels into pages. It also brings a dedicated render dialog, clearer
Widget-Only/Kiosk modes, modernized Csound 7 examples and a more consistent
widget property dialog. This is an alpha build intended for testing.

The source and binaries can be downloaded from:
<https://github.com/CsoundQt/CsoundQt/releases/tag/v7.5.0-alpha>.

## New since 7.4.9

### Text Browser widget

A new read-only text widget shows **Markdown** or **HTML** with native
scrolling. It is meant for documentation, help pages and longer explanations
inside a widget panel.

![Markdown Text Browser](images/textbrowser-markdown.png)

* Markdown and HTML text formats, with a per-widget CSS stylesheet and a
  starting template in the properties dialog.
* Links can be ignored (the default, keeping a panel self-contained) or opened
  externally.
* The content can be replaced at runtime with
  `outvalue "<name>/setmarkdown", "..."` or
  `outvalue "<name>/sethtml", "..."`.
* Fenced `csound` code blocks are syntax highlighted. Inline code and fenced
  blocks are styled independently, so a `code` background no longer paints
  over the text inside a `pre` block.
* The widget's **Font Size** is the base for the whole document, including
  paragraphs, lists, code and tables. No CSS is needed to scale the text;
  CSS can still override the size of individual elements.

![Csound code in a Text Browser](images/textbrowser-csound.png)

### Tab Container widget

A new container groups widgets into tabs. Widgets remain ordinary widgets in
the panel; the container records which tab each one belongs to.

![Tab Container widget](images/tab-container.png)

* Tabs can be **Left Aligned**, **Extend** to fill the container width, or
  **Join** the selected tab to the container body.
* Configurable selected/unselected background and text colours, selected and
  unselected bold text, tab padding, border width and a single border colour
  shared by the tabs and the container.
* Widgets belong to at most the topmost container that contains them. Dragging
  a container moves its members. Membership is stored in the container XML.
* In edit mode, clicking a tab switches pages; widgets on inactive tabs do not
  show an edit frame, while widgets that are explicitly invisible still keep
  their empty frame.
* Default colours follow the panel background. The default style is
  **Extend**; new containers are created at 300×200.
* The properties dialog exposes the tab list, style, colours, bold flags,
  padding and border settings.

![Tab Container properties](images/tab-container-properties.png)

### Buttons

* A third button type, **Property**, sets a boolean property of another widget
  while the button is pressed (or while a latch is on) and clears it on release.
  The target is written as `<widgetname>/<property>`, e.g. `docs/visible`;
  a property latch button toggles it. This works even when Csound is not
  running.
* Buttons have a **Horizontal Align** setting (left, center, right) for their
  caption, with center as the default.

### Widget visibility and panel modes

* Invisible widgets now reserve their space in the panel layout, so setting a
  widget back to visible no longer places it outside the panel bounds.
* **Widget-Only** mode and **Kiosk** mode are now clearly separate.
  Widget-Only mode can be toggled per document and still allows editing;
  Kiosk mode is a one-way, single-file application mode with a saved
  *Original* preset that acts as a factory reset.
* Display widgets can show tooltips when they have a description, while
  labels, images and displays without one remain click-through.
* Settings → Widgets controls tooltip behaviour.
* Holding a configurable modifier chord (default **Ctrl+Alt**) temporarily
  shows the widget name/channel badges, even when the panel is not in edit
  mode. Settings → Widgets → **Name Overlay Peek** chooses which modifiers are
  required (none disables the peek). Left/right modifier keys are not
  distinguished. The persistent "Show name overlay in edit mode" setting is
  now controlled only by the View menu and edit toolbar; the redundant
  Settings checkbox was removed.
* Settings → Widgets → **Name overlay opacity** scales the badge *background*
  opacity for both edit mode and the name-overlay peek (default 0.85); the
  badge text stays fully visible. The **Crisp** checkbox switches the text to
  ProggyTinyTT at size 12 without antialiasing; otherwise it uses bold Noto
  Sans at size 7.

### Widget fixes

* The zoomed widget panel now also scales the details that used to stay
  fixed: the downward triangle and row padding of flat menus, and the waveform
  widget's amplitude/time axis margins, tick labels and channel labels.
  Inline code in Markdown-rendered labels no longer keeps its original size;
  the text is re-imported after a font-size change so code spans follow the
  magnification.
* Shift+drag on the waveform widget marks a selection again. The Shift+click
  focus gesture no longer intercepts the press for waveform widgets, which use
  Shift for their selection overlay.

* Name/channel badges are no longer silently dropped on widgets that are too
  small to hold them, such as the 20 × 20 checkboxes in
  `Checkbox_Widget.csd`. The badges are now drawn by a panel-level overlay:
  when a widget is narrower (or shorter) than its badge, the badge extends
  beyond the widget, to the left when there is room and to the right near the
  panel's left edge. The overlay follows widgets while they are moved, resized,
  shown or hidden, and the peek chord uses the same rendering.

* Settings → Widgets is tidier: the numeric spin boxes have a bounded width,
  and the **Selected**/**Unselected** frame colour buttons sit next to each
  other with their right edge lined up with the drop-downs above and below.

* Moving widgets with the keyboard (arrow keys) or the align/distribute
  commands now updates the stored coordinates, so the properties dialog and the
  saved file agree with the panel. Distributing fewer than three widgets no
  longer leaves the panel locked.
* Spectrogram colormap and amplitude-range changes are recoloured in small
  slices instead of one long pass. Changing them from Csound with
  `outvaluek "spec/colormap", ...` therefore no longer stalls the GUI and
  causes audio xruns; the properties dialog benefits as well.
* Channel highlighting, reference underlining and channel-name completion now
  recognise the k-rate and i-rate channel opcodes too: `chngetks`, `chnsetks`,
  `chnsetk`, `chnseti`, `outvaluek` and the other k/i/a/S variants.

### Logical units and panel scale

* Widget geometry, fonts and visual dimensions are now stored in one abstract
  unit, the **csoundqt point** (`pt`). At the default scale, one point is one
  pixel, so panel files stay easy to read: a 1 pt border is 1 px and a 20 pt
  label is 20 px wide. Qt's own typographic points are a separate unit and are
  only used internally for font rendering.
* **Settings → Widgets → Widget scale** (25–400 %, default 100 %) scales every
  open panel coherently: positions, sizes, fonts, borders, paddings, ruler
  ticks, plot labels and edit frames keep their proportions. The setting is
  global; panels are re-rendered in place and are not marked as modified.
* Panels are saved as `<bsbPanel units="pt">`. Files without the marker are
  read as legacy pixel panels: geometry carries over unchanged, and the font
  sizes of buttons and drop-downs (the only widgets that stored typographic
  points) are converted once so old panels look the same at 100 %.
* Widget property dialogs accept fractional dimensions. No unit suffix is
  shown because every widget size is in points.
* The widget panel can be zoomed in place with **Ctrl++** and **Ctrl+-**
  (10 % steps). **Ctrl+wheel** over the panel zooms the
  same way, like in a web browser, but in fine proportional steps (about 3 %
  per classic wheel notch; high-resolution wheels and touchpads zoom even more
  smoothly). The current magnification is shown at the
  bottom of the edit-mode widget toolbar, below the name-overlay toggle;
  clicking that label resets the zoom. The reset is also available as the
  **Reset Widget Magnification** action in Settings → Shortcuts (default
  **Ctrl+Alt+0**). Text Browser documents are re-rendered 150 ms after
  zooming stops, so scroll-wheel bursts stay responsive: the frame follows
  every step, the content only needs one final render. Slider and VU-meter
  rulers follow the magnification: their
  tick lengths, label font and reserved space scale with the panel. The
  zoom is per open file and
  session-only — it is not written to the .csd. While the panel is docked in
  the editor, the shortcuts only act when the panel (or one of its widgets) has
  focus; in Widget-Only mode they work anywhere in the widget window.

### Paths relative to the .csd

* The directory of the document being performed is passed to Csound as
  `CSQT_CSD_DIR` (`--env:CSQT_CSD_DIR=...`), per instance. Orchestra code and
  opcodes can read it with `csoundGetEnv()` to resolve file paths relative to
  the .csd instead of relying on the process working directory. It is also set
  for renders, which do not change the working directory.
* The variable is omitted for documents without a file of their own (unsaved
  buffers, bundled examples), so no temporary path is exposed.

### Rendering

* A new **Render** dialog is shown for every render action. It selects file
  type (WAV, AIFF, FLAC, CAF, WAV64), a supported sample format, file name,
  sample rate, ksmps, an optional end time and whether displays are disabled
  during rendering.
* **Disable Sound Output** renders with `--nosound`; Filename and Browse are
  then disabled. An empty Filename has the same effect. If the document's
  options already contain `--nosound` or `-n`, the checkbox starts checked and
  the file controls start disabled, but the checkbox can be unchecked to
  override the document for this render. Soundless renders appear in Render
  History with no sound file, and never ask about overwriting a file.
* End time is a real stop: the render copy appends a generated stop instrument
  and an `e N` marker, so indefinite notes cannot run forever.
* The status bar shows per-tab render progress, elapsed score time, the size of
  the file written so far, a Stop button and a Render History button.
* Render History is a non-modal window listing source, sound file, format,
  measured signal maximum, duration and sample rate, with locate, rename and
  reveal actions.

### Plugins manager

* The Plugins window checks PyPI for the latest risset release when it opens.
  If a newer version is available, the status line reads "A new risset version
  is available: \<current\> -\> \<new\>" and an **Upgrade risset** button next
  to it upgrades the uv tool with `uv tool upgrade risset`.
* A failed version lookup simply leaves the upgrade hint hidden; risset itself
  keeps working.

### Editor fixes

* **Go to Source** no longer mistakes statement-form UDO calls for variable
  declarations, so it jumps to the UDO definition instead of the calling line.
* Escape closes widget property dialogs, colour dialogs and the find bar again;
  notification banners and the virtual keyboard no longer consume it globally.
* **Copy Style** keeps value ranges (minimum, maximum, exponent and the
  corresponding display ranges) on the destination widget while still copying
  colours, fonts and borders.

### Examples

* The Csound 7 examples **Variables**, **Arrays**, **For-loops** and
  **User Defined Opcodes** now present their explanations in a single Text
  Browser, with exclusive example buttons and syntax-highlighted Csound code.
* The bundled examples were further modernized: counted loops, old-style
  opcode calls, `invalue`/`outvalue`, UDO signatures and variable declarations
  were updated, obsolete per-file headers removed, and several widget panels
  refreshed.
* The Stockhausen *Studie II-2* example was added.

### Developer tooling

* `--debug-ui-script FILE` runs a JSON UI script: open widget properties, a
  named dialog or a normal editor document, click buttons and actions, set
  properties/channels/tabs, send key presses, wait, take screenshots (also of
  individual objects) while a modal dialog is open, and quit.
  `--debug-ui-output DIR` chooses the image directory. This is what produced
  the screenshots above.
* `--debug-render-widgets-as-png FILE` renders a CSD's widget panel to a PNG
  and exits.
* `util/dev/migrate-widget-panels.py` migrates example panels ahead of time:
  it adds `<bsbPanel units="pt">` and converts the legacy button/drop-down
  font sizes. It is a dry run unless `--write` is passed, so individual files
  or folders can be inspected before anything is modified.
* Shared `WidgetUi` helpers now centralise colour parsing, bundled-font combo
  boxes, widget fonts, editor-font lookup, panel darkness, derived colour
  buttons and value emission across the widget implementations.
* `util/dev/modernize-syntax.py` gained rules for `printf`/`printf_i`,
  `fillarray`, `event_i`/`event` and variable declarations that are emitted
  only once per instrument (once per file for globals).
* The `_SaveBrowse` button channel opens a native save-file dialog, like
  `_Browse` and `_MBrowse` do for opening files.
* `outvalue "_Locate", "<file>"` reveals a file in the system file manager;
  relative paths are resolved against the folder of the current document.
  Repeated writes of the same path are ignored (outvalue also runs at init and
  on each control cycle); an empty value re-arms the action.
* ProggyClean and ProggyTiny are now available in widget font pickers.
* Tests cover the new modernizer rules, variable declaration collapsing and
  the tab-container/Text Browser behaviour.

## Review since 7.4.6

The changes since 7.4.6 fall into three stages: the 7.4.7 and 7.4.8
development builds added most of the widget and application infrastructure
that 7.5.0 builds on, 7.4.9 was a version/packaging update with no separate
user-facing feature set, and 7.5.0 adds the Text Browser, Tab Container and
render work described above.

### 7.4.7 — plugins and examples

* A complete plugin manager built on risset, including installing/removing
  plugins, upgrades, plugin information and documentation generation.
* Automatic detection of missing plugin dependencies from `<CsMeta>` or from
  opcodes used in the orchestra, with a banner that can install exactly the
  missing plugins.
* Widgets can be dragged from the edit-mode overlay onto the panel.
* The bundled examples were reorganised into clearly named folders and the
  Examples menu gained `.order` support.

### 7.4.8 — widgets, displays and keyboard control

* New **Image** widget with aspect-ratio scaling and SVG support.
* New **Spectrogram** and **Spectrograph** widgets with configurable FFT,
  frequency/amplitude ranges, colormaps, peak readout, pan and zoom.
* Per-document **detached widget windows** and a reworked **Kiosk** mode.
* A rebuilt **virtual keyboard** with eight layouts, adaptive octaves,
  click-position velocity and sustained notes.
* Keyboard shortcuts, focus indicators and Tab cycling for widget panels.
* Tidier widget property dialogs, a name-based preset manager, slider steps,
  knob number formats, checkbox circles and Markdown/locked labels.
* Crash recovery for documents that were playing when CsoundQt exited
  abnormally, plus playback fixes for `_Play`, 0dBFS and widget actions across
  tab switches.
* Refreshed translations, including complete German and Spanish translations.

### 7.5.0 — this release

* **Text Browser** and **Tab Container** widgets.
* Csound code highlighting and independent inline/fenced code styling.
* Dedicated render dialog, render progress and render history.
* Clarified Widget-Only/Kiosk modes and fixed invisible-widget layout bounds.
* Modernized Csound 7 examples and developer tooling for screenshots and
  example modernization.
