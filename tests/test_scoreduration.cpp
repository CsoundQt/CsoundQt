/*
    Copyright (C) 2026 CsoundQt contributors

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published by
    the Free Software Foundation; either version 2.1 of the License, or
    (at your option) any later version.

    CsoundQt is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.
*/

#include <QtTest>

#include "scoreduration.h"

class TestScoreDuration : public QObject
{
    Q_OBJECT

private slots:
    void testEmptyScore();
    void testHighestEventEnd();
    void testCompactInstrumentNotation();
    void testQuotedInstrumentName();
    void testTimedEndMarkerWins();
    void testBareEndMarkerStopsTheScan();
    void testHeldNoteIsUndefined();
    void testTimedEndMarkerWithHeldNote();
    void testZeroDurationNote();
    void testDummyTableEvents();
    void testCommentsAndMacros();
    void testEndMarkerCommentedOut();
    void testEndMarkerAppended();
    void testEndMarkerNumberFormat();
    void testDocumentScoreReplaced();
    void testRenderLimitDocument();
    void testRenderLimitUniqueName();
    void testRenderLimitNeedsSections();
    void testRenderLimitAddsScoreSection();
};

void TestScoreDuration::testEmptyScore()
{
    // Csound never reaches the end of a score without any statement, so the
    // render length is unknown (it keeps going until it is stopped).
    const ScoreDuration::Result result = ScoreDuration::parse(QString());
    QVERIFY(!result.defined);
    QVERIFY(!result.hasEndMarker);

    const ScoreDuration::Result comments = ScoreDuration::parse(
        "\n; nothing here\n// nor here\n   \n");
    QVERIFY(!comments.defined);

    // A section end on its own does not give the score an end either.
    QVERIFY(!ScoreDuration::parse("s\n").defined);

    // A preprocessor directive could bring in a score, but its content is
    // not known here.
    QVERIFY(!ScoreDuration::parse("#include \"other.sco\"\n").defined);

    // A table or a tempo statement is enough for Csound to finish at once.
    const ScoreDuration::Result table = ScoreDuration::parse(
        "f 1 0 4096 10 1\n");
    QVERIFY(table.defined);
    QCOMPARE(table.seconds, 0.0);
    const ScoreDuration::Result tempo = ScoreDuration::parse("t 0 60\n");
    QVERIFY(tempo.defined);
    QCOMPARE(tempo.seconds, 0.0);
}

void TestScoreDuration::testHighestEventEnd()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 2\n"
        "i 2 3 1\n"
        "i 3 0 0.5\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 4.0);
    QVERIFY(!result.hasEndMarker);
}

void TestScoreDuration::testCompactInstrumentNotation()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i1 0 2\n"
        "i 2 1 0.5\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 2.0);
}

void TestScoreDuration::testQuotedInstrumentName()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i \"my instr\" 1 2\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 3.0);
}

void TestScoreDuration::testTimedEndMarkerWins()
{
    // Csound keeps rendering until the end marker, even when the last note
    // ends earlier (i 1 0 1 + "e 3" lasts 3 seconds).
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 1\n"
        "e 3\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 3.0);
    QVERIFY(result.hasEndMarker);
    QCOMPARE(result.endMarkerLine, 1);
    QVERIFY(result.endMarkerHasTime);
    QCOMPARE(result.endMarkerTime, 3.0);
}

void TestScoreDuration::testBareEndMarkerStopsTheScan()
{
    // Events after a bare end marker are not performed.
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 1\n"
        "e\n"
        "i 1 2 1\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 1.0);
    QVERIFY(result.hasEndMarker);
    QVERIFY(!result.endMarkerHasTime);
    QCOMPARE(result.endMarkerLine, 1);
}

void TestScoreDuration::testHeldNoteIsUndefined()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 1\n"
        "i 2 2 -1\n");
    QVERIFY(!result.defined);
    QVERIFY(!result.hasEndMarker);
}

void TestScoreDuration::testTimedEndMarkerWithHeldNote()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 -1\n"
        "e 10\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 10.0);
}

void TestScoreDuration::testZeroDurationNote()
{
    // p3 = 0 is a note that does not run; it only marks a point in time.
    const ScoreDuration::Result result = ScoreDuration::parse(
        "i 1 0 0\n"
        "i 2 1.5 0\n");
    QVERIFY(result.defined);
    QCOMPARE(result.seconds, 1.5);
}

void TestScoreDuration::testDummyTableEvents()
{
    QCOMPARE(ScoreDuration::parse("f0 5\n").seconds, 5.0);
    QCOMPARE(ScoreDuration::parse("f 0 7\n").seconds, 7.0);
    QCOMPARE(ScoreDuration::parse("i 1 0 10\nf0 3\n").seconds, 10.0);
}

void TestScoreDuration::testCommentsAndMacros()
{
    const ScoreDuration::Result result = ScoreDuration::parse(
        "; i 9 99 99\n"
        "// i 9 99 99\n"
        "i 1 0 2 ; i 9 99 99\n"
        "i 2 0 $DUR\n"
        "#include \"other.sco\"\n");
    // The macro duration cannot be known: the estimate stays undefined.
    QVERIFY(!result.defined);
}

void TestScoreDuration::testEndMarkerCommentedOut()
{
    const QString score = "i 1 0 1\n  e 3 ; stop\n";
    const QString result = ScoreDuration::withEndMarker(score, 5.0);
    QVERIFY(result.contains("i 1 0 1"));
    QVERIFY(result.contains("  ;e 3 ; stop"));
    QVERIFY(result.endsWith("e 5\n"));
    QVERIFY(!result.contains("\ne 3"));
}

void TestScoreDuration::testEndMarkerAppended()
{
    const QString withoutNewline = "i 1 0 1";
    QCOMPARE(ScoreDuration::withEndMarker(withoutNewline, 2.5),
             QString("i 1 0 1\ne 2.5\n"));
    QCOMPARE(ScoreDuration::withEndMarker(QString(), 1.0),
             QString("e 1\n"));
    // More than one marker is commented out.
    const QString two = "e\ni 1 0 1\ne 2\n";
    const QString result = ScoreDuration::withEndMarker(two, 4.0);
    QCOMPARE(result, QString(";e\ni 1 0 1\n;e 2\ne 4\n"));
    // Without a duration the text is left as it is.
    QCOMPARE(ScoreDuration::withEndMarker(two, 0.0), two);
}

void TestScoreDuration::testEndMarkerNumberFormat()
{
    QVERIFY(ScoreDuration::withEndMarker("i 1 0 1\n", 3.0).endsWith("e 3\n"));
    QVERIFY(ScoreDuration::withEndMarker("i 1 0 1\n", 2.5).endsWith("e 2.5\n"));
    QVERIFY(ScoreDuration::withEndMarker("i 1 0 1\n", 1.25).endsWith("e 1.25\n"));
    QVERIFY(ScoreDuration::withEndMarker("i 1 0 1\n", 0.1).endsWith("e 0.1\n"));
}

void TestScoreDuration::testDocumentScoreReplaced()
{
    const QString document =
        "<CsoundSynthesizer>\n"
        "<CsOptions>\n"
        "-n -d\n"
        "</CsOptions>\n"
        "<CsInstruments>\n"
        "instr 1\n"
        "endin\n"
        "</CsInstruments>\n"
        "<CsScore>\n"
        "i 1 0 1\n"
        "e\n"
        "</CsScore>\n"
        "</CsoundSynthesizer>\n"
        "<bsbPanel>\n"
        " <label>kept</label>\n"
        "</bsbPanel>\n";

    const QString score = ScoreDuration::withEndMarker("i 1 0 1\ne\n", 2.0);
    const QString result = ScoreDuration::withScore(document, score);
    QVERIFY(!result.isNull());
    QVERIFY(result.contains("<CsOptions>\n-n -d\n</CsOptions>"));
    QVERIFY(result.contains("instr 1\nendin"));
    QVERIFY(result.contains("<CsScore>\ni 1 0 1\n;e\ne 2\n</CsScore>"));
    QVERIFY(result.contains("<bsbPanel>\n <label>kept</label>"));

    // A document without a score section cannot be patched.
    QVERIFY(ScoreDuration::withScore("<CsoundSynthesizer>", "e 1").isNull());
}

void TestScoreDuration::testRenderLimitDocument()
{
    const QString document =
        "<CsoundSynthesizer>\n"
        "<CsInstruments>\n"
        "instr 1\n"
        "  p3 = 8\n"
        "endin\n"
        "</CsInstruments>\n"
        "<CsScore>\n"
        "i 1 0 1\n"
        "e 2\n"
        "</CsScore>\n"
        "</CsoundSynthesizer>\n";

    const QString result = ScoreDuration::withRenderLimit(document, 3.5);
    QVERIFY(!result.isNull());

    // The orchestra gets an instrument that ends the performance at once.
    QVERIFY(result.contains("instr __csqt_stop\n  exitnow\nendin\n"
                            "</CsInstruments>"));
    // The old marker is commented out; the stop event comes before the new
    // marker, because an `e` at the same time would wait for the running
    // notes.
    QVERIFY(result.contains("i 1 0 1\n;e 2\n"
                            "i \"__csqt_stop\" 3.5 1\ne 3.5\n</CsScore>"));
    QVERIFY(!result.contains("\ne 2"));

    // Nothing changes without a duration.
    QCOMPARE(ScoreDuration::withRenderLimit(document, 0.0), document);
}

void TestScoreDuration::testRenderLimitUniqueName()
{
    const QString document =
        "<CsInstruments>\n"
        "instr __csqt_stop\n"
        "endin\n"
        "</CsInstruments>\n"
        "<CsScore>\n"
        "i \"__csqt_stop\" 0 1\n"
        "</CsScore>\n";
    const QString result = ScoreDuration::withRenderLimit(document, 2.0);
    QVERIFY(result.contains("instr __csqt_stop_2\n  exitnow\nendin\n"));
    QVERIFY(result.contains("i \"__csqt_stop_2\" 2 1\n"));
}

void TestScoreDuration::testRenderLimitNeedsSections()
{
    // Without an orchestra the stop instrument cannot be added.
    QVERIFY(ScoreDuration::withRenderLimit("<CsScore></CsScore>", 2.0).isNull());
    // Without a score the render copy gets one (see below).
    QVERIFY(!ScoreDuration::withRenderLimit(
                "<CsInstruments></CsInstruments>", 2.0).isNull());
}

void TestScoreDuration::testRenderLimitAddsScoreSection()
{
    // A .csd without any <CsScore> runs in daemon mode; the render copy gets a
    // score section so that the requested duration has a marker.
    const QString document =
        "<CsoundSynthesizer>\n"
        "<CsInstruments>\n"
        "instr 1\n"
        "endin\n"
        "</CsInstruments>\n"
        "</CsoundSynthesizer>\n";

    const QString result = ScoreDuration::withRenderLimit(document, 4.0);
    QVERIFY(!result.isNull());
    QVERIFY(result.contains("instr __csqt_stop\n  exitnow\nendin\n"
                            "</CsInstruments>"));
    QVERIFY(result.contains("</CsInstruments>\n<CsScore>\n"
                            "i \"__csqt_stop\" 4 1\ne 4\n</CsScore>"));
    // The original document is unchanged.
    QVERIFY(!document.contains("<CsScore>"));
}

QTEST_APPLESS_MAIN(TestScoreDuration)

#include "test_scoreduration.moc"
