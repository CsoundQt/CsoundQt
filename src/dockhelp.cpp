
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

#include "dockhelp.h"
#include "ui_dockhelp.h"
#include "dockpanelutils.h"
#include "themedicons.h"

#include <QtWidgets>
#include <QMainWindow>
#include <QStatusBar>
#include <QFile>

using namespace Qt::StringLiterals;

static QIcon externalBrowserIcon(QWidget *widget)
{
    QIcon icon = QIcon::fromTheme(u"internet-web-browser"_s);
    if (icon.isNull())
        icon = QIcon::fromTheme(u"web-browser"_s);
    if (icon.isNull())
        icon = QIcon::fromTheme(u"applications-internet"_s);
    if (icon.isNull())
        icon = widget->style()->standardIcon(QStyle::SP_DialogOpenButton);
    return icon;
}

DockHelp::DockHelp(QWidget *parent)
	: QDockWidget(parent), ui(new Ui::DockHelp)
{
	ui->setupUi(this);
    setWindowTitle("Help"); // titlebar and overall layout
	setMinimumSize(400,200);

	// Keep the native title bar when docked alone or floating, but hide it
	// while this panel is tabified.
	new DockPanelUtils::TitleBarController(this);

	// LiteHtml viewer replaces the previous QtWebEngine view.
	m_view = new LiteHtmlView(this);
	ui->verticalLayout->addWidget(m_view);

    ui->backButton->setIcon(ThemedIcons::icon(":/themes/breeze/browse-prev.svg"));
    ui->forwardButton->setIcon(ThemedIcons::icon(":/themes/breeze/browse-next.svg"));
    ui->externalBrowserButton->setIcon(externalBrowserIcon(this));

    connect(ui->externalBrowserButton, &QToolButton::clicked,
            this, &DockHelp::openCurrentPageExternally);
    connect(ui->toggleFindButton, SIGNAL(toggled(bool)), this, SLOT(toggleFindBarVisible(bool)));
    connect(ui->backButton, SIGNAL(released()), this, SLOT(browseBack()));
	connect(ui->forwardButton, SIGNAL(released()), this, SLOT(browseForward()));
	connect(ui->homeToolButton, SIGNAL(released()), this, SLOT(showManual()));
	connect(ui->searchToolButton, &QToolButton::clicked, m_view, &LiteHtmlView::showSearchPanel);

	ui->findPreviousAct->setShortcut(QKeySequence::FindPrevious);
	ui->nextFindAct->setShortcut(QKeySequence::FindNext);
	connect(ui->findPreviousAct, &QAction::triggered, m_view, &LiteHtmlView::findPrevious);
	connect(ui->nextFindAct, &QAction::triggered, m_view, &LiteHtmlView::findNext);

    ui->toggleFindButton->setChecked(false);

	// Forward viewer signals to the host app.
	connect(m_view, &LiteHtmlView::externalLinkRequested, this, &DockHelp::requestExternalBrowser);
	connect(m_view, &LiteHtmlView::exampleFileRequested, this, &DockHelp::openManualExample);
	connect(m_view, &LiteHtmlView::statusMessage, this, [this](const QString &msg) {
		if (auto *mw = qobject_cast<QMainWindow *>(window()))
			mw->statusBar()->showMessage(msg, 5000);
	});
	connect(m_view, &LiteHtmlView::escapePressed, this, [this] { toggleFindBarVisible(false); });
	connect(m_view, &LiteHtmlView::browseBackRequested, this, &DockHelp::browseBack);
	connect(m_view, &LiteHtmlView::browseForwardRequested, this, &DockHelp::browseForward);

    auto updateExternalButton = [this]() {
        const QString path = m_view->currentPath();
        ui->externalBrowserButton->setEnabled(
                    !path.isEmpty()
                    && !path.startsWith(u"csoundqt-inline:"_s));
    };
    connect(m_view, &LiteHtmlView::historyChanged,
            this, updateExternalButton);
    updateExternalButton();
}


DockHelp::~DockHelp()
{
	delete ui;
}

bool DockHelp::hasFocus()
{
    // Focus may be on a descendant (e.g. the in-page find box or the search
    // panel), so check the whole widget subtree rather than just this dock.
    QWidget *focus = QApplication::focusWidget();
    return focus && (focus == this || isAncestorOf(focus));
}

void DockHelp::loadFile(QString fileName, QString anchor) {
    m_view->loadFile(fileName, anchor);
}

bool DockHelp::loadFileAsync(QString fileName, QString anchor) {
    return m_view->loadFileAsync(fileName, anchor);
}

void DockHelp::showHtml(const QString &title, const QString &html)
{
    const QString page = uR"(<!DOCTYPE html>
<html><head><meta charset="utf-8"></head><body>
<div dir="ltr"><h1>%1</h1>
%2
</div></body></html>)"_s.arg(title.toHtmlEscaped(), html);
    setWindowTitle(tr("Help: %1").arg(title));
    m_view->loadHtml(page);
}

void DockHelp::clear()
{
    m_view->clear();
}

void DockHelp::setIconTheme(QString theme)
{
    ui->backButton->setIcon(ThemedIcons::icon(QString(":/themes/%1/browse-prev.svg").arg(theme)));
    ui->forwardButton->setIcon(ThemedIcons::icon(QString(":/themes/%1/browse-next.svg").arg(theme)));
    ui->homeToolButton->setIcon(ThemedIcons::icon(QString(":/themes/%1/home.svg").arg(theme)));
    ui->toggleFindButton->setIcon(ThemedIcons::icon(QString(":/themes/%1/edit-find.svg").arg(theme)));
    ui->searchToolButton->setIcon(ThemedIcons::icon(QString(":/themes/%1/edit-find.svg").arg(theme)));
    ui->externalBrowserButton->setIcon(externalBrowserIcon(this));
}

void DockHelp::changeFontSize(int change)
{
    // Keyboard zoom (the application font-size actions): rebuild the page at
    // the new zoom directly instead of showing a scaled preview first.
    m_view->setZoomFactor(m_view->zoomFactor() + change * 0.1, true);
}

void DockHelp::resetFontSize()
{
    m_view->setZoomFactor(1.0, true);
}

void DockHelp::addSearchRoot(const QString &rootPath, const QString &label)
{
    m_view->addSearchRoot(rootPath, label);
}

void DockHelp::removeSearchRoot(const QString &rootPath)
{
    m_view->removeSearchRoot(rootPath);
}

void DockHelp::closeEvent(QCloseEvent * /*event*/)
{
	emit Close(false);
}

void DockHelp::showManual()
{
	this->setVisible(true);
	this->loadFile(docDir + "/indexall.html");
}


void DockHelp::showGen()
{
	this->setVisible(true);
	this->loadFile(docDir + "/reference/genRoutinesRef.html");
}

void DockHelp::showOverview()
{
	this->setVisible(true);
	this->raise();
	this->loadFile(docDir + "/opcodesQuickRef.html");
	this->focusText();
}

void DockHelp::
showOpcodeQuickRef()
{
	this->setVisible(true);
	this->loadFile(docDir + "/opcodesQuickRef.html");
}

void DockHelp::browseBack()
{
	m_view->back();
}

void DockHelp::browseForward()
{
	m_view->forward();
}

void DockHelp::openCurrentPageExternally()
{
    const QString path = m_view->currentPath();
    if (path.isEmpty() || path.startsWith(u"csoundqt-inline:"_s))
        return;
    emit requestExternalBrowser(QUrl::fromLocalFile(path));
}

void DockHelp::followLink(QUrl url)
{
	m_view->loadFile(url.toLocalFile());
}

void DockHelp::copy()
{
	m_view->copySelection();
}

void DockHelp::resizeEvent(QResizeEvent *e)
{
	QDockWidget::resizeEvent(e);
}

void DockHelp::contextMenuEvent(QContextMenuEvent *event)
{
	QMenu menu;
	DockPanelUtils::addPanelActions(this, menu);
	menu.exec(event->globalPos());
}


void DockHelp::focusText() {
    m_view->setFocus();
}

void DockHelp::keyPressEvent(QKeyEvent *event) {
    if(event->key() == Qt::Key_Escape) {
        toggleFindBarVisible(false);
    }
}

void DockHelp::toggleFindBarVisible(bool show) {
    ui->toggleFindButton->blockSignals(true);
    ui->toggleFindButton->setChecked(show);
    ui->toggleFindButton->blockSignals(false);
    if(show) {
        m_view->showFindBar();
    } else {
        m_view->clearFind();
    }
}

void DockHelp::findNext()
{
    m_view->findNext();
}

void DockHelp::findPrevious()
{
    m_view->findPrevious();
}
