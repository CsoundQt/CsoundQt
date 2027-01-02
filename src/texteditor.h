/*
	Copyright (C) 2010 Andres Cabrera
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

#ifndef TEXTEDITOR_H
#define TEXTEDITOR_H

#include <QTextEdit>
#include <QAction>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QFontMetricsF>

#include <functional>

#include "codefolding.h"

// The tab size is configured in spaces, as in most editors: it is both the
// number of spaces the Tab key inserts and the number of columns a tab
// character occupies. QTextEdit's tab stop distance is in pixels, so it has to
// be derived from the current font. The editor fonts are monospaced, hence one
// space is exactly one tab column.
inline int tabStopDistanceForFont(const QFont &font, int tabSize)
{
	const int columns = tabSize > 0 ? tabSize : 1;
	const QFontMetricsF metrics(font);
	return qMax(1, qRound(metrics.horizontalAdvance(QLatin1Char(' ')) * columns));
}

class TextEditor : public QTextEdit
{
	Q_OBJECT
public:
	TextEditor(QWidget *parent = 0);

	void setTabUseSpaces(bool useSpaces) {m_tabUseSpaces = useSpaces;}
	void setTabSpaces(int spaces) {m_tabSpaces = spaces > 0 ? spaces : 1;}
	bool tabUseSpaces() const {return m_tabUseSpaces;}
	int tabSpaces() const {return m_tabSpaces;}
	// Text inserted for one indentation step: either a tab or N spaces.
	QString tabString() const {
		return m_tabUseSpaces ? QString(m_tabSpaces, QLatin1Char(' ')) : QStringLiteral("\t");
	}
	void setParameterMode(bool on) {m_parameterMode = on; setCursorWidth(on ? 8 : 1);}
	bool getParameterMode() {return m_parameterMode;}
    int getLastKey() {return m_lastkey;}
    // The text produced by the last key press (empty for arrows, modifiers,
    // backspace, delete, etc.). Autocomplete uses this to react only to actual
    // identifier characters.
    QString getLastText() const {return m_lastText;}
    // The cursor at the given position of the editor's viewport, which is
    // what a context menu request gives. The position must not be converted
    // again: the line number area is a viewport margin, so subtracting it a
    // second time would point at the text to the left of the clicked one.
    QTextCursor cursorAt(const QPoint &pos) const;
    // Paste tracking: set whenever text is inserted from the clipboard or
    // selection (Ctrl+V, context menu, DocumentView::paste(), middle-click,
    // drag-and-drop). DocumentView consumes it in textChanged() so the
    // autocomplete menu is never triggered as a result of a paste.
    // Returns true once if a paste happened since the last call.
    bool consumePaste() {bool pasted = m_pasteHappened; m_pasteHappened = false; return pasted;}


protected:
	virtual void keyPressEvent (QKeyEvent * event);
    virtual void mouseReleaseEvent(QMouseEvent * e);
    virtual void dropEvent(QDropEvent *event);
    virtual void dragEnterEvent(QDragEnterEvent *event);
    virtual void dragMoveEvent(QDragMoveEvent *event);
    virtual void insertFromMimeData(const QMimeData *source);

	bool m_tabUseSpaces;
	int  m_tabSpaces;
	bool m_parameterMode;
	bool m_commaTyped;
    int  m_lastkey;
    QString m_lastText;
    bool m_pasteHappened;

signals:
	void showParameterInfo();
	void escapePressed();
	void enterPressed();
	void arrowPressed();
	void tabPressed();
	void backtabPressed();
	void newLine();
	void requestIndent();
	void requestUnindent();
	void requestParameterModeExit();
    void mouseReleased();
    // Position is in global coordinates, so the drop menu can be shown at the
    // point where the files were dropped.
    void fileDropped(QList<QUrl> urls, QPoint globalPos);
};

class LineNumberArea;
class EditorPaddingArea;

class TextEditLineNumbers : public TextEditor
{
	Q_OBJECT
public:
	TextEditLineNumbers(QWidget *parent = 0);
	int getAreaWidth();
	void setLineAreaVisible(bool visible);
    bool lineAreaVisble() {return m_lineAreaVisble;}
	QAction *toggleAction;
    void setLineAreaColors(QColor foreground, QColor background, int contrast);
    void setEditorPadding(int padding);
    void setEditorBackground(const QColor &color);
    // Re-apply the Fusion-only scrollbar look (thin, arrow-less, rounded
    // handle) to this editor's scrollbars. Other widget styles keep their
    // native ones. Called by BaseView when the settings are applied.
    void updateScrollBarStyle();
    // Fold region queries and commands (used by the gutter and the editor
    // actions). Block numbers are 0-based, as in QTextBlock::blockNumber().
    void setFoldingEnabled(bool enabled);
    bool foldingEnabled() const { return m_folding.isEnabled(); }
    bool hasFoldAtBlock(int blockNumber) const;
    bool isFoldCollapsed(int blockNumber) const;
    int foldColumnWidth() const;
    int foldableBlockAtY(int y) const;
    void toggleFoldAtBlock(int blockNumber);
    void toggleFoldAtCursor();
    void foldAll();
    void unfoldAll();
    // Forget collapsed state (new document / reload / mode change).
    void resetFoldingState();

public slots:
	void markDebugLine(int line);
	void unmarkDebugLine(int line);
	void setCurrentDebugLine(int line);

protected:
	void resizeEvent(QResizeEvent *e);
	void changeEvent(QEvent *e) override;
	void keyPressEvent(QKeyEvent *event) override;
	void paintEvent(QPaintEvent *event) override;

private:
	LineNumberArea *lineNumberArea;
	EditorPaddingArea *paddingArea;
	bool m_lineAreaVisble;
    int m_leftPadding = 8;
	QVector<int> m_debugLines;

	CodeFolding m_folding;
	QTimer m_foldTimer;
	bool m_applyingFolds = false;
	bool m_handlingKeyPress = false;

private:
	void updateMargins();
	void updateFolds();
	void applyFoldChange(const std::function<void()> &change);
	void onContentsChange(int position, int charsRemoved, int charsAdded);
	void onCursorPositionChanged();
	bool adjustCursorAfterKey(QKeyEvent *event, int originalColumn);
	// Fills the corner between the two scrollbars with the editor background
	// (only used with Fusion; null when not installed).
	QPointer<QWidget> m_scrollCorner;

private slots:
	void updateLineArea(int);
	void updateLineArea();
};

class EditorPaddingArea : public QWidget
{
	Q_OBJECT

public:
	explicit EditorPaddingArea(QWidget *parent) : QWidget(parent) {}
	void setColor(const QColor &color) { m_color = color; update(); }

protected:
	void paintEvent(QPaintEvent *) override;

private:
	QColor m_color;
};

class LineNumberArea : public QWidget
{
	Q_OBJECT

public:
	LineNumberArea(TextEditLineNumbers *editor) : QWidget(editor) {
		codeEditor = editor;
		m_currentDebugLine = -1;
        m_lineNumbersSizeFactor = 1;
        m_padding = 8;
        m_background = QColor("#A0A0A0");
        m_foreground = QColor("#303030");
        setMouseTracking(true);
        setObjectName(QStringLiteral("lineNumberArea"));
	}
	void setDebugLines(QVector<int> debugLines) {m_debugLines = debugLines;}
	void setCurrentDebugLine(int line) {m_currentDebugLine = line;}
    void setLineNumberSizeScaling(qreal factor) {m_lineNumbersSizeFactor = factor;}
    qreal lineNumberSizeScaling() { return m_lineNumbersSizeFactor; }
    int padding() { return m_padding; }
    // The font the line numbers are drawn with: the editor font scaled by
    // m_lineNumbersSizeFactor. Used both for painting and for the gutter width
    // so the two always agree.
    QFont lineNumberFont() const;
    void setColors(QColor foreground, QColor background, int contrast) {
        m_foreground = foreground;
        m_background = background;
        m_contrast = contrast;
        update();
    }

protected:
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void leaveEvent(QEvent *event) override;
	void wheelEvent(QWheelEvent *event) override;

private:
	void setHoverBlock(int blockNumber);
	QVector<int> m_debugLines;
	int m_currentDebugLine;
    int m_padding;
    double m_lineNumbersSizeFactor;
    QColor m_background;
    QColor m_foreground;
    int m_contrast = 100;
    int m_hoverBlock = -1;
    TextEditLineNumbers *codeEditor;
};

#endif // TEXTEDITOR_H
