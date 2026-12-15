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

#ifndef OPCODEINSERTBAR_H
#define OPCODEINSERTBAR_H

#include <QFrame>
#include <QString>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QLineEdit;
class QSpinBox;
class QTextEdit;
class QTreeWidget;
class QTreeWidgetItem;

// A compact, non-modal opcode search bar overlaid on a QTextEdit.
// Modelled after the help panel's global search: a search field filters a
// list of entries, but here the entries are all known opcodes and matching
// is by substring rather than by prefix (unlike autocomplete). Each row shows
// the opcode name and its description (the text shown in the status bar).
// Tab expands the runtime overload variants of an opcode with more than one
// signature; Shift+Tab collapses them again. Enter inserts the selected opcode
// name, Esc dismisses the bar, Up/Down and PgUp/PgDown move over the visible
// rows. The bar only owns the UI state; DocumentView performs the actual
// insertion at the cursor.
class OpcodeInsertBar : public QFrame
{
	Q_OBJECT
public:
	struct Entry
	{
		QString name;
		QString description;
		QStringList variants;
	};

	explicit OpcodeInsertBar(QTextEdit *editor);

	void setOpcodes(const QVector<Entry> &opcodes);

	void showBar();
	void hideBar();
	// Opcode name of the currently selected row (including a variant row),
	// or empty when no opcode row is selected.
	QString currentOpcode() const;

signals:
	void opcodeChosen(const QString &opcode);
	void closed();

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	void buildUi();
	void reposition();
	void refilter();
	void updateListHeight();
	void moveSelection(int delta);
	void pageSelection(int delta);
	void acceptCurrent();

	QTextEdit *m_editor = nullptr;
	QLineEdit *m_searchEdit = nullptr;
	QCheckBox *m_fullCheck = nullptr;
	QSpinBox *m_linesSpin = nullptr;
	QTreeWidget *m_list = nullptr;
	QTreeWidgetItem *m_expandedItem = nullptr;
	QVector<Entry> m_opcodes;
	bool m_listDirty = true;
};

#endif // OPCODEINSERTBAR_H
