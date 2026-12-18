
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

#include "console.h"
#include "dockpanelutils.h"

#include <QDebug>
#include <QtWidgets>
using namespace Qt::StringLiterals;


// Mixes color a towards color b. percentB = 0 gives a, 100 gives b.
static QColor mixColor(const QColor &a, const QColor &b, int percentB)
{
    return QColor(a.red()   + (b.red()   - a.red())   * percentB / 100,
                  a.green() + (b.green() - a.green()) * percentB / 100,
                  a.blue()  + (b.blue()  - a.blue())  * percentB / 100);
}

Console::Console(QWidget *parent) : QTextEdit(parent)
{
	error = false;
	errorLine = false;
	setReadOnly(true);
    m_warningColor = QColor("orange");
    m_infoColor = QColor("#006400");
    m_debugColor = QColor(128, 128, 128);
    m_pendingRole = (int) MessageRole::Auto;
    rxerr.setPattern(uR"(^\s*error:\.+line\ )"_s);
}

Console::~Console()
{
	// Outgoing messages must stop before the members are torn down, but the
	// wildcard disconnect can warn (and touch stale connections) during
	// shutdown. QObject cleans the connections up itself.
	blockSignals(true);
}

void Console::appendMessage(QString msg)
{
    appendMessage(msg, (int) MessageRole::Auto);
}

QColor Console::lineColor(const QString &line, int role) const
{
    if (role == (int) MessageRole::Error)
        return m_errorColor;
    if (role == (int) MessageRole::Warning)
        return m_warningColor;
    if (role == (int) MessageRole::Debug)
        return m_debugColor;
    if (role == (int) MessageRole::Info)
        return m_infoColor;
    return m_textColor;
}

void Console::removePendingDisplay()
{
    if (m_pendingStartPos < 0)
        return;
    QTextCursor cursor(document());
    const int endPos = document()->characterCount() - 1;
    if (m_pendingStartPos <= endPos) {
        cursor.setPosition(m_pendingStartPos);
        cursor.setPosition(endPos, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
    }
    m_pendingStartPos = -1;
    m_pendingRendered.clear();
}

void Console::updatePendingDisplay(int role)
{
    if (messageLine.isEmpty()) {
        removePendingDisplay();
        return;
    }
    if (m_pendingStartPos >= 0 && m_pendingRendered == messageLine)
        return;
    const bool hadPending = m_pendingStartPos >= 0;
    if (hadPending)
        removePendingDisplay();
    QTextCursor cursor(document());
    cursor.movePosition(QTextCursor::End);
    m_pendingStartPos = cursor.position();
    QTextCharFormat format;
    format.setForeground(lineColor(messageLine, role));
    cursor.insertText(messageLine, format);
    m_pendingRendered = messageLine;
    moveCursor(QTextCursor::End);
}

void Console::appendCompletedLine(const QString &line, int role)
{
    QColor color = m_textColor;
    if (role == (int) MessageRole::Error) {
        color = m_errorColor;
    }
    else if (role == (int) MessageRole::Warning) {
        color = m_warningColor;
    }
    else if (role == (int) MessageRole::Debug) {
        color = m_debugColor;
    }
    else if (role == (int) MessageRole::Info) {
        color = m_infoColor;
    }
    else if (rxerr.match(line).hasMatch()) {
        color = m_errorColor;
        errorTexts.append(line);
        errorTexts.last().remove("\n");
        QStringList parts = line.split("line "); // get the line number
        QString lnr = parts.last().remove(">>>");
        lnr = lnr.remove(":");
        lnr = lnr.trimmed();
        errorLines.append(lnr.toInt());
        qDebug() << "error line appended --- " << lnr.toInt();
    }
    else if (line.contains("Line:", Qt::CaseSensitive)) {
        // as in type erroris in csound6 like  'Line: 54 Loc: 1'
        color = m_errorColor;
        errorTexts.append("Error");
        QStringList parts = line.split(" ");  // get the line number
        QString lnr = parts[1];               // 2nd element in the array
        errorLines.append(lnr.toInt());
        qDebug() << "error line appended --- " << lnr.toInt();
    }
    else if (line.startsWith("B ")
            || line.contains("rtevent", Qt::CaseInsensitive)
            || line.contains("evaluated", Qt::CaseInsensitive)) {
        color = QColor("#4040FF");
    }
    else if (line.contains("overall samples out of range")
            || line.contains("disabled")
            || line.contains("error", Qt::CaseInsensitive)
            || line.contains("Found:")
            || line.contains("Line:")) { // any error
        color = m_errorColor;
    }
    else if (line.contains("warning", Qt::CaseInsensitive)) {
        color = m_warningColor;
    }
    else if (line.contains("sread: unexpected char")) {
        // score error
        color = m_errorColor;
    }

    QTextCursor cursor(document());
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat format;
    format.setForeground(color);
    cursor.insertText(line + u"\n"_s, format);
    moveCursor(QTextCursor::End);
}

void Console::appendMessage(QString msg, int role)
{
    QMutexLocker locker(&consoleLock);
    logMessage(msg);
    m_pendingRole = role;

    // Preserve the historical special case where a message with "(token"
    // continues on the same line.
    if (msg.contains("(token"))
        msg.remove("\n");

    // Process the stream as a terminal-like line: '\r' returns to column 0 and
    // subsequent characters overwrite the current line in place; '\n' commits
    // the line. The incomplete line is rendered live so printsk("\r...")
    // status updates are visible without waiting for a newline.
    for (const QChar ch : msg) {
        if (ch == '\r') {
            m_messageCursor = 0;
        } else if (ch == '\n') {
            removePendingDisplay();
            appendCompletedLine(messageLine, role);
            messageLine.clear();
            m_messageCursor = 0;
        } else {
            if (m_messageCursor < messageLine.size()) {
                messageLine[m_messageCursor] = ch;
            } else {
                while (m_messageCursor > messageLine.size())
                    messageLine.append(' ');
                messageLine.append(ch);
            }
            ++m_messageCursor;
        }
    }
    if (!messageLine.isEmpty())
        updatePendingDisplay(role);
    else
        removePendingDisplay();
}

void Console::setDefaultFont(QFont font)
{
	document()->setDefaultFont(font);
}

void Console::setColors(QColor textColor, QColor bgColor, bool clear)
{
    // Sets the colors of the csound console. Colors for warnings
    // and errors are set depending on these colors (is it dark
    // foreground on light background or the other way around)

    // before it was setPalette, but that does not work runtime.
    // comment: it does, when there is no stylesheet. or no colors defined in global stylesheet

    // auto sheet = QString("QTextEdit { color: %1; background-color: %2 }"
    //                      ).arg(textColor.name(), bgColor.name());
    // this->setStyleSheet(sheet);


    QPalette palette = this->palette();
    palette.setColor(QPalette::Text, textColor);
    palette.setColor(QPalette::Base, bgColor);
    this->setPalette(palette);
    this->setStyleSheet(""); // to be sure there is no local stylesheet hanging

	m_textColor = textColor;
	m_bgColor = bgColor;
    if(m_textColor.lightness() < m_bgColor.lightness()) {
        // dark text on light background
        m_warningColor = QColor("#AC7F00");
        m_errorColor = QColor("#AC0000");
        m_infoColor = QColor("#006400"); // dark green
    }
    else {
        // dark background
        m_warningColor = QColor("orange");
        m_errorColor = QColor("#ff974c");
        m_infoColor = QColor("#90EE90"); // light green
    }
    // Debug messages are muted towards the background so they stay unobtrusive
    m_debugColor = mixColor(m_textColor, m_bgColor, 45);

    // The docked console clears its history on a colour change; widget consoles
    // keep their messages when their colours are applied or zoomed.
    if (clear)
        reset();
}

void Console::reset()
{
	clear();
	errorLines.clear();
	errorTexts.clear();
	error = false;
	messageLine.clear();
	m_messageCursor = 0;
	m_pendingStartPos = -1;
	m_pendingRendered.clear();
	m_pendingRole = (int) MessageRole::Auto;
}

void Console::scrollToEnd()
{
	moveCursor(QTextCursor::End);
}

void Console::setKeyRepeatMode(bool repeat)
{
	m_repeatKeys = repeat;
}

void Console::contextMenuEvent(QContextMenuEvent *event)
{
	QMenu *menu = createStandardContextMenu();
	menu->addAction("Clear", this, SLOT(reset()));
	if (QDockWidget *dock = DockPanelUtils::dockWidgetFor(this))
		DockPanelUtils::addPanelActions(dock, *menu);
	menu->exec(event->globalPos());
	delete menu;
}

void Console::keyPressEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat() || m_repeatKeys) {
		QString keyText = event->text();
		if (!keyText.isEmpty()) {
			appendMessage(keyText);
			emit keyPressed(static_cast<int>(keyText[0].toLatin1()));
		} else {
			emit keyPressed(event->key());
		}
	}
}

void Console::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat() || m_repeatKeys) {
		QString keyText = event->text();
		if (!keyText.isEmpty()) {
			appendMessage(keyText);
			emit keyReleased(static_cast<int>(keyText[0].toLatin1()));
		} else {
			emit keyReleased(event->key());
		}
	}
}

// ---------------------------------------------------------------

DockConsole::DockConsole(QWidget * parent): QDockWidget(parent)
{
    setWindowTitle(tr("Console"));
    new DockPanelUtils::TitleBarController(this);
}

DockConsole::~DockConsole()
{;}

void DockConsole::copy()
{
	qDebug() ;
	static_cast<Console *>(widget())->copy();
}

bool DockConsole::widgetHasFocus()
{
	return widget()->hasFocus();
}

void DockConsole::focusText()
{
	if (QWidget *w = widget())
		w->setFocus(Qt::ActiveWindowFocusReason);
}

void DockConsole::appendMessage(QString msg)
{
	static_cast<Console *>(widget())->appendMessage(msg);
	//  static_cast<Console *>(widget())->scrollToEnd();
}


void DockConsole::contextMenuEvent(QContextMenuEvent *event)
{
	QMenu menu;
	DockPanelUtils::addPanelActions(this, menu);
	menu.exec(event->globalPos());
}

void DockConsole::closeEvent(QCloseEvent * /*event*/)
{
	emit Close(false);
}

// ---------------------------------------------------------------

void ConsoleWidget::setWidgetGeometry(int /*x*/,int /*y*/,int width,int height)
{
	setGeometry(QRect(0,0,width, height));
}
