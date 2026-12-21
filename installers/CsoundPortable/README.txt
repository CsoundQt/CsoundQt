Csound 7 Portable Linux Distribution
====================================

This archive contains a portable build of Csound 7 for Linux x86-64, built
from the current csound/csound development branch by CsoundQt's GitHub
Actions workflow.

The package is intended for users who want a `csound` command-line program
matching the Csound library bundled with the CsoundQt AppImage. The AppImage
already includes its own Csound; this distribution is for running the same
Csound version from the command line. It is not required to use the
CsoundQt AppImage.

The archive is published as a pre-release under the `csound-portable-latest`
tag on the CsoundQt GitHub releases page. Because it is built from the
development branch, its version may change between builds.

Contents
--------

  csound                  Csound 7 command-line executable
  libcsound64.so.*        Csound shared library
  libcsound64.so          Linker symlink to libcsound64.so.7.0
  plugins/                Csound's built-in plugin opcodes
  install.sh              Interactive installer
  README.txt              This file

Requirements
------------

- Linux x86-64 with a CPU supporting x86-64-v3 (AVX2).
- glibc 2.39 or newer (for example Ubuntu 24.04 or newer).
- System ALSA, JACK and PipeWire libraries for the corresponding audio
  backends. Other dependencies (libsndfile, FLAC, Vorbis, Ogg, Opus, liblo,
  PortMidi and PortAudio) are linked statically into the distribution.

Installation
------------

1. Download `csound7-linux-x86_64.zip` and its checksum file
   `csound7-linux-x86_64.zip.sha256` from the `csound-portable-latest`
   pre-release.

2. Verify the archive (from the directory containing both files):

       sha256sum -c csound7-linux-x86_64.zip.sha256

3. Extract the archive:

       unzip csound7-linux-x86_64.zip -d csound7-linux-x86_64

4. Run the interactive installer from a terminal:

       cd csound7-linux-x86_64
       ./install.sh

   The installer offers two modes:

   User-local installation
       Installs Csound under `~/.local`:

         ~/.local/csound/csound
         ~/.local/csound/libcsound64.so.7.0
         ~/.local/csound/libcsound64.so
         ~/.local/lib/csound/7.0/plugins64/

       It adds `~/.local/csound` to PATH in your shell configuration
       (`~/.bashrc`, `~/.zshrc` or the fish configuration). Open a new
       terminal, or source the updated shell configuration file, before
       running `csound`.

   System-wide installation
       Installs Csound under `/usr/local`:

         /usr/local/bin/csound
         /usr/local/lib/libcsound64.so.7.0
         /usr/local/lib/libcsound64.so
         /usr/local/lib/csound/plugins64-7.0/

       This mode requires administrator rights (`sudo`) and the `patchelf`
       utility, and runs `ldconfig` after installing the shared library.

The installer asks for confirmation before overwriting an existing
installation.

Verification
------------

Check that the command-line program starts:

    csound --version

Then run a simple CSD to verify the audio backends and plugins, for example:

    csound -n -d your-file.csd

Uninstallation
--------------

User-local installation:

    rm -rf ~/.local/csound
    rm -rf ~/.local/lib/csound/7.0/plugins64

Also remove the two-line `# Added by Csound 7 installer` block from your
shell configuration file.

System-wide installation:

    sudo rm -f /usr/local/bin/csound
    sudo rm -f /usr/local/lib/libcsound64.so.7.0 \
               /usr/local/lib/libcsound64.so
    sudo rm -rf /usr/local/lib/csound/plugins64-7.0
    sudo ldconfig
