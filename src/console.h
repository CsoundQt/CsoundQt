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

#ifndef CONSOLE_H
#define CONSOLE_H

#include <QTextEdit>
#include <QDockWidget>
#include <QtGui>

#include "types.h"


class Console : public QTextEdit
{
	Q_OBJECT
public:
	Console(QWidget *parent = 0);

	virtual ~Console();

	virtual void setDefaultFont(QFont font);
	virtual void setColors(QColor textColor, QColor bgColor, bool clear = true);
	void scrollToEnd();
	void setKeyRepeatMode(bool repeat);
	//     void refresh();

	QList<int> errorLines;
	QStringList errorTexts;

public slots:
	virtual void appendMessage(QString msg);
	// role is a MessageRole value; Auto (-1) infers the colour from the text
	virtual void appendMessage(QString msg, int role);
	void reset();

protected:
	virtual void contextMenuEvent(QContextMenuEvent *event);
	virtual void keyPressEvent(QKeyEvent *event);
	virtual void keyReleaseEvent(QKeyEvent *event);

	QColor lineColor(const QString &line, int role) const;
	void removePendingDisplay();
	void updatePendingDisplay(int role);
	void appendCompletedLine(const QString &line, int role);

	bool error;
	bool errorLine;
	QString errorLineText;
	// Current incomplete output line (without newline), with carriage-return
	// semantics already applied. Completed lines are inserted immediately.
	QString messageLine;
	int m_messageCursor = 0;
	// Document position of the live-rendered incomplete line, or -1.
	int m_pendingStartPos = -1;
	QString m_pendingRendered;
	QColor m_textColor;
	QColor m_bgColor;
    QColor m_warningColor;
    QColor m_errorColor;
    QColor m_infoColor;
    QColor m_debugColor;
    int m_pendingRole; // MessageRole of the line currently being accumulated

	bool m_repeatKeys;
    QMutex consoleLock;

    QRegularExpression rxerr;

signals:
	void keyPressed(int key);
	void keyReleased(int key);
	void logMessage(QString msg);
};

class DockConsole : public QDockWidget
{
	Q_OBJECT
public:
	DockConsole(QWidget * parent);
	~DockConsole();
	void copy();
	bool widgetHasFocus();
	void focusText();
	void appendMessage(QString msg);

public slots:

protected:
	virtual void closeEvent(QCloseEvent * event);
	virtual void contextMenuEvent(QContextMenuEvent *event) override;

private:
	Console *text;
signals:
	void Close(bool visible);
};

class ConsoleWidget : public Console
{
	Q_OBJECT
public:
	ConsoleWidget(QWidget * parent = 0): Console(parent)
	{
		setReadOnly(true);
		setFontItalic(false);
#ifdef Q_OS_MACOS
        document()->setDefaultFont(QFont("Courier New", 10));
#else
        document()->setDefaultFont(QFont("Courier New", 7));
#endif
		//       connect(text, SIGNAL(popUpMenu(QPoint)), this, SLOT(emitPopUpMenu(QPoint)));
	}

	~ConsoleWidget() {;}

	virtual void setWidgetGeometry(int x,int y,int width,int height);
protected:
	//   private slots:
	//     void emitPopUpMenu(QPoint point) {emit(popUpMenu(point));}
signals:
	//     void popUpMenu(QPoint pos);

};

#endif
