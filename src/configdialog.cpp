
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

#include <QDir>
#include <algorithm>
#include <cmath>
//#include <QOperatingSystemVersion> // not present before Qt 5.9
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QHideEvent>
#include <QShowEvent>
#include <QSysInfo>
#include <QStandardItemModel>
#include <QTextEdit>
#include <QTimer>
#include <QTemporaryFile>
#include <QUrl>
#include <QVBoxLayout>
#include <QWhatsThis>

#include "csoundqt.h"
#include "configdialog.h"
#include "spinbox.h"
#include "options.h"
#include "bundledfonts.h"
#include "widgetstyle.h"
#include "types.h"
#include "configlists.h"
#include "debuglog.h"
#include "editorthemes.h"
#include "externallauncher.h"
#include "keyboardshortcuts.h"
#include <csound.hpp>
#include <csPerfThread.hpp>
using namespace Qt::StringLiterals;


typedef QPair<QString, QString> QStringPair;

// PortAudio does not expose the device channel count reliably enough for the
// "Device" setup method, so that method is disabled for these modules.
static bool isPortAudioModule(const QString &module)
{
    return module == "pa_cb"_L1 || module == "pa_bl"_L1
            || module == "portaudio"_L1;
}

#ifdef CSQT_RTMIDI
#include "RtMidi.h"
#endif

static int channelHighlightIndex(ChannelHighlightMode mode)
{
	switch (mode) {
	case ChannelHighlightMode::Never: return 0;
	case ChannelHighlightMode::CursorOnly: return 1;
	case ChannelHighlightMode::MouseOnly: return 2;
	case ChannelHighlightMode::Full: return 3;
	}
	return 3;
}

static ChannelHighlightMode channelHighlightModeFromIndex(int index)
{
	switch (index) {
	case 0: return ChannelHighlightMode::Never;
	case 1: return ChannelHighlightMode::CursorOnly;
	case 2: return ChannelHighlightMode::MouseOnly;
	case 3: return ChannelHighlightMode::Full;
	}
	return ChannelHighlightMode::CursorOnly;
}

namespace {

// A setting widget and its position within the visible tab page, used to
// build a predictable reading-order tab chain.
struct TabOrderEntry {
    QWidget *widget;
    QPoint pos;
};

// Show a What's This? window once the context menu has really closed. If the
// menu was activated while a mouse button is still held, wait for the release
// first; otherwise the popup can be dismissed immediately.
static void showWhatsThisLater(const QPoint &pos, const QString &text,
                               QWidget *target, int delay = 0)
{
    QTimer::singleShot(delay, target, [pos, text, target]() {
        if (QGuiApplication::mouseButtons() != Qt::NoButton) {
            showWhatsThisLater(pos, text, target, 20);
            return;
        }
        QWhatsThis::showText(pos, text, target);
    });
}

static bool isTabFocusable(QWidget *widget)
{
    if (widget->focusPolicy() == Qt::NoFocus)
        return false;
    // Popups (e.g. a combo box's list view) are top-level windows and are not
    // part of the dialog's tab chain. Hidden controls are skipped for the same
    // reason Qt skips them when tabbing.
    if (widget->isWindow() || !widget->isVisible())
        return false;
    if (qobject_cast<QGroupBox *>(widget)
            || qobject_cast<QTabWidget *>(widget)
            || qobject_cast<QStackedWidget *>(widget)
            || qobject_cast<QTabBar *>(widget)
            || qobject_cast<QScrollBar *>(widget)) {
        return false;
    }
    // Internal line edits of combo boxes and spin boxes are not tab stops.
    if (QWidget *parent = widget->parentWidget()) {
        if (qobject_cast<QComboBox *>(parent)
                || qobject_cast<QAbstractSpinBox *>(parent)) {
            return false;
        }
    }
    return true;
}

static void setReadingOrderTabOrder(QWidget *page,
                                    const QList<QWidget *> &trailingWidgets)
{
    QList<TabOrderEntry> entries;
    const QList<QWidget *> widgets = page->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (isTabFocusable(widget))
            entries.append({widget, widget->mapTo(page, QPoint(0, 0))});
    }

    // First sort by vertical position, then group widgets whose tops are close
    // together into one visual row and sort each row from left to right. This
    // gives the usual reading order: top to bottom, left to right.
    std::sort(entries.begin(), entries.end(),
              [](const TabOrderEntry &a, const TabOrderEntry &b) {
        if (a.pos.y() != b.pos.y())
            return a.pos.y() < b.pos.y();
        return a.pos.x() < b.pos.x();
    });

    QList<QWidget *> ordered;
    const int rowTolerance = 12; // pixels; covers small layout offsets
    for (int i = 0; i < entries.size();) {
        const int rowTop = entries[i].pos.y();
        int rowEnd = i + 1;
        while (rowEnd < entries.size()
               && entries[rowEnd].pos.y() - rowTop <= rowTolerance) {
            ++rowEnd;
        }
        std::sort(entries.begin() + i, entries.begin() + rowEnd,
                  [](const TabOrderEntry &a, const TabOrderEntry &b) {
            return a.pos.x() < b.pos.x();
        });
        for (int j = i; j < rowEnd; ++j)
            ordered.append(entries[j].widget);
        i = rowEnd;
    }

    // Dialog buttons come after the settings, in their own left-to-right order.
    ordered.append(trailingWidgets);

    QWidget *previous = nullptr;
    for (QWidget *widget : ordered) {
        if (previous != nullptr)
            QWidget::setTabOrder(previous, widget);
        previous = widget;
    }
    // Close the loop so that tabbing from the last button returns to the first
    // setting instead of wandering into the tab bar or a hidden page.
    if (ordered.size() > 1)
        QWidget::setTabOrder(ordered.last(), ordered.first());
}

} // namespace

static int channelReferenceHighlightIndex(ChannelReferenceHighlightMode mode)
{
	switch (mode) {
	case ChannelReferenceHighlightMode::Never: return 0;
	case ChannelReferenceHighlightMode::EditMode: return 1;
	case ChannelReferenceHighlightMode::NotPerforming: return 2;
	case ChannelReferenceHighlightMode::Always: return 3;
	}
	return 2;
}

static ChannelReferenceHighlightMode channelReferenceHighlightModeFromIndex(int index)
{
	switch (index) {
	case 0: return ChannelReferenceHighlightMode::Never;
	case 1: return ChannelReferenceHighlightMode::EditMode;
	case 2: return ChannelReferenceHighlightMode::NotPerforming;
	case 3: return ChannelReferenceHighlightMode::Always;
	}
	return ChannelReferenceHighlightMode::NotPerforming;
}

// A compact horizontal LED meter used by the Audio settings input test.
// It has no ruler: the level is shown as N lit segments across -90..0 dB,
// with the same colour progression as the VU meter widget.
class LevelLedMeter : public QWidget
{
public:
    explicit LevelLedMeter(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedHeight(10);
        setMinimumWidth(100);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setLevelDb(double db)
    {
        if (!std::isfinite(db))
            db = MinDb;
        const double clamped = qBound(MinDb, db, MaxDb);
        const int lit = qBound(0, qRound((clamped - MinDb)
                                         / ((MaxDb - MinDb) / SegmentCount)),
                               SegmentCount);
        if (lit == m_litSegments)
            return;
        m_litSegments = lit;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.fillRect(rect(), QColor(18, 22, 25));

        const double segmentWidth = double(width()) / SegmentCount;
        const int gap = width() >= SegmentCount * 3 ? 1 : 0;
        for (int i = 0; i < SegmentCount; ++i) {
            const int x0 = qRound(i * segmentWidth);
            const int x1 = qRound((i + 1) * segmentWidth) - gap;
            if (x1 <= x0)
                continue;
            const QRect segment(x0, 1, x1 - x0, qMax(1, height() - 2));
            if (i < m_litSegments) {
                const double centerDb = MinDb
                        + (i + 0.5) * (MaxDb - MinDb) / SegmentCount;
                p.fillRect(segment, colorForDb(centerDb));
            } else {
                p.fillRect(segment, QColor(31, 37, 42));
            }
        }
    }

private:
    static QColor colorForDb(double db)
    {
        struct Stop { double db; QColor color; };
        static const Stop stops[] = {
            {-90.0, QColor(40, 50, 56)},
            {-60.0, QColor(55, 71, 79)},
            {-48.0, QColor(23, 107, 80)},
            {-36.0, QColor(32, 164, 100)},
            {-24.0, QColor(101, 200, 74)},
            {-18.0, QColor(185, 217, 43)},
            {-12.0, QColor(240, 210, 47)},
            {-6.0,  QColor(245, 165, 35)},
            {-2.0,  QColor(230, 60, 53)},
            {0.0,   QColor(255, 23, 68)}
        };
        const int count = int(sizeof(stops) / sizeof(stops[0]));
        if (db <= stops[0].db)
            return stops[0].color;
        for (int i = 1; i < count; ++i) {
            if (db <= stops[i].db) {
                const double span = stops[i].db - stops[i - 1].db;
                const double t = span > 0.0
                        ? (db - stops[i - 1].db) / span : 0.0;
                auto mix = [t](int a, int b) {
                    return qRound(a + (b - a) * t);
                };
                return QColor(mix(stops[i - 1].color.red(), stops[i].color.red()),
                              mix(stops[i - 1].color.green(), stops[i].color.green()),
                              mix(stops[i - 1].color.blue(), stops[i].color.blue()));
            }
        }
        return stops[count - 1].color;
    }

    static constexpr int SegmentCount = 20;
    static constexpr double MinDb = -90.0;
    static constexpr double MaxDb = 0.0;
    int m_litSegments = 0;
};

// Lightweight internal Csound performance used only to monitor the first two
// input channels while the Audio tab is open. It follows the realtime audio
// options built by the dialog but never touches documents or widgets.
class AudioInputTest
{
public:
    AudioInputTest() = default;
    ~AudioInputTest() { stop(); }

    bool start(const CsoundOptions &baseOptions, QString *errorMessage = nullptr)
    {
        stop();

        auto *tempFile = new QTemporaryFile(
                    QDir::tempPath() + u"/csoundqt-input-test-XXXXXX.csd"_s);
        if (!tempFile->open()) {
            if (errorMessage != nullptr)
                *errorMessage = tempFile->errorString();
            delete tempFile;
            return false;
        }
        tempFile->write(inputTestCsd());
        tempFile->flush();
        tempFile->close();

        CsoundOptions options(baseOptions);
        options.rt = true;
        options.fileName1 = tempFile->fileName();
        options.fileName2.clear();
        options.docName = u"csoundqt-input-test"_s;
        options.documentDir.clear();
        options.csdSetsDbfs32768 = false;
        options.checkSyntaxOnly = false;
        options.useCsoundMidi = false;
        if (options.channelsSetupMethod == ChannelsSetupMethod::Orchestra) {
            // The test CSD has no user orchestra to take counts from; use the
            // selected devices, keeping at least stereo for the meters/test.
            options.channelsSetupMethod = ChannelsSetupMethod::Override;
            options.numChannels = qMax(2, options.deviceNumChannels);
            options.numInputChannels = qMax(2, options.deviceNumInputChannels);
        }

        CSOUND *csound = csoundCreate(nullptr, nullptr);
        if (csound == nullptr) {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                        "AudioInputTest",
                        "Could not create a Csound instance.");
            delete tempFile;
            return false;
        }
        csoundCreateMessageBuffer(csound, 0);

        const QStringList flags = options.generateCmdLineFlagsList();
        char **argv = static_cast<char **>(
                    calloc(size_t(flags.size() + 8), sizeof(char *)));
        int argc = 0;
        int result = CSOUND_ERROR;
        if (argv != nullptr) {
            argc = options.generateCmdLine(argv);
            result = csoundCompile(csound, argc,
                                   const_cast<const char **>(argv));
            for (int i = 0; i < argc; ++i)
                free(argv[i]);
            free(argv);
        } else {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                    "AudioInputTest", "Out of memory.");
        }
        QString messages = drainMessages(csound);
        if (result == CSOUND_SUCCESS) {
            if (csoundStart(csound) != CSOUND_SUCCESS) {
                result = CSOUND_ERROR;
                messages = drainMessages(csound);
                if (messages.isEmpty())
                    messages = QCoreApplication::translate(
                        "AudioInputTest",
                        "Csound could not start the input test.");
            } else {
                drainMessages(csound);
            }
        }
        if (result != CSOUND_SUCCESS) {
            if (errorMessage != nullptr)
                *errorMessage = messages;
            csoundDestroyMessageBuffer(csound);
            csoundDestroy(csound);
            delete tempFile;
            return false;
        }

        m_csound = csound;
        m_tempFile = tempFile;
        m_thread = new CsoundPerformanceThread(m_csound);
        m_thread->Play();
        return true;
    }

    void stop()
    {
        if (m_thread != nullptr) {
            m_thread->Stop();
            m_thread->Join();
            delete m_thread;
            m_thread = nullptr;
        }
        if (m_csound != nullptr) {
            csoundDestroyMessageBuffer(m_csound);
            csoundDestroy(m_csound);
            m_csound = nullptr;
        }
        delete m_tempFile;
        m_tempFile = nullptr;
    }

    bool isRunning() const
    {
        return m_thread != nullptr && m_thread->GetStatus() == 0;
    }

    void setOutputTest(bool enabled)
    {
        if (m_csound != nullptr)
            csoundSetControlChannel(m_csound, "csqt_output_test",
                                    enabled ? 1.0 : 0.0);
    }

    void readLevels(double *channel1, double *channel2) const
    {
        double first = -120.0;
        double second = -120.0;
        if (m_csound != nullptr) {
            int32_t err = 0;
            cs_float value = csoundGetControlChannel(
                        m_csound, "csqt_input_db_1", &err);
            if (err == CSOUND_SUCCESS)
                first = double(value);
            err = 0;
            value = csoundGetControlChannel(
                        m_csound, "csqt_input_db_2", &err);
            if (err == CSOUND_SUCCESS)
                second = double(value);
        }
        if (channel1 != nullptr)
            *channel1 = first;
        if (channel2 != nullptr)
            *channel2 = second;
    }

private:
    static QString drainMessages(CSOUND *csound)
    {
        QStringList messages;
        while (csound != nullptr && csoundGetMessageCnt(csound) > 0) {
            const char *message = csoundGetFirstMessage(csound);
            if (message != nullptr)
                messages.append(QString::fromLocal8Bit(message).trimmed());
            csoundPopFirstMessage(csound);
        }
        return messages.join('\n'_L1);
    }

    static QByteArray inputTestCsd()
    {
        return QByteArrayLiteral(
R"(<CsoundSynthesizer>
<CsInstruments>
sr = 48000
ksmps = 64
nchnls = 2
nchnls_i = 2
0dbfs = 1
instr 1
  ktrig = metro(30)
  a1 = 0
  a2 = 0
  if nchnls_i > 0 then
    a1 inch 1
  endif
  if nchnls_i > 1 then
    a2 inch 2
  endif
  k1 maxk a1, ktrig, 1
  k1 = lagud(k1, 0.0, 0.1)
  k2 maxk a2, ktrig, 1
  k2 = lagud(k2, 0.0, 0.1)
  if ktrig == 1 then
    chnset dbamp(max(k1, 1e-9)), "csqt_input_db_1"
    if nchnls_i > 1 then
      chnset dbamp(max(k2, 1e-9)), "csqt_input_db_2"
    endif
  endif
endin
instr 2
  kOn chnget "csqt_output_test"
  kPrev init 0
  if kOn != 0 && kPrev == 0 then
    schedulek(3, 0, -1)
  elseif kOn == 0 && kPrev != 0 then
    turnoff2 3, 0, 1
  endif
  kPrev = kOn
endin
instr 3
  aenv = cossegr(0, 0.4, 1, 0.4, 0)
  asig = oscili(ampdb(-12), 440)
  outall(asig * aenv)
endin

schedule 1, 0, -1
schedule 2, 0, -1
</CsInstruments>
</CsoundSynthesizer>
)");
    }

    CSOUND *m_csound = nullptr;
    CsoundPerformanceThread *m_thread = nullptr;
    QTemporaryFile *m_tempFile = nullptr;
};

ConfigDialog::ConfigDialog(CsoundQt *parent, Options *options, ConfigLists *configlists,
						   const QVector<QAction *> &keyActions,
						   const QHash<QAction *, QKeySequence> &defaultShortcuts)
	: QDialog(parent), m_parent(parent), m_options(options), m_configlists(configlists)
{
	setupUi(this);
    for (QAbstractSpinBox *spinBox : findChildren<QAbstractSpinBox *>())
        setSpinBoxLocale(spinBox);
    setupInputMeters();
    m_inputTest = new AudioInputTest;
    m_inputTestTimer = new QTimer(this);
    m_inputTestTimer->setInterval(33);
    connect(m_inputTestTimer, &QTimer::timeout,
            this, &ConfigDialog::updateInputMeters);
    m_inputTestRestartTimer = new QTimer(this);
    m_inputTestRestartTimer->setSingleShot(true);
    m_inputTestRestartTimer->setInterval(250);
    connect(m_inputTestRestartTimer, &QTimer::timeout,
            this, &ConfigDialog::startInputTest);
    // don't expand over screen, leave some room for panels
    setMaximumSize(  QGuiApplication::primaryScreen()->geometry().width()  * 0.9,
                   QGuiApplication::primaryScreen()->geometry().height() * 0.9);

    // What's This? help reuses the existing tooltip texts.
    for (QWidget *widget : findChildren<QWidget *>()) {
        if (widget->whatsThis().isEmpty() && !widget->toolTip().isEmpty())
            widget->setWhatsThis(widget->toolTip());
    }
    connect(helpButton, &QPushButton::clicked, this, []() {
        QWhatsThis::enterWhatsThisMode();
    });
    // Shift+F1 is Qt's standard What's This shortcut. Add it to the dialog
    // explicitly so that it also works when no widget has focus (the built-in
    // handling in QWidget only sees it when a widget is focused).
    QAction *whatsThisAction = QWhatsThis::createAction(this);
    whatsThisAction->setShortcutContext(Qt::WindowShortcut);
    addAction(whatsThisAction);

    m_shortcutsWidget = new KeyboardShortcutsWidget(this, keyActions, defaultShortcuts);
    shortcutsTabLayout->addWidget(m_shortcutsWidget);
    connect(m_shortcutsWidget, &KeyboardShortcutsWidget::restoreDefaultShortcuts,
            this, &ConfigDialog::restoreDefaultShortcuts);

    // "Tab Size" applies in both modes: it is the width of a tab character and,
    // when spaces are inserted, the number of spaces a Tab press inserts.

    // "Apply" must copy the widget values before the main window applies them.
    // (The main window connects its applySettings() slot to the same signal.)
    connect(applyButton, &QPushButton::released, this, &ConfigDialog::apply);

	if(m_configlists->rtAudioNames.size() == 1) {
		QMessageBox::warning(this, tr("No Audio Modules"),
                             tr("No real-time audio modules were found.\n"
                                "Make sure OPCODE7DIR64 is set properly in your system"
                                "or the configuration dialog."));
	}
    const bool jackNotRunning = m_configlists->rtAudioNames.contains("jack"_L1)
            && !m_configlists->isJackRunning();

    if(m_configlists->rtAudioNames.contains("jack")) {
        if(jackNotRunning)
            JackNameLineEdit->setEnabled(false);
    } else {
        JackNameLineEdit->setEnabled(false);
    }
	foreach (QString item, m_configlists->rtAudioNames) {
		QString display = ConfigLists::audioModuleDisplayName(item);
		if (item == "jack"_L1 && jackNotRunning)
			display += tr(" (not running)");
		RtModuleComboBox->addItem(display, item);
	}
	foreach (QString item, m_configlists->rtMidiNames) {
		if (item == "virtual"_L1)
			continue;
		// Do not probe every MIDI backend while constructing the dialog. Device
		// enumeration can block (and creates a temporary Csound instance); the
		// selected backend's devices are queried when its lists are populated.
		RtMidiModuleComboBox->addItem(item, item);
	}
	for (int i = 0; i < m_configlists->languages.size(); i++) {
        languageComboBox->addItem(m_configlists->languages[i],
                                  QVariant(m_configlists->languageCodes[i]));
	}
	fontComboBox->setCurrentIndex(fontComboBox->findText(m_options->font) );
	fontSizeSpinBox->setValue(m_options->fontPointSize);
	codePadFontSizeSpinBox->setValue(m_options->codePadFontPointSize);
	inspectorFontSizeSpinBox->setValue(m_options->inspectorFontPointSize);
	lineNumbersCheckBox->setChecked(m_options->showLineNumberArea);
	autoCloseBlocksCheckBox->setChecked(m_options->autoCloseBlocks);
	foldingCheckBox->setChecked(m_options->codeFoldingEnabled);
	lineNumberContrastSpinBox->setValue(m_options->lineNumberContrast);

	consoleFontComboBox->setCurrentIndex(consoleFontComboBox->findText(m_options->consoleFont) );
	consoleFontSizeSpinBox->setValue(m_options->consoleFontPointSize);
	QPixmap pixmap(64,64);
	pixmap.fill(m_options->consoleFontColor);
	consoleFontColorPushButton->setIcon(pixmap);
	QPalette palette(m_options->consoleFontColor);
	consoleFontColorPushButton->setPalette(palette);

	pixmap.fill(m_options->consoleBgColor);
	consoleBgColorPushButton->setIcon(pixmap);
	palette = QPalette(m_options->consoleBgColor);
	consoleBgColorPushButton->setPalette(palette);

	pixmap.fill(m_options->editorBgColor);
    // editorBgColorButton->setIcon(pixmap);
	palette = QPalette(m_options->editorBgColor);
    // editorBgColorButton->setPalette(palette);

	// Edit-mode widget frame colours (the unselected one carries an alpha).
	QPixmap framePixmap(64, 64);
	framePixmap.fill(m_options->widgetFrameColorUnselected);
	frameColorUnselectedButton->setIcon(framePixmap);
	framePixmap.fill(m_options->widgetFrameColorSelected);
	frameColorSelectedButton->setIcon(framePixmap);

	tabUseSpacesCheckBox->setChecked(m_options->tabUseSpaces);
	tabSizeSpinBox->setValue(m_options->tabSpaces);
	editorPaddingSpinBox->setValue(m_options->editorPadding);

    // allow translations for highlightingThemeComboBox and themeCombobox
    // NB! make sure that the strings are the same as in configdialog.ui
    // highlightingThemeComboBox->setItemData(0, "light");
    // highlightingThemeComboBox->setItemData(1, "dark");
    // highlightingThemeComboBox->setItemData(2, "classic");
    // highlightingThemeComboBox->setItemData(3, "none");
    // highlightingThemeComboBox->setCurrentIndex(highlightingThemeComboBox->findData(m_options->highlightingTheme));


    themeComboBox->setItemData(0, "auto");
    themeComboBox->setItemData(1, "dark");
    themeComboBox->setItemData(2, "light");
    themeComboBox->setCurrentIndex(themeComboBox->findData(m_options->themeMode));

    // The user may have edited or added theme JSON files while the dialog was
    // closed. Rescan the theme folder so the editor theme list is current.
    EditorThemes::refresh();
    populateEditorThemes();
    connect(duplicateThemeButton, &QPushButton::clicked,
            this, &ConfigDialog::duplicateEditorTheme);
    connect(openThemesFolderButton, &QPushButton::clicked,
            this, &ConfigDialog::openThemesFolder);
    lineNumberContrastSpinBox->setEnabled(lineNumbersCheckBox->isChecked());
    connect(lineNumbersCheckBox, &QCheckBox::toggled,
            lineNumberContrastSpinBox, &QWidget::setEnabled);
    // The hover delay only means something while the card appears on hover.
    quickHelpOnHoverDelaySpinBox->setEnabled(quickHelpOnHoverCheckBox->isChecked());
    connect(quickHelpOnHoverCheckBox, &QCheckBox::toggled,
            quickHelpOnHoverDelaySpinBox, &QWidget::setEnabled);
    connect(editorThemeComboBox, &QComboBox::currentIndexChanged,
            this, [this](int) {
        duplicateThemeButton->setEnabled(
                    editorThemeComboBox->currentData().toString() != "auto");
    });

    // Qt widget styles available on this platform, minus the hidden legacy
    // styles (see widgetstyle.h). Fusion is offered first as the recommended,
    // fully palette-driven style; the remaining styles keep Qt's own order.
    QStringList styleKeys = availableWidgetStyleNames();
    for (int i = 0; i < styleKeys.size(); ++i) {
        if (styleKeys.at(i).compare(u"Fusion"_s, Qt::CaseInsensitive) == 0) {
            styleKeys.move(i, 0);
            break;
        }
    }
    for (const QString &key : styleKeys)
        widgetStyleComboBox->addItem(key, key);
    bool haveFusion = false;
    for (int i = 0; i < widgetStyleComboBox->count(); ++i) {
        if (widgetStyleComboBox->itemData(i).toString()
                .compare(u"Fusion"_s, Qt::CaseInsensitive) == 0) {
            haveFusion = true;
            break;
        }
    }
    if (!haveFusion)
        widgetStyleComboBox->addItem(u"Fusion"_s, u"Fusion"_s);

    // Select the configured style. When none is configured yet (or the
    // configured one is hidden), show the style that is actually in use (the
    // platform default).
    QString wanted = m_options->widgetStyle;
    if (wanted.isEmpty() || isHiddenWidgetStyle(wanted))
        wanted = currentWidgetStyleName();
    if (isHiddenWidgetStyle(wanted))
        wanted.clear();
    int styleIndex = -1;
    for (int i = 0; i < widgetStyleComboBox->count(); ++i) {
        if (widgetStyleComboBox->itemData(i).toString()
                .compare(wanted, Qt::CaseInsensitive) == 0) {
            styleIndex = i;
            break;
        }
    }
    // Keep a configured style that is no longer available selectable, so saving
    // the dialog does not silently change it.
    if (styleIndex < 0 && !wanted.isEmpty()) {
        widgetStyleComboBox->addItem(wanted, wanted);
        styleIndex = widgetStyleComboBox->count() - 1;
    }
    if (styleIndex < 0)
        styleIndex = 0;
    widgetStyleComboBox->setCurrentIndex(styleIndex);
    tabFontSizeSpinBox->setValue(m_options->tabFontSizeOffset);

    // Flat scrollbars are a Fusion-only extra: hide the option (it is inert)
    // for every other style instead of only disabling it.
    flatScrollBarsCheckBox->setChecked(m_options->flatScrollBars);
    const auto updateFlatScrollBarsVisibility = [this]() {
        flatScrollBarsCheckBox->setVisible(
                    widgetStyleComboBox->currentData().toString()
                    .compare(u"Fusion"_s, Qt::CaseInsensitive) == 0);
    };
    updateFlatScrollBarsVisibility();
    connect(widgetStyleComboBox, &QComboBox::currentIndexChanged, this,
            [updateFlatScrollBarsVisibility](int) { updateFlatScrollBarsVisibility(); });



	saveChangesCheckBox->setChecked(m_options->saveChanges);
	rememberFileCheckBox->setChecked(m_options->rememberFile);
	widgetsIndependentCheckBox->setChecked(m_options->widgetsIndependent);
	channelHighlightModeComboBox->setCurrentIndex(
				channelHighlightIndex(m_options->channelHighlightMode));
	channelReferenceHighlightModeComboBox->setCurrentIndex(
				channelReferenceHighlightIndex(m_options->channelReferenceHighlightMode));
	iconTextCheckBox->setChecked(m_options->iconText);
	toolbarCheckBox->setChecked(m_options->showToolbar);
    lockToolbarCheckBox->setChecked(m_options->lockToolbar);
    toolbarIconSizeSpinBox->setValue(m_options->toolbarIconSize);
	wrapLinesCheckBox->setChecked(m_options->wrapLines);
	autoCompleteCheckBox->setChecked(m_options->autoComplete);
    quickHelpOnHoverCheckBox->setChecked(m_options->quickHelpOnHover);
    quickHelpOnHoverDelaySpinBox->setValue(m_options->quickHelpHoverDelay);
    showVariableOccurrencesCheckBox->setChecked(m_options->showVariableOccurrences);
    autoCompleteDelaySpinBox->setValue(m_options->autoCompleteDelay);
    autocompleteMenuWidthSpinBox->setValue(m_options->autocompleteMenuWidth);
    autocompleteMenuMaxLinesSpinBox->setValue(m_options->autocompleteMenuMaxLines);

	midiCcToCurrentPageOnlyCheckBox->setChecked(m_options->midiCcToCurrentPageOnly);
	antialiasScopesCheckBox->setChecked(m_options->antialiasScopes);
	invertVerticalScrollCheckBox->setChecked(m_options->invertVerticalScroll);
	focusEnabledCheckBox->setChecked(m_options->widgetFocusEnabled);
	focusSizeSpinBox->setValue(m_options->widgetFocusSize);
	focusLineWidthSpinBox->setValue(m_options->widgetFocusLineWidth);
	focusOffsetSpinBox->setValue(m_options->widgetFocusOffset);
	focusOpacitySpinBox->setValue(m_options->widgetFocusOpacity);
	focusColorButton->setEnabled(m_options->widgetFocusEnabled);
	QPixmap focusPixmap(64, 64);
	focusPixmap.fill(m_options->widgetFocusColor.isValid()
	                 ? m_options->widgetFocusColor : QColor(u"#f57c00"_s));
	focusColorButton->setIcon(focusPixmap);
	defaultFontComboBox->clear();
	defaultFontComboBox->addItems(BundledFonts::allFamilies());
	defaultFontComboBox->setCurrentText(
	            BundledFonts::resolveFamily(m_options->defaultWidgetFont));
	showWidgetsOnRunCheckBox->setChecked(m_options->showWidgetsOnRun);
	nameOverlayOpacitySpinBox->setValue(m_options->nameOverlayOpacity);
	nameOverlayCrispCheckBox->setChecked(m_options->nameOverlayCrisp);
	namePeekCtrlCheckBox->setChecked(
	            m_options->namePeekModifiers.testFlag(Qt::ControlModifier));
	namePeekAltCheckBox->setChecked(
	            m_options->namePeekModifiers.testFlag(Qt::AltModifier));
	namePeekShiftCheckBox->setChecked(
	            m_options->namePeekModifiers.testFlag(Qt::ShiftModifier));
	namePeekMetaCheckBox->setChecked(
	            m_options->namePeekModifiers.testFlag(Qt::MetaModifier));
	tooltipsComboBox->setCurrentIndex(static_cast<int>(m_options->widgetTooltips));
	flatStyleNewWidgetsCheckBox->setChecked(m_options->flatStyleNewWidgets);
	widgetScaleSpinBox->setValue(qRound(m_options->widgetScale * 100.0));
	editModeWhilePlayingCheckBox->setChecked(m_options->editModeWhilePlaying);
	zoomWhilePlayingCheckBox->setChecked(m_options->zoomWhilePlaying);
    graphUpdateRateSpinBox->setValue(m_options->graphUpdateRate);
	openPropertiesCheckBox->setChecked(m_options->openProperties);
    tabCloseButtonCheckBox->setChecked(m_options->tabShowCloseButton);
    tooltipDelaySpinBox->setValue(m_options->tooltipWakeUpDelay);


	//  threadCheckBox->setChecked(m_options->thread);
	keyRepeatCheckBox->setChecked(m_options->keyRepeat);
    hideDockedPanelTitlesCheckBox->setChecked(m_options->hideDockedPanelTitles);
	int bufferIndex = consoleBufferComboBox->findText(QString::number(m_options->consoleBufferSize));
	if (bufferIndex < 0) {
		bufferIndex = consoleBufferComboBox->count() - 1;
	}
	consoleBufferComboBox->setCurrentIndex(bufferIndex);


	BufferSizeLineEdit->setText(QString::number(m_options->bufferSize));
	BufferSizeCheckBox->setChecked(m_options->bufferSizeActive);
	BufferSizeLineEdit->setEnabled(m_options->bufferSizeActive);
	HwBufferSizeLineEdit->setText(QString::number(m_options->HwBufferSize));
	HwBufferSizeCheckBox->setChecked(m_options->HwBufferSizeActive);
	HwBufferSizeLineEdit->setEnabled(m_options->HwBufferSizeActive);
    // DitherCheckBox->setChecked(m_options->dither);
    // newParserCheckBox->setChecked(m_options->newParser);
	multicoreCheckBox->setChecked(m_options->multicore);
	numThreadsSpinBox->setValue(m_options->numThreads);
	AdditionalFlagsCheckBox->setChecked(m_options->additionalFlagsActive);
	AdditionalFlagsLineEdit->setText(m_options->additionalFlags);
	AdditionalFlagsLineEdit->setEnabled(m_options->additionalFlagsActive);
	messageVersionCheckBox->setChecked(m_options->messageVersion);
	messageInfoCheckBox->setChecked(m_options->messageInfo);
	messageEventsCheckBox->setChecked(m_options->messageEvents);
	messageBenchmarksCheckBox->setChecked(m_options->messageBenchmarks);
	RtOverrideCheckBox->setChecked(m_options->rtOverrideOptions);
	int index = RtModuleComboBox->findData(m_options->rtAudioModule);
	if (index < 0 || index >= RtModuleComboBox->count()) {
		index = 0;
	}
    RtModuleComboBox->setCurrentIndex(index);
    connect(RtModuleComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(onRtModuleComboBoxChanged(int)) );

    const QString module = RtModuleComboBox->currentData().toString();
	RtInputLineEdit->setText(
	            m_configlists->audioDeviceDisplayName(module, false, m_options->rtInputDevice));
	RtOutputLineEdit->setText(
	            m_configlists->audioDeviceDisplayName(module, true, m_options->rtOutputDevice));
	selectDefaultAudioDeviceIfNeeded(false);
	selectDefaultAudioDeviceIfNeeded(true);
	updateAudioDeviceControls();
	updateSamplerateComboBox();

    channelsSetupMethod->clear();
    channelsSetupMethod->addItem(tr("Device"), int(ChannelsSetupMethod::Device));
    channelsSetupMethod->addItem(tr("Override"), int(ChannelsSetupMethod::Override));
    channelsSetupMethod->addItem(tr("Orchestra"), int(ChannelsSetupMethod::Orchestra));
    int channelsMethodIndex = channelsSetupMethod->findData(int(m_options->channelsSetupMethod));
    if (channelsMethodIndex < 0)
        channelsMethodIndex = channelsSetupMethod->findData(int(ChannelsSetupMethod::Device));
    channelsSetupMethod->setCurrentIndex(channelsMethodIndex);
    connect(channelsSetupMethod, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateChannelControls(); });
    // Do not force a backend default here: this would overwrite the persisted
    // channelsSetupMethod every time the dialog opens. updateChannelControls()
    // only replaces an invalid selection (e.g. Device for PortAudio).

    numChannelsSpinBox->setMinimum(1);
    numChannelsSpinBox->setMaximum(64);
    m_overrideOutputChannels = qMax(1, m_options->numChannels);
    numChannelsSpinBox->setValue(m_overrideOutputChannels);

    numInputChannelsSpinBox->setMinimum(1);
    numInputChannelsSpinBox->setMaximum(64);
    m_overrideInputChannels = qMax(1, m_options->numInputChannels);
    numInputChannelsSpinBox->setValue(m_overrideInputChannels);
    connect(numChannelsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) {
        if (static_cast<ChannelsSetupMethod>(channelsSetupMethod->currentData().toInt())
                == ChannelsSetupMethod::Override) {
            m_overrideOutputChannels = value;
        }
    });
    connect(numInputChannelsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) {
        if (static_cast<ChannelsSetupMethod>(channelsSetupMethod->currentData().toInt())
                == ChannelsSetupMethod::Override) {
            m_overrideInputChannels = value;
        }
    });
    updateChannelControls();

    ksmpsComboBox->clear();
    for (int value : {16, 32, 64, 128, 256, 512})
        ksmpsComboBox->addItem(QString::number(value), value);
    int ksmpsIndex = ksmpsComboBox->findData(m_options->ksmps);
    if (ksmpsIndex < 0)
        ksmpsIndex = ksmpsComboBox->findData(64);
    ksmpsComboBox->setCurrentIndex(ksmpsIndex);
    ksmpsSpinBox->setValue(m_options->ksmps);
    ksmpsOrchestraCheckBox->setChecked(m_options->ksmpsUseOrchestra);
    connect(ksmpsOrchestraCheckBox, &QCheckBox::toggled,
            this, [this](bool) { updateKsmpsControls(); });
    updateKsmpsControls();

    realtimeCheckBox->setChecked(m_options->realtimeFlag);
    sampleAccurateCheckBox->setChecked(m_options->sampleAccurateFlag);

    //limiter
    bool limiterAvailable = csoundGetVersion()>=6160;
    limiterCheckBox->setEnabled(limiterAvailable);
    limiterSpinBox->setEnabled(limiterAvailable);
    if (limiterAvailable) {
        limiterCheckBox->setChecked(m_options->useLimiter);
        limiterSpinBox->setValue(m_options->limitValue);
    }

	JackNameLineEdit->setMaxLength(CsoundOptions::MaxJackNameLength);
	JackNameLineEdit->setText(m_options->rtJackName);
	int midiModuleIndex = RtMidiModuleComboBox->findData(m_options->rtMidiModule);
	if (midiModuleIndex < 0)
		midiModuleIndex = RtMidiModuleComboBox->findText("none"_L1);
	if (midiModuleIndex < 0)
		midiModuleIndex = 0;
	RtMidiModuleComboBox->setCurrentIndex(midiModuleIndex);
	connect(RtMidiModuleComboBox, &QComboBox::currentIndexChanged,
	        this, [this](int) {
		if (!internalMidiCheckBox->isChecked())
			updateMidiDeviceLists();
	});
	{
		// This is the initial state, not a user toggle: do not let the
		// auto-connected toggled() slot query the devices and then query them
		// again below.
		const QSignalBlocker blocker(internalMidiCheckBox);
		internalMidiCheckBox->setChecked(!m_options->useCsoundMidi);
	}
	updateMidiDeviceLists();
	simultaneousCheckBox->setChecked(m_options->simultaneousRun);
	quitOnLastTabClosedCheckBox->setChecked(m_options->quitOnLastTabClosed);
	includeActiveFileInTitleCheckBox->setChecked(m_options->includeActiveFileInTitle);
	focusToggledPanelCheckBox->setChecked(m_options->focusToggledPanel);
	focusHelpPanelAfterHelpActionCheckBox->setChecked(
				m_options->focusHelpPanelAfterHelpAction);

	sampleFormatComboBox->setCurrentIndex(m_options->sampleFormat);
	debugPortSpinBox->setValue(m_options->debugPort);

	CsdocdirLineEdit->setText(m_options->csdocdir);
    Opcode7dir64LineEdit->setText(m_options->opcode7dir64);
    Opcode7dir64CheckBox->setChecked(m_options->opcode7dir64Active);
	SadirCheckBox->setChecked(m_options->sadirActive);
	SadirLineEdit->setText(m_options->sadir);
	SsdirCheckBox->setChecked(m_options->ssdirActive);
	SsdirLineEdit->setText(m_options->ssdir);
	IncdirCheckBox->setChecked(m_options->incdirActive);
	IncdirLineEdit->setText(m_options->incdir);
	//  defaultCsdCheckBox->setChecked(m_options->defaultCsdActive);
	//  defaultCsdLineEdit->setText(m_options->defaultCsd);
	//  defaultCsdLineEdit->setEnabled(m_options->defaultCsdActive);
    examplePathlineEdit->setText(m_options->examplePath);
	csoundExecutableLineEdit->setText(m_options->csoundExecutable);
	RenderFolderLineEdit->setText(m_options->renderFolder);
	logDebugCheckBox->setChecked(m_options->logDebug);

	TerminalLineEdit->setText(m_options->terminal);
#if defined(FLATPAK_BUILD)
    // Inside a flatpak the terminal set here is not accessible; the bundled
    // terminal is always used. Disable the widgets to make it obvious
    // that this setting has no effect within a flatpak.
    TerminalLineEdit->setText(QStringLiteral(FLATPAK_TERM_EXECUTABLE));
    TerminalLineEdit->setEnabled(false);
    terminalToolButton->setEnabled(false);
    terminalLabel->setEnabled(false);
#endif
	browserLineEdit->setText(m_options->browser);
#if defined(FLATPAK_BUILD)
    // Inside a flatpak URLs are always opened through the freedesktop portal;
    // a browser configured here cannot be launched from the sandbox. Disable
    // the widgets to make it obvious that this setting has no effect.
    browserLineEdit->setText(QString());
    browserLineEdit->setEnabled(false);
    browserToolButton->setEnabled(false);
    label_20->setEnabled(false);
#endif
	WavePlayerLineEdit->setText(m_options->waveplayer);
	languageComboBox->setCurrentIndex(m_options->language);

	m_csdTemplate = m_options->csdTemplate;

    connect(csdocdirToolButton, SIGNAL(clicked()), this, SLOT(browseCsdocdir()));
    connect(opcode7dir64ToolButton, SIGNAL(clicked()), this, SLOT(browseOpcode7dir64())); // was commented out - why?
	connect(sadirToolButton, SIGNAL(clicked()), this, SLOT(browseSadir()));
	connect(ssdirToolButton, SIGNAL(clicked()), this, SLOT(browseSsdir()));
	connect(incdirToolButton, SIGNAL(clicked()), this, SLOT(browseIncdir()));
	connect(renderFolderToolButton, SIGNAL(clicked()), this, SLOT(browseRenderFolder()));
	//  connect(defaultCsdToolButton, SIGNAL(clicked()), this, SLOT(browseDefaultCsd()));
    connect(examplePathToolButton, SIGNAL(clicked()), this, SLOT(browseExamplePath()) );
    connect(terminalToolButton, SIGNAL(clicked()), this, SLOT(browseTerminal()));
	connect(browserToolButton, SIGNAL(clicked()), this, SLOT(browseBrowser()));
	connect(wavePlayerToolButton, SIGNAL(clicked()), this, SLOT(browseWavePlayer()));
	connect(logDebugCheckBox, &QCheckBox::toggled, this, &ConfigDialog::updateLogPathLabel);
	connect(openLogToolButton, &QToolButton::clicked, this, &ConfigDialog::openDebugLog);
	updateLogPathLabel();

	//  connect(this, SIGNAL(changeFont()), parent, SLOT(changeFont()));
	connect(audioInputToolButton, SIGNAL(released()), this, SLOT(selectAudioInput()));
	connect(audioOutputToolButton, SIGNAL(released()), this, SLOT(selectAudioOutput()));
	connect(RtOutputLineEdit, &QLineEdit::editingFinished,
	        this, &ConfigDialog::updateSamplerateComboBox);
	connect(RtOutputLineEdit, &QLineEdit::editingFinished,
	        this, &ConfigDialog::updateChannelControls);
	connect(RtInputLineEdit, &QLineEdit::editingFinished,
	        this, &ConfigDialog::updateChannelControls);
	connect(consoleFontColorPushButton, SIGNAL(released()), this, SLOT(selectTextColor()));
	connect(consoleBgColorPushButton, SIGNAL(released()), this, SLOT(selectBgColor()));
    // connect(editorBgColorButton, SIGNAL(released()), this, SLOT(selectEditorBgColor()));
	connect(frameColorUnselectedButton, SIGNAL(released()), this, SLOT(selectWidgetFrameColorUnselected()));
	connect(focusColorButton, &QPushButton::released, this, [this]() {
		QColor color = QColorDialog::getColor(m_options->widgetFocusColor,
		                                      this, tr("Focus indicator colour"));
		if (color.isValid()) {
			m_options->widgetFocusColor = color;
			QPixmap pixmap(64, 64);
			pixmap.fill(color);
			focusColorButton->setIcon(pixmap);
		}
	});
	connect(focusEnabledCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
		for (QObject *child : focusIndicatorGroupBox->children()) {
			QWidget *widget = qobject_cast<QWidget *>(child);
			if (widget != nullptr && widget != focusEnabledCheckBox)
				widget->setEnabled(enabled);
		}
	});
	connect(frameColorSelectedButton, SIGNAL(released()), this, SLOT(selectWidgetFrameColorSelected()));

	connect(templatesButton, &QPushButton::clicked, this, &ConfigDialog::editTemplates);

    // connect(OpcodedirCheckBox, SIGNAL(toggled(bool)), this, SLOT(warnOpcodeDir(bool)));
    // connect(Opcodedir64CheckBox, SIGNAL(toggled(bool)), this, SLOT(warnOpcodeDir(bool)));
    // connect(Opcode6dir64CheckBox, SIGNAL(toggled(bool)), this, SLOT(uDir(bool)));

	connect(csoundExecutableToolButton,SIGNAL(clicked()),this, SLOT(browseCsoundExecutable()));

    connect(testAudioSetupButton, SIGNAL(released()), this, SLOT(testAudioSetup()));
    // connect(envirRecommendButton, SIGNAL(clicked()), this, SLOT(recommendEnvironmentSettings()));


    m_selectedOutputDeviceIndex = -1;

    // Geometry is only valid once the dialog has been laid out, so the tab
    // order is applied when it is shown (and again for each tab page).
    connect(editorTabWidget, &QTabWidget::currentChanged, this, [this](int) {
        if (m_tabOrderApplied)
            scheduleReadingOrderTabOrder();
    });
    // Restart the live input test when any of the audio parameters changes.
    auto restartInputTest = [this]() { scheduleInputTestRestart(); };
    connect(RtModuleComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, restartInputTest);
    connect(samplerateComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, restartInputTest);
    connect(channelsSetupMethod, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, restartInputTest);
    connect(ksmpsComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, restartInputTest);
    connect(RtInputLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(RtOutputLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(JackNameLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(numInputChannelsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, restartInputTest);
    connect(numChannelsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, restartInputTest);
    connect(ksmpsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, restartInputTest);
    connect(ksmpsOrchestraCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(limiterCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(limiterSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, restartInputTest);
    connect(BufferSizeLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(BufferSizeCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(HwBufferSizeLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(HwBufferSizeCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(RtOverrideCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(AdditionalFlagsLineEdit, &QLineEdit::textChanged, this, restartInputTest);
    connect(AdditionalFlagsCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(multicoreCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(numThreadsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, restartInputTest);
    connect(realtimeCheckBox, &QCheckBox::toggled, this, restartInputTest);
    connect(sampleAccurateCheckBox, &QCheckBox::toggled, this, restartInputTest);
    // Right-clicking any setting should offer its What's This? text.
    qApp->installEventFilter(this);
}

ConfigDialog::~ConfigDialog()
{
    stopInputTest();
    delete m_inputTest;
    m_inputTest = nullptr;
}

void ConfigDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (!m_tabOrderApplied) {
        m_tabOrderApplied = true;
        // Let the layout run before reading widget geometry.
        scheduleReadingOrderTabOrder();
    }
    m_inputTestEnabled = true;
    startInputTest();
}

void ConfigDialog::hideEvent(QHideEvent *event)
{
    m_inputTestEnabled = false;
    stopInputTest();
    QDialog::hideEvent(event);
}

void ConfigDialog::setupInputMeters()
{
    auto *container = new QWidget(this);
    container->setObjectName("inputLevelMeters"_L1);
    container->setToolTip(tr("Input level of the first two input channels (dB)"));
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    m_inputMeter1 = new LevelLedMeter(container);
    m_inputMeter2 = new LevelLedMeter(container);
    m_inputMeter1->setToolTip(tr("Input channel 1 level (dB)"));
    m_inputMeter2->setToolTip(tr("Input channel 2 level (dB)"));
    layout->addWidget(m_inputMeter1);
    layout->addWidget(m_inputMeter2);
    container->setFixedSize(120, 22);
    gridLayout_19->addWidget(container, 4, 6, 1, 1, Qt::AlignVCenter);
    m_outputTestButton = new QPushButton(tr("Test"), this);
    m_outputTestButton->setCheckable(true);
    m_outputTestButton->setFixedSize(120, 22);
    m_outputTestButton->setToolTip(
                tr("Play a 440 Hz sine tone at -12 dB on all output channels"));
    gridLayout_19->addWidget(m_outputTestButton, 5, 6, 1, 1, Qt::AlignVCenter);
    connect(m_outputTestButton, &QPushButton::toggled,
            this, &ConfigDialog::setOutputTestEnabled);
}

void ConfigDialog::scheduleInputTestRestart()
{
    if (!m_inputTestEnabled)
        return;
    // Release the audio device immediately. Waiting until the debounce expires
    // would start the new backend right after stopping the old one, which can
    // race with the old backend releasing the hardware (e.g. PipeWire -> ALSA).
    if (m_inputTestTimer != nullptr)
        m_inputTestTimer->stop();
    if (m_inputTest != nullptr)
        m_inputTest->stop();
    if (m_inputMeter1 != nullptr)
        m_inputMeter1->setLevelDb(-120.0);
    if (m_inputMeter2 != nullptr)
        m_inputMeter2->setLevelDb(-120.0);
    if (m_inputTestRestartTimer != nullptr)
        m_inputTestRestartTimer->start();
}

void ConfigDialog::startInputTest()
{
    if (m_inputTestTimer != nullptr)
        m_inputTestTimer->stop();
    if (m_inputTestRestartTimer != nullptr)
        m_inputTestRestartTimer->stop();
    if (m_inputTest != nullptr)
        m_inputTest->stop();
    if (m_inputMeter1 != nullptr)
        m_inputMeter1->setLevelDb(-120.0);
    if (m_inputMeter2 != nullptr)
        m_inputMeter2->setLevelDb(-120.0);

    if (!m_inputTestEnabled)
        return;

    CsoundOptions options(static_cast<const CsoundOptions &>(*m_options));
    applyAudioOptions(options);
    QString error;
    if (!m_inputTest->start(options, &error)) {
        if (!error.isEmpty())
            qDebug() << "Audio input test could not start:" << error;
        return;
    }
    if (m_outputTestButton != nullptr && m_outputTestButton->isChecked())
        m_inputTest->setOutputTest(true);
    if (m_inputTestTimer != nullptr)
        m_inputTestTimer->start();
}

void ConfigDialog::stopInputTest()
{
    if (m_inputTestRestartTimer != nullptr)
        m_inputTestRestartTimer->stop();
    if (m_inputTestTimer != nullptr)
        m_inputTestTimer->stop();
    if (m_inputTest != nullptr)
        m_inputTest->stop();
    if (m_inputMeter1 != nullptr)
        m_inputMeter1->setLevelDb(-120.0);
    if (m_inputMeter2 != nullptr)
        m_inputMeter2->setLevelDb(-120.0);
}

void ConfigDialog::updateInputMeters()
{
    if (m_inputTest == nullptr || !m_inputTest->isRunning()) {
        if (m_inputMeter1 != nullptr)
            m_inputMeter1->setLevelDb(-120.0);
        if (m_inputMeter2 != nullptr)
            m_inputMeter2->setLevelDb(-120.0);
        return;
    }
    double channel1 = -120.0;
    double channel2 = -120.0;
    m_inputTest->readLevels(&channel1, &channel2);
    if (m_inputMeter1 != nullptr)
        m_inputMeter1->setLevelDb(channel1);
    if (m_inputMeter2 != nullptr)
        m_inputMeter2->setLevelDb(channel2);
}

void ConfigDialog::setOutputTestEnabled(bool enabled)
{
    if (m_inputTest != nullptr)
        m_inputTest->setOutputTest(enabled);
}

void ConfigDialog::scheduleReadingOrderTabOrder()
{
    if (m_tabOrderUpdatePending)
        return;
    m_tabOrderUpdatePending = true;
    QTimer::singleShot(0, this, [this]() {
        m_tabOrderUpdatePending = false;
        applyReadingOrderTabOrder();
    });
}

void ConfigDialog::applyReadingOrderTabOrder()
{
    if (QWidget *page = editorTabWidget->currentWidget()) {
        setReadingOrderTabOrder(page,
                                {helpButton, okButton, applyButton, cancelButton});
    }
}

bool ConfigDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide) {
        QWidget *widget = qobject_cast<QWidget *>(watched);
        if (widget != nullptr && !widget->isWindow() && m_tabOrderApplied
                && isAncestorOf(widget)) {
            // Controls that appear or disappear change the tab chain.
            scheduleReadingOrderTabOrder();
        }
        return QDialog::eventFilter(watched, event);
    }

    if (event->type() != QEvent::ContextMenu)
        return QDialog::eventFilter(watched, event);

    QWidget *widget = qobject_cast<QWidget *>(watched);
    if (widget == nullptr || (widget != this && !isAncestorOf(widget)))
        return QDialog::eventFilter(watched, event);

    // Spin boxes and editable combo boxes receive the event on their internal
    // line edit; their help text is stored on the parent widget.
    QWidget *target = widget;
    if (QWidget *parent = widget->parentWidget()) {
        if (qobject_cast<QAbstractSpinBox *>(parent)
                || qobject_cast<QComboBox *>(parent)) {
            target = parent;
        }
    }
    const QString whatsThis = target->whatsThis();
    if (whatsThis.isEmpty())
        return QDialog::eventFilter(watched, event);

    auto *contextEvent = static_cast<QContextMenuEvent *>(event);
    QMenu *menu = nullptr;
    if (auto *lineEdit = qobject_cast<QLineEdit *>(widget))
        menu = lineEdit->createStandardContextMenu();
    else if (auto *textEdit = qobject_cast<QTextEdit *>(widget))
        menu = textEdit->createStandardContextMenu();
    else if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(widget))
        menu = plainTextEdit->createStandardContextMenu();
    else
        menu = new QMenu(this);

    QAction *whatsThisAction = menu->addAction(tr("What's this?"));
    QAction *chosen = menu->exec(contextEvent->globalPos());
    const bool showHelp = (chosen == whatsThisAction);
    delete menu;

    if (showHelp) {
        showWhatsThisLater(contextEvent->globalPos(), whatsThis, target);
    }
    return true;
}

void ConfigDialog::populateEditorThemes()
{
    const QString wanted = editorThemeComboBox->currentData().toString().isEmpty()
            ? m_options->editorTheme
            : editorThemeComboBox->currentData().toString();

    editorThemeComboBox->clear();
    editorThemeComboBox->addItem(tr("auto"), "auto");
    for (const QString &name : EditorThemes::builtInNames())
        editorThemeComboBox->addItem(name, name);
    for (const QString &name : EditorThemes::jsonThemeNames())
        editorThemeComboBox->addItem(name, name);

    int index = editorThemeComboBox->findData(wanted);
    if (index < 0)
        index = editorThemeComboBox->findData(m_options->editorTheme);
    editorThemeComboBox->setCurrentIndex(index < 0 ? 0 : index);
    duplicateThemeButton->setEnabled(
                editorThemeComboBox->currentData().toString() != "auto");
}

void ConfigDialog::duplicateEditorTheme()
{
    const QString name = editorThemeComboBox->currentData().toString();
    if (name.isEmpty() || name == "auto"_L1)
        return;

    QString error;
    const QString newName = EditorThemes::duplicateTheme(name, &error);
    if (newName.isEmpty()) {
        QMessageBox::warning(this, tr("Duplicate theme"),
                             error.isEmpty()
                             ? tr("Could not duplicate the theme.")
                             : error);
        return;
    }

    populateEditorThemes();
    const int index = editorThemeComboBox->findData(newName);
    if (index >= 0)
        editorThemeComboBox->setCurrentIndex(index);

    const QString dirPath = EditorThemes::userThemeDir();
    QMessageBox box(this);
    box.setIcon(QMessageBox::Information);
    box.setWindowTitle(tr("Theme duplicated"));
    box.setText(tr("A copy of the theme \"%1\" was created as \"%2\" in:\n%3")
                .arg(name, newName, QDir::toNativeSeparators(dirPath)));
    box.setInformativeText(tr("You can edit the JSON file in that folder."));
    QPushButton *openButton = box.addButton(tr("Open Theme Folder"),
                                            QMessageBox::ActionRole);
    QPushButton *okButton = box.addButton(QMessageBox::Ok);
    // Esc dismisses the dialog without opening the folder, just like Ok.
    box.setEscapeButton(okButton);
    box.exec();
    if (box.clickedButton() == openButton)
        openThemesFolder();
}

void ConfigDialog::openThemesFolder()
{
    const QString dirPath = EditorThemes::userThemeDir();
    QDir().mkpath(dirPath);
    QString error;
    if (!ExternalLauncher::openFolder(dirPath, &error,
                                      u"themes-folder"_s)) {
        QMessageBox::warning(this, tr("Open Themes Folder"),
                             error.isEmpty()
                             ? tr("Could not open the themes folder:\n%1").arg(dirPath)
                             : error);
    }
}

void ConfigDialog::onRtModuleComboBoxChanged(int index) {
    Q_UNUSED(index);
    // Todo: remember the settings for each backend in a hash table, and set it to the last
    // known value when changed back. Otherwise set it to the default adc/dac
    const QString module = RtModuleComboBox->currentData().toString();
    if(module == "null") {
        RtInputLineEdit->setText("");
        RtOutputLineEdit->setText("");
    } else if (module == "jack") {
        RtInputLineEdit->setText("adc");
        RtOutputLineEdit->setText("dac");
    } else if ((module == "pa_cb" || module == "pa_bl") && QSysInfo::productType()=="osx" ) { // on newer Mac's the internal microphone has 1 channel and that causes problems for portaudio. Disable input by default
			qDebug() << "Set audio input to none for portaudio on MacOS";
			RtInputLineEdit->setText("");
			RtOutputLineEdit->setText("dac");
	} else {
        RtInputLineEdit->setText("adc");
        RtOutputLineEdit->setText("dac");
    }
    selectDefaultAudioDeviceIfNeeded(false);
    selectDefaultAudioDeviceIfNeeded(true);
    resetChannelsMethodForBackend();
    updateSamplerateComboBox();
    updateAudioDeviceControls();
    updateChannelControls();
    updateKsmpsControls();
}

void ConfigDialog::updateSamplerateComboBox()
{
    const QString module = RtModuleComboBox->currentData().toString();
    const QSignalBlocker blocker(samplerateComboBox);
    samplerateComboBox->clear();

    if (m_configlists->isFixedSamplerateBackend(module)) {
        int sampleRate = -1;
        if (ConfigLists::isPerDeviceSamplerateBackend(module)) {
            const QString device = m_configlists->audioDeviceIdForDisplay(
                        module, true, RtOutputLineEdit->text());
            if (!device.isEmpty())
                sampleRate = m_configlists->deviceSamplerate(module, device, true);
        }
        if (sampleRate <= 0)
            sampleRate = m_configlists->backendSamplerate(module);
        if (sampleRate > 0)
            samplerateComboBox->addItem(QString::number(sampleRate), sampleRate);
        else
            samplerateComboBox->addItem(tr("Fixed by system"), 0);
        samplerateComboBox->setCurrentIndex(0);
        samplerateComboBox->setEnabled(false);
        // Show fixed rates as a non-editable value, visually distinct from the
        // surrounding static text.
        QFont fixedFont = samplerateValueLineEdit->font();
        fixedFont.setBold(true);
        samplerateValueLineEdit->setFont(fixedFont);
        samplerateValueLineEdit->setText(samplerateComboBox->itemText(0));
        samplerateValueLineEdit->setToolTip(samplerateComboBox->toolTip());
        samplerateValueLineEdit->setMinimumHeight(samplerateComboBox->sizeHint().height());
        samplerateComboBox->hide();
        samplerateValueLineEdit->show();
    } else {
        const bool isAlsa = module == "alsa"_L1;
        const bool isPortAudio = module == "pa_cb"_L1
                || module == "pa_bl"_L1
                || module == "portaudio"_L1;
        QList<int> rates = {44100, 48000, 88200, 96000};
        int nativeRate = -1;
        if ((isAlsa || isPortAudio) && m_configlists->isPipeWireRunning()) {
            nativeRate = m_configlists->pipeWireSamplerate();
            if (nativeRate > 0 && !rates.contains(nativeRate)) {
                rates.append(nativeRate);
                std::sort(rates.begin(), rates.end());
            }
        }
        if (!isAlsa)
            samplerateComboBox->addItem(tr("Orchestra"), 0);
        for (int sampleRate : rates) {
            const QString text = sampleRate == nativeRate
                    ? tr("%1 (native)").arg(sampleRate)
                    : QString::number(sampleRate);
            samplerateComboBox->addItem(text, sampleRate);
        }
        int index = -1;
        if (isAlsa) {
            int preferred = m_options->samplerate;
            if (preferred <= 0)
                preferred = nativeRate;
            if (preferred > 0)
                index = samplerateComboBox->findData(preferred);
            if (index < 0 && nativeRate > 0)
                index = samplerateComboBox->findData(nativeRate);
            if (index < 0)
                index = 0;
        } else {
            index = samplerateComboBox->findData(m_options->samplerate);
            if (index < 0)
                index = 0;
        }
        samplerateComboBox->setCurrentIndex(index);
        samplerateComboBox->setEnabled(true);
        samplerateValueLineEdit->hide();
        samplerateComboBox->show();
    }
}

int ConfigDialog::currentTab()
{
	return editorTabWidget->currentIndex();
}

void ConfigDialog::warnOpcodeDir(bool on)
{
	if (on) {
		QMessageBox::warning(this, "CsoundQt",
							 tr("Please note that OPCODEDIR and OPCODEDIR64 will overwrite current settings so you will need to restart CsoundQt to return to default.")
							 );
	}
}

void ConfigDialog::setCurrentTab(int index)
{
	if (index >= 0 && index < editorTabWidget->count()) {
		editorTabWidget->setCurrentIndex(index);
	}
}

bool ConfigDialog::shortcutsModified() const
{
	return m_shortcutsWidget != nullptr && m_shortcutsWidget->needsSave();
}

void ConfigDialog::accept()
{
	apply();
	QDialog::accept();
}

void ConfigDialog::applyAudioOptions(CsoundOptions &options)
{
    options.bufferSize = BufferSizeLineEdit->text().toInt();
    options.bufferSizeActive = BufferSizeCheckBox->isChecked();
    options.HwBufferSize = HwBufferSizeLineEdit->text().toInt();
    options.HwBufferSizeActive = HwBufferSizeCheckBox->isChecked();
    options.realtimeFlag = realtimeCheckBox->isChecked();
    options.useLimiter = limiterCheckBox->isEnabled() && limiterCheckBox->isChecked();
    options.limitValue = limiterSpinBox->value();
    options.multicore = multicoreCheckBox->isChecked();
    options.numThreads = numThreadsSpinBox->value();
    options.additionalFlags = AdditionalFlagsLineEdit->text();
    options.additionalFlagsActive = AdditionalFlagsCheckBox->isChecked();
    options.messageVersion = messageVersionCheckBox->isChecked();
    options.messageInfo = messageInfoCheckBox->isChecked();
    options.messageEvents = messageEventsCheckBox->isChecked();
    options.messageBenchmarks = messageBenchmarksCheckBox->isChecked();
    options.rtOverrideOptions = RtOverrideCheckBox->isChecked();
    options.rtAudioModule = RtModuleComboBox->itemData(
                RtModuleComboBox->currentIndex()).toString();
    options.rtInputDevice = m_configlists->audioDeviceIdForDisplay(
                options.rtAudioModule, false, RtInputLineEdit->text());
    options.rtOutputDevice = m_configlists->audioDeviceIdForDisplay(
                options.rtAudioModule, true, RtOutputLineEdit->text());
    options.rtJackName = JackNameLineEdit->text();
    options.samplerate = samplerateComboBox->currentData().toInt();
    options.channelsSetupMethod = static_cast<ChannelsSetupMethod>(
                channelsSetupMethod->currentData().toInt());
    const int selectedOutputChannels = selectedDeviceChannels(true);
    const int selectedInputChannels = selectedDeviceChannels(false);
    options.deviceNumChannels = selectedOutputChannels >= 0 ? selectedOutputChannels : 2;
    options.deviceNumInputChannels = selectedInputChannels >= 0 ? selectedInputChannels : 2;
    if (options.channelsSetupMethod == ChannelsSetupMethod::Override) {
        m_overrideOutputChannels = numChannelsSpinBox->value();
        m_overrideInputChannels = numInputChannelsSpinBox->value();
        options.numChannels = m_overrideOutputChannels;
        options.numInputChannels = m_overrideInputChannels;
    }
    if (ConfigLists::isFixedKsmpsModule(options.rtAudioModule)) {
        options.ksmps = ksmpsComboBox->currentData().toInt();
        options.ksmpsUseOrchestra = false;
    } else if (ConfigLists::isSelectableKsmpsModule(options.rtAudioModule)) {
        options.ksmps = ksmpsSpinBox->value();
        options.ksmpsUseOrchestra = ksmpsOrchestraCheckBox->isChecked();
    }
    options.sampleAccurateFlag = sampleAccurateCheckBox->isChecked();
}

void ConfigDialog::apply()
{
	m_options->font = fontComboBox->currentText();
	m_options->fontPointSize = qBound(MIN_EDITOR_FONT_POINT_SIZE,
	                                  fontSizeSpinBox->value(),
	                                  MAX_EDITOR_FONT_POINT_SIZE);
	m_options->codePadFontPointSize = qBound(MIN_EDITOR_FONT_POINT_SIZE,
	                                         codePadFontSizeSpinBox->value(),
	                                         MAX_EDITOR_FONT_POINT_SIZE);
	m_options->inspectorFontPointSize = inspectorFontSizeSpinBox->value();
	m_options->showLineNumberArea = lineNumbersCheckBox->isChecked();
	m_options->autoCloseBlocks = autoCloseBlocksCheckBox->isChecked();
	m_options->codeFoldingEnabled = foldingCheckBox->isChecked();
	m_options->lineNumberContrast = lineNumberContrastSpinBox->value();
	m_options->consoleFont = consoleFontComboBox->currentText();
	m_options->consoleFontPointSize = consoleFontSizeSpinBox->value();
	m_options->tabUseSpaces = tabUseSpacesCheckBox->isChecked();
	m_options->tabSpaces = tabSizeSpinBox->value();
	m_options->editorPadding = editorPaddingSpinBox->value();

    // deal with localized themes:
    m_options->themeMode = themeComboBox->currentData().toString();    // to allow to be translated
    m_options->editorTheme = editorThemeComboBox->currentData().toString();
    m_options->widgetStyle = widgetStyleComboBox->currentData().toString();
    m_options->flatScrollBars = flatScrollBarsCheckBox->isChecked();
    m_options->tabFontSizeOffset = tabFontSizeSpinBox->value();

	m_options->saveChanges = saveChangesCheckBox->isChecked();
	m_options->widgetsIndependent = widgetsIndependentCheckBox->isChecked();
	m_options->channelHighlightMode =
			channelHighlightModeFromIndex(channelHighlightModeComboBox->currentIndex());
	m_options->channelReferenceHighlightMode =
			channelReferenceHighlightModeFromIndex(
				channelReferenceHighlightModeComboBox->currentIndex());
	m_options->rememberFile = rememberFileCheckBox->isChecked();
	m_options->iconText = iconTextCheckBox->isChecked();
	m_options->showToolbar = toolbarCheckBox->isChecked();
    m_options->lockToolbar = lockToolbarCheckBox->isChecked();
    m_options->toolbarIconSize = toolbarIconSizeSpinBox->value();
	m_options->wrapLines = wrapLinesCheckBox->isChecked();
	m_options->autoComplete = autoCompleteCheckBox->isChecked();
	m_options->quickHelpOnHover = quickHelpOnHoverCheckBox->isChecked();
	// Keep the delay on the spin box grid even when a value was typed in.
	m_options->quickHelpHoverDelay =
			(quickHelpOnHoverDelaySpinBox->value() / 10) * 10;
	m_options->showVariableOccurrences = showVariableOccurrencesCheckBox->isChecked();
    m_options->autoCompleteDelay = autoCompleteDelaySpinBox->value();
    m_options->autocompleteMenuWidth = autocompleteMenuWidthSpinBox->value();
    m_options->autocompleteMenuMaxLines = autocompleteMenuMaxLinesSpinBox->value();
	m_options->midiCcToCurrentPageOnly = midiCcToCurrentPageOnlyCheckBox->isChecked();
	m_options->antialiasScopes = antialiasScopesCheckBox->isChecked();
	m_options->invertVerticalScroll = invertVerticalScrollCheckBox->isChecked();
	m_options->widgetFocusEnabled = focusEnabledCheckBox->isChecked();
	m_options->widgetFocusSize = focusSizeSpinBox->value();
	m_options->widgetFocusLineWidth = focusLineWidthSpinBox->value();
	m_options->widgetFocusOffset = focusOffsetSpinBox->value();
	m_options->widgetFocusOpacity = focusOpacitySpinBox->value();
	if (!m_options->widgetFocusColor.isValid())
		m_options->widgetFocusColor = QColor(u"#f57c00"_s);
	m_options->showWidgetsOnRun = showWidgetsOnRunCheckBox->isChecked();
	m_options->nameOverlayOpacity = nameOverlayOpacitySpinBox->value();
	m_options->nameOverlayCrisp = nameOverlayCrispCheckBox->isChecked();
	Qt::KeyboardModifiers peekModifiers;
	if (namePeekCtrlCheckBox->isChecked())
		peekModifiers |= Qt::ControlModifier;
	if (namePeekAltCheckBox->isChecked())
		peekModifiers |= Qt::AltModifier;
	if (namePeekShiftCheckBox->isChecked())
		peekModifiers |= Qt::ShiftModifier;
	if (namePeekMetaCheckBox->isChecked())
		peekModifiers |= Qt::MetaModifier;
	m_options->namePeekModifiers = peekModifiers;
	m_options->widgetTooltips = static_cast<WidgetTooltipMode>(tooltipsComboBox->currentIndex());
	m_options->defaultWidgetFont = defaultFontComboBox->currentText();
	m_options->flatStyleNewWidgets = flatStyleNewWidgetsCheckBox->isChecked();
	m_options->widgetScale = widgetScaleSpinBox->value() / 100.0;
	m_options->editModeWhilePlaying = editModeWhilePlayingCheckBox->isChecked();
	m_options->zoomWhilePlaying = zoomWhilePlayingCheckBox->isChecked();
	m_options->openProperties = openPropertiesCheckBox->isChecked();
    m_options->graphUpdateRate = graphUpdateRateSpinBox->value();
	m_options->debugPort = debugPortSpinBox->value();
    m_options->tabShowCloseButton = tabCloseButtonCheckBox->isChecked();
    m_options->tooltipWakeUpDelay = tooltipDelaySpinBox->value();
	//  m_options->thread = threadCheckBox->isChecked();
	m_options->keyRepeat = keyRepeatCheckBox->isChecked();
    m_options->hideDockedPanelTitles = hideDockedPanelTitlesCheckBox->isChecked();
	m_options->consoleBufferSize = consoleBufferComboBox->itemText(consoleBufferComboBox->currentIndex()).toInt();
	const bool internalMidi = internalMidiCheckBox->isChecked();
	m_options->useCsoundMidi = !internalMidi;
	m_options->rtMidiModule = RtMidiModuleComboBox->currentData().toString();
	if (internalMidi) {
		m_options->midiInterface = midiInterfaceComboBox->currentData().toInt();
		m_options->midiInterfaceName = midiInterfaceComboBox->currentText();
		m_options->midiOutInterface = midiOutInterfaceComboBox->currentData().toInt();
		m_options->midiOutInterfaceName = midiOutInterfaceComboBox->currentText();
	} else {
		m_options->rtMidiInputDevice = midiInterfaceComboBox->currentData().toString();
		m_options->rtMidiOutputDevice = midiOutInterfaceComboBox->currentData().toString();
	}
	if (m_options->consoleBufferSize < 0)
		m_options->consoleBufferSize = 0;
	applyAudioOptions(*m_options);

	m_options->simultaneousRun = simultaneousCheckBox->isChecked();
	m_options->quitOnLastTabClosed = quitOnLastTabClosedCheckBox->isChecked();
	m_options->includeActiveFileInTitle = includeActiveFileInTitleCheckBox->isChecked();
	m_options->focusToggledPanel = focusToggledPanelCheckBox->isChecked();
	m_options->focusHelpPanelAfterHelpAction =
			focusHelpPanelAfterHelpActionCheckBox->isChecked();

	m_options->sampleFormat = sampleFormatComboBox->currentIndex();

	m_options->csdocdir = CsdocdirLineEdit->text();
    m_options->opcode7dir64Active = Opcode7dir64CheckBox->isChecked();
    m_options->opcode7dir64 = Opcode7dir64LineEdit->text();
	m_options->sadirActive = SadirCheckBox->isChecked();
	m_options->sadir = SadirLineEdit->text();
	m_options->ssdirActive = SsdirCheckBox->isChecked();
	m_options->ssdir = SsdirLineEdit->text();
	m_options->incdirActive = IncdirCheckBox->isChecked();
	m_options->incdir = IncdirLineEdit->text();
	//  m_options->defaultCsdActive = defaultCsdCheckBox->isChecked();
	//  m_options->defaultCsd = defaultCsdLineEdit->text();
    m_options->examplePath = examplePathlineEdit->text();
	m_options->csoundExecutable = csoundExecutableLineEdit->text();
	m_options->renderFolder = RenderFolderLineEdit->text();
	m_options->logDebug = logDebugCheckBox->isChecked();

	m_options->terminal = TerminalLineEdit->text();
	m_options->browser = browserLineEdit->text();
	m_options->waveplayer = WavePlayerLineEdit->text();
	m_options->language = languageComboBox->currentIndex();

	m_options->csdTemplate = m_csdTemplate;


	//  emit(changeFont());
}

void ConfigDialog::browseRenderFolder()
{
	browseDir(m_options->renderFolder);
	RenderFolderLineEdit->setText(m_options->renderFolder);
}

void ConfigDialog::browseCsdocdir()
{
	browseDir(m_options->csdocdir);
	CsdocdirLineEdit->setText(m_options->csdocdir);
}


void ConfigDialog::browseOpcode7dir64()
{
	browseDir(m_options->opcode7dir64);
    Opcode7dir64LineEdit->setText(m_options->opcode7dir64);
}

void ConfigDialog::browseSadir()
{
	browseDir(m_options->sadir);
	SadirLineEdit->setText(m_options->sadir);
}

void ConfigDialog::browseSsdir()
{
	browseDir(m_options->ssdir);
	SsdirLineEdit->setText(m_options->ssdir);
}

void ConfigDialog::browseIncdir()
{
	browseDir(m_options->incdir);
	IncdirLineEdit->setText(m_options->incdir);
}

void ConfigDialog::browseCsoundExecutable()
{
	browseFile(m_options->csoundExecutable);
	csoundExecutableLineEdit->setText(m_options->csoundExecutable);
}

//void ConfigDialog::browseDefaultCsd()
//{
//  browseFile(m_options->defaultCsd);
//  if (!m_options->defaultCsd.endsWith(".csd")) {
//    QMessageBox::warning(this, tr("CsoundQt"),
//                         tr("Only files with extension .csd are accepted"));
//    return;
//  }
//  defaultCsdLineEdit->setText(m_options->defaultCsd);
//}

void ConfigDialog::browseExamplePath()
{
    browseDir(m_options->examplePath);
    examplePathlineEdit->setText(m_options->examplePath);
}

void ConfigDialog::browseTerminal()
{
	browseFile(m_options->terminal);
	TerminalLineEdit->setText(m_options->terminal);
}

void ConfigDialog::browseBrowser()
{
	browseFile(m_options->browser);
	browserLineEdit->setText(m_options->browser);
}

void ConfigDialog::browseWavePlayer()
{
	browseFile(m_options->waveplayer);
	WavePlayerLineEdit->setText(m_options->waveplayer);
}

void ConfigDialog::openDebugLog()
{
	const QString path = DebugLog::filePath();
	if (!QFile::exists(path)) {
		QMessageBox::information(this, tr("CsoundQt"),
								 tr("No log file exists yet.\n\n"
									"The log file is created when \"Log debug info\" "
									"is enabled:\n%1").arg(path));
		return;
	}
	if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
		QMessageBox::warning(this, tr("CsoundQt"),
							 tr("Could not open the log file:\n%1").arg(path));
	}
}

void ConfigDialog::updateLogPathLabel()
{
	const bool enabled = logDebugCheckBox->isChecked();
	logPathLabel->setVisible(enabled);
	logPathLabel->setText(enabled ? DebugLog::filePath() : QString());
	logPathLabel->setToolTip(enabled ? DebugLog::filePath() : QString());
}

QList<AudioDeviceInfo> ConfigDialog::cachedAudioDeviceGroups(bool isOutput)
{
	const QString module = RtModuleComboBox->currentData().toString();
	const QString inKey = module + u"|in"_s;
	const QString outKey = module + u"|out"_s;
	if (!m_audioDeviceCache.contains(inKey)
	        || !m_audioDeviceCache.contains(outKey)) {
		const QPair<QList<AudioDeviceInfo>, QList<AudioDeviceInfo>> both =
		        m_configlists->audioDeviceGroups(module);
		m_audioDeviceCache.insert(inKey, both.first);
		m_audioDeviceCache.insert(outKey, both.second);
	}
	return m_audioDeviceCache.value(isOutput ? outKey : inKey);
}

void ConfigDialog::selectAudioInput()
{
    const QString module = RtModuleComboBox->currentData().toString();
    QVector<QStringPair> entries;

    const QList<AudioDeviceInfo> devices = cachedAudioDeviceGroups(false);
    for (const AudioDeviceInfo &device : devices) {
        QStringList details;
        if (module != "jack"_L1 && !device.id.isEmpty())
            details.append(device.id);
        if (device.channels > 0)
            details.append(tr("%1 ch").arg(device.channels));
        QString text = device.name;
        if (!details.isEmpty())
            text += u"  ("_s + details.join(u", "_s)
                    + ')'_L1;
        entries.append(QStringPair(text, device.id));
    }

    if (module == "jack"_L1) {
        entries.prepend(QStringPair("Do Not Autoconnect", "adc:null"));
        if (m_configlists->isPipeWireRunning())
            entries.prepend(QStringPair("All Hardware Inputs", "adc:.*:capture_.*"));
        else
            entries.prepend(QStringPair("System Inputs", "adc:system:capture_"));
    }
    entries.prepend(QStringPair("Disabled", ""));

    QMenu menu(audioInputToolButton);
    QVector<QAction*> actions;
    const QString currentText = RtInputLineEdit->text();
    QString currentSelection;
    for (const AudioDeviceInfo &device : devices) {
        if (device.name == currentText) {
            currentSelection = device.id;
            break;
        }
    }
    if (currentSelection.isEmpty())
        currentSelection = currentText;
    for (const QStringPair &entry : entries) {
        QString option = entry.first;
        if (currentSelection == entry.second)
            option.prepend("> ");
        actions.append(menu.addAction(option));
    }

    const QPoint pos = audioInputToolButton->mapToGlobal(
                QPoint(0, audioInputToolButton->height()));
    const int index = actions.indexOf(menu.exec(pos));
    if (index >= 0) {
        const QString id = entries[index].second;
        QString display = id;
        for (const AudioDeviceInfo &device : devices) {
            if (device.id == id) {
                display = device.name;
                break;
            }
        }
        RtInputLineEdit->setText(display);
        updateChannelControls();
    }
}

void ConfigDialog::selectAudioOutput()
{
    const QString module = RtModuleComboBox->currentData().toString();
    QVector<QStringPair> entries;

    const QList<AudioDeviceInfo> devices = cachedAudioDeviceGroups(true);
    for (const AudioDeviceInfo &device : devices) {
        QStringList details;
        if (module != "jack"_L1 && !device.id.isEmpty())
            details.append(device.id);
        if (device.channels > 0)
            details.append(tr("%1 ch").arg(device.channels));
        QString text = device.name;
        if (!details.isEmpty())
            text += u"  ("_s + details.join(u", "_s)
                    + ')'_L1;
        entries.append(QStringPair(text, device.id));
    }

    if (module == "jack"_L1) {
        entries.prepend(QStringPair("Do Not Autoconnect", "dac:null"));
        if (m_configlists->isPipeWireRunning())
            entries.prepend(QStringPair("All Hardware Outputs", "dac:.*:playback_.*"));
        else
            entries.prepend(QStringPair("System Outputs", "dac:system:playback_"));
    }
    entries.append(QStringPair("Disabled", ""));

    QMenu menu(this);
    QVector<QAction*> actions;
    const QString currentText = RtOutputLineEdit->text();
    QString currentSelection;
    for (const AudioDeviceInfo &device : devices) {
        if (device.name == currentText) {
            currentSelection = device.id;
            break;
        }
    }
    if (currentSelection.isEmpty())
        currentSelection = currentText;
    for (const QStringPair &entry : entries) {
        QString option = entry.first;
        if (currentSelection == entry.second)
            option.prepend("> ");
        actions.append(menu.addAction(option));
    }

    const QPoint pos = audioOutputToolButton->mapToGlobal(
                QPoint(0, audioOutputToolButton->height()));
    const int index = actions.indexOf(menu.exec(pos));
    if (index >= 0) {
        const QString id = entries[index].second;
        QString display = id;
        for (const AudioDeviceInfo &device : devices) {
            if (device.id == id) {
                display = device.name;
                break;
            }
        }
        RtOutputLineEdit->setText(display);
        updateSamplerateComboBox();
        updateChannelControls();
    }
}

void ConfigDialog::browseFile(QString &destination)
{
    QString file =  QFileDialog::getOpenFileName(this,tr("Select File"),destination);
	if (file!="")
		destination = file;
}

void ConfigDialog::browseSaveFile(QString &destination)
{
    QString file =  QFileDialog::getSaveFileName(this,tr("Select File"),destination);
	if (file!="")
		destination = file;
}

void ConfigDialog::browseDir(QString &destination)
{
    QString dir =  QFileDialog::getExistingDirectory(this,tr("Select Directory"),destination);
	if (dir!="")
		destination = dir;
}


void ConfigDialog::selectTextColor()
{
	QColor color = QColorDialog::getColor(m_options->consoleFontColor, this);
	if (color.isValid()) {
		m_options->consoleFontColor = color;
		QPixmap pixmap (64,64);
		pixmap.fill(m_options->consoleFontColor);
		consoleFontColorPushButton->setIcon(pixmap);
		QPalette palette(m_options->consoleFontColor);
		consoleFontColorPushButton->setPalette(palette);
	}
}

void ConfigDialog::selectBgColor()
{
	QColor color = QColorDialog::getColor(m_options->consoleBgColor, this);
	if (color.isValid()) {
		m_options->consoleBgColor = color;
		QPixmap pixmap (64,64);
		pixmap.fill(m_options->consoleBgColor);
		consoleBgColorPushButton->setIcon(pixmap);
		QPalette palette(m_options->consoleBgColor);
		consoleBgColorPushButton->setPalette(palette);
	}
}


void ConfigDialog::selectEditorBgColor()
{
	QColor color = QColorDialog::getColor(m_options->editorBgColor, this);
	if (color.isValid()) {
		m_options->editorBgColor = color;
		QPixmap pixmap (64,64);
		pixmap.fill(m_options->editorBgColor);
        // editorBgColorButton->setIcon(pixmap);
		QPalette palette(m_options->editorBgColor);
        // editorBgColorButton->setPalette(palette);
	}
}


void ConfigDialog::selectWidgetFrameColorUnselected()
{
	// Opacity is part of the colour (ShowAlphaChannel).
	QColor color = QColorDialog::getColor(m_options->widgetFrameColorUnselected, this,
	                                      tr("Widget frame colour (unselected)"),
	                                      QColorDialog::ShowAlphaChannel);
	if (color.isValid()) {
		m_options->widgetFrameColorUnselected = color;
		QPixmap pixmap(64, 64);
		pixmap.fill(color);
		frameColorUnselectedButton->setIcon(pixmap);
	}
}

void ConfigDialog::selectWidgetFrameColorSelected()
{
	QColor color = QColorDialog::getColor(m_options->widgetFrameColorSelected, this,
	                                      tr("Widget frame colour (selected)"));
	if (color.isValid()) {
		m_options->widgetFrameColorSelected = color;
		QPixmap pixmap(64, 64);
		pixmap.fill(color);
		frameColorSelectedButton->setIcon(pixmap);
	}
}

TemplateDialog::TemplateDialog(const QString &text, QWidget *parent)
	: QDialog(parent)
{
	setWindowTitle(tr("Csd Template"));
	resize(640, 480);

	auto *layout = new QVBoxLayout(this);
	auto *group = new QGroupBox(tr("csd Template"), this);
	auto *groupLayout = new QVBoxLayout(group);
	m_edit = new QPlainTextEdit(group);
	m_edit->setPlainText(text);
	groupLayout->addWidget(m_edit);

	auto *buttonLayout = new QHBoxLayout;
	buttonLayout->addStretch();
	auto *clearButton = new QPushButton(tr("Clear"), group);
	auto *defaultButton = new QPushButton(tr("Default"), group);
	buttonLayout->addWidget(clearButton);
	buttonLayout->addWidget(defaultButton);
	groupLayout->addLayout(buttonLayout);
	layout->addWidget(group);

	auto *buttonBox = new QDialogButtonBox(
				QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	layout->addWidget(buttonBox);

	connect(clearButton, &QPushButton::clicked, m_edit, &QPlainTextEdit::clear);
	connect(defaultButton, &QPushButton::clicked, this, [this]() {
		m_edit->setPlainText(QString(CSQT_DEFAULT_TEMPLATE));
	});
}

QString TemplateDialog::text() const
{
	return m_edit != nullptr ? m_edit->toPlainText() : QString();
}

void ConfigDialog::editTemplates()
{
	TemplateDialog dialog(m_csdTemplate, this);
	if (dialog.exec() == QDialog::Accepted)
		m_csdTemplate = dialog.text();
}

int ConfigDialog::selectedDeviceChannels(bool isOutput)
{
	const QString module = RtModuleComboBox->currentData().toString();
	if (module == "null"_L1)
		return -1;
	const QList<AudioDeviceInfo> devices = cachedAudioDeviceGroups(isOutput);
	const QString text = isOutput ? RtOutputLineEdit->text() : RtInputLineEdit->text();
	QString id = text;
	for (const AudioDeviceInfo &device : devices) {
		if (device.name == text || device.id == text) {
			id = device.id;
			break;
		}
	}
	return m_configlists->audioDeviceChannels(module, id, isOutput, &devices);
}

void ConfigDialog::selectDefaultAudioDeviceIfNeeded(bool isOutput)
{
	const QString module = RtModuleComboBox->currentData().toString();
	QLineEdit *edit = isOutput ? RtOutputLineEdit : RtInputLineEdit;
	if (module == "null"_L1) {
		edit->clear();
		return;
	}
	const QString text = edit->text();
	if (text.isEmpty())
		return; // explicit No Input / No Output
	if (text.contains('*'_L1))
		return; // expert regex
	// ALSA's "adc"/"dac" tokens use the system default PCM. This is generally
	// the right choice (and keeps working under PipeWire/PulseAudio), whereas
	// the first enumerated "hw:" device is often held exclusively by the
	// sound server. Explicit hardware choices are still preserved below.
	if (module == "alsa"_L1
	        && text == (isOutput ? u"dac"_s : u"adc"_s))
		return;

	static const QStringList inputSpecial = {
		u"adc:null"_s, u"adc:system:capture_"_s, u"adc:.*:capture_.*"_s
	};
	static const QStringList outputSpecial = {
		u"dac:null"_s, u"dac:system:playback_"_s, u"dac:.*:playback_.*"_s
	};
	if ((isOutput ? outputSpecial : inputSpecial).contains(text))
		return;

	const QList<AudioDeviceInfo> devices = cachedAudioDeviceGroups(isOutput);
	for (const AudioDeviceInfo &device : devices) {
		if (device.id == text || device.name == text)
			return;
	}

	const QString defaultId = ConfigLists::defaultAudioDeviceId(module, isOutput, devices);
	if (defaultId.isEmpty()) {
		edit->clear();
		return;
	}
	QString display = defaultId;
	for (const AudioDeviceInfo &device : devices) {
		if (device.id == defaultId) {
			display = device.name;
			break;
		}
	}
	edit->setText(display);
}

void ConfigDialog::resetChannelsMethodForBackend()
{
	const QString module = RtModuleComboBox->currentData().toString();
	// Fixed-KSMPS backends take their channel counts from the device;
	// PortAudio cannot do that reliably, so it defaults to the override values.
	int target = -1;
	if (ConfigLists::isFixedKsmpsModule(module))
		target = int(ChannelsSetupMethod::Device);
	else if (isPortAudioModule(module))
		target = int(ChannelsSetupMethod::Override);
	if (target < 0)
		return;
	const int targetIndex = channelsSetupMethod->findData(target);
	if (targetIndex < 0)
		return;
	const QSignalBlocker blocker(channelsSetupMethod);
	channelsSetupMethod->setCurrentIndex(targetIndex);
}

void ConfigDialog::updateChannelControls()
{
	const QString module = RtModuleComboBox->currentData().toString();
	const int inputChannels = selectedDeviceChannels(false);
	const int outputChannels = selectedDeviceChannels(true);
	const int effectiveInput = inputChannels >= 0 ? inputChannels : 2;
	const int effectiveOutput = outputChannels >= 0 ? outputChannels : 2;

	ChannelsSetupMethod method = static_cast<ChannelsSetupMethod>(
	            channelsSetupMethod->currentData().toInt());
	const bool driverDisabled = module == "null"_L1;
	const bool portAudio = isPortAudioModule(module);
	const int deviceIndex = channelsSetupMethod->findData(
	            int(ChannelsSetupMethod::Device));
	if (deviceIndex >= 0) {
		if (auto *model = qobject_cast<QStandardItemModel *>(channelsSetupMethod->model())) {
			if (QStandardItem *item = model->item(deviceIndex))
				item->setEnabled(!driverDisabled && !portAudio);
		}
	}
	if (method == ChannelsSetupMethod::Device && (driverDisabled || portAudio)) {
		const ChannelsSetupMethod fallback = driverDisabled
		        ? ChannelsSetupMethod::Orchestra
		        : ChannelsSetupMethod::Override;
		const int fallbackIndex = channelsSetupMethod->findData(int(fallback));
		if (fallbackIndex >= 0) {
			const QSignalBlocker blocker(channelsSetupMethod);
			channelsSetupMethod->setCurrentIndex(fallbackIndex);
			method = fallback;
		}
	}

	const QSignalBlocker outputBlocker(numChannelsSpinBox);
	const QSignalBlocker inputBlocker(numInputChannelsSpinBox);
	numChannelsSpinBox->setSpecialValueText(QString());
	numInputChannelsSpinBox->setSpecialValueText(QString());
	numChannelsSpinBox->setVisible(true);
	numInputChannelsSpinBox->setVisible(true);
	if (method == ChannelsSetupMethod::Override) {
		numChannelsSpinBox->setValue(m_overrideOutputChannels);
		numInputChannelsSpinBox->setValue(m_overrideInputChannels);
		numChannelsSpinBox->setReadOnly(false);
		numInputChannelsSpinBox->setReadOnly(false);
		numChannelsSpinBox->setEnabled(true);
		numInputChannelsSpinBox->setEnabled(true);
	} else if (method == ChannelsSetupMethod::Device) {
		// Looks like a normal value field but cannot be changed by the user.
		numChannelsSpinBox->setValue(effectiveOutput);
		numInputChannelsSpinBox->setValue(effectiveInput);
		numChannelsSpinBox->setReadOnly(true);
		numInputChannelsSpinBox->setReadOnly(true);
		numChannelsSpinBox->setEnabled(true);
		numInputChannelsSpinBox->setEnabled(true);
	} else {
		// Orchestra: display the device-declared counts, but inactive.
		numChannelsSpinBox->setValue(effectiveOutput);
		numInputChannelsSpinBox->setValue(effectiveInput);
		numChannelsSpinBox->setReadOnly(true);
		numInputChannelsSpinBox->setReadOnly(true);
		numChannelsSpinBox->setEnabled(false);
		numInputChannelsSpinBox->setEnabled(false);
	}
}

void ConfigDialog::updateKsmpsControls()
{
	const QString module = RtModuleComboBox->currentData().toString();
	const bool fixed = ConfigLists::isFixedKsmpsModule(module);
	const bool selectable = ConfigLists::isSelectableKsmpsModule(module);

	ksmpsLabel->setVisible(fixed || selectable);
	ksmpsComboBox->setVisible(fixed);
	ksmpsSpinBox->setVisible(selectable);
	ksmpsOrchestraCheckBox->setVisible(selectable);
	ksmpsComboBox->setEnabled(fixed);
	ksmpsSpinBox->setEnabled(selectable && !ksmpsOrchestraCheckBox->isChecked());
}

void ConfigDialog::updateAudioDeviceControls()
{
	const bool enabled = RtModuleComboBox->currentData().toString() != "null"_L1;
	inputDeviceLabel->setEnabled(enabled);
	RtInputLineEdit->setEnabled(enabled);
	audioInputToolButton->setEnabled(enabled);
	outputDeviceLabel->setEnabled(enabled);
	RtOutputLineEdit->setEnabled(enabled);
	audioOutputToolButton->setEnabled(enabled);
}

void ConfigDialog::updateMidiControls(bool internalMidi)
{
	// The Input/Output menus are shared by both modes, so they stay enabled.
	midiInterfaceComboBox->setEnabled(true);
	midiOutInterfaceComboBox->setEnabled(true);
	label_37->setEnabled(true);
	label_38->setEnabled(true);

	// The Csound MIDI backend only applies when internal MIDI is off.
	RtMidiModuleComboBox->setEnabled(!internalMidi);
	label_14->setEnabled(!internalMidi);
}

void ConfigDialog::populateInternalMidiInterfaces()
{
	const QSignalBlocker inBlocker(midiInterfaceComboBox);
	const QSignalBlocker outBlocker(midiOutInterfaceComboBox);
	midiInterfaceComboBox->clear();
	midiOutInterfaceComboBox->clear();

#ifdef CSQT_RTMIDI
	try {
		RtMidiIn midiin((RtMidi::Api) m_options->rtMidiApi);
		for (int i = 0; i < (int) midiin.getPortCount(); i++)
			midiInterfaceComboBox->addItem(QString::fromStdString(midiin.getPortName(i)),
			                               QVariant(i));
	}
	catch (RtMidiError &error) {
		error.printMessage();
	}
	try {
		RtMidiOut midiout((RtMidi::Api) m_options->rtMidiApi);
		for (int i = 0; i < (int) midiout.getPortCount(); i++)
			midiOutInterfaceComboBox->addItem(QString::fromStdString(midiout.getPortName(i)),
			                                  QVariant(i));
	}
	catch (RtMidiError &error) {
		error.printMessage();
	}
#else
	midiInterfaceComboBox->addItem(tr("No RtMidi support"), QVariant(9999));
#endif

	midiInterfaceComboBox->addItem(tr("None", "No MIDI In interface"), QVariant(9999));
	midiOutInterfaceComboBox->addItem(tr("None", "No MIDI Out interface"), QVariant(9999));

	int index = midiInterfaceComboBox->findText(m_options->midiInterfaceName);
	if (index < 0)
		index = midiInterfaceComboBox->findData(9999);
	midiInterfaceComboBox->setCurrentIndex(index);

	index = midiOutInterfaceComboBox->findText(m_options->midiOutInterfaceName);
	if (index < 0)
		index = midiOutInterfaceComboBox->findData(9999);
	midiOutInterfaceComboBox->setCurrentIndex(index);
}

void ConfigDialog::populateCsoundMidiDevices()
{
	const QString module = RtMidiModuleComboBox->currentData().toString();
	const QSignalBlocker inBlocker(midiInterfaceComboBox);
	const QSignalBlocker outBlocker(midiOutInterfaceComboBox);
	midiInterfaceComboBox->clear();
	midiOutInterfaceComboBox->clear();

	QHash<QString, QString> inputs = m_configlists->getMidiInputDevices(module);
	if (module == "jack"_L1)
		inputs.insert("jack", "jack");
	inputs.insert(tr("Disabled"), QString());
	if (module == "portmidi"_L1)
		inputs.insert("all", "a");
	QStringList inputNames = inputs.keys();
	inputNames.sort(Qt::CaseInsensitive);
	for (const QString &name : inputNames)
		midiInterfaceComboBox->addItem(name, inputs.value(name));

	QList<QStringPair> outputs = m_configlists->getMidiOutputDevices(module);
	if (module == "jack"_L1)
		outputs.prepend(QStringPair("jack", "jack"));
	outputs.append(QStringPair(tr("Disabled"), QString()));
	for (const QStringPair &entry : outputs)
		midiOutInterfaceComboBox->addItem(entry.first, entry.second);

	int index = midiInterfaceComboBox->findData(m_options->rtMidiInputDevice);
	if (index < 0)
		index = midiInterfaceComboBox->findText(tr("Disabled"));
	midiInterfaceComboBox->setCurrentIndex(index);

	index = midiOutInterfaceComboBox->findData(m_options->rtMidiOutputDevice);
	if (index < 0)
		index = midiOutInterfaceComboBox->findText(tr("Disabled"));
	midiOutInterfaceComboBox->setCurrentIndex(index);
}

void ConfigDialog::updateMidiDeviceLists()
{
	const bool internalMidi = internalMidiCheckBox->isChecked();
	if (internalMidi)
		populateInternalMidiInterfaces();
	else
		populateCsoundMidiDevices();
	updateMidiControls(internalMidi);
}

void ConfigDialog::on_internalMidiCheckBox_toggled(bool checked)
{
	updateMidiDeviceLists();
	if (!checked) { // switch to Csound's MIDI, close internal rtmidi
		qDebug()<<Q_FUNC_INFO<<" closing internal rtmidi now.";
		emit disableInternalRtMidi();
	}
}

bool backendSupportsSystemSamplerate(QString module) {
    if(module == "jack"  ||
       module == "auhal")
        return true;
    return false;
}

void ConfigDialog::testAudioSetup() {
    // here we only accept to close the dialog. The actual functionality
    // is called from CsoundQt::configure, where the testAudioSetupButton
    // is connected to CsoundQt::testAudioSetup
    // This is done like this because CsoundQt creates this dialog
    // each time and holds no reference to it.
    this->accept();
}

void ConfigDialog::recommendEnvironmentSettings() {
#ifdef Q_OS_UNIX
    QString default_opcodes64 = "/usr/local/lib/csound/plugins64-6.0:";
#endif
#ifdef Q_OS_WIN
    // What's the default plugin folder in win?
    QString default_opcodes64 = "";
#endif
    auto home = qgetenv("HOME");
    auto dataLocationApp = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation)[0];
    auto dataLocation = QDir(dataLocationApp);
    dataLocation.cdUp();
    if(this->Opcode7dir64LineEdit->text().isEmpty()) {
        auto opcdirenv = qgetenv("OPCODE7DIR64");
        if(!opcdirenv.isEmpty()) {
            // if the user already set OPCODE7DIR64 then leave it as is. This is probably
            // an expert user
            QDEBUG << "$OPCODE7DIR64 is already set to " << opcdirenv;
            this->Opcode7dir64LineEdit->setText(opcdirenv);
            this->Opcode7dir64CheckBox->setChecked(false);
        } else {
            // We set OPCODE7DIR64 to the default + a user writable location
            auto opcdirstr = dataLocation.path() + "/csound6/plugins64";
            auto opcdir = QDir(opcdirstr);
            if(!opcdir.exists()) {
                opcdir.mkpath(".");
            }
            if(!default_opcodes64.isEmpty())
                opcdirstr = default_opcodes64 + opcdirstr;
            this->Opcode7dir64LineEdit->setText(opcdirstr);
            this->Opcode7dir64CheckBox->setChecked(true);
        }
    }
    if(this->IncdirLineEdit->text().isEmpty()) {
        auto incdirenv = qgetenv("INCDIR");
        if(!incdirenv.isEmpty()) {
            // if the user already set it, then leave it as is. This is probably
            // an expert user
            QDEBUG << "$INCDIR is already set to " << incdirenv;
            this->IncdirLineEdit->setText(incdirenv);
            this->IncdirCheckBox->setChecked(false);
        } else {
            // propose an include folder parallel to the plugins folder
            auto incdirstr = dataLocation.path() + "/csound6/udos";
            auto incdir = QDir(incdirstr);
            if(!incdir.exists()) {
                incdir.mkpath(".");
            }
            this->IncdirLineEdit->setText(incdirstr);
            this->IncdirCheckBox->setChecked(true);
        }
    }
}
