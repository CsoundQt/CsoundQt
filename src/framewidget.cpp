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

#include "framewidget.h"
#include "qutewidget.h"

#include <QApplication>
#include <QColor>
#include <QFontMetrics>
#include <QPainter>
#include <QStringList>
using namespace Qt::StringLiterals;

// Grab zones at the bottom-right and top-left corners of an edit-mode frame.
// The zones shrink for very small widgets so that both always fit without
// overlapping. The visible 6x6 square is drawn only for selected widgets.
static constexpr int kResizeHitSize = 8;
static constexpr int kResizeHandleSize = 8;
static constexpr int kResizeHandleBorder = 1;         // px, opaque
static constexpr qreal kResizeHandleFillOpacity = 0.4;

// Default edit-frame colours, used until Settings/Widgets overrides them.
static const char *kDefaultFrameColorSelected = "#1e96f0";   // rgb(30, 150, 240)
static const char *kDefaultFrameColorUnselected = "#00bbbb"; // used to be "#008000"
static constexpr qreal kDefaultFrameOpacityUnselected = 0.8;

// Current edit-frame colours (a global setting). Unlike the unselected colour,
// the selected colour has no opacity; the resize handle is derived from it.
static QColor s_frameColorUnselected = [] {
    QColor c(kDefaultFrameColorUnselected);
    c.setAlphaF(kDefaultFrameOpacityUnselected);
    return c;
}();
static QColor s_frameColorSelected = QColor(kDefaultFrameColorSelected);

// Frame drawing constants.
static constexpr int kMinimumFrameSize = 2;
static constexpr int kFrameBorderWidth = 2;
static constexpr int kFrameInset = 1;
static constexpr int kMinResizeHandleSize = 1;

// Name/channel and shortcut badge appearance. The background alpha is scaled
// by the configurable opacity; the text is always fully opaque.
static constexpr qreal kMinNameOverlayOpacity = 0.0;
static constexpr qreal kMaxNameOverlayOpacity = 1.0;
static constexpr qreal kDefaultNameOverlayOpacity = 0.85;
static constexpr int kBadgeBackgroundAlpha = 200;
static constexpr int kBadgeTextAlpha = 240;
static constexpr double kBadgeFontSize = 7.0;
static constexpr double kBadgeVerticalFontSize = 6.0;
static constexpr double kBadgeCrispFontSize = 12.0;
static const char *kBadgeFontFamily = "Noto Sans";
static const char *kBadgeCrispFontFamily = "ProggyTinyTT";

// Badge layout, in pixels.
static constexpr int kBadgeOuterPadding = 0;
static constexpr int kBadgeInnerPadding = 2;
static constexpr int kBadgeReservedWidth = 4;
static constexpr int kBadgeMinLineHeight = 1;
static constexpr int kBadgeMinWidth = 24;
static constexpr int kBadgeVerticalThreshold = 32;
static constexpr int kBadgeVerticalMinHeight = 48;
static constexpr int kBadgeVerticalMinAvailable = 8;

double FrameWidget::s_nameOverlayOpacity = kDefaultNameOverlayOpacity;
bool FrameWidget::s_nameOverlayCrisp = false;

void FrameWidget::setNameOverlayOpacity(double opacity)
{
    s_nameOverlayOpacity = qBound(kMinNameOverlayOpacity, opacity,
                                  kMaxNameOverlayOpacity);
}

void FrameWidget::setNameOverlayCrisp(bool crisp)
{
    s_nameOverlayCrisp = crisp;
}

// Font used for the name/channel and shortcut badges. "Crisp" uses the
// bundled pixel font at a larger size and disables antialiasing on the
// painter as well; the normal look is a small bold Noto Sans.
static QFont nameOverlayFont(double size, bool bold)
{
    QFont font;
    if (FrameWidget::nameOverlayCrisp()) {
        font.setFamily(QString::fromLatin1(kBadgeCrispFontFamily));
        font.setPointSizeF(kBadgeCrispFontSize);
        font.setBold(false);
        font.setStyleStrategy(QFont::NoAntialias);
    } else {
        font.setFamily(QString::fromLatin1(kBadgeFontFamily));
        font.setPointSizeF(size);
        font.setBold(bold);
    }
    return font;
}

static bool nameOverlayAntialiasing()
{
    return !FrameWidget::nameOverlayCrisp();
}

int FrameWidget::nameOverlayLineHeight()
{
    const QFontMetrics metrics(nameOverlayFont(kBadgeFontSize, true));
    return qMax(kBadgeMinLineHeight, metrics.height());
}

static QColor badgeBackground()
{
    return QColor(0, 0, 0,
                  int(kBadgeBackgroundAlpha * FrameWidget::nameOverlayOpacity()));
}

static QColor badgeTextColor()
{
    return QColor(255, 255, 255, kBadgeTextAlpha);
}

QColor FrameWidget::frameColorUnselected() { return s_frameColorUnselected; }
QColor FrameWidget::frameColorSelected() { return s_frameColorSelected; }

void FrameWidget::setFrameColors(const QColor &unselected, const QColor &selected)
{
    if (unselected.isValid())
        s_frameColorUnselected = unselected;
    if (selected.isValid())
        s_frameColorSelected = selected;
}

// Effective corner zone size: the full size, but never more than half of either
// dimension, so the two zones can never overlap (at least 2 px for the minimum
// widget size).
static inline int resizeZoneSize(const QWidget *w)
{
    return qMin(kResizeHitSize, qMin(w->width()/2, w->height()/2));
}

// Visible handle size, clamped to the widget.
static inline int resizeHandleSize(const QWidget *w)
{
    return qMin(kResizeHandleSize, qMin(w->width(), w->height()));
}

static inline bool inResizeHitZoneBR(const QWidget *w, int x, int y)
{
    const int z = resizeZoneSize(w);
    return z > 0 && x >= w->width() - z && y >= w->height() - z;
}

static inline bool inResizeHitZoneTL(const QWidget *w, int x, int y)
{
    const int z = resizeZoneSize(w);
    return z > 0 && x < z && y < z;
}

FrameWidget::FrameWidget(QWidget* parent) : QFrame(parent)
{
	this->setMinimumSize(kMinimumFrameSize, kMinimumFrameSize);
	// m_widget is assigned by createEditFrame() (setWidget) after construction.
	m_widget = nullptr;
	m_resize = false;
	startx = starty = oldx = oldy = 0;
	// Invisible children that only provide the resize cursor at the two corners.
	// They ignore mouse events (the default), so press/move/release propagate to
	// this frame and drive the resize (see mouseMoveEvent()).
	m_resizeHitBR = new QWidget(this);
	m_resizeHitBR->setObjectName("resizeHitBR");
	m_resizeHitBR->setCursor(Qt::SizeFDiagCursor);
	m_resizeHitBR->setGeometry(width()-kResizeHitSize, height()-kResizeHitSize,
	                           kResizeHitSize, kResizeHitSize);
	m_resizeHitBR->show();
	m_resizeHitTL = new QWidget(this);
	m_resizeHitTL->setObjectName("resizeHitTL");
	m_resizeHitTL->setCursor(Qt::SizeFDiagCursor);
	m_resizeHitTL->setGeometry(0, 0, kResizeHitSize, kResizeHitSize);
	m_resizeHitTL->show();
	m_selected = false;
	m_selecting = false;
	m_changed = false;
	m_moving = false;
	m_resizeTopLeft = false;
	m_clickPending = false;
	m_dragStarted = false;
}

FrameWidget::~FrameWidget()
{
}

void FrameWidget::select()
{
	if (m_selected)
		return;
	m_selected = true;
    refreshFrameAppearance();
	emit widgetSelected(m_widget);
}

void FrameWidget::setSelected(bool status) {
    if(status) {
        this->select();
    } else
        this->deselect();
}

void FrameWidget::deselect()
{
	if (!m_selected)
		return;
	m_selected = false;
    refreshFrameAppearance();
	emit widgetUnselected(m_widget);
}

bool FrameWidget::isSelected()
{
	return m_selected;
}

void FrameWidget::refreshFrameAppearance()
{
    // Locked widgets get a dotted frame so it is obvious they cannot be moved.
    m_locked = m_widget && m_widget->property("CSQT_locked").toBool();
    update();
}

void FrameWidget::setShowNameOverlay(bool show)
{
    if (m_showNameOverlay == show)
        return;
    m_showNameOverlay = show;
    update();
}

void FrameWidget::paintNameOverlay(QPainter &painter)
{
    if (m_widget == nullptr)
        return;

    QStringList lines;
    const QString widgetName = m_widget->getWidgetName();
    if (!widgetName.isEmpty())
        lines << widgetName;

    const QString channel = m_widget->getChannelName();
    const QString channel2 = m_widget->getChannel2Name();
    QString channelLine;
    if (!channel.isEmpty() && !channel2.isEmpty())
        channelLine = channel + u" / "_s + channel2;
    else if (!channel.isEmpty())
        channelLine = channel;
    else
        channelLine = channel2;
    if (!channelLine.isEmpty() && channelLine != widgetName)
        lines << channelLine;

    if (lines.isEmpty())
        return;

    QFont font = nameOverlayFont(kBadgeFontSize, true);
    const QFontMetrics metrics(font);

    // The badge is flush with the widget's top-right corner, so it uses no
    // outer padding. A little internal padding keeps the glyphs off the edge.
    // When a panel-level overlay owns the badge, the frame can be larger than
    // the widget; the widget rectangle then decides the anchor and height,
    // while the extra room to the left lets a long name extend outside a tiny
    // widget instead of being dropped.
    const QRect area = m_badgeWidgetRect.isNull() ? rect() : m_badgeWidgetRect;
    const int areaRight = area.x() + area.width();
    const bool anchorLeft = m_badgeAnchor == BadgeAnchor::Left;
    const int maxWidth = anchorLeft
            ? width() - area.x() - 2 * kBadgeOuterPadding
            : areaRight - 2 * kBadgeOuterPadding;
    const int lineHeight = qMax(kBadgeMinLineHeight, metrics.height());
    const int maxLines = (area.height() - 2 * kBadgeOuterPadding) / lineHeight;


    // Narrow widgets (typically vertical sliders) have no room for a
    // horizontal badge. Draw a single line down the right edge instead.
    if (area.width() < kBadgeVerticalThreshold
            && area.height() >= kBadgeVerticalMinHeight) {
        QFont verticalFont = nameOverlayFont(kBadgeVerticalFontSize, true);
        const QFontMetrics verticalMetrics(verticalFont);
        const int thickness = verticalMetrics.height() + kBadgeInnerPadding;
        const int available = area.height() - 2 * kBadgeOuterPadding
                - kBadgeReservedWidth;
        if (area.width() - 2 * kBadgeOuterPadding < thickness
                || available < kBadgeVerticalMinAvailable)
            return;
        const QString text = verticalMetrics.elidedText(
                    lines.join(u": "_s), Qt::ElideRight,
                    available);
        if (text.isEmpty())
            return;
        const int textWidth = verticalMetrics.horizontalAdvance(text);

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, nameOverlayAntialiasing());
        painter.translate(areaRight - kBadgeOuterPadding,
                          area.y() + kBadgeOuterPadding);
        painter.rotate(90);
        const QRect box(0, 0, textWidth + kBadgeReservedWidth, thickness);
        painter.setPen(Qt::NoPen);
        painter.setBrush(badgeBackground());
        painter.drawRect(box);
        painter.setFont(verticalFont);
        painter.setPen(badgeTextColor());
        painter.drawText(box.adjusted(kBadgeInnerPadding, 0,
                                      -kBadgeInnerPadding, 0),
                         Qt::AlignLeft | Qt::AlignVCenter, text);
        painter.restore();
        return;
    }

    if (maxWidth < kBadgeMinWidth || maxLines < 1)
        return;
    if (lines.size() > maxLines)
        lines = lines.mid(0, maxLines);

    QStringList elided;
    int textWidth = 0;
    for (const QString &line : lines) {
        const QString text = metrics.elidedText(line, Qt::ElideRight,
                                                maxWidth - kBadgeReservedWidth);
        elided << text;
        textWidth = qMax(textWidth, metrics.horizontalAdvance(text));
    }
    if (elided.isEmpty())
        return;

    const int boxWidth = qMin(maxWidth, textWidth + kBadgeReservedWidth);
    const QRect box(anchorLeft ? area.x() + kBadgeOuterPadding
                               : areaRight - boxWidth,
                    area.y() + kBadgeOuterPadding, boxWidth,
                    elided.size() * lineHeight + kBadgeReservedWidth);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, nameOverlayAntialiasing());
    painter.setPen(Qt::NoPen);
    painter.setBrush(badgeBackground());
    painter.drawRect(box);

    painter.setFont(font);
    painter.setPen(badgeTextColor());
    int y = box.top() + kBadgeInnerPadding;
    for (const QString &line : elided) {
        painter.drawText(QRect(box.left() + kBadgeInnerPadding, y,
                               box.width() - 2 * kBadgeInnerPadding, lineHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, line);
        y += lineHeight;
    }
    painter.restore();
}

void FrameWidget::paintShortcutOverlay(QPainter &painter)
{
	if (m_widget == nullptr)
		return;
	const QString shortcut = m_widget->property("CSQT_keyboardShortcut").toString();
	if (shortcut.isEmpty())
		return;

	QFont font = nameOverlayFont(kBadgeFontSize, true);
	const QFontMetrics metrics(font);
	const QRect area = m_badgeWidgetRect.isNull() ? rect() : m_badgeWidgetRect;
	const QString text = metrics.elidedText(shortcut, Qt::ElideRight,
	                                       qMax(0, area.width() - kBadgeReservedWidth));
	if (text.isEmpty())
		return;
	const int lineHeight = qMax(kBadgeMinLineHeight, metrics.height());
	const int boxWidth = qMin(area.width(), metrics.horizontalAdvance(text)
	                          + kBadgeReservedWidth);
	const QRect box(area.x(),
	                qMax(area.y(), area.y() + area.height() - lineHeight
	                     - kBadgeInnerPadding),
	                boxWidth, lineHeight + kBadgeInnerPadding);

	painter.save();
	painter.setRenderHint(QPainter::Antialiasing, nameOverlayAntialiasing());
	painter.setPen(Qt::NoPen);
	painter.setBrush(badgeBackground());
	painter.drawRect(box);
	painter.setFont(font);
	painter.setPen(badgeTextColor());
	painter.drawText(box.adjusted(kBadgeInnerPadding, 0,
	                              -kBadgeInnerPadding, 0),
	                 Qt::AlignLeft | Qt::AlignVCenter, text);
	painter.restore();
}

void FrameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    // Draw the frame directly. A style sheet per frame (or even one inherited
    // from the panel) makes creating hundreds of frames very slow, because Qt
    // resolves and applies the sheet for every widget.
    QPainter painter(this);
    const QColor frameColor = m_selected ? s_frameColorSelected : s_frameColorUnselected;
    if (m_locked) {
        // Locked widgets keep a patterned frame so the state stays visible
        // when they are selected: dotted when idle, dashed for the selection.
        QPen pen(frameColor);
        pen.setWidth(kFrameBorderWidth);
        pen.setStyle(m_selected ? Qt::DashLine : Qt::DotLine);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect().adjusted(kFrameInset, kFrameInset,
                                         -kFrameInset, -kFrameInset));
    } else {
        // Fill non-overlapping strips instead of stroking a thick rectangle:
        // QPainter's rasterized 2 px pen can omit the lower-left corner pixel.
        const int topHeight = qMin(kFrameBorderWidth, height());
        const int bottomY = qMax(topHeight, height() - kFrameBorderWidth);
        const int leftWidth = qMin(kFrameBorderWidth, width());
        const int rightX = qMax(leftWidth, width() - kFrameBorderWidth);
        painter.fillRect(QRect(0, 0, width(), topHeight), frameColor);
        painter.fillRect(QRect(0, bottomY, width(), height() - bottomY), frameColor);
        painter.fillRect(QRect(0, topHeight, leftWidth, bottomY - topHeight), frameColor);
        painter.fillRect(QRect(rightX, topHeight, width() - rightX, bottomY - topHeight),
                         frameColor);
    }

    if (m_showNameOverlay) {
        paintNameOverlay(painter);
        paintShortcutOverlay(painter);
    }

    if (m_selected) {
        const int size = resizeHandleSize(this);
        if (size <= kMinResizeHandleSize)
            return;
        QColor fill = s_frameColorSelected;
        fill.setAlphaF(kResizeHandleFillOpacity);
        QPen borderPen(s_frameColorSelected);
        borderPen.setWidth(kResizeHandleBorder);
        painter.setPen(borderPen);
        painter.setBrush(fill);
        painter.drawRect(QRect(0, 0, size, size));
        painter.drawRect(QRect(width() - size, height() - size,
                               size, size));
    }
}

void FrameWidget::contextMenuEvent(QContextMenuEvent *event)
{
	emit(popUpMenu(event->globalPos()));
}

void FrameWidget::beginRubberBand(const QPoint &globalPos,
                                  Qt::KeyboardModifiers modifiers)
{
	m_selecting = true;
	m_selectionDragged = false;
	m_pressModifiers = modifiers;
	m_wasSelectedAtPress = isSelected();
	m_selectionPressGlobal = globalPos;
	emit selectionStarted(globalPos);
}

void FrameWidget::applyClickSelection()
{
	if (m_pressModifiers & Qt::ControlModifier) {
		// Plain Ctrl-click: toggle this widget, leaving the others untouched.
		this->setSelected(!this->isSelected());
	}
	else if (m_pressModifiers & Qt::ShiftModifier) {
		// Shift-click without dragging: add this widget to the selection.
		this->select();
	}
	else if (!m_wasSelectedAtPress) {
		// A plain click on an unselected widget replaces the selection.
		// Clicking a widget that is already selected keeps the group untouched.
		emit deselectAllSignal();
		this->select();
	}
}

void FrameWidget::mousePressEvent ( QMouseEvent * event )
{
	if ((event->button() & Qt::LeftButton)
			&& (event->modifiers() & Qt::AltModifier)) {
		// Alt+click cycles the selection through the widgets stacked under the
		// cursor, going one level deeper each time.
		emit selectThrough(event->globalPosition().toPoint());
		event->accept();
		return;
	}
	if ((event->button() & Qt::LeftButton)
			&& (event->modifiers() & Qt::ShiftModifier)) {
		// Shift+click starts a rubber-band selection that is driven by the
		// parent layout. The frame keeps the mouse grab (accepts the event) so
		// it receives the move events and forwards them. A press that is
		// released without dragging adds this widget to the selection instead.
		beginRubberBand(event->globalPosition().toPoint(), event->modifiers());
		event->accept();
		return;
	}
	// A selected widget may handle the click itself. The tab container uses
	// this to switch tabs in edit mode instead of starting a move.
	if (isSelected() && m_widget != nullptr
	        && m_widget->editModeClick(event->position().toPoint())) {
		event->accept();
		return;
	}
	QFrame::mousePressEvent(event);
	this->setFocus(Qt::MouseFocusReason);
	if (event->button() & Qt::LeftButton) {
		const QPoint localPos = event->position().toPoint();
		startx = localPos.x();
		starty = localPos.y();
		oldx = localPos.x();
		oldy = localPos.y();
		// Ctrl-drag works like a normal drag outside the resize corners, and
		// constrains a resize to one axis on them. Selection is resolved later
		// (see mouseMoveEvent/mouseReleaseEvent) so that a Ctrl-drag does not
		// unselect.
		m_pressModifiers = event->modifiers();
		m_wasSelectedAtPress = isSelected();
		m_clickPending = true;
		m_dragStarted = false;
		if (inResizeHitZoneBR(this, startx, starty)) {
			m_resize = true;
			m_resizeTopLeft = false;
		}
		else if (inResizeHitZoneTL(this, startx, starty)) {
			m_resize = true;
			m_resizeTopLeft = true;
		}
		else {
			m_resize = false;
			m_resizeTopLeft = false;
		}
		m_moving = !m_resize;
		m_lastGlobal = event->globalPosition().toPoint();
		m_resizeStartGlobal = m_lastGlobal;
		m_resizeAxis = ResizeAxis::None;
		// A locked widget cannot be moved. A press away from the resize corners
		// starts a rubber-band selection so a drag inside it still selects the
		// surrounding widgets. The locked widget itself is selected only on
		// release, and only if the gesture was a click rather than a drag.
		if (m_locked && !m_resize) {
			m_moving = false;
			m_clickPending = false;
			beginRubberBand(event->globalPosition().toPoint(),
			                event->modifiers());
			event->accept();
			return;
		}
	}
	event->accept(); //to avoid propagation of the event to parent widgets
}

void FrameWidget::mouseReleaseEvent ( QMouseEvent * event )
{
	if (m_selecting && (event->button() & Qt::LeftButton)) {
		const bool dragged = m_selectionDragged;
		m_selecting = false;
		m_selectionDragged = false;
		emit selectionFinished();
		if (!dragged) {
			// The rubber band never moved, so this was a click. Resolve it on
			// release instead of having selected the widget on press.
			applyClickSelection();
		}
		event->accept();
		return;
	}
	QFrame::mouseReleaseEvent(event);
	if (m_clickPending && !m_dragStarted) {
		// The press did not turn into a drag or a resize: resolve the click now.
		applyClickSelection();
	}
	m_clickPending = false;
	m_dragStarted = false;
	m_resize = false;
	m_moving = false;
	emit mouseReleased();
	event->accept(); //to avoid propagation of the event to parent widgets
}

void FrameWidget::mouseMoveEvent (QMouseEvent* event)
{
    // Mouse tracking is off, so this only runs while a button is held. Guard
    // anyway: a stale flag (missed release) must never move/resize on hover.
    const bool leftDown = event->buttons() & Qt::LeftButton;
    if (!leftDown) {
        m_resize = false;
        m_moving = false;
    }
    if (m_selecting) {
        if (leftDown) {
            if (!m_selectionDragged) {
                const QPoint delta = event->globalPosition().toPoint()
                        - m_selectionPressGlobal;
                if (delta.manhattanLength() > QApplication::startDragDistance())
                    m_selectionDragged = true;
            }
            if (m_selectionDragged)
                emit selectionMoved(event->globalPosition().toPoint());
        }
        return;
    }
    if (!leftDown || (!m_resize && !m_moving)) {
        return;
    }
    if (!m_dragStarted) {
        // The press is now a drag rather than a click. Bring the widget into
        // the selection before moving/resizing it, so dragging an unselected
        // widget still moves it. Locked non-resize drags never get here: they
        // are handled as a rubber band above.
        m_dragStarted = true;
        if (!isSelected()) {
            emit deselectAllSignal();
            this->select();
        }
    }
    if (m_resize) {
        // Use global coordinates: when resizing from the top-left the frame
        // itself moves, so frame-local deltas would cancel out.
        const QPoint global = event->globalPosition().toPoint();
        const QPoint total = global - m_resizeStartGlobal;
        // Fix the constrained axis as soon as the drag has a direction. Once
        // chosen it stays fixed for the rest of the gesture, so the resize
        // cannot flip between axes while the mouse jitters.
        if (m_resizeAxis == ResizeAxis::None && (total.x() != 0 || total.y() != 0)) {
            if (total.x() != 0 && total.y() != 0) {
                m_resizeAxis = qAbs(total.x()) >= qAbs(total.y())
                        ? ResizeAxis::Horizontal : ResizeAxis::Vertical;
            } else if (total.x() != 0) {
                m_resizeAxis = ResizeAxis::Horizontal;
            } else {
                m_resizeAxis = ResizeAxis::Vertical;
            }
        }
        QPoint d = global - m_lastGlobal;
        if (event->modifiers() & Qt::ControlModifier) {
            if (m_resizeAxis == ResizeAxis::Horizontal)
                d.setY(0);
            else if (m_resizeAxis == ResizeAxis::Vertical)
                d.setX(0);
        }
        m_lastGlobal = global;
        const QPair<int, int> pair(d.x(), d.y());
        if (m_resizeTopLeft)
            emit resizedTopLeft(pair);
        else
            emit resized(pair);
	}
	else {
		// A locked widget (labels) keeps its position when dragged.
		if (m_widget->property("CSQT_locked").toBool()) {
			return;
		}
		const QPoint localPos = event->position().toPoint();
		QPair<int, int> pair(localPos.x() - startx, localPos.y() - starty);
		emit moved(pair);
	}
	oldx = event->position().x();
	oldy = event->position().y();
	m_widget->markChanged();
	m_changed = true;
}

void FrameWidget::mouseDoubleClickEvent (QMouseEvent * event)
{
	event->accept();
	emit editWidget();
}

void FrameWidget::resizeEvent (QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	// Cursor zones on top: full size normally, scaled down for very small widgets.
	const int z = resizeZoneSize(this);
	m_resizeHitBR->setGeometry(width()-z, height()-z, z, z);
	m_resizeHitBR->raise();
	m_resizeHitTL->setGeometry(0, 0, z, z);
	m_resizeHitTL->raise();
}
