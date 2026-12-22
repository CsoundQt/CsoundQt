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

#ifndef FRAMEWIDGET_H
#define FRAMEWIDGET_H

#include <QFrame>
#include <QWidget>
#include <QColor>

class QuteWidget;
class QPainter;

class FrameWidget : public QFrame
{
	Q_OBJECT
public:
	FrameWidget(QWidget* parent);
	~FrameWidget();

	void select();
	void deselect();
	bool isSelected();
    void setSelected(bool status);

	void setWidget(QuteWidget* widget) {m_widget = widget;}
	QuteWidget* getWidget() {return m_widget;}

	// Draw the widget name/channel as a small overlay while editing.
	void setShowNameOverlay(bool show);
	bool showNameOverlay() const { return m_showNameOverlay; }
	// The badge is normally drawn inside the frame, anchored at its top-right.
	// A panel-level overlay can make the frame larger than the widget so that a
	// badge can extend outside a tiny widget; this maps the widget rectangle
	// inside the frame. An empty rectangle means the whole frame is the widget.
	// Anchor::Left draws the badge from the widget's top-left edge toward the
	// right (used when there is no room to the left of the widget).
	enum class BadgeAnchor { Right, Left };
	void setBadgeWidgetRect(const QRect &rect,
	                        BadgeAnchor anchor = BadgeAnchor::Right)
	{
		m_badgeWidgetRect = rect;
		m_badgeAnchor = anchor;
	}
	// Height of one line of badge text. Used by the overlay to decide whether
	// a short widget needs its badge placed above it.
	static int nameOverlayLineHeight();

	// Edit-frame colours, set from Settings/Widgets. Static because the setting
	// is global; every frame reads the current values.
	static QColor frameColorUnselected();
	static QColor frameColorSelected();
	static void setFrameColors(const QColor &unselected, const QColor &selected);
	// Opacity of the name/channel badge background, shared by edit mode and
	// the name-overlay peek. The default is 0.85; 1.0 keeps the original
	// background. The text is always fully opaque.
	static void setNameOverlayOpacity(double opacity);
	static double nameOverlayOpacity() { return s_nameOverlayOpacity; }
	// Crisp badge text: ProggyTinyTT 12 without antialiasing. Otherwise the
	// badge uses Noto Sans 7, bold, with antialiasing.
	static void setNameOverlayCrisp(bool crisp);
	static bool nameOverlayCrisp() { return s_nameOverlayCrisp; }
	// Repaint after the selection or lock state changed.
	void refreshFrameAppearance();

protected:
	static double s_nameOverlayOpacity;
	static bool s_nameOverlayCrisp;

	void paintEvent(QPaintEvent *event) override;
	virtual void contextMenuEvent(QContextMenuEvent *event);
	virtual void mousePressEvent ( QMouseEvent * event );
	virtual void mouseReleaseEvent ( QMouseEvent * event );
	virtual void mouseMoveEvent (QMouseEvent* event);
	virtual void mouseDoubleClickEvent (QMouseEvent * event);
	virtual void resizeEvent (QResizeEvent* event);

protected:
	void paintNameOverlay(QPainter &painter);
	void paintShortcutOverlay(QPainter &painter);

private:
	// Start a rubber-band selection driven by the parent layout. Used by a
	// Shift+press and by a press anywhere inside a locked widget.
	void beginRubberBand(const QPoint &globalPos, Qt::KeyboardModifiers modifiers);
	// Resolve a press/release gesture as a click (no drag): plain click selects
	// this widget, Ctrl toggles it, Shift adds it to the selection.
	void applyClickSelection();

	int startx, starty, oldx, oldy;
	// Transparent children that only provide the diagonal resize cursor for the
	// bottom-right and top-left corners. They ignore mouse events, so the frame
	// still receives press/move/release and drives the resize.
	QWidget *m_resizeHitBR;
	QWidget *m_resizeHitTL;
	QuteWidget *m_widget;
	bool m_locked = false;
	bool m_resize;
	bool m_resizeTopLeft;
	bool m_moving;
	bool m_selecting;
	// True once a rubber-band drag actually moved; a bare click resolves to a
	// normal selection change instead.
	bool m_selectionDragged = false;
	QPoint m_selectionPressGlobal;
	// State captured at press so a click can be resolved on release, not on
	// press. A locked widget needs this: pressing it starts a rubber band, and
	// only a release without dragging should select it.
	Qt::KeyboardModifiers m_pressModifiers = Qt::NoModifier;
	bool m_wasSelectedAtPress = false;
	// True after a normal press so its release can resolve a click. Alt+press
	// and the rubber-band paths handle their own release instead.
	bool m_clickPending = false;
	bool m_selected;
	bool m_showNameOverlay = false;
	// Maps the widget inside the frame when the badge may extend outside it.
	QRect m_badgeWidgetRect;
	BadgeAnchor m_badgeAnchor = BadgeAnchor::Right;
	bool m_changed;
	bool m_dragStarted;
	QPoint m_lastGlobal;

	// Ctrl-constrained drag (move or resize): the axis is fixed for the whole
	// drag to the first coordinate that changed (or the larger one if both
	// changed at once). Ctrl is used because Shift starts a rubber-band
	// selection on press.
	enum class DragAxis { None, Horizontal, Vertical };
	QPoint m_dragStartGlobal;
	DragAxis m_dragAxis = DragAxis::None;

signals:
	void popUpMenu(QPoint pos);
	void deselectAllSignal();
	void moved(QPair<int, int>);
	void resized(QPair<int, int>);
	void resizedTopLeft(QPair<int, int>);
	void editWidget();
	void mouseReleased();  // When mouse released, send to set undo history
	void widgetSelected(QuteWidget *widget);
	void widgetUnselected(QuteWidget *widget);
	// Rubber-band selection forwarded to the layout (global screen coords).
	void selectionStarted(QPoint globalPos);
	void selectionMoved(QPoint globalPos);
	void selectionFinished();
	// Alt+click: select the next widget below the cursor.
	void selectThrough(QPoint globalPos);
};

#endif
