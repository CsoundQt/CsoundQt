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

#include "opentryparser.h"
#include "types.h"
#include "algorithm"

#include <QFile>
#include <QSet>
using namespace Qt::StringLiterals;

void OpEntryParser::parseOpcodesXml(QString opcodeFile) {
    clearOpcodeNameCache();
    QDomDocument m_doc("opcodes");
    QFile file(opcodeFile);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "OpEntryParser::OpEntryParser could not find opcode file:" << opcodeFile;
        return;
    }
    QString xmlData = QString::fromUtf8(file.readAll());
    file.close();

    QString errorMsg;
    int errorLine = 0;
    int errorColumn = 0;
    if (!m_doc.setContent(xmlData, false, &errorMsg, &errorLine, &errorColumn)) {
        // risset (csound's package manager) can generate a malformed opcodes.xml:
        // an <opcode> with no syntaxes is left unclosed (missing </opcode>), which
        // makes the whole file unparseable and would discard every risset opcode.
        qDebug() << "OpEntryParser::parseOpcodesXml could not parse opcode file:" << opcodeFile
                 << "at line" << errorLine << "column" << errorColumn << ":" << errorMsg;
        qDebug() << "OpEntryParser::parseOpcodesXml trying to repair malformed xml";
        xmlData = repairOpcodesXml(xmlData);
        if (!m_doc.setContent(xmlData, false, &errorMsg, &errorLine, &errorColumn)) {
            qDebug() << "OpEntryParser::parseOpcodesXml could not parse opcode file even after repair:"
                     << opcodeFile << "line" << errorLine << ":" << errorMsg;
            return;
        }
    }
    excludedOpcodes << "|" << "||" << "^" << "+" << "*" << "-" << "/";
    QDomElement docElem = m_doc.documentElement();
    QList<Opcode> opcodesInCategoryList;

    QDomElement cat = docElem.firstChildElement("category");
    while(!cat.isNull()) {
        QString catName = cat.attribute("name", "Miscellaneous");
        opcodesInCategoryList.clear();
        QDomElement opcode = cat.firstChildElement("opcode");
        while(!opcode.isNull()) {
            QDomElement desc = opcode.firstChildElement("desc");
            QString description = desc.text();
            // An opcode the manual marks as deprecated, and the names it had
            // before it was renamed.
            const bool deprecated = (opcode.attribute("deprecated") == "true");
            const QStringList aliases =
                    opcode.attribute("aliases").split(',', Qt::SkipEmptyParts);
            QList<Opcode> opcodesOfElement;
            QDomElement synop = opcode.firstChildElement("synopsis");
            while(!synop.isNull()) {
                Opcode op;
                op.desc = description;
                op.isInstalled = true;
                op.deprecated = deprecated;
                QDomElement s = synop.toElement();
                QDomNode node = s.firstChild();
                QDomElement elem = node.toElement();
                if (elem.tagName()=="opcodename") {
                    op.opcodeName = elem.text().simplified();
                    op.inArgs = node.nextSibling().toText().data().simplified();
                }
                else {
                    op.outArgs = node.toText().data().simplified();
                    node = node.nextSibling();
                    op.opcodeName = node.toElement().text().simplified();
                    node = node.nextSibling();
                    if (!node.isNull())
                        op.inArgs = node.toText().data().simplified();
                }
                // check if several parenthesis ie description added to inArgs like "(MidiNoteNumber)  (init- or control-rate args only)"
                // remove, if existing
                if (op.inArgs.count("(")>1) {
                    QString inArgs = op.inArgs;
                    int lastIndex = inArgs.lastIndexOf("(");
                    if (lastIndex>0) {
                        inArgs = inArgs.left(lastIndex-1);
                        op.inArgs = inArgs;
                    }
                }
                if (op.opcodeName != "" && excludedOpcodes.count(op.opcodeName) == 0
                        && catName !="Utilities") {
                    addOpcode(op);
                    opcodesInCategoryList << op;
                    opcodesOfElement << op;

                }
                synop = synop.nextSiblingElement("synopsis");
            }
            // The names the opcode had before it was renamed are known to the
            // editor, so that older code still resolves, but they are not
            // listed in the menu.
            for (const QString &alias : aliases) {
                const QString name = alias.trimmed();
                if (name.isEmpty() || opcodeMap.contains(name))
                    continue;
                for (const Opcode &op : opcodesOfElement) {
                    Opcode aliasOp = op;
                    aliasOp.opcodeName = name;
                    aliasOp.deprecated = true;
                    addOpcode(aliasOp);
                }
            }
            opcode = opcode.nextSiblingElement("opcode");
        }
        QPair<QString, QList<Opcode> > newCategory(catName, opcodesInCategoryList);
        opcodeListCategory.append(opcodesInCategoryList);
        categoryList.append(catName);
        opcodeCategoryList.append(newCategory);
        cat = cat.nextSiblingElement("category");
    }
}

QString OpEntryParser::repairOpcodesXml(const QString &xml)
{
    // CsoundQt parses opcodes.xml at startup, including the extra file generated by
    // risset (csound's package manager). risset can emit malformed xml: an <opcode>
    // element whose manpage has no syntaxes is left unclosed (missing </opcode>).
    // QDomDocument rejects the whole document on such an error, so every risset
    // opcode would silently lose syntax highlighting. This closes any <opcode>
    // element that is not properly closed before the next <opcode>, </category> or
    // </opcodes>, so the document becomes well-formed.
    QString result;
    result.reserve(xml.size());
    int openOpcodes = 0;
    int pos = 0;
    QRegularExpression tagRx(uR"(<[^>]+>)"_s);
    QRegularExpressionMatchIterator it = tagRx.globalMatch(xml);
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        result += xml.mid(pos, match.capturedStart() - pos);
        pos = match.capturedEnd();
        QString tag = match.captured(0);
        const bool isOpcodeStart = tag.startsWith("<opcode") &&
                (tag.size() == 8 ? tag.at(7) == '>'_L1
                                 : tag.size() > 8 && tag.at(7) == ' '_L1);
        if (isOpcodeStart) {
            while (openOpcodes > 0) {
                result += "</opcode>";
                --openOpcodes;
            }
            ++openOpcodes;
        }
        else if (tag == "</opcode>") {
            if (openOpcodes > 0)
                --openOpcodes;
        }
        else if (tag == "</category>" || tag == "</opcodes>") {
            while (openOpcodes > 0) {
                result += "</opcode>";
                --openOpcodes;
            }
        }
        result += tag;
    }
    result += xml.mid(pos);
    while (openOpcodes > 0) {
        result += "</opcode>";
        --openOpcodes;
    }
    return result;
}

OpEntryParser::OpEntryParser(QString opcodeFile)
	: m_opcodeFile(opcodeFile)
{
    m_udosMap = nullptr;
    parseOpcodesXml(opcodeFile);
	addExtraOpcodes();
}

void OpEntryParser::reload()
{
    opcodeList.clear();
    opcodeMap.clear();
    opcodeCategoryList.clear();
    opcodeListCategory.clear();
    categoryList.clear();
    excludedOpcodes.clear();
    m_opcodeNameListCache.clear();

    parseOpcodesXml(m_opcodeFile);
    addExtraOpcodes();
}

OpEntryParser::~OpEntryParser()
{
}

void OpEntryParser::addExtraOpcodes()
{
    addOpcode(Opcode("then"));

    addFlag("use-system-sr", "Use the samplerate defined by the realtime audio backend");
    addFlag("omacro", "--omacro:XXX=YYY set orchestra macro XXX to value YYY");
    addFlag("port", "--port=N. listen to UDP port N for instruments/orchestra code");
    clearOpcodeNameCache();

}

void OpEntryParser::sortOpcodes()
{
    clearOpcodeNameCache();
    std::sort(opcodeList.begin(), opcodeList.end(),
              [](const Opcode &a, const Opcode &b) -> bool { return a.opcodeName < b.opcodeName; });
}

void OpEntryParser::clearOpcodeNameCache()
{
    m_opcodeNameListCache.clear();
}

QStringList OpEntryParser::opcodeNameList(bool includeDisabled)
{
    if(!m_opcodeNameListCache.isEmpty()) {
       return m_opcodeNameListCache;
    }
	QStringList list;
    includeDisabled = false;
    QSet<QString> seen;
    for(auto opcode : opcodeList) {
        if(includeDisabled || opcode.isInstalled) {
            // Overloads share a name; the list only needs each name once.
            if(!seen.contains(opcode.opcodeName)) {
                seen.insert(opcode.opcodeName);
                list.append(opcode.opcodeName);
            }
        }
    }
    m_opcodeNameListCache = list;
    return list;
}

void OpEntryParser::addOpcode(Opcode opcode)
{
    opcodeList.append(opcode);
    opcodeMap.insert(opcode.opcodeName, opcode);
}

void OpEntryParser::addFlag(QString flag, QString desc) {
    Opcode opcode(flag);
    opcode.desc = desc;
    opcode.isFlag = 1;
    opcodeList.append(opcode);
}


bool OpEntryParser::isKnownOpcode(QString name) {
    return opcodeMap.contains(name) || m_udosMap->contains(name);
}

Opcode OpEntryParser::findOpcode(QString opcodeName) {
    if(opcodeMap.contains(opcodeName))
        return opcodeMap.value(opcodeName);
    if(m_udosMap->contains(opcodeName)) {
        return m_udosMap->value(opcodeName);
    }
    qDebug() << "OpEntryParser::findOpcode: opcode " << opcodeName << "not found";
    return Opcode("");
}

Opcode OpEntryParser::findOpcodeForOutput(const QString &opcodeName,
                                          QChar outputType)
{
    // UDOs have a single definition, so there is no overload to choose from.
    if (m_udosMap != nullptr && m_udosMap->contains(opcodeName))
        return m_udosMap->value(opcodeName);
    // Overloaded opcodes (oscili: ares and kres, ...) share a name. Pick the
    // variant whose first output has the type of the variable the result is
    // assigned to. findOpcode() alone returns the last variant in the file,
    // which is not necessarily the one in use.
    if (!outputType.isNull()) {
        for (const Opcode &opc : opcodeList) {
            if (opc.opcodeName == opcodeName && !opc.isFlag
                    && !opc.outArgs.isEmpty()
                    && opc.outArgs.at(0) == outputType) {
                return opc;
            }
        }
    }
    return findOpcode(opcodeName);
}

namespace {

// The call of an opcode as the manual writes it, without its description.
// (The manual's repeated optional argument groups are already joined into one
// group when opcodes.xml is generated, see util/opcodeparser7.py.)
QString opcodeCallSyntax(const Opcode &opc)
{
    const QString inArgs = opc.inArgs.simplified();
    if (opc.newStyle) {
        QString syntax = opc.opcodeName.simplified() + "(" + inArgs + ")";
        if (!opc.outArgs.isEmpty()) {
            if (opc.outArgs.contains(','_L1))
                syntax += ":(" + opc.outArgs.simplified() + ")";
            else
                syntax += ":" + opc.outArgs.simplified();
        }
        return syntax;
    }
    QString syntax = opc.outArgs.simplified();
    if (!opc.outArgs.isEmpty())
        syntax += " ";
    syntax += opc.opcodeName.simplified();
    if (!inArgs.isEmpty()) {
        // The arguments come with their parentheses: the name is followed by
        // them directly, as in a call.
        syntax += inArgs.startsWith('('_L1) ? inArgs
                                                      : " " + inArgs;
    }
    return syntax;
}

// Whether a [...] group is only repetition/array notation rather than a list
// of optional arguments. opcodes.xml uses the same brackets for both: "k[]"
// is an array type and "[…]" (or "[,…]") means "and so on". Neither is an
// optional argument, so neither should be shown as one.
bool isNotationGroup(const QString &content)
{
    QString rest = content;
    rest.remove(','_L1);
    rest.remove(u'…');
    rest.remove('.'_L1);
    return rest.trimmed().isEmpty();
}

// Wrap each top-level [...] optional argument group in a span of the given
// colour. Nested brackets stay inside the same span.
QString colorizeOptionalArgs(const QString &text, const QString &color)
{
    if (color.isEmpty())
        return text;
    const QString spanOpen = u"<span style=\"color:%1\">"_s.arg(color);
    QString result;
    result.reserve(text.size() + 64);
    int i = 0;
    while (i < text.size()) {
        if (text.at(i) != '['_L1) {
            result += text.at(i);
            ++i;
            continue;
        }
        // Find the bracket that closes this group.
        int depth = 0;
        int end = -1;
        for (int j = i; j < text.size(); ++j) {
            if (text.at(j) == '['_L1)
                ++depth;
            else if (text.at(j) == ']'_L1 && --depth == 0) {
                end = j;
                break;
            }
        }
        if (end < 0) {
            // Unterminated group: leave the rest as it is.
            result += text.mid(i);
            break;
        }
        const QString group = text.mid(i, end - i + 1);
        const QString content = group.mid(1, group.size() - 2);
        if (isNotationGroup(content))
            result += group;
        else
            result += spanOpen + group + u"</span>"_s;
        i = end + 1;
    }
    return result;
}

} // namespace

QString OpEntryParser::opcodeDescription(const QString &opcodeName) const
{
    const auto it = opcodeMap.constFind(opcodeName);
    if (it != opcodeMap.constEnd())
        return it->desc;
    if (m_udosMap != nullptr && m_udosMap->contains(opcodeName))
        return m_udosMap->value(opcodeName).desc;
    return {};
}

QString OpEntryParser::getSyntax(const QString &opcodeName, QChar outputType,
                                 const QString &subduedColor)
{
    if (opcodeName.size() < 2)
        return {};
    const Opcode opc = findOpcodeForOutput(opcodeName, outputType);
    if (opc.opcodeName.isEmpty())
        return {};
    // Escape the call syntax: a few entries (the comparison operators) contain
    // angle brackets. The description is left alone because opcodes.xml stores
    // typographic characters as HTML entities (&#8220; etc.) that must survive.
    QString syntax = colorizeOptionalArgs(opcodeCallSyntax(opc).toHtmlEscaped(),
                                          subduedColor);
    if (!opc.desc.isEmpty()) {
        QString desc = opc.desc;
        if (!subduedColor.isEmpty()) {
            desc = u"<span style=\"color:%1\">%2</span>"_s.arg(subduedColor,
                                                              desc);
        }
        syntax += u"<br />| "_s + desc;
    }
    return syntax;
}

// The body of a quick-reference page for an opcode: every syntax variant the
// manual lists for the name, then its description. The page title is added by
// whoever shows the page. Long options have no syntax, only a description.
QString OpEntryParser::quickReferenceHtml(const QString &opcodeName) const
{
    QStringList syntaxes;
    QString description;
    for (const Opcode &opcode : opcodeList) {
        if (opcode.opcodeName != opcodeName)
            continue;
        if (description.isEmpty())
            description = opcode.desc;
        if (opcode.isFlag)
            continue;
        const QString syntax = opcodeCallSyntax(opcode);
        if (!syntax.isEmpty() && !syntaxes.contains(syntax))
            syntaxes.append(syntax);
    }

    QString html;
    if (!syntaxes.isEmpty()) {
        // One block for all variants: a <pre> per variant would be separated by
        // the element's margin, which reads as an empty line between them.
        html += u"<pre><code>%1</code></pre>\n"_s.arg(
                    syntaxes.join('\n'_L1).toHtmlEscaped());
    }
    if (!description.isEmpty()) {
        html += u"<p>%1</p>\n"_s.arg(description.toHtmlEscaped());
    }
    return html;
}

QVector<Opcode> OpEntryParser::getMatchingOpcodes(QString word, int maxsize)
{
    // returns a vector of opcode definitions which start with <word>
    // if maxsize is not 0, only a maximum of <maxsize> entries are included
    int numopcodes = 0;
    QVector<Opcode> out;
	for (int i = 0; i < opcodeList.size(); i++) {
		if (opcodeList[i].opcodeName.startsWith(word)) {
            if(maxsize > 0 && numopcodes >= maxsize)
                break;
            out << opcodeList[i];
            numopcodes++;
		}
	}
    auto it = m_udosMap->constBegin();
    while(it != m_udosMap->constEnd()) {
        if(it->opcodeName.startsWith(word)) {
            out << it.value();
        }
        it++;
    }
    return out;
}

QList< QPair<QString, QList<Opcode> > > OpEntryParser::getOpcodesByCategory()
{
	return opcodeCategoryList;
}

int OpEntryParser::getCategoryCount()
{
    return categoryList.size();
}

QString OpEntryParser::getCategory(int index)
{
	if (index < categoryList.size())
		return categoryList[index];
	else return QString();
}

QStringList OpEntryParser::getCategoryList()
{
	return QStringList(categoryList);
}

QList<Opcode> OpEntryParser::getOpcodeList(int index)
{
	return opcodeListCategory[index];
}

bool OpEntryParser::isOpcode(QString opcodeName)
{
    for (int i = 0; i < opcodeList.size();i++)  {
		if (opcodeName == opcodeList[i].opcodeName) {
            return true;
        }
	}
    if(this->m_udosMap->contains(opcodeName))
        return true;
    return false;
}


bool OpEntryParser::getOpcodeArgNames(Node &node)
{
    QString opcodeName = node.getName();
	QVector<Port> inputs = node.getInputs();
	QVector<Port> outputs = node.getOutputs();
    int idx = -1;
    for (int i = 0; i < opcodeList.size();i++)  {
        if (opcodeName == opcodeList[i].opcodeName) {
            idx = i;
            break;
        }
    }
    Opcode opcode;
    if(idx >= 0) {
        opcode = opcodeList[idx];
    } else {
        if(m_udosMap->contains(opcodeName))
            opcode = m_udosMap->value(opcodeName);
        else
            return false;
    }
    QString inArgs = opcode.inArgs;
    QString inArgsOpt = "";
    if (inArgs.contains("["))
        inArgsOpt = inArgs.mid(inArgs.indexOf("["));
    inArgs.remove(inArgsOpt);
    QStringList args = inArgs.split(QRegularExpression(uR"([,\"]+)"_s), SKIP_EMPTY_PARTS);
    for (int count = 0; count < args.size(); count ++) {
        args[count] = args[count].trimmed();
        if (args[count] == "")
            args.removeAt(count);
    }
    QStringList argsOpt = inArgsOpt.split(QRegularExpression(uR"([,\\\s\[\]]+)"_s), SKIP_EMPTY_PARTS);
    for (int j = 0; j < inputs.size(); j++) {
        if (j < args.size()) {
            inputs[j].argName = args[j];
            inputs[j].optional = false;
        }
        else { //optional parameter
            int index = j - args.size();
            if (index < inArgsOpt.size()) {
                if (index < argsOpt.size()) {
                    // in case the opcode contains an undefined number of optional arguments
                    inputs[j].argName = argsOpt[index];
                }
                else {
                    inputs[j].argName = "";
                }
                inputs[j].optional = true;
            }
            else {
                qDebug("OpEntryParser::getOpcodeArgNames: Error too many inargs");
            }
        }
    }
    QString outArgs = opcode.outArgs;
    QString outArgsOpt = "";
    if (outArgs.contains("["))
        outArgsOpt = outArgs.mid(outArgs.indexOf("["));
    outArgs.remove(outArgsOpt);
    args = outArgs.split(QRegularExpression(uR"([,\s]+)"_s), SKIP_EMPTY_PARTS);
    argsOpt = outArgsOpt.split(QRegularExpression(uR"([,\\\s\[\]])"_s), SKIP_EMPTY_PARTS);
    for (int j = 0; j < outputs.size(); j++) {
        if (j < args.size()) {
            outputs[j].argName = args[j];
            outputs[j].optional = false;
        }
        else {
            //optional parameter
            int index = j - args.size();
            if (index < inArgsOpt.size()) {
                if (index < argsOpt.size()) {
                    // in case the opcode contains an undefined number of optional arguments
                    outputs[j].argName = argsOpt[index];
                }
                else {
                    outputs[j].argName = "";
                }
                outputs[j].optional = true;
            }
            else {
                qDebug("OpEntryParser::getOpcodeArgNames: Error too many outargs");
            }
        }
    }
    node.setInputs(inputs);
    node.setOutputs(outputs);
    return true;
}
