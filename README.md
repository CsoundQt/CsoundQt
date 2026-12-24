<p align="center">
  <img src="doc/images/csoundqt-title.png" alt="CsoundQt" width="420">
</p>

<h3 align="center">A cross-platform frontend for Csound</h3>

<p align="center">
  <a href="https://github.com/CsoundQt/CsoundQt/releases/latest"><img src="https://img.shields.io/github/v/release/CsoundQt/CsoundQt?display_name=tag" alt="Latest release"></a>
  <a href="https://flathub.org/apps/io.github.CsoundQt.CsoundQt"><img src="https://img.shields.io/badge/Flatpak-Flathub-4A90D9" alt="Flatpak on Flathub"></a>
  <a href="#license"><img src="https://img.shields.io/badge/license-GPLv3%20%7C%20LGPLv2.1-blue" alt="License"></a>
</p>

CsoundQt is an editor and frontend for [Csound](https://csound.com). It combines
a Csound editor with a visual widget panel for building live control surfaces,
and can run a document as a standalone widget window or kiosk application. It is
optimized and tested to be used reliably in realtime, stage performances. 

![Spectrograph showing a PVS channel](release_notes/images/v7.5.0-spectrograph-pvs.png)

## Features

- **Editor.** Csound 7 syntax highlighting, context-aware autocomplete, opcode
  variants and signatures, integrated offline manual, live code evaluation and a
  live coding.
- **Widgets.** Sliders, knobs, buttons, meters, scopes, waveforms, spectrograms,
  spectrographs with audio and PVS input, tab containers and text browsers.
  Widget properties can be automated from csound. Zoomable vector graphics.
- **Panels.** zoom, presets, keyboard shortcuts and focus
  navigation, name and shortcut overlays, MIDI learn, virtual MIDI keyboard,
  table editors, light and dark themes.
- **Rendering and recording.** Offline Rendering, direct recording from the
  widget panel, and Render History with preview playback, and file management
- **Standalone windows.** Widget-Only mode for independent panels, and
  kiosk mode for one-file widget applications.
- **Plugins.** Plugin management through risset, including dependency detection
  and installation for Csound plugins.

![Tab Container widget](release_notes/images/tab-container.png)

![Widget-Only window with the Audio/MIDI Test panel](release_notes/images/v7.5.0-widget-only.png)

![Render History](release_notes/images/v7.5.0-render-history.png)

Videos:
[panel zoom and tab switching](https://csoundqt.github.io/videos/v7.5.0-alpha2-zoom1.mp4),
[widget name overlay](https://csoundqt.github.io/videos/v7.5.0-alpha2-name-overlay-peek.mp4).

## Download

Get the latest release from the
[Releases page](https://github.com/CsoundQt/CsoundQt/releases/latest).

- **Linux** – [AppImage](https://github.com/CsoundQt/CsoundQt/releases/latest)
  or [Flatpak on Flathub](https://flathub.org/apps/io.github.CsoundQt.CsoundQt)
- **macOS** – universal `.dmg` for Intel and Apple Silicon
- **Windows** – installer

CsoundQt 7 works with Csound 7.

## Links

- Website and manual: <https://csoundqt.github.io> · <https://csoundqt.github.io/doc/>
- [Release notes](release_notes/) ·
  [Wiki](https://github.com/CsoundQt/CsoundQt/wiki) ·
  [Issues](https://github.com/CsoundQt/CsoundQt/issues) ·
  [Users mailing list](https://lists.sourceforge.net/lists/listinfo/qutecsound-users)

## License

CsoundQt is available under the **GPLv3** or, at your option, the
**LGPLv2.1**. It was started by Andrés Cabrera and is maintained by Eduardo
Moguillansky, Tarmo Johannes, Joachim Heintz and the CsoundQt community.
