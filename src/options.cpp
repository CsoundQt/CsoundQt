/*
    Copyright (C) 2008, 2009 Andres Cabrera
    mantaraya36@gmail.com

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it
    and/or modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    CsoundQt is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public
    License along with Csound; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
    02111-1307 USA
*/

#include "options.h"
// #include "configlists.h"
#include "types.h"
#include "widgetstyle.h"
#include "stdlib.h"
using namespace Qt::StringLiterals;

Options::Options(ConfigLists *configlists) :
    CsoundOptions(configlists)
{
    // The editor and console fonts are bundled with CsoundQt (see
    // bundledfonts.cpp), so they are available on every platform; use them
    // everywhere rather than per-OS fonts.
    font = "JetBrains Mono";
    theme = "breeze";
    themeMode = "auto";
    // Default widget style: Fusion on Linux (consistent look everywhere), and
    // the native Qt style elsewhere (macOS, windows11/windowsvista on Windows).
    widgetStyle = defaultWidgetStyleName();
    flatScrollBars = true;
    tabFontSizeOffset = -1;
    fontPointSize = 10;
    codePadFontPointSize = 10;
    inspectorFontPointSize = 0;
    showLineNumberArea = true;
    autoCloseBlocks = true;
    codeFoldingEnabled = true;
    antialiasScopes = true;
    invertVerticalScroll = true;
    // Focus indicator: corner brackets on the widget that has focus.
    widgetFocusEnabled = true;
    widgetFocusSize = 8;
    widgetFocusLineWidth = 1;
    widgetFocusOffset = 0;
    widgetFocusColor = QColor(u"#f57c00"_s); // hue seed for each panel's indicator
    widgetFocusOpacity = 1.0;
    namePeekModifiers = Qt::ControlModifier | Qt::AltModifier;
    lineNumberContrast = 50;
    consoleFont = "JetBrains Mono";
    consoleFontPointSize = 8;
    // Dark text on a light background. In dark theme the console colours are
    // swapped (see CsoundQt::setColors/applyThemeToPage).
    consoleFontColor = QColor("#1e1e1e");
    consoleBgColor = QColor("#eeeeee");
    editorBgColor = Qt::white;

    tabUseSpaces = true;
    tabSpaces = 2;
    editorPadding = 8;
    colorVariables = true;
    editorTheme = "auto";
    highlightingTheme = "light";
	midiCcToCurrentPageOnly = false;
    saveChanges = false;
    quitOnLastTabClosed = false;
    includeActiveFileInTitle = true;
    focusToggledPanel = false;
    focusHelpPanelAfterHelpAction = true;
    hideDockedPanelTitles = false;
    rememberFile = true;
    // iconText = true;
    iconText = false;
    showToolbar = true;
    lockToolbar = false;
    toolbarIconSize = 16;
    wrapLines = true;
    showScrollBar = true;
    autoComplete = true;
    autoCompleteDelay = 250;
    quickHelpOnHover = true;
    quickHelpHoverDelay = 500;
    showVariableOccurrences = true;
    // The width the autocomplete menu had before it became configurable: the
    // entries are 42 characters wide.
    autocompleteMenuWidth = 42;
    autocompleteMenuMaxLines = 20;
    tooltipWakeUpDelay = 500;
    tabShowCloseButton = false;

    showWidgetsOnRun = true;
    showWidgetToolbar = true;
    widgetTooltips = WidgetTooltipMode::Description;
    showWidgetNameOverlay = false;
    defaultWidgetFont = u"Liberation Sans"_s;
    flatStyleNewWidgets = true;
    widgetScale = 1.0;
    editModeWhilePlaying = false;
    zoomWhilePlaying = false;
    openProperties = true;  // Open properties automatically when creating a widget
    graphUpdateRate = 30;

    widgetsIndependent = false;  // Widget layouts in Separate Window (instead of Dock Widget)
    keyRepeat = true;
    debugLiveEvents = false;
    consoleBufferSize = 1024;
    midiInterface = 0; // For internal CsoundQt MIDI control
    midiOutInterface = 0; // For internal CsoundQt MIDI control

    rtMidiApi = 0;

    csdPath = "./"; //path of active csd needed for setting -o -i paths

    defaultCsd = "";
    defaultCsdActive = false;
    opcodexmldir = "";
    opcodexmldirActive = false;
    examplePath = "";
	renderFolder = "";
#ifdef Q_OS_MACOS
    csoundExecutable = "/usr/local/bin/csound ";
#else
    csoundExecutable = "csound ";
#endif
    logDebug = false;
    evalLanguage = CS_ORC;

#ifdef USE_WEBENGINE
    debugPort = 34711;
#endif

    // External applications
    terminal = "";
    browser = "";
    waveplayer = "";
    language = 0;  // Interface language

    csdTemplate = CSQT_DEFAULT_TEMPLATE ; // was: ""

    // Csound Utilities options
    cvInputName = "input.wav";
    cvOutputName = "input.cv";
    cvSampleRate = "44100";
    cvBeginTime = "0.0";
    cvDuration = "0.0";
    cvChannels = "";

    hetInputName = "input.wav";
    hetOutputName = "output.het";
    hetSampleRate = "44100";
    hetChannel = "1";
    hetBeginTime = "0.0";
    hetDuration = "0.0";
    hetStartFrequency = "100.0";
    hetNumPartials = "10";
    hetMaxAmplitude = "32767";
    hetMinAplitude = "64";
    hetNumBreakPoints = "256";
    hetFilterCutoff = "0";

    lpInputName = "input.wav";
    lpOutputName = "output.lp";
    lpSampleRate ="44100" ;
    lpChannel = "1";
    lpBeginTime = "0.0";
    lpDuration = "0.0";
    lpNumPoles = "34";
    lpHopSize = "200";
    lpLowestFreq = "";
    lpVerbosity = 0;
    lpAlternateStorage = true;

    pvInputName = "input.wav";
    pvOutputName = "output.pvx";
    pvSampleRate = "";
    pvChannel = "1";
    pvBeginTime = "0.0";
    pvDuration = "0.0";
    pvFrameSize = "1024";
    pvOverlap = "4";
    pvWindow = 0;
    pvBeta = "6.4";

    atsInputName = "input.wav";
    atsOutputName = "output.ats";
    atsBeginTime = "0.0";
    atsEndTime = "0.0";
    atsLowestFreq = "20";
    atsHighestFreq = "20000";
    atsFreqDeviat = "0.1";
    atsWinCycle = "4";
    atsHopSize = "0.25";
    atsLowestMag = "-60";
    atsTrackLen = "3";
    atsMinSegLen = "3";
    atsMinGapLen = "3";
    atsSmrThresh = "30";
    atsLastPkCon = "0.0";
    atsSmrContr = "0.5";
    atsFileType = 3;
    atsWindow = 1;
    }


Options::~Options()
{
}
