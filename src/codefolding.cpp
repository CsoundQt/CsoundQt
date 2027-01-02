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

#include "codefolding.h"
#include "highlighter.h"

#include <QTextBlock>
#include <QTextDocument>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Replace the characters that are inside comments or strings with spaces so
// keyword matching only sees code. The length is kept so indices stay valid.
QString maskedLine(const QString &text, const CsoundLex::Line &lex)
{
	QString masked = text;
	auto blank = [&masked](const QVector<QPair<int, int>> &ranges) {
		for (const QPair<int, int> &range : ranges) {
			const int start = qMax(0, range.first);
			const int end = qMin(int(masked.size()), range.second);
			for (int i = start; i < end; ++i)
				masked[i] = QLatin1Char(' ');
		}
	};
	blank(lex.comments);
	blank(lex.strings);
	blank(lex.multilineStrings);
	return masked;
}

// The first identifier word of a masked line, or an empty string when the line
// starts with something else (a digit, '#', a label bracket, ...).
QString firstWord(const QString &masked)
{
	int i = 0;
	const int n = int(masked.size());
	while (i < n && masked.at(i).isSpace())
		++i;
	if (i >= n || !(masked.at(i).isLetter() || masked.at(i) == QLatin1Char('_')))
		return QString();
	const int start = i;
	while (i < n && (masked.at(i).isLetterOrNumber()
	                 || masked.at(i) == QLatin1Char('_')))
		++i;
	return masked.mid(start, i - start);
}

} // namespace

CodeFolding::CodeFolding(QTextDocument *document)
	: m_document(document)
{
}

void CodeFolding::setDocument(QTextDocument *document)
{
	m_document = document;
	m_regions.clear();
	m_regionByOpener.clear();
	m_collapsedKeys.clear();
}

void CodeFolding::setEnabled(bool enabled)
{
	if (m_enabled == enabled)
		return;
	m_enabled = enabled;
	if (!enabled) {
		m_regions.clear();
		m_regionByOpener.clear();
		m_collapsedKeys.clear();
	}
	applyVisibility();
}

bool CodeFolding::hasFoldAt(int openerBlock) const
{
	return m_regionByOpener.contains(openerBlock);
}

bool CodeFolding::isCollapsed(int openerBlock) const
{
	const auto it = m_regionByOpener.constFind(openerBlock);
	if (it == m_regionByOpener.constEnd())
		return false;
	return m_regions.at(it.value()).collapsed;
}

int CodeFolding::closerFor(int openerBlock) const
{
	const auto it = m_regionByOpener.constFind(openerBlock);
	if (it == m_regionByOpener.constEnd())
		return -1;
	return m_regions.at(it.value()).closerBlock;
}

void CodeFolding::update()
{
	m_regions.clear();
	m_regionByOpener.clear();
	if (m_document == nullptr || !m_enabled) {
		applyVisibility();
		return;
	}

	struct OpenRegion {
		int openerBlock;
		QString type;
		QString key;
	};
	QVector<OpenRegion> stack;
	QHash<QString, int> occurrences;
	CsoundLex::Line lexLine;
	int lexState = 0;
	int blockNumber = 0;

	for (QTextBlock block = m_document->begin(); block.isValid();
	     block = block.next(), ++blockNumber) {
		const QString text = block.text();
		CsoundLex::scanInto(QStringView(text), lexState, lexLine);
		lexState = lexLine.endState;
		const QString masked = maskedLine(text, lexLine);
		const QString word = firstWord(masked);
		if (word.isEmpty())
			continue;

		auto open = [&](const QString &type) {
			const QString base = type + u"|"_s + masked.simplified();
			const int occurrence = occurrences.value(base, 0);
			occurrences.insert(base, occurrence + 1);
			stack.append({ blockNumber, type,
			               base + u"#"_s + QString::number(occurrence) });
		};
		auto close = [&](const QString &type) {
			if (stack.isEmpty() || stack.constLast().type != type)
				return;
			const OpenRegion opener = stack.takeLast();
			if (type == u"if"_s
			        && blockNumber - opener.openerBlock < kIfFoldMinSpan)
				return;
			if (blockNumber <= opener.openerBlock)
				return;
			FoldRegion region;
			region.openerBlock = opener.openerBlock;
			region.closerBlock = blockNumber;
			region.key = opener.key;
			region.collapsed = m_collapsedKeys.contains(region.key);
			m_regions.append(region);
		};

		if (word == u"instr"_s)
			open(u"instr"_s);
		else if (word == u"opcode"_s)
			open(u"opcode"_s);
		else if (word == u"if"_s)
			open(u"if"_s);
		else if (word == u"endin"_s)
			close(u"instr"_s);
		else if (word == u"endop"_s)
			close(u"opcode"_s);
		else if (word == u"endif"_s)
			close(u"if"_s);
	}

	// Drop collapsed keys whose regions no longer exist (e.g. the block was
	// rewritten or the if block became shorter than the fold threshold).
	QSet<QString> presentKeys;
	for (const FoldRegion &region : std::as_const(m_regions))
		presentKeys.insert(region.key);
	QSet<QString> keptKeys;
	for (const QString &key : std::as_const(m_collapsedKeys)) {
		if (presentKeys.contains(key))
			keptKeys.insert(key);
	}
	m_collapsedKeys = keptKeys;

	std::sort(m_regions.begin(), m_regions.end(),
	          [](const FoldRegion &a, const FoldRegion &b) {
		return a.openerBlock < b.openerBlock;
	});
	for (int i = 0; i < m_regions.size(); ++i)
		m_regionByOpener.insert(m_regions.at(i).openerBlock, i);
	applyVisibility();
}

bool CodeFolding::toggle(int openerBlock)
{
	const auto it = m_regionByOpener.constFind(openerBlock);
	if (it == m_regionByOpener.constEnd())
		return false;
	FoldRegion &region = m_regions[it.value()];
	region.collapsed = !region.collapsed;
	if (region.collapsed)
		m_collapsedKeys.insert(region.key);
	else
		m_collapsedKeys.remove(region.key);
	applyVisibility();
	return true;
}

void CodeFolding::foldAll()
{
	if (m_regions.isEmpty())
		return;
	for (FoldRegion &region : m_regions) {
		region.collapsed = true;
		m_collapsedKeys.insert(region.key);
	}
	applyVisibility();
}

void CodeFolding::unfoldAll()
{
	if (m_regions.isEmpty() && m_collapsedKeys.isEmpty())
		return;
	m_collapsedKeys.clear();
	for (FoldRegion &region : m_regions)
		region.collapsed = false;
	applyVisibility();
}

bool CodeFolding::unfoldContaining(int blockNumber)
{
	bool changed = false;
	for (FoldRegion &region : m_regions) {
		if (!region.collapsed)
			continue;
		if (blockNumber > region.openerBlock
		        && blockNumber <= region.closerBlock) {
			region.collapsed = false;
			m_collapsedKeys.remove(region.key);
			changed = true;
		}
	}
	if (changed)
		applyVisibility();
	return changed;
}

void CodeFolding::clearState()
{
	m_collapsedKeys.clear();
	for (FoldRegion &region : m_regions)
		region.collapsed = false;
	applyVisibility();
}

void CodeFolding::applyVisibility()
{
	if (m_document == nullptr || m_applying)
		return;
	m_applying = true;

	QVector<QPair<int, int>> hidden;
	if (m_enabled) {
		for (const FoldRegion &region : std::as_const(m_regions)) {
			if (region.collapsed && region.closerBlock > region.openerBlock)
				hidden.append(qMakePair(region.openerBlock + 1,
				                        region.closerBlock));
		}
	}
	std::sort(hidden.begin(), hidden.end());

	// Batch the visibility changes so the document lays out only once.
	const bool layoutWasEnabled = m_document->isLayoutEnabled();
	if (layoutWasEnabled)
		m_document->setLayoutEnabled(false);

	int nextInterval = 0;
	int hideEnd = -1;
	int blockNumber = 0;
	for (QTextBlock block = m_document->begin(); block.isValid();
	     block = block.next(), ++blockNumber) {
		while (nextInterval < hidden.size()
		       && hidden.at(nextInterval).first <= blockNumber) {
			hideEnd = qMax(hideEnd, hidden.at(nextInterval).second);
			++nextInterval;
		}
		const bool shouldHide = blockNumber <= hideEnd;
		if (block.isVisible() == shouldHide)
			block.setVisible(!shouldHide);
	}

	if (layoutWasEnabled)
		m_document->setLayoutEnabled(true);
	m_applying = false;
}
