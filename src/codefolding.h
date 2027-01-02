/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General
	Public License as published by the Free Software Foundation; either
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

#ifndef CODEFOLDING_H
#define CODEFOLDING_H

#include <QHash>
#include <QSet>
#include <QString>
#include <QVector>

class QTextDocument;

// One foldable block in the editor document. The region includes the closer
// line: when collapsed, blocks openerBlock+1 .. closerBlock are hidden and the
// opener line stays visible.
struct FoldRegion {
	int openerBlock = -1;
	int closerBlock = -1;
	QString key;       // canonical opener text + occurrence (session state key)
	bool collapsed = false;
};

// Session-only code folding for the Csound/Qt text editor.
//
// Supported regions (first version):
//  - instr ... endin
//  - opcode ... endop (UDO)
//  - if ... endif when its span is at least kIfFoldMinSpan lines
class CodeFolding
{
public:
	// An if/endif region is foldable only when closerBlock - openerBlock is
	// at least this many lines (i.e. the whole block spans at least 10 lines).
	static constexpr int kIfFoldMinSpan = 10;

	CodeFolding() = default;
	explicit CodeFolding(QTextDocument *document);

	void setDocument(QTextDocument *document);
	QTextDocument *document() const { return m_document; }

	void setEnabled(bool enabled);
	bool isEnabled() const { return m_enabled; }

	// Re-scan the document and apply visibility. Collapsed state is kept for
	// regions whose opener line (canonical text + occurrence) still exists.
	void update();

	bool hasFoldAt(int openerBlock) const;
	bool isCollapsed(int openerBlock) const;
	int closerFor(int openerBlock) const;
	bool toggle(int openerBlock);
	void foldAll();
	void unfoldAll();
	// Expand collapsed regions that hide `blockNumber` (not regions where it is
	// the opener, since that line is already visible). Returns true if changed.
	bool unfoldContaining(int blockNumber);
	// Forget all collapsed state (used when a new document is loaded / mode
	// changes); makes all blocks visible.
	void clearState();

	const QVector<FoldRegion> &regions() const { return m_regions; }

private:
	void applyVisibility();

	QTextDocument *m_document = nullptr;
	bool m_enabled = false;
	bool m_applying = false;
	QVector<FoldRegion> m_regions;
	QSet<QString> m_collapsedKeys;
	QHash<int, int> m_regionByOpener; // opener block number -> index in m_regions
};

#endif // CODEFOLDING_H
