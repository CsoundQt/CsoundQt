#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "codefolding.h"

using namespace Qt::StringLiterals;

namespace {

void setLines(QTextDocument &document, const QStringList &lines)
{
	document.setPlainText(lines.join(QLatin1Char('\n')));
	document.setModified(false);
}

bool blockVisible(QTextDocument &document, int blockNumber)
{
	return document.findBlockByNumber(blockNumber).isVisible();
}

} // namespace

class TestCodeFolding : public QObject
{
	Q_OBJECT

private slots:
	void instrAndOpcode();
	void ifThreshold();
	void commentsAndStrings();
	void nestedRegions();
	void unmatchedRegions();
	void preservesCollapsedStateAcrossEdits();
	void cursorHelpers();
};

void TestCodeFolding::instrAndOpcode()
{
	QTextDocument document;
	setLines(document, {
		u"instr 1"_s,
		u"  a1 = oscili(0.1, 440)"_s,
		u"endin"_s,
		u""_s,
		u"opcode Foo(a) (k)"_s,
		u"  kout = a"_s,
		u"endop"_s,
	});
	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();

	QVERIFY(folding.hasFoldAt(0));
	QCOMPARE(folding.closerFor(0), 2);
	QVERIFY(folding.hasFoldAt(4));
	QCOMPARE(folding.closerFor(4), 6);
	QVERIFY(!folding.hasFoldAt(1));
	QVERIFY(!folding.hasFoldAt(2));

	QCOMPARE(document.blockCount(), 7);
	for (int i = 0; i < 7; ++i)
		QVERIFY(blockVisible(document, i));

	QVERIFY(folding.toggle(0));
	QVERIFY(blockVisible(document, 0));
	QVERIFY(!blockVisible(document, 1));
	QVERIFY(!blockVisible(document, 2));
	QVERIFY(blockVisible(document, 3));
	QVERIFY(blockVisible(document, 4));
	// Folding is session state, not an edit.
	QVERIFY(!document.isModified());
	QVERIFY(!document.isUndoAvailable());
	QCOMPARE(document.toPlainText(), QStringList({
		u"instr 1"_s, u"  a1 = oscili(0.1, 440)"_s, u"endin"_s, u""_s,
		u"opcode Foo(a) (k)"_s, u"  kout = a"_s, u"endop"_s,
	}).join(QLatin1Char('\n')));

	QVERIFY(folding.toggle(0));
	for (int i = 0; i < 7; ++i)
		QVERIFY(blockVisible(document, i));
}

void TestCodeFolding::ifThreshold()
{
	// Span of exactly 10 lines (endif - if == 10): foldable.
	QTextDocument longDoc;
	QStringList longLines;
	longLines << u"if k == 1 then"_s;
	for (int i = 0; i < 9; ++i)
		longLines << u"  a1 = a1"_s;
	longLines << u"endif"_s;
	longLines << u"if k == 2 then"_s << u"  a1 = a1"_s << u"endif"_s;
	setLines(longDoc, longLines);
	CodeFolding longFolding(&longDoc);
	longFolding.setEnabled(true);
	longFolding.update();
	QVERIFY(longFolding.hasFoldAt(0));
	QCOMPARE(longFolding.closerFor(0), 10);
	QVERIFY(!longFolding.hasFoldAt(11)); // only 2 lines: below the threshold

	// Span of 9 lines: not foldable.
	QTextDocument shortDoc;
	QStringList shortLines;
	shortLines << u"if k == 1 then"_s;
	for (int i = 0; i < 8; ++i)
		shortLines << u"  a1 = a1"_s;
	shortLines << u"endif"_s;
	setLines(shortDoc, shortLines);
	CodeFolding shortFolding(&shortDoc);
	shortFolding.setEnabled(true);
	shortFolding.update();
	QVERIFY(!shortFolding.hasFoldAt(0));
}

void TestCodeFolding::commentsAndStrings()
{
	QTextDocument document;
	setLines(document, {
		u"/*"_s,
		u"instr 99"_s,
		u"*/"_s,
		u"; instr 98"_s,
		u"// opcode Foo"_s,
		u"S1 = \"instr 97\""_s,
		u"{{"_s,
		u"instr 96"_s,
		u"}}"_s,
		u"instr 1"_s,
		u"  a1 = a1"_s,
		u"; endin"_s,
		u"endin"_s,
	});
	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();

	QVERIFY(!folding.hasFoldAt(1));
	QVERIFY(!folding.hasFoldAt(7));
	QVERIFY(folding.hasFoldAt(9));
	QCOMPARE(folding.closerFor(9), 12);
	QVERIFY(!folding.hasFoldAt(10));
	QVERIFY(!folding.hasFoldAt(11));
}

void TestCodeFolding::nestedRegions()
{
	QStringList lines;
	lines << u"instr 1"_s;
	lines << u"  if k == 1 then"_s;
	for (int i = 0; i < 9; ++i)
		lines << u"    a1 = a1"_s;
	lines << u"  endif"_s;
	lines << u"endin"_s;
	QTextDocument document;
	setLines(document, lines);

	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();

	QVERIFY(folding.hasFoldAt(0));
	QCOMPARE(folding.closerFor(0), 12);
	QVERIFY(folding.hasFoldAt(1));
	QCOMPARE(folding.closerFor(1), 11);

	// Collapsing the inner if hides its body and closer only.
	QVERIFY(folding.toggle(1));
	QVERIFY(blockVisible(document, 0));
	QVERIFY(blockVisible(document, 1));
	for (int i = 2; i <= 11; ++i)
		QVERIFY(!blockVisible(document, i));
	QVERIFY(blockVisible(document, 12));

	// Collapsing the outer instr hides the inner opener too.
	QVERIFY(folding.toggle(0));
	for (int i = 1; i <= 12; ++i)
		QVERIFY(!blockVisible(document, i));

	// Unfolding for a line inside both regions expands both.
	QVERIFY(folding.unfoldContaining(5));
	for (int i = 0; i <= 12; ++i)
		QVERIFY(blockVisible(document, i));
}

void TestCodeFolding::unmatchedRegions()
{
	QTextDocument document;
	setLines(document, {
		u"instr 1"_s,
		u"  a1 = a1"_s,
		u"endop"_s,
		u"opcode Foo(a) (k)"_s,
		u"  kout = a"_s,
	});
	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();
	QVERIFY(folding.regions().isEmpty());
	QVERIFY(folding.toggle(0) == false);

	setLines(document, {
		u"if k == 1 then"_s,
		u"  a1 = a1"_s,
		u"endin"_s,
		u"endif"_s,
	});
	folding.update();
	QVERIFY(folding.regions().isEmpty());
}

void TestCodeFolding::preservesCollapsedStateAcrossEdits()
{
	QTextDocument document;
	setLines(document, {
		u"instr 1"_s,
		u"  a1 = a1"_s,
		u"endin"_s,
	});
	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();
	QVERIFY(folding.toggle(0));
	QVERIFY(!blockVisible(document, 1));
	QVERIFY(!blockVisible(document, 2));

	// Insert a line above the folded instrument: the opener line moves down,
	// but its text is unchanged so the region stays collapsed.
	QTextCursor cursor(&document);
	cursor.setPosition(0);
	cursor.insertText(u"// header\n"_s);
	folding.update();
	QVERIFY(!folding.hasFoldAt(0));
	QVERIFY(folding.hasFoldAt(1));
	QCOMPARE(folding.closerFor(1), 3);
	QVERIFY(folding.isCollapsed(1));
	QVERIFY(blockVisible(document, 0));
	QVERIFY(blockVisible(document, 1));
	QVERIFY(!blockVisible(document, 2));
	QVERIFY(!blockVisible(document, 3));
}

void TestCodeFolding::cursorHelpers()
{
	// unfoldContaining() must not affect regions that do not hide the line.
	QTextDocument document;
	setLines(document, {
		u"instr 1"_s,
		u"  a1 = a1"_s,
		u"endin"_s,
		u"instr 2"_s,
		u"  a1 = a1"_s,
		u"endin"_s,
	});
	CodeFolding folding(&document);
	folding.setEnabled(true);
	folding.update();
	folding.foldAll();
	QVERIFY(!blockVisible(document, 1));
	QVERIFY(!blockVisible(document, 4));

	// The opener line is visible, so unfolding for it does nothing.
	QVERIFY(!folding.unfoldContaining(0));
	QVERIFY(!blockVisible(document, 1));
	QVERIFY(!blockVisible(document, 4));

	// A hidden line of the second instrument only expands that region.
	QVERIFY(folding.unfoldContaining(4));
	QVERIFY(!blockVisible(document, 1));
	QVERIFY(blockVisible(document, 4));
	QVERIFY(blockVisible(document, 5));

	folding.unfoldAll();
	folding.clearState();
	for (int i = 0; i < 6; ++i)
		QVERIFY(blockVisible(document, i));
}

QTEST_MAIN(TestCodeFolding)
#include "test_codefolding.moc"
