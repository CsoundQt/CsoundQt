/*
	Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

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

#include "opcodeinsertbar.h"

#include <QApplication>
#include <QCheckBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include "spinbox.h"

using namespace Qt::StringLiterals;

namespace {

constexpr int kDefaultInsertLines = 15;
constexpr int kMinInsertLines = 8;
constexpr int kMaxInsertLines = 100;
constexpr const char *kInsertLinesSetting = "Options/Editor/opcodeInsertLines";
constexpr const char *kInsertFullSetting = "Options/Editor/opcodeInsertFull";

} // namespace

namespace {

// opcodes.xml stores some descriptions with HTML entities (e.g. &#8220;)
// because the status bar renders them as rich text. The table shows plain
// text, so decode those while leaving ordinary descriptions untouched.
QString plainDescription(const QString &description)
{
	if (description.isEmpty())
		return {};
	if (!description.contains('&'_L1) && !description.contains('<'_L1))
		return description;
	return QTextDocumentFragment::fromHtml(description).toPlainText();
}

void appendVisibleItems(QTreeWidget *tree, QVector<QTreeWidgetItem *> &items)
{
	for (int i = 0; i < tree->topLevelItemCount(); ++i) {
		QTreeWidgetItem *item = tree->topLevelItem(i);
		items.append(item);
		if (item->isExpanded()) {
			for (int child = 0; child < item->childCount(); ++child)
				items.append(item->child(child));
		}
	}
}

} // namespace

OpcodeInsertBar::OpcodeInsertBar(QTextEdit *editor)
	: QFrame(editor), m_editor(editor)
{
	setObjectName("opcodeInsertBar");
	setFrameShape(QFrame::StyledPanel);
	setFrameShadow(QFrame::Raised);
	setAutoFillBackground(true);
	// The bar is a child of the (monospace) editor, from which it would inherit
	// the editor font. Use the normal UI font instead.
	setFont(QApplication::font());
	buildUi();

	if (m_editor) {
		m_editor->installEventFilter(this);
		if (m_editor->viewport())
			m_editor->viewport()->installEventFilter(this);
	}
	hide();
}

void OpcodeInsertBar::buildUi()
{
	auto *outer = new QVBoxLayout(this);
	outer->setContentsMargins(6, 4, 6, 4);
	outer->setSpacing(3);

	auto *searchRow = new QHBoxLayout;
	searchRow->setContentsMargins(0, 0, 0, 0);
	m_searchEdit = new QLineEdit(this);
	m_searchEdit->setPlaceholderText(tr("Insert opcode..."));
	m_searchEdit->setClearButtonEnabled(true);
	m_searchEdit->installEventFilter(this);
	searchRow->addWidget(m_searchEdit, 1);

	m_fullCheck = new QCheckBox(tr("Full"), this);
	m_fullCheck->setToolTip(tr("Match against the description and signatures also"));
	m_fullCheck->installEventFilter(this);
	searchRow->addWidget(m_fullCheck);

	auto *linesLabel = new QLabel(tr("Lines"), this);
	searchRow->addWidget(linesLabel);
	m_linesSpin = new CSpinBox(this);
	m_linesSpin->setObjectName(u"opcodeInsertLinesSpinBox"_s);
	m_linesSpin->setAccessibleName(tr("Lines"));
	m_linesSpin->setToolTip(tr("Maximum number of lines shown"));
	m_linesSpin->setRange(kMinInsertLines, kMaxInsertLines);
	m_linesSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	m_linesSpin->setKeyboardTracking(false);
	{
		QSettings settings("csoundqt", "csoundqt");
		const int lines = settings.value(kInsertLinesSetting,
		                                 kDefaultInsertLines).toInt();
		m_linesSpin->setValue(qBound(kMinInsertLines, lines, kMaxInsertLines));
		m_fullCheck->setChecked(settings.value(kInsertFullSetting, false).toBool());
	}
	searchRow->addWidget(m_linesSpin);
	outer->addLayout(searchRow);

	m_list = new QTreeWidget(this);
	m_list->setColumnCount(2);
	m_list->setHeaderHidden(true);
	m_list->setRootIsDecorated(true);
	m_list->setIndentation(14);
	m_list->setExpandsOnDoubleClick(false);
	m_list->setUniformRowHeights(true);
	m_list->setSelectionMode(QAbstractItemView::SingleSelection);
	m_list->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_list->setAllColumnsShowFocus(true);
	m_list->setTextElideMode(Qt::ElideRight);
	m_list->header()->setStretchLastSection(true);
	m_list->header()->setSectionResizeMode(0, QHeaderView::Fixed);
	m_list->header()->setSectionResizeMode(1, QHeaderView::Stretch);
	m_list->installEventFilter(this);
	outer->addWidget(m_list);

	updateListHeight();

	connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &) { refilter(); });
	connect(m_fullCheck, &QCheckBox::toggled, this, [this](bool checked) {
		QSettings settings("csoundqt", "csoundqt");
		settings.setValue(kInsertFullSetting, checked);
		refilter();
	});
	connect(m_linesSpin, QOverload<int>::of(&QSpinBox::valueChanged),
	        this, [this](int lines) {
		QSettings settings("csoundqt", "csoundqt");
		settings.setValue(kInsertLinesSetting, lines);
		updateListHeight();
		if (isVisible())
			reposition();
	});
	connect(m_list, &QTreeWidget::itemDoubleClicked, this,
	        [this](QTreeWidgetItem *, int) { acceptCurrent(); });
	// Only one opcode can be unfolded at a time: expanding one folds the
	// previously expanded opcode.
	connect(m_list, &QTreeWidget::itemExpanded, this,
	        [this](QTreeWidgetItem *expanded) {
		if (expanded == nullptr)
			return;
		if (m_expandedItem != nullptr && m_expandedItem != expanded)
			m_expandedItem->setExpanded(false);
		m_expandedItem = expanded;
	});
	connect(m_list, &QTreeWidget::itemCollapsed, this,
	        [this](QTreeWidgetItem *collapsed) {
		if (m_expandedItem == collapsed)
			m_expandedItem = nullptr;
	});
}

void OpcodeInsertBar::setOpcodes(const QVector<Entry> &opcodes)
{
	m_opcodes = opcodes;
	m_listDirty = true;
	int nameWidth = 0;
	const QFontMetrics metrics = m_list->fontMetrics();
	for (const Entry &entry : m_opcodes)
		nameWidth = qMax(nameWidth, metrics.horizontalAdvance(entry.name));
	// Keep the opcode column stable while filtering so the descriptions stay
	// aligned. The extra space accounts for the tree indentation/expand
	// indicator of opcodes that have variants.
	m_list->setColumnWidth(0, nameWidth + 36);
	if (isVisible())
		refilter();
}

void OpcodeInsertBar::showBar()
{
	if (!m_searchEdit->text().isEmpty())
		m_searchEdit->clear();
	if (m_listDirty)
		refilter();
	updateListHeight();
	show();
	raise();
	reposition();
	m_searchEdit->setFocus(Qt::ShortcutFocusReason);
}

void OpcodeInsertBar::hideBar()
{
	hide();
	if (m_editor)
		m_editor->setFocus(Qt::OtherFocusReason);
}

QString OpcodeInsertBar::currentOpcode() const
{
	QTreeWidgetItem *item = m_list->currentItem();
	if (item == nullptr || item->isHidden())
		return {};
	return item->data(0, Qt::UserRole).toString();
}

void OpcodeInsertBar::refilter()
{
	const QString filter = m_searchEdit->text();
	const bool matchFull = m_fullCheck->isChecked();
	QTreeWidgetItem *previousItem = m_list->currentItem();
	if (previousItem != nullptr && previousItem->parent() != nullptr)
		previousItem = previousItem->parent();
	const int previousRow = m_list->indexOfTopLevelItem(previousItem);
	// When filtering, collect matches with a relevance rank: 0 = opcode
	// prefix, 1 = opcode substring, 2 = match in description/signatures only.
	// With the Full checkbox off only opcode matches are considered.
	struct Match
	{
		int index = 0;
		int rank = 0;
	};
	QVector<Match> matches;
	matches.reserve(m_opcodes.size());
	for (int i = 0; i < m_opcodes.size(); ++i) {
		const Entry &entry = m_opcodes.at(i);
		int rank = -1;
		if (filter.isEmpty()) {
			rank = 0;
		} else if (entry.name.startsWith(filter, Qt::CaseInsensitive)) {
			rank = 0;
		} else if (entry.name.contains(filter, Qt::CaseInsensitive)) {
			rank = 1;
		} else if (matchFull) {
			bool fullMatch = plainDescription(entry.description)
					.contains(filter, Qt::CaseInsensitive);
			for (int v = 0; !fullMatch && v < entry.variants.size(); ++v) {
				fullMatch = entry.variants.at(v)
						.contains(filter, Qt::CaseInsensitive);
			}
			if (fullMatch)
				rank = 2;
		}
		if (rank >= 0)
			matches.append({i, rank});
	}
	if (matchFull && !filter.isEmpty()) {
		std::stable_sort(matches.begin(), matches.end(),
		                 [this](const Match &a, const Match &b) {
			if (a.rank != b.rank)
				return a.rank < b.rank;
			return m_opcodes.at(a.index).name.compare(
			            m_opcodes.at(b.index).name, Qt::CaseInsensitive) < 0;
		});
	}
	const int matchCount = matches.size();
	const QFont fixedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
	m_list->setUpdatesEnabled(false);
	m_expandedItem = nullptr; // items are deleted by clear()
	m_list->clear();
	for (const Match &match : matches) {
		const Entry &entry = m_opcodes.at(match.index);
		const QString description = plainDescription(entry.description);
		auto *item = new QTreeWidgetItem(m_list);
		item->setText(0, entry.name);
		item->setText(1, description);
		if (!description.isEmpty())
			item->setToolTip(1, description);
		item->setData(0, Qt::UserRole, entry.name);
		if (entry.variants.size() > 1) {
			for (const QString &variant : entry.variants) {
				auto *child = new QTreeWidgetItem(item);
				child->setText(1, variant);
				child->setFont(1, fixedFont);
				child->setToolTip(1, variant);
				child->setData(0, Qt::UserRole, entry.name);
			}
		}
	}
	if (matchCount == 0) {
		auto *status = new QTreeWidgetItem(m_list);
		status->setText(0, tr("No matches.")); // status row carries no data
		status->setFirstColumnSpanned(true);
	}
	// Select the first match by default so Enter/Tab inserts it; keep the
	// current row if it is still valid (cf. LiteHtmlView::runManualSearch).
	if (matchCount > 0) {
		const int row = (previousRow >= 0 && previousRow < matchCount)
				? previousRow : 0;
		m_list->setCurrentItem(m_list->topLevelItem(row));
	}
	m_list->setUpdatesEnabled(true);
	m_listDirty = false;
}

void OpcodeInsertBar::updateListHeight()
{
	int rowHeight = m_list->sizeHintForRow(0);
	if (rowHeight <= 0)
		rowHeight = m_list->fontMetrics().height() + 4;
	const int rows = m_linesSpin != nullptr
			? m_linesSpin->value() : kDefaultInsertLines;
	int visibleRows = rows;
	if (m_editor != nullptr && m_editor->viewport() != nullptr) {
		const int searchHeight = qMax(m_searchEdit->sizeHint().height(),
		                              m_linesSpin != nullptr
		                              ? m_linesSpin->sizeHint().height() : 0);
		const int chrome = 4 + 4 + 3 + searchHeight
				+ 2 * m_list->frameWidth();
		const int available = m_editor->viewport()->height() - chrome;
		if (available > 0)
			visibleRows = qBound(1, available / rowHeight, rows);
	}
	m_list->setFixedHeight(visibleRows * rowHeight + 2 * m_list->frameWidth());
}

void OpcodeInsertBar::moveSelection(int delta)
{
	QVector<QTreeWidgetItem *> visible;
	appendVisibleItems(m_list, visible);
	if (visible.isEmpty())
		return;
	int row = visible.indexOf(m_list->currentItem());
	if (row < 0)
		row = 0;
	else
		row = qBound(0, row + delta, int(visible.size()) - 1);
	QTreeWidgetItem *item = visible.at(row);
	m_list->setCurrentItem(item);
	m_list->scrollToItem(item);
}

void OpcodeInsertBar::pageSelection(int delta)
{
	if (m_list->topLevelItemCount() == 0)
		return;
	int rowHeight = m_list->sizeHintForRow(0);
	if (rowHeight <= 0)
		rowHeight = m_list->fontMetrics().height();
	const int page = qMax(1, m_list->viewport()->height() / rowHeight);
	moveSelection(delta * page);
}

void OpcodeInsertBar::acceptCurrent()
{
	QTreeWidgetItem *item = m_list->currentItem();
	if (!item)
		return;
	const QVariant data = item->data(0, Qt::UserRole); // status rows have no data
	if (!data.isValid())
		return;
	emit opcodeChosen(data.toString());
}

bool OpcodeInsertBar::eventFilter(QObject *watched, QEvent *event)
{
	const bool fromEditor = m_editor
			&& (watched == m_editor || watched == m_editor->viewport());
	if (fromEditor && event->type() == QEvent::Resize) {
		if (isVisible()) {
			updateListHeight();
			reposition();
		}
		return false;
	}

	if ((watched == m_searchEdit || watched == m_fullCheck || watched == m_list)
			&& event->type() == QEvent::KeyPress) {
		auto *ke = static_cast<QKeyEvent *>(event);
		switch (ke->key()) {
		case Qt::Key_Return:
		case Qt::Key_Enter:
			acceptCurrent();
			return true;
		case Qt::Key_Tab:
		case Qt::Key_Backtab: {
			QTreeWidgetItem *item = m_list->currentItem();
			const bool backward = ke->key() == Qt::Key_Backtab
					|| (ke->modifiers() & Qt::ShiftModifier);
			if (item == nullptr)
				return true;
			if (backward) {
				QTreeWidgetItem *parent = item->parent();
				QTreeWidgetItem *target = parent != nullptr ? parent : item;
				if (target->isExpanded() || parent != nullptr) {
					target->setExpanded(false);
					m_list->setCurrentItem(target);
					m_list->scrollToItem(target);
				}
			} else if (item->parent() != nullptr) {
				// Tab on a variant folds its opcode and returns to it.
				QTreeWidgetItem *parent = item->parent();
				parent->setExpanded(false);
				m_list->setCurrentItem(parent);
				m_list->scrollToItem(parent);
			} else if (item->childCount() > 1) {
				if (item->isExpanded()) {
					item->setExpanded(false);
					m_list->setCurrentItem(item);
					m_list->scrollToItem(item);
				} else {
					item->setExpanded(true);
					QTreeWidgetItem *first = item->child(0);
					if (first != nullptr) {
						m_list->setCurrentItem(first);
						m_list->scrollToItem(first);
					}
				}
			}
			return true;
		}
		case Qt::Key_Escape:
			hideBar();
			emit closed();
			return true;
		case Qt::Key_Up:
			moveSelection(-1);
			return true;
		case Qt::Key_Down:
			moveSelection(1);
			return true;
		case Qt::Key_PageUp:
			pageSelection(-1);
			return true;
		case Qt::Key_PageDown:
			pageSelection(1);
			return true;
		default:
			break;
		}
	}
	return QFrame::eventFilter(watched, event);
}

void OpcodeInsertBar::reposition()
{
	if (!m_editor || !m_editor->viewport())
		return;
	adjustSize();
	// The bar is a child of the editor itself (a sibling of its viewport), so
	// it does not move when the editor scrolls its viewport. Keep it flush
	// with the top of the editor and centred horizontally.
	const QRect area = m_editor->contentsRect();
	const int preferredWidth = 720;
	const int width = qMin(area.width(), preferredWidth);
	const int height = qMin(sizeHint().height(), area.height());
	const int x = area.left() + qMax(0, (area.width() - width) / 2);
	const int y = area.top();
	setGeometry(x, y, width, height);
	raise();
}
