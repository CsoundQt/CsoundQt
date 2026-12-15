# CsoundQt 7.5.0-alpha2 Release Notes

CsoundQt 7.5.0-alpha2 is the second alpha preview of CsoundQt 7.5.0. It
includes everything from the first 7.5.0-alpha plus widget-panel scaling and
zoom, smoother panel editing, reworked slider/VU-meter geometry, new knob and
button controls, and many widget, rendering and example refinements.

The source and binaries can be downloaded from:
<https://github.com/CsoundQt/CsoundQt/releases/tag/v7.5.0-alpha2>.

## Changes since 7.5.0-alpha

### Zoom!! (Logical units, panel scale and zoom)

* Widget geometry, fonts and visual dimensions are stored in one abstract
  unit, the **csoundqt point** (`pt`); one point is one pixel at 100 % scale.
  Legacy pixel panels are converted once on load so old layouts look the same 
  at 100 %. Property dialogs accept fractional dimensions.
* **Settings/Widgets/Widget scale** (25–400 %, default 100 %) scales every
  open panel coherently, including fonts, borders, paddings, rulers, plot
  labels and edit frames. This makes the widget panel resolution independent
  and makes it possible for any end user to set the magnification level to 
  any confortable value, set a zoom level for performance, etc.
* Widget panels can be zoomed in place with **Ctrl++** / **Ctrl+-** (10 %
  steps) and **Ctrl+wheel** (proportional steps, finer with high-resolution
  wheels and touchpads). Wheel zoom is a smooth gesture: the panel is recorded
  once and replayed at each step, anchored under the cursor, with the full
  re-apply running once the gesture settles.
  Keyboard zoom keeps the sharp per-label preview with a 100 ms settle.
* Per-panel **Zoom** (25–400 %, default 100 %) is saved in `<bsbPanel>` as the
  startup magnification and multiplies with the global widget scale. A session
  zoom takes precedence for the open file. The effective magnification is
  shown in the edit toolbar below the name-overlay toggle; clicking it resets
  the zoom. **Reset Widget Magnification** defaults to **Ctrl+Alt+0**.
* New **Settings → Widgets → Enable Zoom while playing** (default off). While
  a document plays, zoom gestures and shortcuts are ignored unless enabled. This
  prevents a user from unknowingly modify the zoom during performance.
* Detached widget windows live in a scroll area sized from the unzoomed
  panel, so the window never resizes while zooming; scrollbars appear when the
  content outgrows it, and closing the window reattaches the panel.

### Rulers

* Previously showing the ruler for sliders and VU meters would change the
  size of the slider / meter itself, as the rectangle made place for the 
  ruler. Now it is the other way around: the rectangle always makes place for
  the ruler, which can be hidden, shows as compact or full. This makes it
  easier to create sliders and meters which match their geometry and decide
  later if they should have a ruler or not, or even script the ruler to be 
  shown/hidden dynamically. 
* Ruler label gaps, padding, tick lengths and minimum tick spacing scale with 
  magnification, end ticks align with the border rows, and compact rulers use 
  short ticks. 
* A VU meter always reserves room for its ruler, even when hidden, and its 
  orientation follows the body. Existing files are converted once on load so 
  widgets do not move or resize; the unified format is marked with `<bodySize>`.

### Widgets and panel editing

* **Knobs** gain a **Step** value that snaps to multiples anchored at the
  minimum and moves exactly one step with the arrow keys, a **Value padding**
  setting for the space between the value text and the ring, and a **1
  Decimal** (`%.1f`) format. Auto precision now comes from the width of the
  value range, not only its maximum, and with a step shows enough decimals to
  distinguish every step.
* **Buttons**: the new **Property** type sets another widget's boolean
  property while pressed/latched and works even when Csound is stopped. This 
  makes it possible to show/hide another widget via a button. For example it
  would be possible to add explanations for a given csd in a markdown 
  textbrowser and have its visibility controlled via a button, without csound
  scripting needed
* Buttons also gain **Horizontal Align** (left, center, right) for their caption. 
 
* **Text Browser** scales headings, code and lists from the widget font instead
  of requiring per-widget CSS; imported Markdown no longer carries inline font
  styles into `<body>`. Inline and fenced code styling are independent.
* Widget name/channel badges are drawn by a panel-level overlay instead of
  being dropped on small widgets; they extend outside narrow widgets, follow
  moves/resizes/show/hide/tab switches, and support the configurable peek
  chord, background opacity and **Crisp** ProggyTinyTT text.
* Waveform selection requests made with `outvalue "<name>/selection"` before
  the table or sample rate is readable are kept in seconds, re-projected when
  the table geometry changes, and survive a stop/restart. Shift+drag selection
  works again.
* Moving widgets with the keyboard or align/distribute updates the stored
  coordinates; distributing fewer than three widgets no longer locks the panel.
  Panel background is applied to the surrounding scroll area as well.
* Spectrogram colormap/range changes are recoloured in small slices so
  `outvaluek "spec/colormap", ...` no longer stalls the GUI or causes xruns.
* Channel highlighting, reference underlining and channel-name completion
  recognise the k/i/a/S channel opcode variants (`chngetk`, `chngetks`,
  `chnsetks`, `chnsetk`, `chnseti`, `outvaluek`, etc.).
* **Ctrl+arrow** panel navigation now uses a consistent band/midpoint rule and
  picks the nearest widget. **Align Left/Right/Top/Bottom** are configurable
  panel shortcuts (default **Ctrl+Shift+arrows**), enabled only in widget edit
  mode.
* **Alt+Enter** accepts the dialog which owns keyboard focus from any of its
  controls; plain Enter stays available to multi-line fields such as the widget
  description.
* Settings → Widgets is tidier with bounded numeric fields and aligned frame
  colour buttons; selected/unselected frame colour labels clarify opacity.

### Csound interface, rendering and plugins

* The performed document's directory is passed to Csound as
  `CSQT_CSD_DIR` (`--env:CSQT_CSD_DIR=...`) for realtime play, widget-only
  play and renders. It is omitted for unsaved buffers and bundled examples. Vanilla
  csound does not have a way to read an env variable, this can be done via 
  the external opcode `getEnvVar`.
* Relative command-line file names are resolved to absolute paths before being
  sent to an already running CsoundQt instance over the local socket. This makes
  it possible to open files from the command line as `csoundqt <myfile>`
* Soundless renders can be produced with **Disable Sound Output** (`--nosound`
  or an empty filename), also overriding a document's `--nosound`/`-n` option
  for one render. They appear in Render History with no sound file and never
  prompt about overwriting. A use case for this is a csd which renders using
  `fout` to a number of channels set dynamically so cannot be controlled via `nchnls`
* The Plugins window checks for upgrades for risset and offers an
  **Upgrade risset** button (`uv tool upgrade risset`); offline/failed lookups
  stay silent.
* Autocomplete inserts only the selected name, never the full signature. 

### Examples and developer tooling

* New example category, `Translations`, with translations of synthesis snippets
  from languages like tpzl and supercollider into csound. 
* Added the **Knob** widget example, the knob template, and a new 
  **AudioMidiTest** layout.
* Removed the obsolete `Event_Panel.csd`, `Matrix.csd`, `Play Buffer with
  Looping.csd`, `Snippets Player.csd` and `String_Channels.csd` examples.
* All bundled panels were migrated to `<bsbPanel units="pt">`, with button and
  drop-down font sizes converted once and native sliders replaced by the flat
  slider style. More examples were modernized to Csound 7 syntax; the latency
  test reports its result in a widget display.
* `util/dev/migrate-widget-panels.py` migrates panels ahead of time; 
  `migrate-sliders.py` accepts multiple files or directories recursively; 
  `src/opcodes.xml` was refreshed from the current Csound 7 opcode catalogue.
* `--debug-ui-script` gained window-delivered key events, widget selection,
  detached-panel targeting, click-target screenshots and selection/window
  logging. New tests cover panel migration, slider CLI and modernize-style
  regexes.

## Changes since 7.4.8

CsoundQt 7.5.0 adds two new widget types: a scrollable **Text Browser** for
Markdown and HTML documentation, and a **Tab Container** for organising widget
panels into pages. It also brings a dedicated render dialog, clearer
Widget-Only/Kiosk modes, modernized Csound 7 examples, logical units and panel
zoom, and a more consistent widget property dialog. This is an alpha build
intended for testing. (7.4.9 was a version/packaging update with no separate
user-facing feature set.)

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
  paragraphs, headings, lists, code and tables. No CSS is needed to scale the
  text; CSS can still override the size of individual elements.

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

* The zoomed widget panel also scales the details that used to stay fixed:
  the downward triangle and row padding of flat menus, and the waveform
  widget's amplitude/time axis margins, tick labels and channel labels.
  Inline code in Markdown-rendered labels no longer keeps its original size;
  the text is re-imported after a font-size change so code spans follow the
  magnification.
* Shift+drag on the waveform widget marks a selection again. The Shift+click
  focus gesture no longer intercepts the press for waveform widgets, which use
  Shift for their selection overlay. Selection requests made through
  `outvalue "<name>/selection"` before the table or sample rate is readable are
  kept in seconds and re-projected when the table geometry changes; they
  survive a stop/restart.
* Name/channel badges are no longer silently dropped on widgets that are too
  small to hold them, such as the 20 × 20 checkboxes in
  `Checkbox_Widget.csd`. The badges are drawn by a panel-level overlay: when a
  widget is narrower (or shorter) than its badge, the badge extends beyond the
  widget, to the left when there is room and to the right near the panel's left
  edge. The overlay follows widgets while they are moved, resized, shown or
  hidden, and the peek chord uses the same rendering.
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
* The panel background is applied to the containing scroll area as well and
  restored on show, so the space behind scroll bars is not left in the style's
  default colour.

### Logical units, panel scale and zoom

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
* Per-panel **Zoom** (25–400 %, default 100 %) is stored in `<bsbPanel>` as
  the startup magnification and multiplies with the global widget scale. A
  session zoom for the open file wins over the saved startup value.
* Widget property dialogs accept fractional dimensions. No unit suffix is
  shown because every widget size is in points.
* The widget panel can be zoomed in place with **Ctrl++** and **Ctrl+-**
  (10 % steps). **Ctrl+wheel** over the panel zooms like in a web browser, in
  fine proportional steps (about 3 % per classic wheel notch; high-resolution
  wheels and touchpads zoom even more smoothly). Wheel zoom is recorded as a
  vector gesture: the panel is replayed at the new scale each step, anchored
  under the cursor, and the full re-apply runs once the gesture ends
  (ScrollEnd or 200 ms idle). Keyboard zoom uses a sharp per-label preview with
  a 100 ms settle. The current magnification is shown at the bottom of the
  edit-mode widget toolbar, below the name-overlay toggle; clicking that label
  resets the zoom. The reset is also available as the **Reset Widget
  Magnification** action in Settings → Shortcuts (default **Ctrl+Alt+0**).
* Text Browser documents are re-rendered 150 ms after zooming stops, so
  scroll-wheel bursts stay responsive: the frame follows every step, the
  content keeps showing the current text and makes one final render at the new
  size while preserving the reader's scroll position. Scopes and spectrographs
  freeze their last frame during a wheel gesture; spectrogram and table plots
  keep the vector freeze.
* **Settings → Widgets → Enable Zoom while playing** (default off) controls
  whether zoom gestures and shortcuts are active while a document is playing,
  including Kiosk mode.
* Detached panels live in a scroll area sized from the unzoomed panel, so the
  window never resizes while zooming, scrollbars appear when the content
  outgrows it, and closing the window reattaches the panel.
* Sliders and VU meters store their **body** rectangle; the ruler lives in
  extra reserved space and never changes the body. Ruler label gaps, padding,
  tick lengths and minimum tick spacing scale with magnification, end ticks
  align with the border rows, and compact rulers use short ticks. A VU meter
  always reserves room for its ruler, even when hidden, and its orientation
  follows the body. Files from before this format are converted once at load
  so the upgrade does not move or resize the widget; the document is marked
  modified so the conversion is written back. Sliders and meters now use one
  geometry format, marked per widget with `<bodySize>`; files from the interim
  panel-wide slider flag are still read and rewritten in the current format.
* While the panel is docked in the editor, zoom shortcuts only act when the
  panel (or one of its widgets) has focus; in Widget-Only mode they work
  anywhere in the widget window.

### Knobs and sliders

* Knobs gain a **Step** value that snaps to multiples anchored at the minimum
  and makes the arrow keys move exactly one step; **Value padding** controls
  the space between the value text and the ring.
* Knob **Format** gains **1 Decimal** (`%.1f`). Auto precision now comes from
  the width of the range, not only from its maximum: a dB knob from -60 to 0
  used to show three decimals ("-27.499") and now shows one ("-27.5"). With a
  step, Auto shows enough decimals to distinguish every step.

### Panel editing

* **Ctrl+arrow** navigation is formalized: a candidate must intersect the band
  that starts at the leading edge of the selection and spans its perpendicular
  extent, and must start past the middle of the selection, so containers which
  merely overlap it are not picked. The nearest widget wins
  (leftmost/rightmost/topmost/bottommost), ties go to the one closest to the
  centre, and nothing happens when no widget qualifies.
* **Align Left/Right/Top/Bottom** are available as configurable panel
  shortcuts (default **Ctrl+Shift+arrows**), enabled only in widget edit mode.
* **Alt+Enter** accepts the dialog which owns keyboard focus from any of its
  controls. Plain Enter is consumed by multi-line fields such as the widget
  description; the chord does nothing outside a dialog.

### Paths relative to the .csd

* The directory of the document being performed is passed to Csound as
  `CSQT_CSD_DIR` (`--env:CSQT_CSD_DIR=...`), per instance. Orchestra code and
  opcodes can read it with `csoundGetEnv()` to resolve file paths relative to
  the .csd instead of relying on the process working directory. It is also set
  for renders, which do not change the working directory.
* The variable is omitted for documents without a file of their own (unsaved
  buffers, bundled examples), so no temporary path is exposed.
* Relative command-line file names are resolved to absolute paths before being
  handed to an already running CsoundQt instance over the local socket, since
  the running instance changes its working directory to the last performed
  document.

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
* Autocomplete inserts only the selected name (or opcode), never the full
  signature, for Enter, Tab and mouse clicks alike.

### Examples

* The Csound 7 examples **Variables**, **Arrays**, **For-loops** and
  **User Defined Opcodes** now present their explanations in a single Text
  Browser, with exclusive example buttons and syntax-highlighted Csound code.
* The bundled examples were further modernized: counted loops, old-style
  opcode calls, `invalue`/`outvalue`, UDO signatures and variable declarations
  were updated, obsolete per-file headers removed, and several widget panels
  refreshed.
* All bundled panels were migrated to `<bsbPanel units="pt">`, with button and
  drop-down font sizes converted once and native sliders replaced by the flat
  slider style.
* Added the **Text Browser**, **Tab Container** and **Knob** widget examples,
  the knob template, the `Translations` examples `bubbles.csd` and `tpzl.csd`,
  and the Stockhausen *Studie II-2* example.
* Removed the obsolete `Event_Panel.csd`, `Matrix.csd`, `Play Buffer with
  Looping.csd`, `Snippets Player.csd` and `String_Channels.csd` examples.
* The latency test now reports its result in a widget display, and the
  **AudioMidiTest** example has a refreshed layout.

### Developer tooling

* `--debug-ui-script FILE` runs a JSON UI script: open widget properties, a
  named dialog or a normal editor document, click buttons and actions, set
  properties/channels/tabs, send key presses (including window-delivered key
  events), select widgets, log selections/windows, wait, take screenshots
  (also of individual objects or detached panels) while a modal dialog is
  open, and quit. `--debug-ui-output DIR` chooses the image directory. This is
  what produced the screenshots above.
* `--debug-render-widgets-as-png FILE` renders a CSD's widget panel to a PNG
  and exits.
* `util/dev/migrate-widget-panels.py` migrates example panels ahead of time:
  it adds `<bsbPanel units="pt">` and converts the legacy button/drop-down
  font sizes. It is a dry run unless `--write` is passed, so individual files
  or folders can be inspected before anything is modified.
  `migrate-sliders.py` accepts several files or directories recursively, and
  `modernize-style.py` matches panel tags with attributes such as `units="pt"`.
* Shared `WidgetUi` helpers now centralise colour parsing, bundled-font combo
  boxes, widget fonts, editor-font lookup, panel darkness, derived colour
  buttons and value emission across the widget implementations.
* `util/dev/modernize-syntax.py` gained rules for `printf`/`printf_i`,
  `fillarray`, `event_i`/`event` and variable declarations that are emitted
  only once per instrument (once per file for globals).
* `src/opcodes.xml` was refreshed from the current Csound 7 opcode catalogue
  (STM state-machine and SWT families, `pshifter`, `sliceview`, `strlosc`,
  `atonela`/`tonela`, updated signatures).
* The `_SaveBrowse` button channel opens a native save-file dialog, like
  `_Browse` and `_MBrowse` do for opening files.
* `outvalue "_Locate", "<file>"` reveals a file in the system file manager;
  relative paths are resolved against the folder of the current document.
  Repeated writes of the same path are ignored (outvalue also runs at init and
  on each control cycle); an empty value re-arms the action.
* ProggyClean and ProggyTiny are now available in widget font pickers.
* Tests cover the new modernizer rules, variable declaration collapsing,
  panel migration (including CRLF preservation), slider CLI, modernize-style
  regexes and the tab-container/Text Browser behaviour.
