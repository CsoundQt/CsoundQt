#ifndef SCOREDURATION_H
#define SCOREDURATION_H

#include <QString>

// What a Csound score says about how long a performance lasts. This is purely
// textual: it does not run Csound and does not follow #include directives in
// the score, so it is an estimate, not a promise. Instruments can extend
// their own duration and can stop the performance with exitnow.
namespace ScoreDuration {

struct Result
{
    // False when the length cannot be known from the score: the score has no
    // performance statement at all (Csound then waits until it is stopped), a
    // note has a negative p3 (held until turned off), or a p-field cannot be
    // evaluated (a macro, for example). An end marker with a time always
    // defines the length.
    bool defined = false;
    double seconds = 0.0;

    // The `e` statement, when the score has one. Events after it are not
    // performed. An end marker with a time sets the performance length.
    bool hasEndMarker = false;
    int endMarkerLine = -1; // 0-based line within the score text
    bool endMarkerHasTime = false;
    double endMarkerTime = 0.0;
};

// The duration the score asks for:
//  - an end marker with a time (`e 30`) defines it;
//  - otherwise the highest p2 + p3 (and any f0 / "f 0" table length) does,
//    as long as no note has a negative p3 (held until turned off) and the
//    score has at least one performance statement, both of which make the
//    result undefined otherwise. An empty score never ends: Csound keeps
//    waiting until it is stopped.
Result parse(const QString &scoreText);

// The score text with every end marker commented out and a new
// `e <seconds>` marker appended. A non-positive seconds returns the text
// unchanged. The original text is not changed: the caller writes the result
// to a render-only copy.
QString withEndMarker(const QString &scoreText, double seconds);

// The document text limited to `seconds`. Any end marker in the score is
// commented out; an instrument that calls exitnow is added to the orchestra
// and started at that time, followed by an `e <seconds>` marker. The extra
// instrument is needed because Csound's `e` lets notes finish, including
// notes whose instrument extends its own p3, so the marker alone cannot cut a
// render short. Returns a null QString when the document has no
// <CsInstruments> or <CsScore> section.
QString withRenderLimit(const QString &documentText, double seconds);

// The document text with everything between <CsScore ...> and </CsScore>
// replaced by scoreText. Everything else -- options, orchestra, widget panels
// -- is kept. Returns a null QString when the document has no score section.
QString withScore(const QString &documentText, const QString &scoreText);

} // namespace ScoreDuration

#endif // SCOREDURATION_H
