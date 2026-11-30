#include "scoreduration.h"

#include <QRegularExpression>
#include <QStringList>

using namespace Qt::StringLiterals;

namespace ScoreDuration {

namespace {

// The code part of a score line: `;` and `//` comments removed. Score lines
// have no string literals, so a simple search is enough.
QString stripComment(const QString &line)
{
    qsizetype cut = line.indexOf(';'_L1);
    const qsizetype slashes = line.indexOf(u"//"_s);
    if (slashes >= 0 && (cut < 0 || slashes < cut))
        cut = slashes;
    return cut >= 0 ? line.left(cut) : line;
}

QStringList fields(const QString &line)
{
    static const QRegularExpression whitespace(uR"(\s+)"_s);
    return stripComment(line).split(whitespace, Qt::SkipEmptyParts);
}

// The number a score field holds, or false when it is not a plain number
// (a macro, an expression, an instrument name).
bool number(const QString &field, double *value)
{
    if (field.isEmpty())
        return false;
    bool ok = false;
    *value = field.toDouble(&ok);
    return ok;
}

enum class Event { No, Known, Unknown };

// An `i` statement: "i 1 0 2", "i1 0 2" and "i \"name\" 0 2" are all valid.
// Unknown means the line is an instrument event whose p2 or p3 is not a plain
// number (a macro, for example), so its end cannot be computed.
Event instrumentEvent(const QStringList &tokens, double *start, double *duration)
{
    if (tokens.isEmpty())
        return Event::No;
    const QString &event = tokens.first();
    int index = -1;
    if (event == u"i"_s) {
        index = 1;
        if (tokens.size() > index && tokens.at(index).startsWith('"'_L1))
            ++index; // a quoted instrument name
        ++index;     // the instrument
    }
    else if (event.size() > 1 && event.startsWith('i'_L1)) {
        bool instrumentNumber = false;
        event.mid(1).toInt(&instrumentNumber);
        if (!instrumentNumber)
            return Event::No;
        index = 1;
    }
    else {
        return Event::No;
    }
    if (tokens.size() <= index)
        return Event::Unknown;
    if (!number(tokens.at(index), start))
        return Event::Unknown;
    // A missing p3 is 0: such a note has no duration.
    *duration = 0.0;
    if (tokens.size() > index + 1 && !number(tokens.at(index + 1), duration))
        return Event::Unknown;
    return Event::Known;
}

// The length of a dummy table event: "f0 5" or "f 0 5".
bool dummyTableEvent(const QStringList &tokens, double *duration)
{
    if (tokens.isEmpty())
        return false;
    if (tokens.first() == u"f0"_s) {
        return tokens.size() > 1 && number(tokens.at(1), duration);
    }
    if (tokens.first() == u"f"_s && tokens.size() > 2
            && tokens.at(1) == u"0"_s) {
        return number(tokens.at(2), duration);
    }
    return false;
}

bool isEndMarker(const QStringList &tokens)
{
    return !tokens.isEmpty() && tokens.first() == u"e"_s;
}

// True for a statement that makes the score perform something and therefore
// ends at some point. A section end ("s") on its own does not: Csound keeps
// waiting, like it does for an empty score. A preprocessor directive is not a
// statement we can look through, so the content it pulls in is unknown.
bool startsPerformance(const QStringList &tokens)
{
    if (tokens.isEmpty())
        return false;
    const QString &first = tokens.first();
    if (first == u"s"_s)
        return false;
    if (first.startsWith('#'_L1))
        return false;
    return true;
}

QString formatSeconds(double seconds)
{
    QString text = QString::number(seconds, 'f', 6);
    while (text.endsWith('0'_L1))
        text.chop(1);
    if (text.endsWith('.'_L1))
        text.chop(1);
    return text;
}

} // namespace

Result parse(const QString &scoreText)
{
    Result result;
    double end = 0.0;
    bool undefined = false; // a held note, or a p-field we cannot evaluate
    bool performs = false;  // the score has a statement to perform

    const QStringList lines = scoreText.split('\n'_L1);
    for (int lineIndex = 0; lineIndex < lines.size(); ++lineIndex) {
        const QStringList tokens = fields(lines.at(lineIndex));
        if (tokens.isEmpty())
            continue;

        if (startsPerformance(tokens))
            performs = true;

        if (isEndMarker(tokens)) {
            result.hasEndMarker = true;
            result.endMarkerLine = lineIndex;
            double time = 0.0;
            if (tokens.size() > 1 && number(tokens.at(1), &time)) {
                result.endMarkerHasTime = true;
                result.endMarkerTime = time;
            }
            // Events after the marker are not performed.
            break;
        }
        double start = 0.0;
        double duration = 0.0;
        const Event event = instrumentEvent(tokens, &start, &duration);
        if (event == Event::Unknown) {
            undefined = true;
            continue;
        }
        if (event == Event::Known) {
            if (duration < 0.0)
                undefined = true; // held until turned off
            else
                end = qMax(end, start + duration);
            continue;
        }
        if (dummyTableEvent(tokens, &duration))
            end = qMax(end, duration);
    }

    if (result.endMarkerHasTime) {
        result.defined = true;
        result.seconds = result.endMarkerTime;
    }
    else if (undefined || !performs) {
        // No performance statement: Csound never reaches the end of the score
        // and runs until it is stopped.
        result.defined = false;
    }
    else {
        result.defined = true;
        result.seconds = end;
    }
    return result;
}

// The score text with every end marker commented out.
QString withoutEndMarker(const QString &scoreText)
{
    QStringList lines = scoreText.split('\n'_L1);
    // A trailing newline leaves an empty last element; drop it and let the
    // join at the end put the newline back.
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();

    for (QString &line : lines) {
        const QStringList tokens = fields(line);
        if (!isEndMarker(tokens))
            continue;
        // Comment the marker out, keeping the indentation.
        const qsizetype indent = line.indexOf(stripComment(line).trimmed());
        if (indent >= 0)
            line.insert(indent, ';'_L1);
        else
            line.prepend(';'_L1);
    }

    QString text = lines.join('\n'_L1);
    if (!text.isEmpty())
        text += '\n'_L1;
    return text;
}

QString withEndMarker(const QString &scoreText, double seconds)
{
    if (seconds <= 0.0)
        return scoreText;
    return withoutEndMarker(scoreText) + u"e "_s + formatSeconds(seconds)
            + '\n'_L1;
}

QString withRenderLimit(const QString &documentText, double seconds)
{
    if (seconds <= 0.0)
        return documentText;

    const qsizetype instrEnd = documentText.indexOf(u"</CsInstruments>"_s);
    if (instrEnd < 0)
        return QString();

    // A name the document does not use yet.
    QString stopName = u"__csqt_stop"_s;
    for (int n = 2; documentText.contains(stopName); ++n)
        stopName = u"__csqt_stop_%1"_s.arg(n);

    const QString number = formatSeconds(seconds);
    const qsizetype scoreTag = documentText.lastIndexOf(u"<CsScore"_s);
    const qsizetype scoreOpen = scoreTag >= 0
            ? documentText.indexOf(u'>', scoreTag) : -1;
    const qsizetype scoreEnd = scoreOpen >= 0
            ? documentText.indexOf(u"</CsScore>"_s, scoreOpen) : -1;
    if (scoreTag >= 0 && scoreEnd < 0)
        return QString(); // a score section that cannot be read

    QString score;
    if (scoreEnd >= 0) {
        // Replace the score, dropping the document's own end markers: the
        // requested duration defines the render, even when it is longer.
        score = withoutEndMarker(documentText.mid(
                                     scoreOpen + 1, scoreEnd - scoreOpen - 1));
    }
    // The stop must be listed before the end marker: at the same time Csound
    // handles score events in file order, and an `e` waits for the running
    // notes, while this instrument ends the performance immediately.
    score += u"i \"%1\" %2 1\n"_s.arg(stopName, number);
    score += u"e "_s + number + '\n'_L1;

    QString text;
    if (scoreEnd >= 0) {
        text = withScore(documentText, score);
    }
    else {
        // The document has no score at all (Csound would run it in daemon
        // mode): give the render copy one, right after the orchestra.
        text = documentText;
        text.insert(instrEnd + qstrlen("</CsInstruments>"),
                    u"\n<CsScore>\n"_s + score + u"</CsScore>\n"_s);
    }
    if (text.isEmpty())
        return QString();

    const qsizetype insertAt = text.indexOf(u"</CsInstruments>"_s);
    if (insertAt < 0)
        return QString();
    text.insert(insertAt, u"\ninstr %1\n  exitnow\nendin\n"_s.arg(stopName));
    return text;
}

QString withScore(const QString &documentText, const QString &scoreText)
{
    const qsizetype tagStart = documentText.lastIndexOf(u"<CsScore"_s);
    const qsizetype openEnd = tagStart >= 0
            ? documentText.indexOf(u'>', tagStart) : -1;
    const qsizetype closeStart = openEnd >= 0
            ? documentText.indexOf(u"</CsScore>"_s, openEnd) : -1;
    if (closeStart < 0)
        return QString();
    QString inner = scoreText;
    if (!inner.isEmpty() && !inner.endsWith('\n'_L1))
        inner += '\n'_L1;
    return documentText.left(openEnd + 1) + '\n' + inner
            + documentText.mid(closeStart);
}

} // namespace ScoreDuration
