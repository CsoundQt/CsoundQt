
/*
	Copyright (C) 2008-2010 Andres Cabrera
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

#include <cwindow.h>
#include <csound.hpp>  // TODO These two are necessary for the WINDAT struct. Can they be moved?


#include "documentpage.h"
#include "documentview.h"
#include "scanservice.h"
#include "includecache.h"
#include "csoundengine.h"
#include "csoundqt.h" // Application-wide types used around DocumentPage
#include "opentryparser.h"
#include "types.h"
#include "highlighter.h"
#include "widgetlayout.h"
#include "console.h"
#include "midilearndialog.h"
#include "qutebutton.h"
#include "notification.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>

#include <utility>
using namespace Qt::StringLiterals;

namespace {

QStringList legacyPresetChannelsInText(const QString &text)
{
    static const QStringList legacyNames = {
        u"_SetPresetIndex"_s, u"_GetPresetIndex"_s, u"_GetPresetName"_s,
        u"_SetPreset"_s, u"_GetPresetNumber"_s
    };
    QStringList found;
    for (const QString &name : legacyNames) {
        const QRegularExpression rx(
                    u"(?<![A-Za-z0-9_])%1(?![A-Za-z0-9_])"_s
                    .arg(QRegularExpression::escape(name)));
        if (rx.match(text).hasMatch())
            found << name;
    }
    return found;
}

QStringList parseTomlPluginArray(const QString &toml)
{
    static const QRegularExpression pluginsAssignment(
                uR"((?:^|\n)[\t ]*plugins[\t ]*=[\t ]*\[)"_s);
    const QRegularExpressionMatch assignment = pluginsAssignment.match(toml);
    if (!assignment.hasMatch())
        return {};

    int pos = assignment.capturedEnd(); // immediately after '['
    QStringList plugins;
    auto skipWhitespaceAndComments = [&]() {
        while (pos < toml.size()) {
            if (toml.at(pos).isSpace()) {
                ++pos;
            } else if (toml.at(pos) == '#'_L1) {
                while (pos < toml.size() && toml.at(pos) != '\n'_L1)
                    ++pos;
            } else {
                break;
            }
        }
    };

    while (pos < toml.size()) {
        skipWhitespaceAndComments();
        if (pos >= toml.size())
            return {};
        if (toml.at(pos) == ']'_L1)
            return plugins;

        const QChar quote = toml.at(pos);
        if (quote != '"'_L1 && quote != '\''_L1)
            return {}; // plugins must be an array of TOML strings

        const int tokenStart = pos++;
        bool closed = false;
        while (pos < toml.size()) {
            const QChar c = toml.at(pos++);
            if (c == quote) {
                closed = true;
                break;
            }
            if (quote == '"'_L1 && c == '\\'_L1) {
                if (pos >= toml.size())
                    return {};
                ++pos; // escaped character; JSON below decodes basic escapes
            }
        }
        if (!closed)
            return {};

        const QString token = toml.mid(tokenStart, pos - tokenStart);
        QString plugin;
        if (quote == '"'_L1) {
            const QJsonDocument decoded = QJsonDocument::fromJson(
                        (u"["_s + token + u"]"_s)
                        .toUtf8());
            if (!decoded.isArray() || decoded.array().size() != 1
                    || !decoded.array().first().isString())
                return {};
            plugin = decoded.array().first().toString();
        } else {
            plugin = token.mid(1, token.size() - 2); // TOML literal string
        }
        plugin = plugin.trimmed();
        if (plugin.isEmpty())
            return {};
        if (!plugins.contains(plugin))
            plugins.append(plugin);

        skipWhitespaceAndComments();
        if (pos < toml.size() && toml.at(pos) == ','_L1) {
            ++pos;
            continue;
        }
        if (pos < toml.size() && toml.at(pos) == ']'_L1)
            return plugins;
        return {};
    }
    return {};
}

// Instrument names and numbers (e.g. "foo" or "1,2") from a scan result, in
// the canonical form WidgetLayout uses for validation.
QStringList instrumentIdentifiersFromScan(const CodeScan::ResultPtr &scan)
{
    QStringList identifiers;
    for (const CodeScan::Definition &instrument : scan->instruments) {
        // Definition::text is the part after "instr": names and/or numbers,
        // separated by commas, with quoted names possible.
        QString token;
        QChar quote;
        const auto addToken = [&identifiers, &token]() {
            const QString id = WidgetLayout::normalizeInstrumentIdentifier(token);
            if (!id.isEmpty())
                identifiers.append(id);
            token.clear();
        };
        for (const QChar c : instrument.text) {
            if (!quote.isNull()) {
                token += c;
                if (c == quote)
                    quote = QChar();
            } else if (c == '"' || c == '\'') {
                quote = c;
                token += c;
            } else if (c == ',') {
                addToken();
            } else {
                token += c;
            }
        }
        addToken();
    }
    for (const QString &name : scan->instrumentNames) {
        const QString id = WidgetLayout::normalizeInstrumentIdentifier(name);
        if (!id.isEmpty())
            identifiers.append(id);
    }
    return identifiers;
}

QStringList pluginDependenciesFromCsd(const QString &text)
{
    static const QRegularExpression metaBlock(
                uR"(<CsMeta\b[^>]*>([\s\S]*?)</CsMeta\s*>)"_s,
                QRegularExpression::CaseInsensitiveOption);
    QStringList result;
    auto blocks = metaBlock.globalMatch(text);
    while (blocks.hasNext()) {
        const QStringList plugins = parseTomlPluginArray(
                    blocks.next().captured(1));
        for (const QString &plugin : plugins) {
            if (!result.contains(plugin))
                result.append(plugin);
        }
    }
    return result;
}

} // namespace

// TODO is is possible to move the editor to a separate child class, to be able to use a cleaner class?
DocumentPage::DocumentPage(QWidget *parent, OpEntryParser *opcodeTree,
                           ConfigLists *configlists, MidiLearnDialog *midiLearn):
	BaseDocument(parent, opcodeTree, configlists)
{
	init(parent, opcodeTree);
	m_view->showLineArea(true);
	// The widget layout is the source of truth for chnget/chnset completion;
	// read it on demand so a renamed channel is picked up immediately.
	m_view->setWidgetChannelsProvider([this]() { return getWidgetChannels(); });
	m_view->setWidgetAddressesProvider([this]() { return getWidgetAddresses(); });
	m_view->setWidgetPropertiesProvider([this](const QString &channelOrName) {
		return getWidgetProperties(channelOrName);
	});
	m_view->setDocumentDirectoryProvider([this]() {
		return workingDirectory();
	});
	m_view->setIncludeSearchPathsProvider([this]() {
		return includeSearchPaths();
	});
	m_view->setVariableTypeProvider([this](int line, const QString &name) {
		return variableTypeAt(line, name);
	});
	m_view->setCurrentBlockVariablesProvider([this](int line) {
		return localVariableTypesAt(line);
	});
	connect(m_view, &DocumentView::channelHighlightRequested,
	        this, [this](const QString &channel) {
		WidgetLayout *layout = getWidgetLayout();
		if (!layout)
			return;
		if (channel.isEmpty())
			layout->clearChannelHighlights();
		else
			layout->highlightChannel(channel);
	});
	connect(m_view, &DocumentView::editorEscapePressed,
	        this, &DocumentPage::clearWidgetChannelHighlights);
	connect(m_view, &DocumentView::editorEscapePressed,
	        this, &DocumentPage::escapePressed);
	connect(m_view, &BaseView::embeddedFilesChanged,
	        this, &DocumentPage::embeddedFilesChanged);
	connect(m_view, &BaseView::embeddedFilesChanged, this, [this]() {
		if (m_view->hasModifiedEmbeddedFiles())
			setModified(true);
	});
	m_midiLearn = midiLearn;
    m_colorTheme = "";
	foreach(WidgetLayout* wl, m_widgetLayouts) {
		wl->setEmbeddedFilesView(m_view);
		// Embedded data is extracted from the document text after the widget
		// XML has been parsed. Refresh image widgets once it is available (and
		// whenever an embedded file is added or removed).
		connect(m_view, &BaseView::embeddedFilesChanged, wl, [wl]() {
			for (QuteWidget *widget : wl->getWidgets()) {
				if (widget->getWidgetTypeID() == QuteWidgetType::IMAGE)
					widget->applyInternalProperties();
			}
		});
		connect(wl, SIGNAL(changed()), this, SLOT(setModified()));
        connect(wl, SIGNAL(widgetSelectedSignal(QuteWidget*)),
                this, SLOT(passSelectedWidget(QuteWidget*)));
        connect(wl, SIGNAL(widgetUnselectedSignal(QuteWidget*)),
                this, SLOT(passUnselectedWidget(QuteWidget*)));
        connect(wl, &WidgetLayout::widgetSelectedSignal,
                this, [this](QuteWidget *) { updateWidgetChannelLineHighlights(); });
        connect(wl, &WidgetLayout::widgetUnselectedSignal,
                this, [this](QuteWidget *) { updateWidgetChannelLineHighlights(); });
        connect(wl, &WidgetLayout::widgetHovered,
                this, [this](QuteWidget *) { updateWidgetChannelLineHighlights(); });
        connect(wl, &WidgetLayout::widgetChannelsHighlightRequested,
                this, &DocumentPage::togglePinnedWidgetChannelHighlights);
        connect(wl, &WidgetLayout::editingEscapePressed,
                this, &DocumentPage::clearWidgetChannelHighlights);
        connect(wl, &WidgetLayout::editModeChanged,
                this, [this](bool) { updateWidgetChannelLineHighlights(); });
		connect(wl,SIGNAL(showMidiLearn(QuteWidget*)),this, SLOT(showMidiLearn(QuteWidget*)));
	}
}

DocumentPage::~DocumentPage()
{
	//  qDebug();
	// The service keys its state by the page; it must not keep a pointer to a
	// page that is going away.
	if (m_scanService != nullptr)
		m_scanService->forget(this);
	// Do not wildcard-disconnect m_console here: the console is reparented to
	// the console dock and may already have been destroyed by the time the page
	// is torn down. Both the console and the view are separate QObjects; Qt
	// removes their connections when this page is destroyed.
	//  deleteAllLiveEvents(); // FIXME This is also crashing...
}

void DocumentPage::setCompanionFileName(QString name)
{
	companionFile = name;
}

void DocumentPage::setReadOnly(bool readOnly)
{
	this->readOnly = readOnly;
	m_view->setReadOnly(readOnly);
	// A read-only document's widget layout cannot be edited either, including
	// through the widget context menu.
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setEditEnabled(!readOnly);
	}
}

bool DocumentPage::isEditorReadOnly() const
{
	return m_view != nullptr && m_view->isReadOnly();
}

void DocumentPage::loadTextString(QString &text)
{
	setTextString(text);
	m_view->clearUndoRedoStack();
}

void DocumentPage::toggleLineArea()
{
	m_view->toggleLineArea();
}

void DocumentPage::toggleParameterMode()
{
	m_view->toggleParameterMode();
}

//void DocumentPage::showParametersInEditor()
//{
//	m_view->parameterShowShortcutPressed();
//}

int DocumentPage::setTextString(QString &text)
{
	int ret = 0;
	const bool isCsdDocument = fileName.isEmpty()
	        || fileName.endsWith(".csd", Qt::CaseInsensitive);
	if (isCsdDocument) {
		const QStringList legacyChannels = legacyPresetChannelsInText(text);
		if (!legacyChannels.isEmpty()) {
			Notification::showTransient(
			            static_cast<QWidget *>(parent()),
			            tr("This document still uses the old preset channels: %1.\n"
			               "Use _PresetIndex and _PresetName instead.")
			                .arg(legacyChannels.join(u", "_s)),
			            tr("Old preset channels"), 10000);
		}
	}
	const QStringList requiredPlugins =
	        isCsdDocument ? pluginDependenciesFromCsd(text) : QStringList();
	if (m_requiredPlugins != requiredPlugins) {
		m_requiredPlugins = requiredPlugins;
		emit pluginDependenciesChanged();
	}
	if (!fileName.endsWith(".csd", Qt::CaseInsensitive) && !fileName.isEmpty()) {
        // Put all text since not a csd file (and not default file which has no name)
        m_view->setFullText(text, true);
		m_view->setModified(false);
		return ret;
	}
    // auto t0 = std::chrono::high_resolution_clock::now();
    parseAndRemoveWidgetText(text);
    updateWidgetChannels();
    // auto t1 = std::chrono::high_resolution_clock::now();
    // auto diff = std::chrono::duration<double, std::milli>(t1-t0).count();
    // QDEBUG << "parseAndRemoveWidgetText:" << diff << "ms";

    // This must be last as some of the text has been removed along the way
    m_view->setFullText(text,true);
    m_view->setModified(false);
    // This ensures that modifications triggered later by the maineditor
    // do not set the modified status of the page when a file is first
    // loaded
    // auto t2 = std::chrono::high_resolution_clock::now();
    // QDEBUG << "finished parsing in (ms)" <<
    //          std::chrono::duration<double, std::milli>(t2-t1).count();
    // QTimer::singleShot(1000, this, [this](){this->setModified(false);});
	return ret;
}

void DocumentPage::setEditorFocus()
{
	m_view->setFocus();
}

void DocumentPage::showLineNumbers(bool show)
{
	m_view->showLineArea(show);
}

void DocumentPage::setAutoCloseBlocks(bool enabled)
{
	m_view->setAutoCloseBlocks(enabled);
}

void DocumentPage::setLineNumberContrast(int contrast)
{
	m_view->setLineNumberContrast(contrast);
}

void DocumentPage::setEditorPadding(int padding)
{
	m_view->setEditorPadding(padding);
}

void DocumentPage::insertText(QString text, int section)
{
	return m_view->insertText(text, section);
}

void DocumentPage::insertPathAtCursor(const QString &path)
{
	return m_view->insertPathAtCursor(path);
}

void DocumentPage::insertOrchestraGlobal(QString text)
{
	return m_view->insertOrchestraGlobal(text);
}

void DocumentPage::insertAtScoreStart(QString text)
{
	return m_view->insertAtScoreStart(text);
}

void DocumentPage::setFullText(QString text)
{
	return m_view->setFullText(text);
}

void DocumentPage::setBasicText(QString text)
{
	return m_view->setBasicText(text);
}

void DocumentPage::setOrc(QString text)
{
	return m_view->setOrc(text);
}

void DocumentPage::setSco(QString text)
{
	return m_view->setSco(text);
}

void DocumentPage::setWidgetsText(QString text)
{
	// TODO support multiple layouts
    qDebug() << "DocumentPage. calling loadXmlWidgets";
	m_widgetLayouts.at(0)->loadXmlWidgets(text);
	updateWidgetChannels();
}

void DocumentPage::setPresetsText(QString text)
{
	// TODO support multiple layouts
	return m_widgetLayouts.at(0)->loadXmlPresets(text);
}

void DocumentPage::setOptionsText(QString text)
{
	m_view->setOptionsText(text);
}

QString DocumentPage::getFullText()
{
	QString fullText = BaseDocument::getFullText();
/*
    QString liveEventsText = "";
	if (saveLiveEvents) { // Only add live events sections if file is a csd file
		for (int i = 0; i < m_liveFrames.size(); i++) {
			liveEventsText += m_liveFrames[i]->getPlainText();
			//        qDebug() << panel;
		}
		fullText += liveEventsText;
	}
*/
	// Always write Unix line endings; reading normalizes CRLF/CR to LF.
    fullText.replace("\r\r\n", "\r\n");
    fullText.replace("\r\n", "\n");
    fullText.replace("\r", "\n");
	return fullText;
}

QString DocumentPage::getSelectedText(int section)
{
	QString text = m_view->getSelectedText(section);
	return text;
}

QString DocumentPage::getSelectedWidgetsText()
{
	//FIXME allow multiple
	QString text = m_widgetLayouts[0]->getSelectedWidgetsText();
	return text;
}

QString DocumentPage::getHtmlText()
{
    QString fullText = BaseDocument::getFullText();
    // does windows need /r/n replacemant? then probably this.getFullText();
	// get the <html> </html> element:
	QString::SectionFlags sectionflags = QString::SectionIncludeLeadingSep |
					QString::SectionIncludeTrailingSep | QString::SectionCaseInsensitiveSeps;
	QString element = fullText.section("<html", 1, 1, sectionflags);
	element = element.section("</html>", 0, 0, sectionflags);
	return element;

}

QString DocumentPage::wordUnderCursor()
{
	return m_view->wordUnderCursor();
}

QString DocumentPage::lineUnderCursor() {
    return m_view->lineUnderCursor();
}

QRect DocumentPage::getWidgetLayoutOuterGeometry()
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->getOuterGeometry();
}

void DocumentPage::setWidgetLayoutOuterGeometry(QRect r)
{
	m_widgetLayouts[0]->setOuterGeometry(r);
}

void DocumentPage::setChannelValue(QString channel, double value)
{
	for (int i = 0; i < m_widgetLayouts.size(); i++) {
        m_widgetLayouts[i]->newValue(QPair<QString,double>(channel, value));
	}
}

double DocumentPage::getChannelValue(QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->getValueForChannel(channel);
}

void DocumentPage::setChannelString(QString channel, QString value)
{
	for (int i = 0; i < m_widgetLayouts.size(); i++) {
		m_widgetLayouts[i]->newValue(QPair<QString,QString>(channel, value));
	}
}

QString DocumentPage::getChannelString(QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->getStringForChannel(channel);
}

void DocumentPage::setWidgetProperty(QString widgetid, QString property, QVariant value)
{
	for (int i = 0; i < m_widgetLayouts.size(); i++) {
		m_widgetLayouts[i]->setWidgetProperty(widgetid, property, value);
	}
}

QVariant DocumentPage::getWidgetProperty(QString widgetid, QString property)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->getWidgetProperty(widgetid, property);
}


QStringList DocumentPage::getWidgetUuids()
{   QStringList uuids = QStringList();
	for (int i = 0; i < m_widgetLayouts.size(); i++) {
		uuids <<  m_widgetLayouts[i]->getUuids();  // add up all widgets from all layouts
	}
	return uuids;
}

bool DocumentPage::destroyWidget(QString widgetid)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->destroyWidget(widgetid);

}

QStringList DocumentPage::listWidgetProperties(QString widgetid)
{
    // widgetid can be eihter uuid (prefered) or channel
	//FIXME allow multiple
	return m_widgetLayouts[0]->listProperties(widgetid);
}


void DocumentPage::loadPreset(int preSetIndex) {
	//FIXME allow multiple
	return m_widgetLayouts[0]->loadPresetFromIndex(preSetIndex);
}

QString DocumentPage::createNewLabel(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewLabel(x, y, channel);
}

QString DocumentPage::createNewDisplay(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewDisplay(x, y, channel);
}

QString DocumentPage::createNewScrollNumber(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewScrollNumber(x, y, channel);
}

QString DocumentPage::createNewLineEdit(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewLineEdit(x, y, channel);
}

QString DocumentPage::createNewSpinBox(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewSpinBox(x, y, channel);
}

QString DocumentPage::createNewSlider(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewSlider(x, y, channel);
}

QString DocumentPage::createNewButton(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewButton(x, y, channel);
}

QString DocumentPage::createNewKnob(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewKnob(x, y, channel);
}

QString DocumentPage::createNewCheckBox(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewCheckBox(x, y, channel);
}

QString DocumentPage::createNewMenu(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewMenu(x, y, channel);
}

QString DocumentPage::createNewMeter(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewMeter(x, y, channel);
}

QString DocumentPage::createNewConsole(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewConsole(x, y, channel);
}

QString DocumentPage::createNewGraph(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewGraph(x, y, channel);
}

QString DocumentPage::createNewScope(int x, int y, QString channel)
{
	//FIXME allow multiple
	return m_widgetLayouts[0]->createNewScope(x, y, channel);
}

int DocumentPage::lineCount(bool countExtras)
{
	QString text;
	if (countExtras) {
		text = this->getBasicText();
	}
	else
	{
		text = this->getFullText();
	}
	return text.count("\n");
}

int DocumentPage::characterCount(bool countExtras)
{
	QString text;
	if (countExtras) {
		text = this->getBasicText();
	}
	else
	{
		text = this->getFullText();
	}
	return text.size();
}

int DocumentPage::instrumentCount()
{
	QString text = this->getBasicText();
    static const  QRegularExpression instrRegex(uR"(\n[ \t]*instr\s)"_s);
    return text.count(instrRegex);
}

int DocumentPage::udoCount()
{
	QString text = this->getBasicText();
    static const  QRegularExpression opcodeRegex(uR"(\n[ \t]*opcode\s)"_s);
    return text.count(opcodeRegex);
}

int DocumentPage::widgetCount()
{
	QString text = this->getWidgetsText();
	return text.count("<bsbObject");
}

QString DocumentPage::embeddedFiles()
{
	QString text = m_view->getFileB();
	return QString::number(text.count("<CsFileB "));
}

QStringList DocumentPage::embeddedFileNames()
{
	return m_view->embeddedFileNames();
}

QString DocumentPage::workingDirectory() const
{
	if (fileName.isEmpty() || fileName.startsWith(":/"_L1))
		return QDir::currentPath();
	return QFileInfo(fileName).absolutePath();
}

QString DocumentPage::getTextWithoutWidgets()
{
	return m_view->getFullText();
}

QString DocumentPage::getFilePath()
{
	return fileName.left(fileName.lastIndexOf("/"));
}

void DocumentPage::setModified(bool mod)
{
	// This slot is triggered by the document children whenever they are modified
	// It is also called from the main application when the file is saved to set as unmodified.
	// FIXME live frame modification should also affect here
    // qDebug() << "DocumentPage::setModified :" << mod;
    if (mod == true) {
        emit modified();
	}
	else {
        // Clear the children before announcing it: the listeners of
        // unmodified() call isModified() to update the tab marker, and must
        // see the saved document, or they put the '*' back.
		m_view->setModified(false);
		m_view->clearModifiedEmbeddedFiles();
		foreach (WidgetLayout  *wl, m_widgetLayouts) {
			wl->setModified(false);
		}
        emit unmodified();
	}
}

void DocumentPage::sendCodeToEngine(QString code)
{
	m_csEngine->evaluate(code);
}

bool DocumentPage::isModified()
{
    if (m_view->isModified() || m_view->hasModifiedEmbeddedFiles()) {
        return true;
    }
	foreach (WidgetLayout *wl, m_widgetLayouts) {
        if (wl->isModified()) {
            return true;
        }
	}
	return false;
}

bool DocumentPage::isRunning()
{
	// TODO what to do with pause?
	return m_csEngine->isRunning();
}

bool DocumentPage::isRecording()
{
	// TODO what to do with pause?
	return m_csEngine->isRecording();
}

bool DocumentPage::usesFltk()
{
	return m_view->getBasicText().contains("FLpanel");
}

QString DocumentPage::getQml()
{
    QString qml = m_widgetLayouts[0]->getQml();
	return qml;
}

QString DocumentPage::getMidiControllerInstrument()
{
	return m_widgetLayouts[0]->getMidiControllerInstrument();
}

void DocumentPage::focusWidgets()
{
	//FIXME allow multiple
	//TODO is this really required?
	m_widgetLayouts[0]->setFocus();
}

QString DocumentPage::getFileName()
{
	return fileName;
}

void DocumentPage::setFileName(QString name)
{
    const QString previous = fileName;
    BaseDocument::setFileName(name);
    // The path is part of how #include directives resolve and how the file
    // type is highlighted. A Save As therefore invalidates the scan.
    if (name != previous && m_scanService != nullptr)
        m_scanService->sourceChanged(this);
}

QString DocumentPage::getCompanionFileName()
{
	return companionFile;
}

void DocumentPage::copy()
{
    foreach (WidgetLayout *wl, m_widgetLayouts) {
        if (wl->hasFocusWithin()) {
            wl->copy();
            return;
        }
    }
    if (m_view->childHasFocus()) {
        m_view->copy();
        return;
    }
    // Preserve the historical fallback when the editor itself is not focused.
    if (!m_widgetLayouts.isEmpty())
        m_widgetLayouts[0]->copy();
}

void DocumentPage::cut()
{
    foreach (WidgetLayout *wl, m_widgetLayouts) {
        if (wl->hasFocusWithin()) {
            wl->cut();
            return;
        }
    }
    if (m_view->childHasFocus())
        m_view->cut();
}

void DocumentPage::paste()
{
    foreach (WidgetLayout *wl, m_widgetLayouts) {
        if (wl->hasFocusWithin()) {
            wl->paste();
            return;
        }
    }
    if (m_view->childHasFocus())
        m_view->paste();
}

void DocumentPage::undo()
{
	//  qDebug()";
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		if (wl->hasFocus()) {
			wl->undo();
			wl->setFocus(Qt::OtherFocusReason);  // Why is this here?
			return;
		}
	}
	if (m_view->childHasFocus()) {
		m_view->undo();
    }
}

void DocumentPage::redo()
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		if (wl->hasFocus()) {
			wl->redo();
			wl->setFocus(Qt::OtherFocusReason);  // Why is this here?
			return;
		}
	}
	if (m_view->childHasFocus())
		m_view->redo();
}

void DocumentPage::gotoNextRow()
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		if (wl->hasFocus()) {
			wl->redo();
			wl->setFocus(Qt::OtherFocusReason);  // Why is this here?
			return;
		}
	}
    if (m_view->childHasFocus()) {
		m_view->gotoNextLine();
	}
}


DocumentView *DocumentPage::getView()
{
	Q_ASSERT(m_view != 0);
	return m_view;
}

void DocumentPage::setTextFont(QFont font)
{
	m_view->setFont(font);

}

void DocumentPage::setTabSize(int tabSize)
{
	m_view->setTabSize(tabSize);
}

void DocumentPage::setTabUseSpaces(bool useSpaces)
{
	m_view->setTabUseSpaces(useSpaces);
}

void DocumentPage::setTabSpaces(int spaces)
{
	m_view->setTabSpaces(spaces);
}

void DocumentPage::setLineWrapMode(QTextEdit::LineWrapMode wrapLines)
{
	m_view->setLineWrapMode(wrapLines);
}

void DocumentPage::setScrollBarVisible(bool visible)
{
	m_view->setScrollBarVisible(visible);
}

void DocumentPage::setColorVariables(bool colorVariables)
{
	m_view->setColorVariables(colorVariables);
}

void DocumentPage::setAutoComplete(bool autoComplete, int delay)
{
    m_view->setAutoComplete(autoComplete, delay);
}

void DocumentPage::setAutoCompleteMenuWidth(int width)
{
    m_view->setAutoCompleteMenuWidth(width);
}

void DocumentPage::setAutoCompleteMenuMaxLines(int lines)
{
    m_view->setAutoCompleteMenuMaxLines(lines);
}

QString DocumentPage::getActiveSection()
{
	return m_view->getActiveSection();
}

QString DocumentPage::getActiveText()
{
	return m_view->getActiveText();
}

void DocumentPage::print(QPagedPaintDevice *device)
{
	// Always render with the built-in light editor theme. A dark theme would
	// put light text on a dark background, which is unreadable on paper and
	// wastes a lot of ink.
	const QString previousTheme = m_colorTheme;
	const QString lightTheme = u"light"_s;
	if (previousTheme != lightTheme)
		setHighlightingTheme(lightTheme);

	m_view->print(device);

	if (previousTheme != lightTheme)
		setHighlightingTheme(previousTheme);
}

void DocumentPage::findReplace()
{
	m_view->findReplace();
}

void DocumentPage::findString()
{
	m_view->findString();
}

void DocumentPage::findPrevious()
{
	m_view->findPrevious();
}

void DocumentPage::getToIn()
{
	m_view->getToIn();
}

void DocumentPage::inToGet()
{
	m_view->inToGet();
}

void DocumentPage::showWidgetTooltips(WidgetTooltipMode mode)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->showWidgetTooltips(mode);
	}
}

void DocumentPage::setWidgetNameOverlayVisible(bool visible)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		if (wl != nullptr)
			wl->setWidgetNameOverlayVisible(visible);
	}
}

void DocumentPage::setKeyRepeatMode(bool keyRepeat)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setKeyRepeatMode(keyRepeat);
	}
	m_console->setKeyRepeatMode(keyRepeat);
}

void DocumentPage::setOpenProperties(bool open)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setProperty("openProperties", open);
	}
}

void DocumentPage::setGraphUpdateRate(int rate) {
    foreach (WidgetLayout *wl, m_widgetLayouts) {
        wl->setUpdateRate(rate);
    }
}

void DocumentPage::setConsoleFont(QFont font)
{
	m_console->setDefaultFont(font);
}

void DocumentPage::setConsoleColors(QColor fontColor, QColor bgColor)
{
	m_console->setColors(fontColor, bgColor);
}

void DocumentPage::setEditorColors(QColor text, QColor bg) {
    this->setProperty("textColor", text);
    this->setProperty("backgroundColor", bg);
    m_view->setColors(text, bg);
}

void DocumentPage::setConsoleBufferSize(int size)
{
	m_csEngine->setConsoleBufferSize(size);
}

void DocumentPage::setWidgetEnabled(bool enabled)
{
	// TODO disable widgetLayout if its not being used?
	//  m_widgetLayout->setEnabled(enabled);
	m_csEngine->enableWidgets(enabled);
}

void DocumentPage::registerButton(QuteButton *b)
{
	//  qDebug();
	connect(b, SIGNAL(play()), this, SIGNAL(playRequested()));
	connect(b, SIGNAL(render()), this, SIGNAL(renderRequested()));
	connect(b, SIGNAL(pause()), this, SIGNAL(pauseRequested()));
	connect(b, SIGNAL(stop()), this, SIGNAL(stopRequested()));
	connect(b, &QuteButton::presetManager, this, [this]() {
		if (WidgetLayout *layout = getWidgetLayout())
			layout->managePresets();
	});
}

void DocumentPage::queueMidiIn(std::vector< unsigned char > *message)
{
    WidgetLayout *d = m_widgetLayouts[0];
    unsigned int nBytes = message->size();
    if (nBytes > 3 || nBytes < 1) {
        qDebug() << "MIDI message ignored. nBytes=" << nBytes << " status =" << (int)message->at(0);
        return;
    }
	if ( (((d->midiWriteCounter + 1) % CSQT_MAX_MIDI_QUEUE) != d->midiReadCounter) && acceptsMidiCC) {
        int index = d->midiWriteCounter;
        for (unsigned int i = 0; i < nBytes; i++) {
            d->midiQueue[index][i] = (int)message->at(i);
        }
        d->midiWriteCounter = (d->midiWriteCounter + 1) % CSQT_MAX_MIDI_QUEUE;
    }
    m_csEngine->queueMidiIn(message);
}

void DocumentPage::queueVirtualMidiIn(std::vector< unsigned char > &message)
{
    m_csEngine->queueVirtualMidiIn(message);
}

void DocumentPage::init(QWidget *parent, OpEntryParser *opcodeTree)
{
	fileName = "";
	companionFile = "";
	askForFile = true;
	readOnly = false;

	//TODO this should be set from CsoundQt configuration
	saveLiveEvents = true;

	m_view = new DocumentView(parent, opcodeTree);

	//connect(m_view, SIGNAL(evaluate(QString)), this, SLOT(evaluate(QString)));
	connect(m_view,SIGNAL(setHelp()), this, SLOT(setHelp()));
	// The definition index lives in the page, so the view only asks for the
	// jump. The new style of connect is used on purpose: it is checked when
	// the program is compiled and does not depend on the meta-object at run
	// time, so the request cannot get lost.
	connect(m_view, &DocumentView::goToSourceRequested, this, &DocumentPage::goToSource);
	connect(m_view, &DocumentView::goToSourceIncludeRequested,
	        this, &DocumentPage::openIncludedFile);
	// "Go to Anything": jump inside this document, or open the included file
	// and jump there.
	connect(m_view, &DocumentView::goToAnythingChosen, this,
	        [this](const QString &file, int line, int column) {
		if (file.isEmpty())
			m_view->jumpToDefinition(line, column);
		else
			emit goToSourceFileRequested(file, line, column);
	});


	// Connect for clearing marked lines and letting inspector know text has changed
	connect(m_view, SIGNAL(contentsChanged()), this, SLOT(textChanged()));

	connect(m_csEngine, SIGNAL(errorLines(QList<QPair<int, QString> >)),
			m_view, SLOT(markErrorLines(QList<QPair<int, QString> >)));
	connect(m_csEngine, SIGNAL(stopSignal()),
			this, SLOT(perfEnded()));

	//  detachWidgets();
}

WidgetLayout* DocumentPage::newWidgetLayout()
{
	WidgetLayout* wl = BaseDocument::newWidgetLayout();
	wl->setEmbeddedFilesView(m_view);
	wl->setInstrumentIdentifiers(instrumentIdentifiersFromScan(m_scan));
	wl->setEditorChannelNames(m_scan->channelNames);
	connect(wl, SIGNAL(changed()), this, SLOT(setModified()));
    connect(wl, SIGNAL(widgetSelectedSignal(QuteWidget*)),
            this, SLOT(passSelectedWidget(QuteWidget*)));
    connect(wl, SIGNAL(widgetUnselectedSignal(QuteWidget*)),
            this, SLOT(passUnselectedWidget(QuteWidget*)));
	//  connect(wl, SIGNAL(setWidgetClipboardSignal(QString)),
	//        this, SLOT(setWidgetClipboard(QString)));
	connect(wl,SIGNAL(showMidiLearn(QuteWidget *)),this, SLOT(showMidiLearn(QuteWidget *)));
    return wl;
}

int DocumentPage::play(CsoundOptions *options)
{
	m_view->unmarkErrorLines();  // Clear error lines when running
	const int ret = BaseDocument::play(options);
	// The performance state affects whether channel references may be shown.
	updateWidgetChannelLineHighlights();
	return ret;
}

void DocumentPage::stop()
{
	BaseDocument::stop();
}

int DocumentPage::record(int format, const QString &outputFile)
{
#ifdef	PERFTHREAD_RECORD
	if (fileName.startsWith(":/")) {
		QMessageBox::critical(static_cast<QWidget *>(parent()),
							  tr("CsoundQt"),
							  tr("You must save the examples to use Record."),
							  QMessageBox::Ok);
		return -1;
	}
	QString recName = outputFile;
	if (recName.isEmpty()) {
		const QFileInfo info(fileName);
		const QString base = info.completeBaseName().isEmpty()
		        ? u"untitled"_s : info.completeBaseName();
		const QString dir = info.absolutePath();
		for (int suffix = 1; ; ++suffix) {
			recName = QDir(dir).filePath(
			            base + u"-"_s + QStringLiteral("%1")
			                   .arg(suffix, 2, 10, QLatin1Char('0'))
			            + u".wav"_s);
			if (!QFileInfo::exists(recName))
				break;
		}
	}
	emit setCurrentAudioFile(recName);
	return m_csEngine->startRecording(format, recName);
#else
    (void) format;
    (void) outputFile;
    QMessageBox::warning(nullptr, tr("Recording not possible"), tr("This version of CsoundQt was not built with recording support."));
	return 0;
#endif
}

void DocumentPage::perfEnded()
{
	foreach (WidgetLayout *wl, m_widgetLayouts)
		wl->setPerformanceRunning(false);
	emit stopSignal();
	// The performance state affects whether channel references may be shown.
	updateWidgetChannelLineHighlights();
}

void DocumentPage::setHelp()
{
	emit setHelpSignal();
}

void DocumentPage::showWidgets(bool show)
{
    if (!show || (!fileName.endsWith(".csd") && !fileName.isEmpty())) {
		hideWidgets();
		return;
	}
	foreach (WidgetLayout *wl, m_widgetLayouts) {
        wl->adjustWidgetSize();
        // Detached layouts are hosted in a scroll area; show that window.
        QWidget *window = wl->property("csqtDetached").toBool()
                && wl->parentWidget() != nullptr ? wl->parentWidget() : wl;
        window->setVisible(true);
        window->raise();
	}
}

void DocumentPage::hideWidgets()
{
	//  qDebug();
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		// Detached widget windows are independent of the docked panel and
		// must remain visible when their tab loses focus.
		if (wl->property("csqtDetached").toBool())
			continue;
		wl->setVisible(false);
	}
}

void DocumentPage::passSelectedWidget(QuteWidget *widget) // necessary only when ML is opened from edit menu and a widget is selected.
{
	m_midiLearn->setCurrentWidget(widget);
}

void DocumentPage::passUnselectedWidget(QuteWidget *widget) // necessary only when ML is opened from edit menu and a widget is selected.
{
	// TODO: Better options for unselecting widgets.
    (void) widget;
    m_midiLearn->setCurrentWidget(nullptr);
}

void DocumentPage::showMidiLearn(QuteWidget *widget)
{
	//qDebug();
	m_midiLearn->setCurrentWidget(widget);
	m_midiLearn->setModal(true); // not to leave the dialog floating around
	m_midiLearn->show();
}

void DocumentPage::setWidgetEditMode(bool active)
{
	//  qDebug();
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setEditMode(active);
	}
}

void DocumentPage::updateWidgetToolbar()
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->updateCreateOverlayVisibility();
	}
}

void DocumentPage::updateWidgetScrollBars()
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->updateScrollBarStyle();
	}
}

void DocumentPage::setWidgetDrawingEnabled(bool enabled)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setDrawingEnabled(enabled);
	}
}

void DocumentPage::setWidgetFrameColors(const QColor &unselected, const QColor &selected)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setFrameColors(unselected, selected);
	}
}

void DocumentPage::setNameOverlayOpacity(double opacity)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setNameOverlayOpacity(opacity);
	}
}

void DocumentPage::setNameOverlayCrisp(bool crisp)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setNameOverlayCrisp(crisp);
	}
}

void DocumentPage::setNamePeekModifiers(Qt::KeyboardModifiers modifiers)
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		wl->setNamePeekModifiers(modifiers);
	}
}

//void DocumentPage::toggleWidgetEditMode()
//{
//  qDebug() <<;
//  m_widgetLayout->toggleEditMode();
//}

void DocumentPage::duplicateWidgets()
{
	foreach (WidgetLayout *wl, m_widgetLayouts) {
		if (wl->hasFocus()) {
			wl->duplicate();
		}
	}
}

void DocumentPage::jumpToLine(int line)
{
	//  qDebug() << line;
	m_view->jumpToLine(line);
}

void DocumentPage::jumpToLineWithoutFocus(int line)
{
	m_view->jumpToLineWithoutFocus(line);
}

void DocumentPage::jumpToDefinition(int line, int column)
{
	m_view->jumpToDefinition(line, column);
}

void DocumentPage::showGoToAnything()
{
	if (m_view == nullptr)
		return;
	// Re-scan now so a definition typed just before invoking the command is
	// included. The result already contains the definitions pulled in by
	// #include, with their file paths.
	if (m_scanService != nullptr)
		m_scanService->scanNow(this);

	QVector<GoToAnythingBar::Entry> entries;
	const auto append = [&entries](const CodeScan::Definition &definition) {
		QString label;
		switch (definition.kind) {
		case CodeScan::Kind::Udo:
			label = u"opcode "_s + definition.name;
			break;
		case CodeScan::Kind::Instrument:
			label = u"instr "_s
					+ (definition.text.isEmpty() ? definition.name : definition.text);
			break;
		default:
			return;
		}
		if (!definition.file.isEmpty()) {
			label += u"  —  "_s
					+ QFileInfo(definition.file).fileName()
					+ ':'_L1 + QString::number(definition.line);
		}
		entries.append({label, definition.file, definition.line, definition.column});
	};

	// Current document first, then the definitions from included files.
	for (const CodeScan::Definition &definition : m_scan->udos) {
		if (definition.file.isEmpty())
			append(definition);
	}
	for (const CodeScan::Definition &definition : m_scan->instruments) {
		if (definition.file.isEmpty())
			append(definition);
	}
	if (m_scan->scoreLine >= 1)
		entries.append({u"<CsScore>"_s, QString(), m_scan->scoreLine, 0});
	for (const CodeScan::Definition &definition : m_scan->udos) {
		if (!definition.file.isEmpty())
			append(definition);
	}
	for (const CodeScan::Definition &definition : m_scan->instruments) {
		if (!definition.file.isEmpty())
			append(definition);
	}

	m_view->showGoToAnything(entries);
}

void DocumentPage::comment()
{
	//  qDebug();
	m_view->comment();
}

void DocumentPage::uncomment()
{
	m_view->uncomment();
}

void DocumentPage::tabsToSpaces()
{
	m_view->tabsToSpaces();
}

void DocumentPage::killToEnd()
{
	m_view->killToEnd();
}

void DocumentPage::killLine()
{
	m_view->killLine();
}

void DocumentPage::duplicateLine()
{
	m_view->duplicateLine();
}

void DocumentPage::moveLineUp()
{
	m_view->moveLineUp();
}

void DocumentPage::moveLineDown()
{
	m_view->moveLineDown();
}

void DocumentPage::applyEditorActions(const QList<QAction *> &actions)
{
	m_view->applyEditorActions(actions);
}

void DocumentPage::setOverriddenHeaderLines(bool sr, bool ksmps, bool channels)
{
    if (m_view != nullptr)
        m_view->setOverriddenHeaderLines(sr, ksmps, channels);
}

void DocumentPage::gotoLine(int line)
{
    m_view->jumpToLine(line);
    // m_view->gotoLine(line);
}

void DocumentPage::gotoLineDialog()
{
    m_view->gotoLineDialog();
}

void DocumentPage::goBackToPreviousPosition() {
    m_view->goBackToPreviousPosition();
}

void DocumentPage::textChanged()
{
    if (m_scanService != nullptr)
        m_scanService->sourceChanged(this);
    // Keep the page's modified state in sync with the editor. Loading a file
    // also inserts text, but loadFile()/setTextString() clear the state again
    // right afterwards. isModified() additionally covers modified widget
    // layouts, so clearing an undone text change must not forget about them.
    setModified(isModified());
}


void DocumentPage::setHighlightingTheme(QString theme) {
    if(m_view == nullptr)
        return;
    m_colorTheme = theme;
    bool modified = isModified();
    m_view->setTheme(theme);
    setModified(modified);
    auto defaultFormat = m_view->getDefaultFormat();
    this->setEditorColors(defaultFormat.foreground().color(),
                          defaultFormat.background().color());
    /*
    m_console->setColors(defaultFormat.foreground().color(),
                         defaultFormat.background().color());
    */
}

void DocumentPage::enableScoreSyntaxHighlighting(bool status) {
    m_view->enableScoreSyntaxHighlighting(status);
}

void DocumentPage::setGlobalVariables(const QStringList &variables) {
    m_view->setGlobalVariables(variables);
}

void DocumentPage::setGlobalStringVariables(const QStringList &variables) {
    m_view->setGlobalStringVariables(variables);
}

void DocumentPage::setInstrumentNames(const QStringList &names) {
    m_view->setInstrumentNames(names);
}

QStringList DocumentPage::getWidgetChannels() {
    QStringList channels;
    if (WidgetLayout *layout = getWidgetLayout()) {
        for (QuteWidget *widget : layout->getWidgets()) {
            if (!widget)
                continue;
            const QString channel = widget->getChannelName();
            const QString channel2 = widget->getChannel2Name();
            if (!channel.isEmpty())
                channels.append(channel);
            if (!channel2.isEmpty())
                channels.append(channel2);
        }
    }
    channels.removeDuplicates();
    channels.sort(Qt::CaseInsensitive);
    return channels;
}

QStringList DocumentPage::getWidgetAddresses() {
    QStringList addresses = getWidgetChannels();
    if (WidgetLayout *layout = getWidgetLayout()) {
        for (QuteWidget *widget : layout->getWidgets()) {
            if (widget == nullptr)
                continue;
            const QString name = widget->getWidgetName();
            if (!name.isEmpty())
                addresses.append(name);
        }
    }
    addresses.removeDuplicates();
    addresses.sort(Qt::CaseInsensitive);
    return addresses;
}

void DocumentPage::refreshOpcodeNames()
{
    if (m_view != nullptr)
        m_view->refreshOpcodeNames();
}

QString DocumentPage::variableTypeAt(int line, const QString &name) const
{
    if (!m_scan || line < 1 || name.isEmpty())
        return {};
    const CodeScan::Definition::Variable *variable =
            m_scan->variableAt(line, name);
    if (variable == nullptr)
        return {};
    QString type = variable->type;
    if (variable->array)
        type += u"[]"_s;
    return type;
}

QHash<QString, QString> DocumentPage::localVariableTypesAt(int line) const
{
    QHash<QString, QString> types;
    if (!m_scan)
        return types;
    const CodeScan::Definition *block = m_scan->blockAt(line);
    if (block == nullptr)
        return types;
    for (auto it = block->localVariables.cbegin();
         it != block->localVariables.cend(); ++it) {
        types.insert(it.key(), it.value().type);
    }
    return types;
}

QList<WidgetPropertyInfo> DocumentPage::getWidgetProperties(
        const QString &channelOrName) {
    if (channelOrName.isEmpty())
        return {};
    if (WidgetLayout *layout = getWidgetLayout()) {
        for (QuteWidget *widget : layout->getWidgets()) {
            if (!widget)
                continue;
            if (widget->getChannelName().compare(channelOrName,
                                                  Qt::CaseInsensitive) == 0
                    || widget->getChannel2Name().compare(channelOrName,
                                                         Qt::CaseInsensitive) == 0
                    || widget->getWidgetName().compare(channelOrName,
                                                       Qt::CaseInsensitive) == 0) {
                // If several widgets share a channel, the first one visible
                // in the layout is the one whose properties are offered.
                return widget->getPropertyInfo();
            }
        }
    }
    return {};
}

void DocumentPage::updateWidgetChannels() {
    m_view->setWidgetChannels(getWidgetChannels());
}

QString DocumentPage::scanText()
{
    return getBasicText();
}

QString DocumentPage::scanFilePath() const
{
    return fileName;
}

QStringList DocumentPage::includeSearchPaths()
{
    // Only CsoundQt's own INCDIR setting and the document's <CsOptions> count.
    // The process environment and .csound7rc are intentionally ignored: they
    // are not portable and the editor must not depend on them.
    return IncludeCache::includePathsFromOptions(getOptionsText(),
                                                 m_includeSearchPaths);
}

CodeScan::Mode DocumentPage::scanMode() const
{
    const QString name = fileName.toLower();
    // HTML panels are not Csound source; a .sco is score text, which the
    // orchestra scanner has nothing to say about.
    if (name.endsWith(".html") || name.endsWith(".sco"))
        return CodeScan::Mode::None;
    if (name.isEmpty() || name.endsWith(".csd"))
        return CodeScan::Mode::Csd;
    // .orc, .udo and .inc (and anything else that is Csound code) are
    // orchestra code; a .udo is the same thing with only opcodes in it.
    return CodeScan::Mode::Orc;
}

namespace {
struct ScopeChange
{
    int firstLine = -1;
    int lastLine = -1;
    QStringList variables; // names whose type or presence changed
};

void appendMainFileScopes(const QVector<CodeScan::Definition> &definitions,
                          QVector<const CodeScan::Definition *> *scopes)
{
    for (const CodeScan::Definition &definition : definitions) {
        // Blocks from included files carry line numbers of another document.
        if (definition.file.isEmpty())
            scopes->append(&definition);
    }
}
}

void DocumentPage::applyScan(const CodeScan::ResultPtr &scan)
{
    const CodeScan::ResultPtr previous = m_scan;
    m_scan = scan;
    bool needFullRehighlight = false;
    QVector<ScopeChange> changedScopes;

    // The highlighter colours calls of the opcodes defined in the document.
    // A name may occur anywhere, so a change to the UDO set still needs a full
    // pass. The same is true when a definition is added or removed, which
    // changes the scope list rather than just its contents.
    QSet<QString> udos;
    udos.reserve(scan->udos.size());
    for (const CodeScan::Definition &udo : scan->udos)
        udos.insert(udo.name);
    if (udos != m_parsedUdos) {
        m_parsedUdos = udos;
        m_view->getHighlighter()->setUDOs(QStringList(udos.begin(), udos.end()));
        needFullRehighlight = true;
    }
    if (previous.isNull()
            || previous->instruments.size() != scan->instruments.size()
            || previous->udos.size() != scan->udos.size()) {
        needFullRehighlight = true;
    }

    // Local variables are kept per block so the same name can have different
    // types in different instruments/opcodes.
    QVector<Highlighter::VariableScope> scopes;
    QVector<const CodeScan::Definition *> currentScopes;
    const auto collectScope = [&scopes, &currentScopes](
            const CodeScan::Definition &definition) {
        if (!definition.file.isEmpty())
            return;
        Highlighter::VariableScope scope;
        scope.startLine = definition.line;
        scope.endLine = definition.endLine;
        for (auto it = definition.localVariables.cbegin();
             it != definition.localVariables.cend(); ++it)
            scope.variables.insert(it.key(), it.value().type);
        scopes.append(scope);
        currentScopes.append(&definition);
    };
    for (const CodeScan::Definition &instrument : scan->instruments)
        collectScope(instrument);
    for (const CodeScan::Definition &udo : scan->udos)
        collectScope(udo);

    if (!needFullRehighlight) {
        QVector<const CodeScan::Definition *> previousScopes;
        appendMainFileScopes(previous->instruments, &previousScopes);
        appendMainFileScopes(previous->udos, &previousScopes);
        if (previousScopes.size() != currentScopes.size()) {
            needFullRehighlight = true;
        } else {
            for (int i = 0; i < currentScopes.size(); ++i) {
                const auto &oldVariables = previousScopes.at(i)->localVariables;
                const auto &newVariables = currentScopes.at(i)->localVariables;
                ScopeChange change;
                change.firstLine = currentScopes.at(i)->line;
                change.lastLine = currentScopes.at(i)->endLine;
                for (auto it = newVariables.cbegin();
                     it != newVariables.cend(); ++it) {
                    const auto old = oldVariables.constFind(it.key());
                    if (old == oldVariables.cend()
                            || old->type != it->type
                            || old->array != it->array)
                        change.variables.append(it.key());
                }
                for (auto it = oldVariables.cbegin();
                     it != oldVariables.cend(); ++it) {
                    if (!newVariables.contains(it.key()))
                        change.variables.append(it.key());
                }
                if (!change.variables.isEmpty())
                    changedScopes.append(change);
            }
        }
    }

    // Update the ranges even when only their line numbers moved: the formats
    // already applied to the blocks move with the text, so the next highlight
    // only needs the new ranges.
    m_view->getHighlighter()->setLocalVariableScopes(scopes);

    if (needFullRehighlight) {
        m_view->rehighlightSyntax();
    } else {
        // A changed type can only alter the lines that mention the variable.
        // Rehighlighting just those blocks avoids repainting the whole
        // instrument when a single declaration is edited.
        for (const ScopeChange &change : std::as_const(changedScopes))
            m_view->getHighlighter()->rehighlightWordsInLines(
                        change.firstLine, change.lastLine, change.variables);
    }

    setGlobalVariables(scan->globalVariables);
    setGlobalStringVariables(scan->globalStringVariables);
    setInstrumentNames(scan->instrumentNames);
    const QStringList instrumentIds = instrumentIdentifiersFromScan(scan);
    for (WidgetLayout *layout : m_widgetLayouts) {
        layout->setInstrumentIdentifiers(instrumentIds);
        layout->setEditorChannelNames(scan->channelNames);
    }
    m_view->setUdoNames(QStringList(udos.begin(), udos.end()));
}

bool DocumentPage::udoInfo(const QString &name, QString *signature, QString *docstring)
{
    if (name.isEmpty())
        return false;
    // The help action may arrive before the debounced scan has run; make sure
    // the information reflects the text as it is now.
    if (m_scanService != nullptr)
        m_scanService->scanNow(this);

    bool found = false;
    for (const CodeScan::Definition &udo : m_scan->udos) {
        if (udo.name != name)
            continue;
        found = true; // a later definition wins
        if (signature != nullptr)
            *signature = udo.callSignature;
        if (docstring != nullptr)
            *docstring = udo.docstring;
    }
    return found;
}

bool DocumentPage::instrInfo(const QString &name, QString *signature, QString *docstring)
{
    if (name.isEmpty())
        return false;
    // The help action may arrive before the debounced scan has run; make sure
    // the information reflects the text as it is now.
    if (m_scanService != nullptr)
        m_scanService->scanNow(this);

    bool found = false;
    for (const CodeScan::Definition &instrument : m_scan->instruments) {
        if (instrument.name != name)
            continue;
        found = true; // a later definition wins
        if (signature != nullptr)
            *signature = instrument.callSignature;
        if (docstring != nullptr)
            *docstring = instrument.docstring;
    }
    return found;
}

void DocumentPage::showQuickHelp(const QString &title, const QString &html)
{
    m_view->showQuickHelp(title, html);
}

void DocumentPage::showQuickHelpAt(const QString &title, const QString &html,
                                   const QPoint &globalAnchor, bool passive)
{
    m_view->showQuickHelpAt(title, html, globalAnchor, passive);
}

void DocumentPage::goToSourceAtCursor()
{
    // Inside the file name of an #include directive the cursor points at the
    // included file, not at a Csound name.
    const QString includePath = m_view->includePathAtCursor();
    if (!includePath.isEmpty()) {
        openIncludedFile(includePath);
        return;
    }
    goToSource(m_view->identifierAtCursor(),
               m_view->isScheduleArgumentAtCursor(),
               m_view->currentLineNumber());
}

void DocumentPage::openIncludedFile(const QString &includePath)
{
    const QString file = m_scanService != nullptr
            ? m_scanService->resolveInclude(includePath, getFileName(),
                                            includeSearchPaths())
            : QString();
    if (!file.isEmpty()) {
        emit goToSourceFileRequested(file, 1, 0);
        return;
    }
    Notification::showTransient(static_cast<QWidget *>(parent()),
        tr("Go to source: included file \"%1\" not found").arg(includePath),
        4000);
}

void DocumentPage::goToSource(const QString &name, bool isScheduleArgument,
                              int line)
{
    // Only the current page can be edited, so the applied scan may be older
    // than the text: bring it up to date before looking anything up.
    if (m_scanService != nullptr)
        m_scanService->scanNow(this);
    const CodeScan::Result *scan = m_scan.data();

    if (name.isEmpty()) {
        qDebug() << "Go to source: there is no name at the cursor";
        return;
    }
    if (line < 0)
        line = m_view->currentLineNumber();

    const CodeScan::Definition *definition = scan->find(name);
    // A schedule() argument names an instrument even if a local variable with
    // the same name exists. In every other position a local variable wins over
    // the document-level definition index.
    const bool instrumentTarget = isScheduleArgument && definition != nullptr
            && definition->kind == CodeScan::Kind::Instrument;
    if (!instrumentTarget) {
        if (const CodeScan::Definition::Variable *variable =
                scan->variableAt(line, name)) {
            if (!variable->file.isEmpty()) {
                emit goToSourceFileRequested(variable->file, variable->line,
                                             variable->column);
            } else {
                m_view->jumpToDefinition(variable->line, variable->column);
            }
            return;
        }
    }

    if (definition == nullptr) {
        qDebug() << "Go to source:" << name << "is not defined in this document";
        Notification::showTransient(static_cast<QWidget *>(parent()),
            tr("Go to source: \"%1\" not defined").arg(name), 4000);
        return;
    }
    if (definition->kind == CodeScan::Kind::Instrument && !isScheduleArgument) {
        // An instrument is only reached through a schedule() or schedulek()
        // call: anywhere else the name may be a variable or a string. This
        // holds for instruments defined in an included file too.
        qDebug() << "Go to source:" << name << "is an instrument but is not scheduled here";
        return;
    }
    if (!definition->file.isEmpty()) {
        // Defined in an included file: the application opens that file.
        emit goToSourceFileRequested(definition->file, definition->line,
                                     definition->column);
        return;
    }
    m_view->jumpToDefinition(definition->line, definition->column);
}

void DocumentPage::autocomplete() {
    m_view->autoCompleteAtCursor(true);
}

void DocumentPage::insertOpcode() {
    m_view->showOpcodeInsertBar();
}

void DocumentPage::highlightWidgetChannel() {
    m_view->highlightWidgetChannel();
}

void DocumentPage::setChannelHighlightMode(ChannelHighlightMode mode) {
    m_view->setChannelHighlightMode(mode);
}

void DocumentPage::setQuickHelpOnHover(bool enabled) {
    m_view->setQuickHelpOnHover(enabled);
}

void DocumentPage::setShowVariableOccurrences(bool enabled) {
    m_view->setShowVariableOccurrences(enabled);
}

void DocumentPage::showWordOccurrences() {
    m_view->showWordOccurrences();
}

void DocumentPage::setQuickHelpHoverDelay(int milliseconds) {
    m_view->setQuickHelpHoverDelay(milliseconds);
}

void DocumentPage::setChannelReferenceHighlightMode(ChannelReferenceHighlightMode mode) {
    if (m_channelReferenceHighlightMode == mode)
        return;
    m_channelReferenceHighlightMode = mode;
    if (!m_widgetChannelHighlightPinned)
        updateWidgetChannelLineHighlights();
}

void DocumentPage::highlightSelectedWidgetChannels() {
    WidgetLayout *layout = getWidgetLayout();
    if (!layout)
        return;
    const QList<QuteWidget *> selected = layout->getSelectedWidgets();
    if (selected.size() != 1)
        return;
    QStringList channels;
    const QString channel = selected.first()->getChannelName();
    const QString channel2 = selected.first()->getChannel2Name();
    const QString widgetName = selected.first()->getWidgetName();
    if (!channel.isEmpty())
        channels.append(channel);
    if (!channel2.isEmpty())
        channels.append(channel2);
    if (!widgetName.isEmpty())
        channels.append(widgetName);
    togglePinnedWidgetChannelHighlights(channels);
}

void DocumentPage::togglePinnedWidgetChannelHighlights(const QStringList &channels) {
    QStringList unique = channels;
    unique.removeAll(QString());
    unique.removeDuplicates();
    if (m_widgetChannelHighlightPinned && unique == m_pinnedWidgetChannels) {
        clearWidgetChannelHighlights();
        return;
    }
    m_pinnedWidgetChannels = unique;
    m_widgetChannelHighlightPinned = !unique.isEmpty();
    if (unique.isEmpty())
        m_view->clearWidgetChannelHighlights();
    else
        m_view->highlightWidgetChannels(unique, true);
}

void DocumentPage::clearWidgetChannelHighlights() {
    m_widgetChannelHighlightPinned = false;
    m_pinnedWidgetChannels.clear();
    m_view->clearWidgetChannelHighlights();
}

void DocumentPage::updateWidgetChannelLineHighlights() {
    if (m_widgetChannelHighlightPinned)
        return;
    WidgetLayout *layout = getWidgetLayout();
    if (!layout) {
        m_view->clearWidgetChannelHighlights();
        return;
    }
    if (m_channelReferenceHighlightMode == ChannelReferenceHighlightMode::Never) {
        m_view->clearWidgetChannelHighlights();
        return;
    }
    const bool editMode = layout->isEditMode();
    if (m_channelReferenceHighlightMode == ChannelReferenceHighlightMode::EditMode
            && !editMode) {
        m_view->clearWidgetChannelHighlights();
        return;
    }
    if (m_channelReferenceHighlightMode == ChannelReferenceHighlightMode::NotPerforming
            && isRunning() && !editMode) {
        // During performance only edit mode may highlight references.
        m_view->clearWidgetChannelHighlights();
        return;
    }
    QuteWidget *hovered = layout->getHoveredWidget();
    QList<QuteWidget *> widgets;
    if (hovered)
        widgets.append(hovered);
    else
        widgets = layout->getSelectedWidgets();

    QStringList channels;
    for (QuteWidget *widget : widgets) {
        if (!widget)
            continue;
        if (!widget->getChannelName().isEmpty())
            channels.append(widget->getChannelName());
        if (!widget->getChannel2Name().isEmpty())
            channels.append(widget->getChannel2Name());
        if (!widget->getWidgetName().isEmpty())
            channels.append(widget->getWidgetName());
    }
    channels.removeDuplicates();
    m_view->highlightWidgetChannels(channels);
}
