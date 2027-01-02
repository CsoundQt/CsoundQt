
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


#include <QtWidgets>
#include <QAbstractTextDocumentLayout>

#include "texteditor.h"
#include "widgetstyle.h"
using namespace Qt::StringLiterals;

namespace {
// Width of the fold-toggle column in the left gutter.
const int kFoldColumnWidth = 14;
}


TextEditor::TextEditor(QWidget *parent) :
	QTextEdit(parent)
{
	setAcceptDrops(true);
	setAcceptRichText(false);
    m_parameterMode = false;
    m_commaTyped = false;
    m_tabUseSpaces = false;
    m_tabSpaces = 2;
    m_lastkey = 0;
    m_lastText.clear();
    m_pasteHappened = false;
    //  qDebug() << "TextEditor::TextEditor" << acceptDrops();
}

void TextEditor::keyPressEvent (QKeyEvent * event)
{
    m_lastkey = event->key();
    m_lastText = event->text();
    // A read-only editor must not insert text through the custom Tab/Backtab
    // handling below (QTextEdit's own read-only mode only covers its built-in
    // editing paths).
    if (isReadOnly()) {
        QTextEdit::keyPressEvent(event);
        if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down
                || event->key() == Qt::Key_Left || event->key() == Qt::Key_Right) {
            emit arrowPressed();
        } else if (event->key() == Qt::Key_Escape) {
            emit escapePressed();
        }
        return;
    }
	if (m_commaTyped && event->key() != Qt::Key_Space) {
		m_commaTyped = false;
	}
	switch(event->key()) {
	case Qt::Key_Tab:
        if (m_parameterMode) {
            emit tabPressed();
        } else if (textCursor().hasSelection()) {
            // A selection is present: indent all selected lines instead of
            // replacing the selection with a tab or spaces.
			emit requestIndent();
        } else if (m_tabUseSpaces) {
            // Insert spaces instead of a tab character.
            insertPlainText(tabString());
        } else {
            QTextEdit::keyPressEvent(event);
		}
		return;
	case Qt::Key_Backtab:
		if (m_parameterMode) {
			emit backtabPressed();
		} else if (m_tabUseSpaces || textCursor().hasSelection()) {
			// Unindent the current line / selected lines. This also handles
			// the case where Tab inserts spaces rather than a tab character.
			emit requestUnindent();
		}
		return;
	case Qt::Key_Return:
	case Qt::Key_Enter:
		emit enterPressed();
		break;
    case Qt::Key_Space:
		if (m_commaTyped) {
			emit showParameterInfo();
		}
		m_commaTyped = false;
		break;
	case Qt::Key_Comma:
        m_commaTyped = true;
		break;
	}
    QTextEdit::keyPressEvent(event); // Process key events in the rest of the application
	if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down
			|| event->key() == Qt::Key_Left || event->key() == Qt::Key_Right) {
		emit arrowPressed();
    } else if (event->key() == Qt::Key_Escape) {
		emit escapePressed();
	} else if(event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
		emit newLine();
    }
    return;
}

QTextCursor TextEditor::cursorAt(const QPoint &pos) const
{
    // cursorForPosition() takes the position in the coordinates of the
    // editor's viewport.
    return cursorForPosition(pos);
}

void TextEditor::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::MiddleButton
            && QApplication::clipboard()
            && QApplication::clipboard()->supportsSelection()) {
        // X11 middle-click pastes the selection without going through
        // insertFromMimeData(), so flag it here beforehand.
        m_pasteHappened = true;
    }
	QTextEdit::mouseReleaseEvent(e); // and do all the necessary qt job
	if (m_parameterMode) {
		emit requestParameterModeExit();
	}

}

void TextEditor::insertFromMimeData(const QMimeData *source)
{
    // All clipboard pastes (Ctrl+V, context menu, paste() API) and
    // drag-and-drop of text funnel through here.
    if (isReadOnly())
        return;
    m_pasteHappened = true;
    QTextEdit::insertFromMimeData(source);
}

void TextEditor::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
    else
        QTextEdit::dragEnterEvent(event);
}

void TextEditor::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
    else
        QTextEdit::dragMoveEvent(event);
}

void TextEditor::dropEvent(QDropEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        // Report the drop point (in global coordinates) so the caller can show
        // its menu right there. Do not use QCursor::pos(): it is unreliable
        // during a drag and unusable on Wayland. The text cursor is left
        // alone: path insertion happens at the cursor, not at the drop point.
        setFocus();
        emit fileDropped(event->mimeData()->urls(),
                         viewport()->mapToGlobal(event->position().toPoint()));
        // Never let the source move/delete the file: we only reference it.
        if (event->possibleActions() & Qt::CopyAction)
            event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        QTextEdit::dropEvent(event);
    }
}

TextEditLineNumbers::TextEditLineNumbers(QWidget *parent)
    : TextEditor(parent)
{
	lineNumberArea = new LineNumberArea(this);
	paddingArea = new EditorPaddingArea(this);
	setLineAreaVisible(false);
	connect(this->document(),SIGNAL(blockCountChanged(int)),this,SLOT(updateLineArea(int)));
	connect(this->verticalScrollBar(),SIGNAL(valueChanged(int)),this,SLOT(updateLineArea(int)));
	connect(this,SIGNAL(cursorPositionChanged()),this,SLOT(updateLineArea()));
    lineNumberArea->setLineNumberSizeScaling(0.8);
    // Palette-based colours are used at runtime (BaseView::setColors clears the
    // stylesheet), so remove the frame itself instead of relying on CSS.
    setFrameShape(QFrame::NoFrame);
    this->setStyleSheet("QTextEdit { border: none !important; }");
    updateScrollBarStyle();

    m_folding.setDocument(document());
    m_folding.setEnabled(false); // enabled by BaseView::setFileType for Csound modes
    connect(document(), &QTextDocument::contentsChange,
            this, &TextEditLineNumbers::onContentsChange);
    connect(this, &QTextEdit::cursorPositionChanged,
            this, &TextEditLineNumbers::onCursorPositionChanged);
    m_foldTimer.setSingleShot(true);
    m_foldTimer.setInterval(80);
    connect(&m_foldTimer, &QTimer::timeout,
            this, &TextEditLineNumbers::updateFolds);
}

void TextEditLineNumbers::updateScrollBarStyle()
{
    // Only Fusion gets the custom scrollbars, and only when the "Flat
    // scrollbars" setting is on; every other style keeps its native ones
    // (macOS overlay bars, windows11, Breeze, ...).
    const bool flat = flatScrollBarsActive();
    if (flat) {
        // The corner between the two scrollbars is painted by the style with
        // the window colour, which shows as a small square next to the
        // background-coloured bar tracks. Use a corner widget that fills with
        // the editor background instead (the palette is inherited, so it
        // follows BaseView::setColors()).
        if (m_scrollCorner == nullptr) {
            m_scrollCorner = new QWidget(this);
            m_scrollCorner->setAutoFillBackground(true);
            m_scrollCorner->setBackgroundRole(QPalette::Base);
        }
        if (cornerWidget() != m_scrollCorner)
            setCornerWidget(m_scrollCorner);
    } else if (cornerWidget() != nullptr) {
        // Back to the style-drawn corner.
        setCornerWidget(nullptr);
    }
    for (QScrollBar *bar : {verticalScrollBar(), horizontalScrollBar()})
        applyFlatScrollBarStyle(bar);
}

void TextEditLineNumbers::setFoldingEnabled(bool enabled)
{
    if (m_folding.isEnabled() == enabled)
        return;
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        updateFolds();
    }
    applyFoldChange([this, enabled]() {
        m_folding.setEnabled(enabled);
        if (enabled)
            m_folding.update();
    });
    updateMargins();
}

bool TextEditLineNumbers::hasFoldAtBlock(int blockNumber) const
{
    return m_folding.hasFoldAt(blockNumber);
}

bool TextEditLineNumbers::isFoldCollapsed(int blockNumber) const
{
    return m_folding.isCollapsed(blockNumber);
}

int TextEditLineNumbers::foldColumnWidth() const
{
    return kFoldColumnWidth;
}

int TextEditLineNumbers::foldableBlockAtY(int y) const
{
    if (!m_folding.isEnabled())
        return -1;
    const int docY = y + verticalScrollBar()->value();
    const QAbstractTextDocumentLayout *layout = document()->documentLayout();
    for (QTextBlock block = document()->begin(); block.isValid();
         block = block.next()) {
        if (!block.isVisible())
            continue;
        const QRectF rect = layout->blockBoundingRect(block);
        if (rect.top() > docY)
            break;
        if (docY >= rect.top() && docY < rect.bottom()) {
            const int blockNumber = block.blockNumber();
            return m_folding.hasFoldAt(blockNumber) ? blockNumber : -1;
        }
    }
    return -1;
}

void TextEditLineNumbers::toggleFoldAtBlock(int blockNumber)
{
    if (!m_folding.isEnabled() || blockNumber < 0)
        return;
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        updateFolds();
    }
    if (!m_folding.hasFoldAt(blockNumber))
        return;
    // Toggling never moves the text cursor: it keeps its document position
    // (line and column), even when its line becomes hidden by the fold.
    applyFoldChange([this, blockNumber]() {
        m_folding.toggle(blockNumber);
    });
}

void TextEditLineNumbers::toggleFoldAtCursor()
{
    if (!m_folding.isEnabled())
        return;
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        updateFolds();
    }
    const QTextBlock block = textCursor().block();
    if (!block.isValid())
        return;
    const int blockNumber = block.blockNumber();
    if (!block.isVisible()) {
        // The cursor stayed on its line inside a folded region: toggling
        // reveals the region instead of doing nothing.
        applyFoldChange([this, blockNumber]() {
            m_folding.unfoldContaining(blockNumber);
        });
        return;
    }
    if (m_folding.hasFoldAt(blockNumber))
        toggleFoldAtBlock(blockNumber);
}

void TextEditLineNumbers::foldAll()
{
    if (!m_folding.isEnabled())
        return;
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        updateFolds();
    }
    // Keep the cursor at its document position; folding must not change the
    // cursor line.
    applyFoldChange([this]() {
        m_folding.foldAll();
    });
}

void TextEditLineNumbers::unfoldAll()
{
    if (!m_folding.isEnabled())
        return;
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        updateFolds();
    }
    applyFoldChange([this]() {
        m_folding.unfoldAll();
    });
    ensureCursorVisible();
}

void TextEditLineNumbers::resetFoldingState()
{
    m_foldTimer.stop();
    applyFoldChange([this]() {
        m_folding.clearState();
    });
}

void TextEditLineNumbers::applyFoldChange(const std::function<void()> &change)
{
    if (m_applyingFolds) {
        change();
        return;
    }
    m_applyingFolds = true;
    QScrollBar *vertical = verticalScrollBar();
    QScrollBar *horizontal = horizontalScrollBar();
    const int verticalValue = vertical->value();
    const int horizontalValue = horizontal->value();
    change();
    vertical->setValue(verticalValue);
    horizontal->setValue(horizontalValue);
    m_applyingFolds = false;
    if (lineNumberArea != nullptr)
        lineNumberArea->update();
    viewport()->update();
}

void TextEditLineNumbers::updateFolds()
{
    if (!m_folding.isEnabled())
        return;
    applyFoldChange([this]() {
        m_folding.update();
    });
    // Editing inside a collapsed region (for example Enter on a collapsed
    // header line) must reveal the new line instead of hiding the cursor.
    const QTextBlock block = textCursor().block();
    if (block.isValid() && !block.isVisible()) {
        const int blockNumber = block.blockNumber();
        applyFoldChange([this, blockNumber]() {
            m_folding.unfoldContaining(blockNumber);
        });
    }
    ensureCursorVisible();
    updateLineArea();
}

void TextEditLineNumbers::onContentsChange(int position, int charsRemoved,
                                           int charsAdded)
{
    Q_UNUSED(position);
    if (m_applyingFolds || !m_folding.isEnabled())
        return;
    if (charsRemoved == 0 && charsAdded == 0)
        return;
    m_foldTimer.start();
}

void TextEditLineNumbers::onCursorPositionChanged()
{
    if (m_applyingFolds || m_handlingKeyPress || !m_folding.isEnabled())
        return;
    const QTextBlock block = textCursor().block();
    if (!block.isValid() || block.isVisible())
        return;
    // A programmatic jump (goto line, find, error line, ...) landed in a
    // folded region: expand the regions hiding it so the cursor is visible.
    const int blockNumber = block.blockNumber();
    if (m_foldTimer.isActive()) {
        m_foldTimer.stop();
        applyFoldChange([this]() {
            m_folding.update();
        });
    }
    applyFoldChange([this, blockNumber]() {
        m_folding.unfoldContaining(blockNumber);
    });
    ensureCursorVisible();
}

void TextEditLineNumbers::paintEvent(QPaintEvent *event)
{
    QTextEdit::paintEvent(event);
    if (!m_folding.isEnabled())
        return;
    QPainter painter(viewport());
    QColor color = palette().color(QPalette::Text);
    color.setAlpha(150);
    painter.setPen(color);
    const QFont editorFont = font();
    painter.setFont(editorFont);
    const QFontMetrics metrics(editorFont);
    const QRect viewportRect = viewport()->rect();
    for (const FoldRegion &region : m_folding.regions()) {
        if (!region.collapsed)
            continue;
        const QTextBlock block = document()->findBlockByNumber(region.openerBlock);
        if (!block.isValid() || !block.isVisible())
            continue;
        QTextCursor endCursor(block);
        endCursor.movePosition(QTextCursor::EndOfBlock);
        const QRect endRect = cursorRect(endCursor);
        if (!viewportRect.intersects(endRect))
            continue;
        painter.drawText(QPointF(endRect.left() + 2,
                                 endRect.top() + metrics.ascent()),
                         u" ..."_s);
    }
}

bool TextEditLineNumbers::adjustCursorAfterKey(QKeyEvent *event, int originalColumn)
{
    const int key = event->key();
    QTextCursor cursor = textCursor();
    const QTextBlock block = cursor.block();
    if (!block.isValid() || block.isVisible())
        return false;

    const bool forward = (key == Qt::Key_Down || key == Qt::Key_PageDown
                          || key == Qt::Key_Right || key == Qt::Key_End);
    const bool backward = (key == Qt::Key_Up || key == Qt::Key_PageUp
                           || key == Qt::Key_Left || key == Qt::Key_Home);
    if (!forward && !backward)
        return false;
    QTextBlock target = block;
    if (forward) {
        while (target.isValid() && !target.isVisible())
            target = target.next();
    } else {
        while (target.isValid() && !target.isVisible())
            target = target.previous();
    }
    if (!target.isValid()) {
        // No visible block that way (a fold at the end/start of the document):
        // fall back to the nearest visible block in the other direction.
        target = block;
        if (forward) {
            target = target.previous();
            while (target.isValid() && !target.isVisible())
                target = target.previous();
        } else {
            target = target.next();
            while (target.isValid() && !target.isVisible())
                target = target.next();
        }
    }
    if (!target.isValid())
        return false;

    const bool vertical = (key == Qt::Key_Up || key == Qt::Key_Down
                           || key == Qt::Key_PageUp || key == Qt::Key_PageDown);
    int newPosition;
    if (vertical) {
        const int column = qBound(0, originalColumn,
                                  qMax(0, target.length() - 1));
        newPosition = target.position() + column;
    } else {
        newPosition = forward ? target.position()
                              : target.position() + qMax(0, target.length() - 1);
    }
    const bool hadSelection = cursor.hasSelection();
    const int anchor = cursor.anchor();
    cursor.setPosition(newPosition);
    if (hadSelection)
        cursor.setPosition(anchor, QTextCursor::KeepAnchor);
    setTextCursor(cursor);
    return true;
}

void TextEditLineNumbers::keyPressEvent(QKeyEvent *event)
{
    if (!m_folding.isEnabled()) {
        TextEditor::keyPressEvent(event);
        return;
    }
    const int key = event->key();
    const bool navigationKey = (key == Qt::Key_Up || key == Qt::Key_Down
            || key == Qt::Key_Left || key == Qt::Key_Right
            || key == Qt::Key_PageUp || key == Qt::Key_PageDown
            || key == Qt::Key_Home || key == Qt::Key_End);
    const QTextCursor cursorBefore = textCursor();
    const int originalColumn = cursorBefore.positionInBlock();
    const bool hadSelection = cursorBefore.hasSelection();

    // Editing that would delete into a hidden block (Backspace at the start of
    // the line after a fold, Delete at the end of the line before one): unfold
    // first so hidden text is not modified invisibly.
    if (!isReadOnly() && !hadSelection) {
        QTextBlock hiddenNeighbour;
        if (key == Qt::Key_Backspace && cursorBefore.atBlockStart())
            hiddenNeighbour = cursorBefore.block().previous();
        else if (key == Qt::Key_Delete && cursorBefore.atBlockEnd())
            hiddenNeighbour = cursorBefore.block().next();
        if (hiddenNeighbour.isValid() && !hiddenNeighbour.isVisible()) {
            if (m_foldTimer.isActive()) {
                m_foldTimer.stop();
                updateFolds();
            }
            const int hiddenNumber = hiddenNeighbour.blockNumber();
            applyFoldChange([this, hiddenNumber]() {
                m_folding.update();
                m_folding.unfoldContaining(hiddenNumber);
            });
        }
    }

    m_handlingKeyPress = true;
    TextEditor::keyPressEvent(event);
    if (navigationKey)
        adjustCursorAfterKey(event, originalColumn);
    m_handlingKeyPress = false;

    // Any other key that leaves the cursor on a hidden block (e.g. Enter on a
    // collapsed header line) reveals the region containing it.
    if (m_folding.isEnabled()) {
        const QTextBlock block = textCursor().block();
        if (block.isValid() && !block.isVisible()) {
            const int blockNumber = block.blockNumber();
            applyFoldChange([this, blockNumber]() {
                m_folding.unfoldContaining(blockNumber);
            });
        }
    }
}

void TextEditLineNumbers::changeEvent(QEvent *e)
{
    QTextEdit::changeEvent(e);
    // The widget style can change at runtime (Settings > General > Theme), and
    // the editor background is set through the palette (BaseView::setColors).
    // Keep the scrollbar look in sync; updateScrollBarStyle() does nothing when
    // the stylesheet already matches.
    if (e->type() == QEvent::StyleChange || e->type() == QEvent::PaletteChange)
        updateScrollBarStyle();
    // The gutter width depends on the font metrics: re-layout when the editor
    // font changes (Settings > Editor > Font size), otherwise the enlarged line
    // numbers are clipped by the old gutter width.
    if (e->type() == QEvent::FontChange) {
        updateMargins();
        lineNumberArea->update();
    }
}

int TextEditLineNumbers::getAreaWidth()
{
    int right_padding = lineNumberArea->padding();
    int left_padding  = lineNumberArea->padding();
    int numDigits = 4;
    // Use the same font the numbers are painted with, so the widest number
    // always fits (hinting makes the scaled font not exactly 0.8x the editor
    // font metrics).
    QFontMetrics numberMetrics(lineNumberArea->lineNumberFont());
    int oneDigit = numberMetrics.horizontalAdvance('9'_L1);
    int width = 0;
    if (m_folding.isEnabled())
        width += kFoldColumnWidth;
    if (m_lineAreaVisble)
        width += oneDigit * numDigits + left_padding + right_padding;
    return width;
}

void TextEditLineNumbers::resizeEvent(QResizeEvent *e)
{
	QTextEdit::resizeEvent(e);
    updateMargins(); // font might have changed, so the gutter width changed

}

void TextEditLineNumbers::setLineAreaVisible(bool visible)
{
	m_lineAreaVisble = visible;
    updateMargins();
}

void TextEditLineNumbers::markDebugLine(int line)
{
	m_debugLines.append(line);
	lineNumberArea->setDebugLines(m_debugLines);
}

void TextEditLineNumbers::unmarkDebugLine(int line)
{
	int index = m_debugLines.indexOf(line);
	if (index >= 0) {
		m_debugLines.remove(index);
	} else {
		qDebug() << "TextEditLineNumbers::unmarkDebugLine no marker at line " << line;
	}
	lineNumberArea->setDebugLines(m_debugLines);
	updateLineArea();
}

void TextEditLineNumbers::setCurrentDebugLine(int line)
{
	lineNumberArea->setCurrentDebugLine(line);
	updateLineArea();
}

void TextEditLineNumbers::updateLineArea(int)
{
	lineNumberArea->update();
}

void TextEditLineNumbers::updateLineArea()
{
	lineNumberArea->update();
}

void TextEditLineNumbers::setLineAreaColors(QColor foreground, QColor background,
                                            int contrast)
{
    lineNumberArea->setColors(foreground, background, contrast);
}

void TextEditLineNumbers::setEditorPadding(int padding)
{
    m_leftPadding = qMax(0, padding);
    updateMargins();
}

void TextEditLineNumbers::setEditorBackground(const QColor &color)
{
    paddingArea->setColor(color);
}

void TextEditLineNumbers::updateMargins()
{
    const QRect cr = contentsRect();
    const bool gutterVisible = m_lineAreaVisble || m_folding.isEnabled();
    const int gutterWidth = gutterVisible ? getAreaWidth() : 0;
    setViewportMargins(gutterWidth + m_leftPadding, 0, 0, 0);
    lineNumberArea->setVisible(gutterVisible);
    if (gutterVisible)
        lineNumberArea->setGeometry(cr.left(), cr.top(), gutterWidth, cr.height());
    paddingArea->setGeometry(cr.left() + gutterWidth, cr.top(),
                             m_leftPadding, cr.height());
    paddingArea->setVisible(m_leftPadding > 0);
}

void EditorPaddingArea::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), m_color);
}

QFont LineNumberArea::lineNumberFont() const
{
    QFont font = codeEditor->font();
    if (font.pointSizeF() > 0.0)
        font.setPointSizeF(qMax(1.0, font.pointSizeF() * m_lineNumbersSizeFactor));
    else if (font.pixelSize() > 0)
        font.setPixelSize(qMax(1, qRound(font.pixelSize() * m_lineNumbersSizeFactor)));
    return font;
}

void LineNumberArea::paintEvent(QPaintEvent *)
{
    if (!codeEditor->lineAreaVisble() && !codeEditor->foldingEnabled())
        return;
    const bool showNumbers = codeEditor->lineAreaVisble();
	QPainter painter(this);
    painter.fillRect(rect(), m_background);
	//code based partly on: http://john.nachtimwald.com/2009/08/15/qtextedit-with-line-numbers/
	QTextBlock block = codeEditor->document()->begin();
	int contents_y = codeEditor->verticalScrollBar()->value();
	int page_bottom = contents_y + codeEditor->viewport()->height();
	QTextBlock current_block = codeEditor->document()->findBlock(codeEditor->textCursor().position());

    // Blend the number colour towards the gutter background. 100 keeps the
    // full foreground colour, 0 makes the numbers disappear into the gutter.
    const qreal contrast = qBound(0, m_contrast, 100) / 100.0;
    const QColor numberColor(
                qRound(m_background.red()   + (m_foreground.red()   - m_background.red())   * contrast),
                qRound(m_background.green() + (m_foreground.green() - m_background.green()) * contrast),
                qRound(m_background.blue()  + (m_foreground.blue()  - m_background.blue())  * contrast));
    painter.setPen(numberColor);

    bool bold = false;
	QFont font = lineNumberFont();
    painter.setFont(font);
    auto width = codeEditor->getAreaWidth();
    auto metrics = codeEditor->fontMetrics();

    while (block.isValid()) {
        if (!block.isVisible()) {
            block = block.next();
            continue;
        }
		const int line_count = block.blockNumber() + 1;
		QString number = QString::number(line_count);
		const QRectF blockRect = codeEditor->document()->documentLayout()->blockBoundingRect(block);
		QPointF position = blockRect.topLeft();
		if (position.y() > page_bottom)
			break;
        int y = round(position.y()) - contents_y + metrics.ascent();
		if (y>=0) { // the line is visible
            if (codeEditor->foldingEnabled()
                    && codeEditor->hasFoldAtBlock(line_count - 1)) {
                const bool collapsed = codeEditor->isFoldCollapsed(line_count - 1);
                const bool hovered = m_hoverBlock == line_count - 1;
                painter.save();
                painter.setRenderHint(QPainter::Antialiasing, true);
                painter.setPen(Qt::NoPen);
                QColor foldColor = hovered ? m_foreground : numberColor;
                painter.setBrush(foldColor);
                const qreal cx = kFoldColumnWidth / 2.0;
                const qreal cy = blockRect.top() + blockRect.height() / 2.0 - contents_y;
                const qreal size = qMax<qreal>(2.5, qMin<qreal>(4.5, blockRect.height() / 4.0));
                QPolygonF triangle;
                if (collapsed) {
                    triangle << QPointF(cx - size * 0.55, cy - size)
                             << QPointF(cx - size * 0.55, cy + size)
                             << QPointF(cx + size * 0.75, cy);
                } else {
                    triangle << QPointF(cx - size, cy - size * 0.55)
                             << QPointF(cx + size, cy - size * 0.55)
                             << QPointF(cx, cy + size * 0.75);
                }
                painter.drawPolygon(triangle);
                painter.restore();
            }
            if (showNumbers) {
                painter.setPen(numberColor);
                if (block == current_block) {
                    bold = true;
                    font.setBold(true);
                    painter.setFont(font);
                }
                int x = width - painter.fontMetrics().horizontalAdvance(number) - m_padding;
                painter.drawText(x, y, number);
                if (bold) {
                    font.setBold(false);
                    painter.setFont(font);
                }
                if (m_debugLines.indexOf(line_count) >= 0) {
                    painter.setPen(QColor(Qt::red));
                    painter.setBrush(QColor(Qt::red));
                    int height = codeEditor->fontMetrics().ascent() ;
                    painter.drawEllipse(position.x(), y - height, height, height);
                    painter.setBrush(QBrush());
                    painter.setPen(QColor(Qt::darkGray).darker()); // not exactly black
                }
                if (m_currentDebugLine >= 0 && line_count == m_currentDebugLine) {
                    // Small play marker for the current debug line. It used to be a
                    // PNG from the old "boring" icon theme, which no longer exists.
                    const qreal height = metrics.ascent();
                    QPolygonF marker;
                    marker << QPointF(position.x() + 1, y - height)
                           << QPointF(position.x() + 1 + height * 0.7, y - height / 2.0)
                           << QPointF(position.x() + 1, y);
                    painter.save();
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(QColor(Qt::red));
                    painter.drawPolygon(marker);
                    painter.restore();
                }
            }
		}
		block = block.next();
	}

    // A single-pixel separator between the gutter and the editor. There is no
    // margin between them any more, so this is the only divider.
    QColor separator = m_foreground;
    separator.setAlpha(60);
    painter.setPen(QPen(separator, 1));
    painter.drawLine(this->width() - 1, 0, this->width() - 1, this->height());
}

void LineNumberArea::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton
            && codeEditor->foldingEnabled()
            && event->position().x() <= codeEditor->foldColumnWidth()) {
        const int blockNumber =
                codeEditor->foldableBlockAtY(int(event->position().y()));
        if (blockNumber >= 0) {
            setHoverBlock(blockNumber);
            codeEditor->toggleFoldAtBlock(blockNumber);
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void LineNumberArea::mouseMoveEvent(QMouseEvent *event)
{
    const int blockNumber =
            (codeEditor->foldingEnabled()
             && event->position().x() <= codeEditor->foldColumnWidth())
            ? codeEditor->foldableBlockAtY(int(event->position().y())) : -1;
    setHoverBlock(blockNumber);
    if (blockNumber >= 0)
        setCursor(Qt::PointingHandCursor);
    else
        unsetCursor();
    QWidget::mouseMoveEvent(event);
}

void LineNumberArea::leaveEvent(QEvent *event)
{
    setHoverBlock(-1);
    unsetCursor();
    QWidget::leaveEvent(event);
}

void LineNumberArea::wheelEvent(QWheelEvent *event)
{
    // Behave exactly as if the wheel event happened over the editor text:
    // forward it to the editor's viewport (which handles scrolling and any
    // modifier-based zoom the same way).
    QWidget *viewport = codeEditor->viewport();
    if (viewport == nullptr) {
        QWidget::wheelEvent(event);
        return;
    }
    const QPointF viewportPos =
            viewport->mapFromGlobal(event->globalPosition().toPoint());
    QWheelEvent forwarded(viewportPos,
                          event->globalPosition(),
                          event->pixelDelta(),
                          event->angleDelta(),
                          event->buttons(),
                          event->modifiers(),
                          event->phase(),
                          event->inverted(),
                          event->source(),
                          event->pointingDevice());
    QCoreApplication::sendEvent(viewport, &forwarded);
    event->setAccepted(forwarded.isAccepted());
}

void LineNumberArea::setHoverBlock(int blockNumber)
{
    if (m_hoverBlock == blockNumber)
        return;
    m_hoverBlock = blockNumber;
    update();
}
