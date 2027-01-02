
RESOURCES += "src/application.qrc" \
    "src/icons.qrc" \
    "src/fonts.qrc" \
    src/risset.qrc \
    src/qml_resources.qrc

FORMS = "src/about.ui" \
    "src/configdialog.ui" \
    "src/keyboardshortcuts.ui" \
    "src/keyselector.ui" \
    "src/utilitiesdialog.ui" \
    src/midilearndialog.ui \
    src/debugpanel.ui \
    src/dockhelp.ui \
    src/livecodeeditor.ui \
    src/newbreakpointdialog.ui \
    src/renderdialog.ui \
    src/embeddedfilesdialog.ui \
    src/html5guidisplay.ui

HEADERS = "src/about.h" \
    "src/configdialog.h" \
    "src/configlists.h" \
    "src/console.h" \
    "src/bundledfonts.h" \
    "src/widgetstyle.h" \
    "src/tooltiphelper.h" \
    "src/notification.h" \
    "src/debuglog.h" \
    "src/editorthemes.h" \
    "src/csoundengine.h" \
    "src/csoundhelper.h" \
    "src/csoundruntime.h" \
    "src/codefolding.h" \
    "src/csoundoptions.h" \
    "src/scoreduration.h" \
    "src/dockhelp.h" \
    "src/dockpanelutils.h" \
    "src/litehtmlview.h" \
    "src/litehtmlcontainer.h" \
    "src/searchindex.h" \
    "src/documentpage.h" \
    "src/documentview.h" \
    "src/embeddedfiles.h" \
    "src/embeddedfilesdialog.h" \
    "src/pluginsdialog.h" \
    "src/externallauncher.h" \
    "src/findbar.h" \
    "src/widgetpropertyinfo.h" \
    "src/widgettooltipmode.h" \
    "src/framewidget.h" \
    "src/bracketmatcher.h" \
    "src/channeltext.h" \
    "src/channelhighlightmode.h" \
    "src/sourcecursor.h" \
    "src/codescan.h" \
    "src/markdown.h" \
    "src/docstringpopup.h" \
    "src/scanservice.h" \
    "src/includecache.h" \
    "src/highlighter.h" \
    "src/inspector.h" \
    "src/keyboardshortcuts.h" \
    "src/node.h" \
    "src/gotoanythingbar.h" \
    "src/opcodeinsertbar.h" \
    "src/opcodesignaturesdialog.h" \
    "src/opentryparser.h" \
    "src/options.h" \
    "src/pythonruntime.h" \
    "src/spinbox.h" \
    "src/qutebutton.h" \
    "src/qutecheckbox.h" \
    "src/qutecombobox.h" \
    "src/quteconsole.h" \
    "src/csoundqt.h" \
    "src/quteimage.h" \
    "src/quteknob.h" \
    "src/qutemeter.h" \
    "src/qutescope.h" \
    "src/qutespectrogram.h" \
    "src/qutespectrograph.h" \
    "src/qutetable.h" \
    "src/qutewaveform.h" \
    "src/qutevumeter.h" \
    "src/quteslider.h" \
    "src/qutespinbox.h" \
    "src/qutetext.h" \
    "src/qutetextbrowser.h" \
    "src/qutetabcontainer.h" \
    "src/qutewidget.h" \
    "src/spectrum.h" \
    "src/texteditor.h" \
    "src/themedicons.h" \
    "src/types.h" \
    "src/valuemapping.h" \
    "src/widgetruler.h" \
    "src/utilitiesdialog.h" \
    "src/uiscriptrunner.h" \
    "src/widgetlayout.h" \
    "src/widgetpanel.h" \
    "src/widgetwindow.h" \
    "src/widgetpreset.h" \
    "src/presetsdialog.h" \
    "src/basedocument.h" \
    "src/baseview.h" \
    $$PWD/../src/csound_threaded_csqt.hpp \
    $$PWD/../src/risset.h \
    $$PWD/../src/selectcolorbutton.h \
    src/midihandler.h \
    src/midilearndialog.h \
    src/debugpanel.h \
    src/livecodeeditor.h \
    src/newbreakpointdialog.h \
    src/renderdialog.h \
    #$$PWD/../src/CsoundHtmlOnlyWrapper.h

SOURCES = "src/about.cpp" \
    "src/configdialog.cpp" \
    "src/configlists.cpp" \
    "src/console.cpp" \
    "src/bundledfonts.cpp" \
    "src/notification.cpp" \
    "src/debuglog.cpp" \
    "src/editorthemes.cpp" \
    "src/csoundengine.cpp" \
    "src/csoundhelper.cpp" \
    "src/codefolding.cpp" \
    "src/csoundoptions.cpp" \
    "src/scoreduration.cpp" \
    "src/dockhelp.cpp" \
    "src/litehtmlview.cpp" \
    "src/litehtmlcontainer.cpp" \
    "src/searchindex.cpp" \
    "src/documentpage.cpp" \
    "src/documentview.cpp" \
    "src/embeddedfiles.cpp" \
    "src/embeddedfilesdialog.cpp" \
    "src/pluginsdialog.cpp" \
    "src/externallauncher.cpp" \
    "src/findbar.cpp" \
    "src/framewidget.cpp" \
    "src/bracketmatcher.cpp" \
    "src/channeltext.cpp" \
    "src/sourcecursor.cpp" \
    "src/codescan.cpp" \
    "src/markdown.cpp" \
    "src/docstringpopup.cpp" \
    "src/scanservice.cpp" \
    "src/includecache.cpp" \
    "src/highlighter.cpp" \
    "src/inspector.cpp" \
    "src/keyboardshortcuts.cpp" \
    "src/main.cpp" \
    "src/node.cpp" \
    "src/gotoanythingbar.cpp" \
    "src/opcodeinsertbar.cpp" \
    "src/opcodesignaturesdialog.cpp" \
    "src/opentryparser.cpp" \
    "src/options.cpp" \
    "src/pythonruntime.cpp" \
    "src/qutebutton.cpp" \
    "src/qutecheckbox.cpp" \
    "src/qutecombobox.cpp" \
    "src/quteconsole.cpp" \
    "src/csoundqt.cpp" \
    "src/quteimage.cpp" \
    "src/quteknob.cpp" \
    "src/qutemeter.cpp" \
    "src/qutescope.cpp" \
    "src/qutespectrogram.cpp" \
    "src/qutespectrograph.cpp" \
    "src/qutetable.cpp" \
    "src/spectrum.cpp" \
    "src/qutewaveform.cpp" \
    "src/qutevumeter.cpp" \
    "src/quteslider.cpp" \
    "src/widgetruler.cpp" \
    "src/qutespinbox.cpp" \
    "src/qutetext.cpp" \
    "src/qutetextbrowser.cpp" \
    "src/qutetabcontainer.cpp" \
    "src/qutewidget.cpp" \
    "src/texteditor.cpp" \
    "src/themedicons.cpp" \
    "src/utilitiesdialog.cpp" \
    "src/uiscriptrunner.cpp" \
    "src/widgetlayout.cpp" \
    "src/widgetpanel.cpp" \
    "src/widgetwindow.cpp" \
    "src/widgetpreset.cpp" \
    "src/presetsdialog.cpp" \
    "src/basedocument.cpp" \
    "src/baseview.cpp" \
    $$PWD/../src/risset.cpp \
    $$PWD/../src/selectcolorbutton.cpp \
    src/midihandler.cpp \
    src/midilearndialog.cpp \
    src/debugpanel.cpp \
    src/livecodeeditor.cpp \
    src/newbreakpointdialog.cpp \
    src/renderdialog.cpp \
    #src/csoundhtmlview.cpp \
    #$$PWD/../src/CsoundHtmlOnlyWrapper.cpp


DISTFILES += "src/default.csd" \
    "src/opcodes.xml" \
    "src/csoundqt.rc" \
    "src/test.csd" \
    $$PWD/../src/QML/ControlSlider.qml

rtmidi {
    # Only the bundled submodule is supported.
    HEADERS += $$PWD/../third_party/rtmidi/RtMidi.h
    SOURCES += $$PWD/../third_party/rtmidi/RtMidi.cpp
    INCLUDEPATH += $$PWD/../third_party/rtmidi
}

html_support: {
	HEADERS += src/csoundhtmlview.h
	HEADERS += src/csoundhtmlwrapper.h
    HEADERS += src/CsoundHtmlOnlyWrapper.h

	SOURCES += src/csoundhtmlview.cpp
	SOURCES += src/csoundhtmlwrapper.cpp
    SOURCES += src/CsoundHtmlOnlyWrapper.cpp
}

LIBS += $${LCSOUND} \
    $${LSNDFILE} \
    $${RTMIDI} \
    $${LPTHREAD}

OTHER_FILES += \
    src/QML/Keyboard.qml \
    src/QML/Key.qml \
    src/QML/VirtualKeyboard.qml \
    src/QML/Controls.qml

# Bundled litehtml (HTML/CSS renderer) for the documentation viewer.
# Included last so its SOURCES += appends after the SOURCES = assignments above.
include($$PWD/litehtml.pri)

# Needed for correct deployment on OS X
QML_IMPORT_PATH =src/QML
QML2_IMPORT_PATH =src/QML
