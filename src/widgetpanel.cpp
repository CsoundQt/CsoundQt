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

#include "widgetpanel.h"
#include "widgetlayout.h"
#include "dockpanelutils.h"

#include "csoundqt.h"

WidgetPanel::WidgetPanel(QWidget *parent)
	: QDockWidget(parent)
{
	setWindowTitle("Widgets");
	setProperty("csqtWidgetPanel", true);
	setMinimumSize(200, 140);
	//   connect(this,SIGNAL(dockLocationChanged(Qt::DockWidgetArea)), this, SLOT(dockLocationChanged(Qt::DockWidgetArea)));
	//connect(this,SIGNAL(topLevelChanged(bool)), this, SLOT(dockStateChanged(bool)));

	m_stack = new QStackedWidget(this);
	m_stack->show();
	setWidget(m_stack);

	// Keep the native title bar when docked alone or floating, but hide it
	// while this panel is tabified.
	new DockPanelUtils::TitleBarController(this);

	setMouseTracking(true);
}

WidgetPanel::~WidgetPanel()
{
}

void WidgetPanel::addWidgetLayout(WidgetLayout *w)
{
	QScrollArea *scrollArea;
	scrollArea = new PanelScrollArea(this);
	scrollArea->setWidget(w);
	scrollArea->setAutoFillBackground(true);
    scrollArea->setBackgroundRole(QPalette::Window);
	// Empty panel background belongs to the viewport, not to the (smaller)
	// contained layout. Forward its double click to the New Widget palette.
	scrollArea->viewport()->installEventFilter(new WidgetLayoutViewportFilter(w));
	scrollArea->viewport()->setAcceptDrops(true);
	// The layout can be smaller than the dock's viewport. Track mouse moves on
	// the viewport too so the _Mouse* channels keep updating over the empty
	// panel background.
	scrollArea->viewport()->setMouseTracking(true);
	m_stack->addWidget(scrollArea);
	m_stack->setFocusProxy(w);
	scrollArea->setFocusProxy(w);
	//    QHBoxLayout *l = new QHBoxLayout(this);
	//    l->addWidget(scrollArea);
	//    stack->setLayout(l);
	connect(scrollArea->horizontalScrollBar(), SIGNAL(valueChanged(int)),
			this, SLOT(scrollBarMoved(int)));
	connect(scrollArea->verticalScrollBar(), SIGNAL(valueChanged(int)),
			this, SLOT(scrollBarMoved(int)));
	w->setContained(true);
	// The geometry stored in the document describes a floating panel. A docked
	// panel is positioned and sized by QMainWindow, so moving it here would
	// make it jump to the document's saved coordinates (often the top-left of
	// the main window) until the dock layout snaps it back on the next event
	// loop pass. That momentary jump is visible as a one-frame flash when
	// switching document tabs.
	if (isFloating())
		this->setGeometry(w->getOuterGeometry());
	w->blockSignals(true);
	w->adjustLayoutSize();
	w->show();
	scrollArea->show();
	w->blockSignals(false);
}

WidgetLayout * WidgetPanel::takeWidgetLayout(QRect outerGeometry)
{
	//  qDebug() << "WidgetPanel::takeWidgetLayout()";
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (!s) // scroll area is sometimes null during startup and shutdown
        return nullptr;
    // This transfers ownership of the widget to the caller
    WidgetLayout *w = (WidgetLayout *) s->takeWidget();
    if (w != nullptr) {
		w->setOuterGeometry(outerGeometry);
		w->setContained(false);  // Must set before removing from container to get background
		disconnect(w, SIGNAL(selection(QRect)), 0, 0);
	}
	m_stack->removeWidget(s);
	delete s;
	return w;
}

QRect WidgetPanel::getOuterGeometry()
{
	QRect g;
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (s){
		if (x() >= 0 && y() >= 0) {
			g = this->geometry();
		}
	}
	return g;
}

void WidgetPanel::closeEvent(QCloseEvent * /*event*/)
{
	emit Close(false);
}

void WidgetPanel::showEvent(QShowEvent *event)
{
	QDockWidget::showEvent(event);
	// The widget layout is populated while this panel is still hidden (e.g. when
	// a document is opened or restored), so the scroll area viewport is only
	// provisional at that point and the contained layout is never re-sized once
	// the panel becomes visible. Re-synchronise here, otherwise the layout can be
	// shown with a stale size/position until some other event forces a relayout.
	QScrollArea *s = qobject_cast<QScrollArea *>(m_stack->currentWidget());
	if (s == nullptr) {
		return;
	}
	if (WidgetLayout *w = qobject_cast<WidgetLayout *>(s->widget())) {
		w->adjustLayoutSize();
		w->show();
	}
	s->show();
	// Drop any scroll offset left over from the hidden state so the layout is
	// displayed from its origin.
	s->horizontalScrollBar()->setValue(0);
	s->verticalScrollBar()->setValue(0);
	s->viewport()->update();
}

void WidgetPanel::contextMenuEvent(QContextMenuEvent *event)
{
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	WidgetLayout *w = s ? qobject_cast<WidgetLayout *>(s->widget()) : nullptr;
	if (w != nullptr) {
		if (w->shouldSuppressContextMenu()) {
			event->accept();
			return;
		}
		// Includes the Float/Dock panel action (see WidgetLayout::createContextMenu)
		w->createContextMenu(event);
		return;
	}
	// No layout (e.g. during startup/shutdown): still offer the panel actions.
	QMenu menu;
	DockPanelUtils::addPanelActions(this, menu);
	menu.exec(event->globalPos());
}

void WidgetPanel::showBackgroundContextMenu(const QPoint &globalPos)
{
	QScrollArea *s = qobject_cast<QScrollArea *>(m_stack->currentWidget());
	WidgetLayout *w = s ? qobject_cast<WidgetLayout *>(s->widget()) : nullptr;
	if (w == nullptr) {
		QMenu menu;
		DockPanelUtils::addPanelActions(this, menu);
		menu.exec(globalPos);
		return;
	}
	if (w->shouldSuppressContextMenu())
		return;

	// The dock tab lies outside the widget layout. Insert new widgets at the
	// centre of the visible layout instead of using the tab position.
	const QRect layoutGlobal(w->mapToGlobal(QPoint(0, 0)), w->size());
	const QRect viewportGlobal(s->viewport()->mapToGlobal(QPoint(0, 0)),
	                           s->viewport()->size());
	const QRect visible = layoutGlobal.intersected(viewportGlobal);
	const QPoint target = !visible.isEmpty() ? visible.center()
	                                        : layoutGlobal.center();
	w->createContextMenu(w->mapFromGlobal(target), globalPos);
}

void WidgetPanel::mousePressEvent(QMouseEvent * event)
{
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (!s) // scroll area is sometimes null during startup and shutdown
		return;
	static_cast<WidgetLayout *>(s->widget())->mousePressEventParent(event);
}

void WidgetPanel::mouseReleaseEvent(QMouseEvent * event)
{
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (!s) // scroll area is sometimes null during startup and shutdown
		return;
	static_cast<WidgetLayout *>(s->widget())->mouseReleaseEventParent(event);
}

void WidgetPanel::mouseMoveEvent(QMouseEvent * event)
{
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (!s) // scroll area is sometimes null during startup and shutdown
		return;
	WidgetLayout *w  = static_cast<WidgetLayout *>(s->widget());
    if (w != nullptr) {
		w->mouseMoveEventParent(event);
	}
}

void WidgetPanel::scrollBarMoved(int /*value*/)
{
	QScrollArea *s = (QScrollArea*) m_stack->currentWidget();
	if (!s) // scroll area is sometimes null during startup and shutdown
		return;
	int v = s->verticalScrollBar()->value();
	int h = s->horizontalScrollBar()->value();
	static_cast<WidgetLayout *>(s->widget())->setMouseOffset(h, v);
}
