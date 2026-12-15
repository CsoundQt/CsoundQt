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

#ifndef OPENTRYPARSER_H
#define OPENTRYPARSER_H

#include <QString>
#include <QStringList>
#include <QtXml>
#include "node.h"
#include "types.h" // For Opcode class

class OpEntryParser
{
public:
	OpEntryParser(QString opcodeFile);

	~OpEntryParser();

    void parseOpcodesXml(QString opcodeFile);
    void sortOpcodes();
	void addExtraOpcodes();
    // Reset to the opcode file given to the constructor plus the extra entries,
    // dropping any previously parsed external (risset) opcodes. Call this
    // before parsing an updated external file: it makes removed opcodes
    // disappear and prevents repeated refreshes from duplicating entries.
    void reload();
    // Drop the cached name list after adding/removing opcodes (e.g. external
    // plugin opcodes parsed from risset's opcodes.xml).
    void clearOpcodeNameCache();
    QStringList opcodeNameList(bool includeDisabled=false);
	// The call syntax and description of an opcode as HTML, for the status bar
	// and the parameter-mode hover. outputType is the type of the variable the
	// result is assigned to ('a', 'k', ...): it selects the matching overload
	// when the opcode has several syntax variants. When subduedColor is not
	// empty, optional argument groups and the description are wrapped in a
	// span of that colour.
	QString getSyntax(const QString &opcodeName, QChar outputType = QChar(),
	                  const QString &subduedColor = QString());
	// The raw description from opcodes.xml (may contain HTML entities, as the
	// status bar renders it as rich text). Empty when the name is unknown.
	QString opcodeDescription(const QString &opcodeName) const;
    // The body of a quick-reference page for an opcode, built from what was
    // parsed from opcodes.xml: every syntax variant and the description, as
    // simple HTML. Empty when the name is not in the list.
    QString quickReferenceHtml(const QString &opcodeName) const;
    QVector<Opcode> getMatchingOpcodes(QString word, int maxsize = 0);
	QList< QPair<QString, QList<Opcode> > > getOpcodesByCategory();
	int getCategoryCount();
	QString getCategory(int index);
	QStringList getCategoryList();
	QList<Opcode> getOpcodeList(int index);
	bool isOpcode(QString opcodeName);
	bool getOpcodeArgNames(Node &node);
    void setUdos(QHash<QString, Opcode>*udosMap) { m_udosMap = udosMap; }
    Opcode findOpcode(QString opcodeName);
    bool isKnownOpcode(QString name);
    QList<Opcode> opcodeList;

private:
	QString m_opcodeFile;
    QHash<QString, Opcode> opcodeMap;
    // The variant of an overloaded opcode whose first output matches outputType.
    Opcode findOpcodeForOutput(const QString &opcodeName, QChar outputType);
	QList< QPair<QString, QList<Opcode> > > opcodeCategoryList;
	QVector<QList<Opcode> > opcodeListCategory;
	QStringList categoryList;
	QStringList excludedOpcodes;
    QStringList m_opcodeNameListCache;

	void addOpcode(Opcode opcode);
    void addFlag(QString flag, QString description);
    QString repairOpcodesXml(const QString &xml);

    QHash<QString, Opcode>*m_udosMap;

};

#endif
