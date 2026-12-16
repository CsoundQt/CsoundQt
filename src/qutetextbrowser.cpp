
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

#include "qutetextbrowser.h"

#include "bundledfonts.h"
#include "selectcolorbutton.h"
#include "widgetlayout.h"
#include "widgetstyle.h"

#include <QApplication>
#include <QDir>
#include <QPair>
#include <QVector>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QEvent>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QSpinBox>
#include <QSyntaxHighlighter>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QUrl>
#include <QXmlStreamWriter>

using namespace Qt::StringLiterals;

namespace {

// QML strings need the usual C-style escapes.
QString qmlString(const QString &text)
{
	QString out = text;
	out.replace(u'\\', u"\\\\"_s);
	out.replace(u'"', u"\\\""_s);
	out.replace(u'\n', u"\\n"_s);
	return out;
}

QString normalizedFormat(const QString &value)
{
	// Plain text is a Label's job; a Text Browser is Markdown or HTML.
	return value.trimmed().toLower() == u"html"_s ? u"html"_s : u"markdown"_s;
}

// An unset border colour keeps following the text colour, so it is omitted
// from the file rather than being frozen to the current text colour.
void writeBorderColor(QXmlStreamWriter &s, const QVariant &value)
{
	const QColor color = value.value<QColor>();
	if (color.isValid())
		QuteWidget::writeColorElement(s, u"bordercolor"_s, color);
}

// Starting stylesheet inserted from the CSS tab. Only properties from Qt's
// documented subset are used.
const QString cssTemplate = uR"(/* Qt rich text supports a limited CSS subset.
   Edit the values below and apply to restyle the document. */

h1, h2, h3 {
    color: #2c3e50;
    font-weight: bold;
    margin-top: 12px;
    margin-bottom: 6px;
}

p {
    color: #232627;
    line-height: 100%;
    margin-top: 6px;
    margin-bottom: 6px;
}

a {
    color: #2980b9;
    text-decoration: underline;
}

/* Inline code. Text sizes come from the widget's Font Size, not from CSS. */
code {
    font-family: monospace;
    background-color: #f4f4f4;
}

/* Fenced code blocks. */
pre {
    font-family: monospace;
    background-color: #f4f4f4;
}

table {
    background-color: #ffffff;
    margin-top: 8px;
    margin-bottom: 8px;
}
)"_s;

// The Markdown importer writes the application font family and size into the
// generated <body> style. That inline size pins paragraphs, list items and
// code to whatever size was current when the Markdown was imported; only
// headings (which carry a relative xx-large/x-large keyword) follow the
// widget's font. Drop the two font declarations so the base font set in
// updateAppearance() governs every text block, with no CSS required.
void stripBodyFontStyles(QString &html)
{
	static const QRegularExpression bodyRx{u"<body([^>]*)>"_s};
	const QRegularExpressionMatch bodyMatch = bodyRx.match(html);
	if (!bodyMatch.hasMatch())
		return;
	static const QRegularExpression styleRx{uR"attr(style\s*=\s*"([^"]*)")attr"_s};
	const QRegularExpressionMatch styleMatch = styleRx.match(bodyMatch.captured());
	if (!styleMatch.hasMatch())
		return;
	QString style = styleMatch.captured(1);
	static const QRegularExpression fontDeclRx{
	            uR"(\s*font-(?:size|family)\s*:[^;]*;)"_s};
	style.remove(fontDeclRx);
	QString tag = bodyMatch.captured();
	tag.replace(styleMatch.capturedStart(), styleMatch.capturedLength(),
	            u"style=\""_s + style + u"\""_s);
	html.replace(bodyMatch.capturedStart(), bodyMatch.capturedLength(), tag);
}

// Internal stylesheet derived from the widget's Font Size. The importer does
// not emit font sizes for ordinary blocks, so the widget font alone would
// reach only the elements with relative keyword sizes (the headings). This
// gives every text block a size based on the property. User CSS is appended
// after these rules and can still override any of them.
QString baseStyleSheet(const QuteWidget *widget)
{
	const qreal base = qMax(1, widget->fontPixelSize());
	const auto px = [base](double factor) {
		return WidgetUi::formatPoints(qMax(0.1, base * factor));
	};
	return u"p, li, td, th, blockquote, pre, code { font-size: %1px; } "
	       u"h1 { font-size: %2px; } h2 { font-size: %3px; } "
	       u"h3 { font-size: %4px; } h4 { font-size: %5px; } "
	       u"h5 { font-size: %6px; } h6 { font-size: %7px; }"_s
	    .arg(px(1.0), px(2.0), px(1.6), px(1.3), px(1.15), px(1.1), px(1.0));
}

// QTextMarkdownImporter emits one <pre> block per line of a fenced code block,
// so CSS margins and backgrounds get applied to every line. Merge consecutive
// <pre> blocks into one with line breaks between them.
void mergePreBlocks(QString &html)
{
	static const QRegularExpression preRx{
	            uR"(<pre[^>]*>(.*?)</pre>)"_s,
	            QRegularExpression::DotMatchesEverythingOption};

	QString result;
	int copiedTo = 0;
	QStringList lines;
	int runStart = -1;
	int runEnd = -1;
	const auto flush = [&]() {
		if (lines.isEmpty())
			return;
		result += u"<pre>"_s + lines.join(u"<br>"_s) + u"</pre>"_s;
		lines.clear();
	};

	auto it = preRx.globalMatch(html);
	while (it.hasNext()) {
		const QRegularExpressionMatch match = it.next();
		const bool consecutive = !lines.isEmpty()
		        && html.mid(runEnd, match.capturedStart() - runEnd).trimmed().isEmpty();
		if (!consecutive) {
			flush();
			runStart = match.capturedStart();
			result += html.mid(copiedTo, runStart - copiedTo);
		}
		lines << match.captured(1);
		runEnd = match.capturedEnd();
		copiedTo = runEnd;
	}
	flush();
	result += html.mid(copiedTo);
	html = result;
}

// Qt's Markdown importer drops the language tag of fenced code blocks, so
// csound blocks are temporarily replaced by a one-line token. After the HTML
// has been generated the token is swapped for colourised source code.
using CodeBlocks = QVector<QPair<QString, QString>>; // token, source

CodeBlocks takeCsoundBlocks(QString &markdown)
{
	static const QRegularExpression fenceRx{
	            uR"(^```[ \t]*csound[ \t]*\r?\n(.*?)^```[ \t\r]*$)"_s,
	            QRegularExpression::MultilineOption
	            | QRegularExpression::DotMatchesEverythingOption};

	CodeBlocks blocks;
	QString result;
	int copiedTo = 0;
	auto it = fenceRx.globalMatch(markdown);
	while (it.hasNext()) {
		const QRegularExpressionMatch match = it.next();
		result += markdown.mid(copiedTo, match.capturedStart() - copiedTo);
		const QString token = u"CSQTCB%1"_s.arg(blocks.size());
		result += u"```csound\n"_s + token + u"\n```"_s;
		blocks.append({token, match.captured(1)});
		copiedTo = match.capturedEnd();
	}
	result += markdown.mid(copiedTo);
	markdown = result;
	return blocks;
}

// Minimal Csound token colouring: enough to make short examples in a Text
// Browser readable without pulling in the editor's full theme/opcode machinery.
QString highlightCsound(const QString &code)
{
	static const QStringList keywords{
		u"instr"_s, u"endin"_s, u"opcode"_s, u"endop"_s,
		u"if"_s, u"then"_s, u"elseif"_s, u"else"_s, u"endif"_s,
		u"while"_s, u"do"_s, u"od"_s, u"until"_s, u"return"_s,
		u"goto"_s, u"igoto"_s, u"kgoto"_s, u"schedule"_s};
	static const QRegularExpression tokenRx{
	            uR"((?:;|//)[^\n]*|"(?:[^"\\]|\\.)*"|\b\d+(?:\.\d+)?\b|:\w+|@\w+|\b[A-Za-z_]\w*\b)"_s};

	const bool dark = QuteWidget::isDarkTheme();
	const QString commentColor = dark ? u"#9aa0a6"_s : u"#7f8c8d"_s;
	const QString stringColor = dark ? u"#ffd43b"_s : u"#b8860b"_s;
	const QString numberColor = dark ? u"#8ce99a"_s : u"#0a7a3d"_s;
	const QString typeColor = dark ? u"#e0bee8"_s : u"#7d3c98"_s;
	const QString keywordColor = dark ? u"#7ee0ff"_s : u"#1a5f8a"_s;
	const QString opcodeColor = dark ? u"#d2a8ff"_s : u"#6c3aa0"_s;

	const auto styled = [](const QString &text, const QString &color,
	                       bool bold = false) {
		return u"<span style=\"color:"_s + color
		       + (bold ? u"; font-weight:bold"_s : QString())
		       + u";\">"_s + text.toHtmlEscaped() + u"</span>"_s;
	};

	const QStringList lines = code.split(u'\n');
	QStringList highlighted;
	highlighted.reserve(lines.size());
	for (const QString &line : lines) {
		QString html;
		int copiedTo = 0;
		auto it = tokenRx.globalMatch(line);
		while (it.hasNext()) {
			const QRegularExpressionMatch match = it.next();
			html += line.mid(copiedTo, match.capturedStart() - copiedTo).toHtmlEscaped();
			const QString token = match.captured();
			QString color;
			bool bold = false;
			if (token.startsWith(u';') || token.startsWith(u"//"_s)) {
				color = commentColor;
			} else if (token.startsWith(u'"')) {
				color = stringColor;
			} else if (token.startsWith(u':') || token.startsWith(u'@')) {
				color = typeColor;
			} else if (token.at(0).isDigit()) {
				color = numberColor;
			} else if (keywords.contains(token)) {
				color = keywordColor;
				bold = true;
			} else if (match.capturedEnd() < line.size()
			           && line.at(match.capturedEnd()) == u'(') {
				color = opcodeColor;
			}
			if (!color.isEmpty())
				html += styled(token, color, bold);
			else
				html += token.toHtmlEscaped();
			copiedTo = match.capturedEnd();
		}
		html += line.mid(copiedTo).toHtmlEscaped();
		highlighted << html;
	}
	return highlighted.join(u"<br>"_s);
}

void insertHighlightedBlocks(QString &html, const CodeBlocks &blocks)
{
	for (const auto &[token, source] : blocks) {
		// The token sits inside the <pre> block. Replace only the token, so the
		// surrounding <pre> keeps its own styling and the "code" rules stay
		// reserved for inline code.
		html.replace(token, highlightCsound(source));
	}
}

// Relative image paths in Markdown/HTML are resolved against the .csd file,
// not the application's working directory.
QString documentDirectory(const QuteWidget *widget)
{
	if (auto *layout = qobject_cast<const WidgetLayout *>(widget->parentWidget()))
		return layout->documentDirectory();
	return QDir::currentPath();
}

} // namespace

// The text field in the properties dialog shows the raw Markdown source, so
// give it a lightweight highlighter: bold, italic, headings, code and links.
class MarkdownHighlighter : public QSyntaxHighlighter
{
public:
	explicit MarkdownHighlighter(QTextDocument *parent)
		: QSyntaxHighlighter(parent)
	{
		const QPalette pal = qApp->palette();
		const bool dark = QuteWidget::isDarkTheme();

		m_heading.setForeground(QColor(dark ? u"#7ee0ff"_s : u"#1a5f8a"_s));
		m_heading.setFontWeight(QFont::Bold);
		m_bold.setFontWeight(QFont::Bold);
		m_italic.setFontItalic(true);
		m_link.setForeground(QColor(dark ? u"#5dade2"_s : u"#2980b9"_s));
		m_link.setUnderlineStyle(QTextCharFormat::SingleUnderline);

		// Same family as the editor, so Markdown tables line up on screen.
		const QString family = BundledFonts::resolveFamily(
		            WidgetUi::editorFontFamily());
		QFont mono(family);
		mono.setPointSize(10);
		m_code.setFont(mono);
		m_code.setBackground(pal.color(QPalette::AlternateBase));
		m_fenceFormat = m_code;
	}

	void setMarkdown(bool markdown)
	{
		if (m_enabled == markdown)
			return;
		m_enabled = markdown;
		rehighlight();
	}

protected:
	void highlightBlock(const QString &text) override
	{
		if (!m_enabled)
			return;

		// Fenced code blocks span lines; while inside one, leave the text alone.
		if (previousBlockState() == 1) {
			setFormat(0, text.size(), m_fenceFormat);
			if (m_fenceRx.match(text).hasMatch())
				setCurrentBlockState(0);
			return;
		}
		if (m_fenceRx.match(text).hasMatch()) {
			setFormat(0, text.size(), m_fenceFormat);
			setCurrentBlockState(1);
			return;
		}

		apply(m_heading, text, m_headingRx);
		apply(m_bold, text, m_boldRx);
		apply(m_italic, text, m_italicRx);
		apply(m_code, text, m_codeRx);
		apply(m_link, text, m_linkRx);
	}

private:
	void apply(const QTextCharFormat &format, const QString &text,
	           const QRegularExpression &rx)
	{
		auto it = rx.globalMatch(text);
		while (it.hasNext()) {
			const QRegularExpressionMatch match = it.next();
			setFormat(match.capturedStart(), match.capturedLength(), format);
		}
	}

	bool m_enabled = true;
	QTextCharFormat m_heading, m_bold, m_italic, m_code, m_link, m_fenceFormat;
	QRegularExpression m_headingRx{u"^#{1,6}\\s+.*$"_s};
	QRegularExpression m_fenceRx{u"^\\s*```"_s};
	QRegularExpression m_boldRx{u"(\\*\\*|__).+?\\1"_s};
	QRegularExpression m_italicRx{u"(?<!\\*)\\*(?!\\*)[^*\\n]+?\\*"_s};
	QRegularExpression m_codeRx{u"`[^`\\n]+`"_s};
	QRegularExpression m_linkRx{u"\\[[^\\]\\n]+\\]\\([^)\\n]+\\)"_s};
};

// Same idea for the HTML source: colour tags, attribute names/values,
// entities and comments without needing a full HTML parser.
class HtmlHighlighter : public QSyntaxHighlighter
{
public:
	explicit HtmlHighlighter(QTextDocument *parent)
		: QSyntaxHighlighter(parent)
	{
		const bool dark = QuteWidget::isDarkTheme();
		m_tag.setForeground(QColor(dark ? u"#7ee0ff"_s : u"#1a5f8a"_s));
		m_name.setForeground(QColor(dark ? u"#7ee0ff"_s : u"#1a5f8a"_s));
		m_name.setFontWeight(QFont::Bold);
		m_attribute.setForeground(QColor(dark ? u"#e0bee8"_s : u"#7d3c98"_s));
		m_value.setForeground(QColor(dark ? u"#8ce99a"_s : u"#0a7a3d"_s));
		m_entity.setForeground(QColor(dark ? u"#ffd43b"_s : u"#b8860b"_s));
		m_comment.setForeground(QColor(dark ? u"#9aa0a6"_s : u"#7f8c8d"_s));
		m_comment.setFontItalic(true);
	}

	void setHtml(bool html)
	{
		if (m_enabled == html)
			return;
		m_enabled = html;
		rehighlight();
	}

protected:
	void highlightBlock(const QString &text) override
	{
		if (!m_enabled)
			return;
		apply(m_tag, text, m_tagRx);
		apply(m_name, text, m_nameRx);
		apply(m_attribute, text, m_attributeRx);
		apply(m_value, text, m_valueRx);
		apply(m_entity, text, m_entityRx);
		apply(m_comment, text, m_commentRx);
	}

private:
	void apply(const QTextCharFormat &format, const QString &text,
	           const QRegularExpression &rx)
	{
		auto it = rx.globalMatch(text);
		while (it.hasNext()) {
			const QRegularExpressionMatch match = it.next();
			setFormat(match.capturedStart(), match.capturedLength(), format);
		}
	}

	bool m_enabled = false;
	QTextCharFormat m_tag, m_name, m_attribute, m_value, m_entity, m_comment;
	QRegularExpression m_tagRx{u"</?[A-Za-z][^>]*>"_s};
	QRegularExpression m_nameRx{u"</?\\s*([A-Za-z][A-Za-z0-9-]*)"_s};
	QRegularExpression m_attributeRx{u"\\s([A-Za-z_:][A-Za-z0-9_:.-]*)\\s*="_s};
	QRegularExpression m_valueRx{u"=\\s*(\"[^\"]*\"|'[^']*')"_s};
	QRegularExpression m_entityRx{u"&[A-Za-z#][A-Za-z0-9#]*;"_s};
	QRegularExpression m_commentRx{u"<!--.*?-->"_s};
};

QuteTextBrowser::QuteTextBrowser(QWidget *parent) : QuteWidget(parent)
{
	m_browser = new QTextBrowser(this);
	m_widget = m_browser;
	m_browser->setReadOnly(true);
	// Links are handled explicitly (see anchorClicked()). Disabling Qt's own
	// navigation keeps a kiosk panel from leaving the application by accident.
	m_browser->setOpenLinks(false);
	m_browser->setOpenExternalLinks(false);
	m_browser->setFocusPolicy(Qt::StrongFocus);
	m_browser->setContextMenuPolicy(Qt::NoContextMenu);
	connect(m_browser, &QTextBrowser::anchorClicked,
	        this, &QuteTextBrowser::anchorClicked);

	// No value channel: the text is static unless changed from Csound with a
	// method-like property (setmarkdown/sethtml).
	setProperty("CSQT_objectName", QString());
	setProperty("CSQT_label", QString());
	setProperty("CSQT_css", QString());
	setProperty("CSQT_textformat", u"markdown"_s);
	setProperty("CSQT_links", u"ignore"_s);
	// Method-like properties written with outvalue(); see transitoryProperties().
	setProperty("CSQT_setmarkdown", QString());
	setProperty("CSQT_sethtml", QString());
	setProperty("CSQT_font", QApplication::font().family());
	setProperty("CSQT_fontsize", 10);
	setProperty("CSQT_color", qApp->palette().color(QPalette::Text));
	setProperty("CSQT_bgcolor", qApp->palette().color(QPalette::Window));
	setProperty("CSQT_bgcolormode", false);
	setProperty("CSQT_bordercolor", QColor());
	setProperty("CSQT_bordermode", u"noborder"_s);
	setProperty("CSQT_borderwidth", 0);
	setProperty("CSQT_borderradius", 0);
	setProperty("CSQT_padding", 4);
	setProperty("CSQT_visible", true);
	setProperty("CSQT_enabled", true);
	setProperty("CSQT_locked", false);

	m_contentTimer.setSingleShot(true);
	m_contentTimer.setInterval(150);
	connect(&m_contentTimer, &QTimer::timeout, this, [this]() {
		updateContent();
	});
}

QuteTextBrowser::~QuteTextBrowser() = default;

QuteWidgetType QuteTextBrowser::getWidgetTypeID()
{
	return QuteWidgetType::TEXTBROWSER;
}

QString QuteTextBrowser::getWidgetType()
{
	return u"BSBTextBrowser"_s;
}

void QuteTextBrowser::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	updateContent();
	updateAppearance();
}

void QuteTextBrowser::applyZoomProperties()
{
	// Geometry and frame follow each zoom step. Changing the browser font is
	// deferred: it re-lays out the current document, which is the expensive
	// part on a rich Markdown document. updateContent() applies it to a cleared
	// document once the zoom has settled.
	QuteWidget::applyInternalProperties();
	updateFrameStyle();
	m_contentTimer.start();
}

bool QuteTextBrowser::applyProperty(const QString &name)
{
	if (name == u"CSQT_setmarkdown"_s) {
		setContent(property(name.toUtf8().constData()).toString(), u"markdown"_s);
		return true;
	}
	if (name == u"CSQT_sethtml"_s) {
		setContent(property(name.toUtf8().constData()).toString(), u"html"_s);
		return true;
	}
	if (name == u"CSQT_label"_s || name == u"CSQT_css"_s
	        || name == u"CSQT_textformat"_s
	        || name == u"CSQT_font"_s || name == u"CSQT_fontsize"_s
	        || name == u"CSQT_color"_s || name == u"CSQT_bgcolor"_s
	        || name == u"CSQT_bgcolormode"_s || name == u"CSQT_bordercolor"_s
	        || name == u"CSQT_borderwidth"_s || name == u"CSQT_borderradius"_s
	        || name == u"CSQT_padding"_s) {
		updateContent();
		updateAppearance();
		return true;
	}
	if (name == u"CSQT_links"_s) {
		updateAppearance();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

QStringList QuteTextBrowser::transitoryProperties() const
{
	// Method-like properties: outvalue("<name>/sethtml", "...") replaces the
	// document at runtime but is never saved into the widget XML.
	return { u"setmarkdown"_s, u"sethtml"_s };
}

QHash<QString, QString> QuteTextBrowser::propertyDescriptions() const
{
	return {
		{ u"textformat"_s, tr("How the text is interpreted: markdown or html.") },
		{ u"css"_s, tr("Qt rich-text stylesheet applied to the document.") },
		{ u"links"_s, tr("What a clicked link does: ignore (default) or external.") },
		{ u"setmarkdown"_s, tr("Method: replace the Markdown source, written with outvalue.") },
		{ u"sethtml"_s, tr("Method: replace the HTML source, written with outvalue.") },
	};
}

void QuteTextBrowser::setContent(const QString &text, const QString &format)
{
	setProperty("CSQT_label", text);
	setProperty("CSQT_textformat", format);
	updateContent();
}

void QuteTextBrowser::updateContent()
{
	if (m_browser == nullptr)
		return;
	// setHtml() rebuilds the document and drops the scroll position. Keep the
	// same place in the text: pixel offsets follow the magnification like the
	// rest of the content, since the document is laid out at the new font size.
	// Prefer the position captured before the zoom action: Qt clamps the
	// scrollbar while the frame grows but the content still has its old size.
	const qreal scale = WidgetUi::unitScale(this);
	const bool fromZoom = m_zoomScrollPending;
	const int vertical = fromZoom ? m_zoomScrollVertical
	                             : m_browser->verticalScrollBar()->value();
	const int horizontal = fromZoom ? m_zoomScrollHorizontal
	                               : m_browser->horizontalScrollBar()->value();
	const qreal baseScale = fromZoom ? m_zoomScrollScale : m_contentScale;
	const qreal ratio = baseScale > 0.0 ? scale / baseScale : 1.0;
	m_contentScale = scale;
	m_zoomScrollPending = false;
	const QString text = property("CSQT_label").toString();
	const QString format = normalizedFormat(property("CSQT_textformat").toString());
	const QString css = property("CSQT_css").toString();
	// The document is about to be re-imported, so apply a changed font to an
	// empty document: setting it while the old content is still there lays that
	// content out at the new size just to throw it away.
	const QFont font = WidgetUi::widgetFont(this);
	if (m_browser->font() != font) {
		m_browser->clear();
		m_browser->setFont(font);
	}
	// The generated base rules set the size of every text block from
	// CSQT_fontsize. User CSS follows them, so an explicit font-size there
	// still wins, but no CSS is needed just to scale the document.
	m_browser->document()->setDefaultStyleSheet(
	            baseStyleSheet(this) + u"\n"_s + css);
	if (format == u"html"_s) {
		m_browser->setHtml(text);
	} else if (!m_cachedHtml.isNull() && m_cachedSource == text
	           && m_cachedFormat == format) {
		// Same document, new stylesheet (e.g. after a zoom step): reuse the
		// processed HTML instead of re-running the Markdown importer.
		m_browser->setHtml(m_cachedHtml);
	} else {
		// QTextMarkdownImporter sets formats directly and ignores the document's
		// default stylesheet, so go through HTML to make CSS work for Markdown too.
		QString source = text;
		const CodeBlocks blocks = takeCsoundBlocks(source);
		QTextDocument markdown;
		markdown.setMarkdown(source);
		QString html = markdown.toHtml();
		// The Markdown importer hardcodes an inline fixed font on code spans
		// instead of emitting <code>. Inline styles beat the document
		// stylesheet, so emit real <code> elements for *inline* code: CSS can
		// then style them with the standard "code" selector. Spans inside a
		// <pre> block are left alone, so fenced code blocks are styled by the
		// "pre" rules and the two selectors do not interfere.
		// The importer writes the application's fixed font family here, which
		// is not necessarily the literal name "monospace" (it follows the
		// editor font setting), so match any font-family span.
		static const QRegularExpression codeSpanRx{
		            uR"(<span style="[^"]*font-family:[^"]*">(.*?)</span>(?!\s*</pre>))"_s};
		html.replace(codeSpanRx, u"<code>\\1</code>"_s);
		mergePreBlocks(html);
		// The importer also hardcodes inline margins on every block. Inline
		// styles beat the stylesheet, so drop them to let CSS margin rules work.
		static const QRegularExpression inlineMarginRx{
		            uR"(\s*margin-(?:top|bottom|left|right):\s*[^;"]+;\s*)"_s};
		html.remove(inlineMarginRx);
		// The importer pins body text to a font size captured at import time.
		// Remove it so baseStyleSheet()/setFont() set the size for all text.
		stripBodyFontStyles(html);
		insertHighlightedBlocks(html, blocks);
		m_cachedSource = text;
		m_cachedFormat = format;
		m_cachedHtml = html;
		m_browser->setHtml(html);
	}
	// Set this after the content: setHtml() resets the base URL.
	m_browser->document()->setBaseUrl(
	            QUrl::fromLocalFile(documentDirectory(this) + QLatin1Char('/')));
	scaleDocumentImages();
	m_browser->verticalScrollBar()->setValue(qRound(vertical * ratio));
	m_browser->horizontalScrollBar()->setValue(qRound(horizontal * ratio));
}

void QuteTextBrowser::beginZoomScroll()
{
	if (m_browser == nullptr || m_zoomScrollPending)
		return;
	m_zoomScrollVertical = m_browser->verticalScrollBar()->value();
	m_zoomScrollHorizontal = m_browser->horizontalScrollBar()->value();
	m_zoomScrollScale = WidgetUi::unitScale(this);
	m_zoomScrollPending = true;
}

void QuteTextBrowser::scaleDocumentImages()
{
	QTextDocument *doc = m_browser->document();
	const qreal scale = WidgetUi::unitScale(this);
	if (doc == nullptr || scale <= 0.0)
		return;
	struct Entry {
		int position;
		int length;
		QTextImageFormat format;
	};
	QVector<Entry> entries;
	for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
		for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
			const QTextFragment fragment = it.fragment();
			if (!fragment.isValid() || !fragment.charFormat().isImageFormat())
				continue;
			QTextImageFormat image = fragment.charFormat().toImageFormat();
			qreal width = image.width();
			qreal height = image.height();
			if (width <= 0.0 || height <= 0.0) {
				// Markdown/HTML without width attributes uses the intrinsic
				// image size, which is in unscaled pixels.
				const QVariant resource = doc->resource(
				        QTextDocument::ImageResource, QUrl(image.name()));
				QSize intrinsic;
				if (resource.canConvert<QImage>())
					intrinsic = resource.value<QImage>().size();
				else if (resource.canConvert<QPixmap>())
					intrinsic = resource.value<QPixmap>().size();
				if (intrinsic.isEmpty())
					continue;
				width = intrinsic.width();
				height = intrinsic.height();
			}
			image.setWidth(width * scale);
			image.setHeight(height * scale);
			entries.append({fragment.position(), fragment.length(), image});
		}
	}
	// Apply after the scan: changing a char format invalidates iterators.
	QTextCursor cursor(doc);
	for (const Entry &entry : entries) {
		cursor.setPosition(entry.position);
		cursor.setPosition(entry.position + entry.length,
		                   QTextCursor::KeepAnchor);
		cursor.setCharFormat(entry.format);
	}
}

void QuteTextBrowser::updateAppearance()
{
	if (m_browser == nullptr)
		return;

	updateBrowserFont();
	updateFrameStyle();
}

void QuteTextBrowser::updateBrowserFont()
{
	if (m_browser == nullptr)
		return;
	const QFont font = WidgetUi::widgetFont(this);
	if (m_browser->font() != font)
		m_browser->setFont(font);
}

void QuteTextBrowser::updateFrameStyle()
{
	if (m_browser == nullptr)
		return;

	QColor textColor = property("CSQT_color").value<QColor>();
	if (!textColor.isValid())
		textColor = qApp->palette().color(QPalette::Text);
	QColor disabledText = QuteWidget::disabledColor(textColor);

	QColor bg = property("CSQT_bgcolor").value<QColor>();
	const bool hasBg = property("CSQT_bgcolormode").toBool();
	const QString bgCss = hasBg && bg.isValid()
	        ? (bg.alpha() < 255 ? bg.name(QColor::HexArgb) : bg.name())
	        : u"transparent"_s;

	QColor border = property("CSQT_bordercolor").value<QColor>();
	if (!border.isValid())
		border = textColor;
	const int borderWidth = propertyPixels("CSQT_borderwidth");
	const int radius = propertyPixels("CSQT_borderradius");
	const int padding = propertyPixels("CSQT_padding");

	const QString css = u"QTextBrowser { color: %1; background-color: %2; "
	                    u"border: %3px solid %4; border-radius: %5px; "
	                    u"padding: %6px; } "
	                    u"QTextBrowser:disabled { color: %7; }"_s
	        .arg(textColor.name(), bgCss, QString::number(borderWidth),
	             border.name(), QString::number(radius), QString::number(padding),
	             disabledText.name());
	m_browser->setStyleSheet(css);

	// Link handling is a widget property so a kiosk panel can stay self-contained.
	const QString links = property("CSQT_links").toString().trimmed().toLower();
	m_browser->setOpenLinks(false);
	m_browser->setOpenExternalLinks(false);
	m_browser->viewport()->setCursor(links == u"external"_s
	                                 ? Qt::PointingHandCursor : Qt::IBeamCursor);

	updateScrollBars();
}

void QuteTextBrowser::updateScrollBars()
{
	if (m_browser == nullptr)
		return;
	// The browser background can come from the widget's own colour properties
	// or CSS rather than the palette, so tell the flat scrollbar helper which
	// colour the scrollbar tracks should blend into.
	QColor background = property("CSQT_bgcolormode").toBool()
	        ? property("CSQT_bgcolor").value<QColor>()
	        : qApp->palette().color(QPalette::Window);
	if (!background.isValid())
		background = qApp->palette().color(QPalette::Window);
	for (QScrollBar *bar : {m_browser->verticalScrollBar(),
	                        m_browser->horizontalScrollBar()}) {
		bar->setProperty("csqtFlatScrollBarBackground", background);
		applyFlatScrollBarStyle(bar);
	}
}

void QuteTextBrowser::changeEvent(QEvent *event)
{
	QuteWidget::changeEvent(event);
	if (event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange)
		updateScrollBars();
}

void QuteTextBrowser::anchorClicked(const QUrl &url)
{
	// ignore is the default: clicking a link never leaves the application.
	if (property("CSQT_links").toString().trimmed().toLower() != u"external"_s)
		return;
	// Restrict external activity to web/mail links; a file:// anchor could
	// otherwise open arbitrary local documents from a kiosk panel.
	if (url.scheme() != u"http"_s && url.scheme() != u"https"_s
	        && url.scheme() != u"mailto"_s)
		return;
	QDesktopServices::openUrl(url);
}

QString QuteTextBrowser::getWidgetXmlText()
{
	xmlText.clear();
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

	s.writeTextElement(u"label"_s, property("CSQT_label").toString());
	const QString css = property("CSQT_css").toString();
	if (!css.isEmpty())
		s.writeTextElement(u"css"_s, css);
	const QString format = normalizedFormat(property("CSQT_textformat").toString());
	if (format != u"markdown"_s) // markdown is the default; keep files stable
		s.writeTextElement(u"textformat"_s, format);
	const QString links = property("CSQT_links").toString().trimmed().toLower();
	if (links != u"ignore"_s) // ignore is the default
		s.writeTextElement(u"links"_s, links);
	s.writeTextElement(u"font"_s, property("CSQT_font").toString());
	s.writeTextElement(u"fontsize"_s, WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));
	s.writeTextElement(u"padding"_s, WidgetUi::formatPoints(property("CSQT_padding").toDouble()));
	s.writeTextElement(u"locked"_s, property("CSQT_locked").toBool()
	                   ? u"true"_s : u"false"_s);

	writeColorElement(s, u"color"_s, property("CSQT_color").value<QColor>());
	s.writeStartElement(u"bgcolor"_s);
	s.writeAttribute(u"mode"_s, property("CSQT_bgcolormode").toBool()
	                 ? u"background"_s : u"nobackground"_s);
	const QColor bg = property("CSQT_bgcolor").value<QColor>();
	s.writeCharacters(bg.alpha() < 255 ? bg.name(QColor::HexArgb) : bg.name());
	s.writeEndElement();

	writeBorderColor(s, property("CSQT_bordercolor"));
	s.writeTextElement(u"bordermode"_s, property("CSQT_bordermode").toString());
	s.writeTextElement(u"borderradius"_s,
	                   WidgetUi::formatPoints(property("CSQT_borderradius").toDouble()));
	s.writeTextElement(u"borderwidth"_s,
	                   WidgetUi::formatPoints(property("CSQT_borderwidth").toDouble()));

	s.writeEndElement();
	return xmlText;
}

QString QuteTextBrowser::getQml()
{
	const QString format = normalizedFormat(property("CSQT_textformat").toString());
	const QString textFormat = format == u"html"_s ? u"RichText"_s
	                                               : u"MarkdownText"_s;
	QColor color = property("CSQT_color").value<QColor>();
	if (!color.isValid())
		color = qApp->palette().color(QPalette::Text);

	QString qml = u"\n\tTextEdit {\n"_s;
	qml += u"\t\tx: %1 * scaleItem.scale\n"_s.arg(QString::number(x()));
	qml += u"\t\ty: %1 * scaleItem.scale\n"_s.arg(QString::number(y()));
	qml += u"\t\twidth: %1 * scaleItem.scale\n"_s.arg(QString::number(width()));
	qml += u"\t\theight: %1 * scaleItem.scale\n"_s.arg(QString::number(height()));
	qml += u"\t\ttext: \"%1\"\n"_s.arg(qmlString(property("CSQT_label").toString()));
	qml += u"\t\ttextFormat: TextEdit.%1\n"_s.arg(textFormat);
	qml += u"\t\treadOnly: true\n"_s;
	qml += u"\t\tcolor: \"%1\"\n"_s.arg(color.name());
	qml += u"\t\tfont.pixelSize: %1 * scaleItem.scale\n"_s
	        .arg(QString::number(property("CSQT_fontsize").toInt()));
	qml += u"\t}\n"_s;
	return qml;
}

void QuteTextBrowser::createPropertiesDialog()
{
	// One tab widget fills the whole area between Geometry and the shared
	// Widget/MIDI footer (which therefore starts at row 2).
	m_footerRow = 2;
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle(tr("Text Browser"));
	dialog->resize(560, 570);

	// No value channel. Keep the optional widget Name in the left column.
	channelLabel->hide();
	nameLineEdit->hide();
	if (widgetGroup != nullptr && widgetNameLabel != nullptr
	        && widgetNameLineEdit != nullptr) {
		if (auto *groupLayout = qobject_cast<QGridLayout *>(widgetGroup->layout())) {
			groupLayout->removeWidget(widgetNameLabel);
			groupLayout->removeWidget(widgetNameLineEdit);
			groupLayout->addWidget(widgetNameLabel, 0, 0,
			                       Qt::AlignRight|Qt::AlignVCenter);
			groupLayout->addWidget(widgetNameLineEdit, 0, 1,
			                       Qt::AlignLeft|Qt::AlignVCenter);
			// No value channel and no tooltip description for a document
			// widget: keep only the Name and put Visible beside it.
			if (descriptionLabel != nullptr) {
				groupLayout->removeWidget(descriptionLabel);
				descriptionLabel->hide();
			}
			if (descriptionLineEdit != nullptr) {
				groupLayout->removeWidget(descriptionLineEdit);
				descriptionLineEdit->hide();
			}
			m_visibleCheckBox = new QCheckBox(tr("Visible"), widgetGroup);
			m_visibleCheckBox->setToolTip(tr("Show or hide the widget."));
			m_visibleCheckBox->setChecked(property("CSQT_visible").toBool());
			groupLayout->addWidget(m_visibleCheckBox, 0, 3, 1, 2,
			                       Qt::AlignLeft|Qt::AlignVCenter);
		}
	}

	m_lockedCheckBox = new QCheckBox(tr("Locked"), geometryGroup);
	m_lockedCheckBox->setToolTip(tr("Lock the text browser in place so it cannot be dragged."));
	m_lockedCheckBox->setChecked(property("CSQT_locked").toBool());
	if (auto *geometryGrid = qobject_cast<QGridLayout *>(geometryGroup->layout())) {
		geometryGrid->addWidget(m_lockedCheckBox, 0, 5,
		                        Qt::AlignLeft|Qt::AlignVCenter);
		geometryGrid->setColumnStretch(5, 0);
		geometryGrid->setColumnStretch(6, 1);
	}

	auto *tabs = new QTabWidget(dialog);
	layout->addWidget(tabs, 1, 0, 1, -1);

	// ---------------------------------------------------------------- Text tab
	auto *textTab = new QWidget;
	auto *textLayout = new QVBoxLayout(textTab);
	textLayout->setContentsMargins(6, 6, 6, 6);
	textLayout->setSpacing(6);

	m_formatCombo = new QComboBox(textTab);
	m_formatCombo->setToolTip(tr("How the text is interpreted."));
	m_formatCombo->addItem(tr("Markdown", "Text format"), u"markdown"_s);
	m_formatCombo->addItem(tr("HTML", "Text format"), u"html"_s);
	const int formatIndex = m_formatCombo->findData(normalizedFormat(
	                            property("CSQT_textformat").toString()));
	m_formatCombo->setCurrentIndex(qMax(0, formatIndex));
	textLayout->addWidget(m_formatCombo);

	m_textEdit = new QTextEdit(textTab);
	m_textEdit->setAcceptRichText(false);
	// Documents are long: make the editing field large enough to work in.
	m_textEdit->setMinimumSize(460, 400);
	m_textEdit->setToolTip(tr("Text shown by this widget."));
	// Same monospaced family as the editor keeps Markdown tables aligned.
	const QString editorFamily = BundledFonts::resolveFamily(
	            WidgetUi::editorFontFamily());
	QFont sourceFont(editorFamily);
	sourceFont.setPointSize(10);
	m_textEdit->setFont(sourceFont);

	// A document can only have one effective highlighter: a second one clears
	// the formats set by the first. Also create it *before* setting the text,
	// otherwise the initial content is never highlighted. The base class
	// deletes the dialog on close, so these must never outlive it.
	const auto attachHighlighter = [this]() {
		delete m_markdownHighlighter;
		m_markdownHighlighter = nullptr;
		delete m_htmlHighlighter;
		m_htmlHighlighter = nullptr;
		if (m_formatCombo->currentData().toString() == u"html"_s) {
			m_htmlHighlighter = new HtmlHighlighter(m_textEdit->document());
			m_htmlHighlighter->setHtml(true);
		} else {
			m_markdownHighlighter = new MarkdownHighlighter(m_textEdit->document());
			m_markdownHighlighter->setMarkdown(true);
		}
	};
	attachHighlighter();
	// Always edit the document *source*. setText() would parse HTML and
	// toPlainText() in applyProperties() would then strip the tags again.
	m_textEdit->setPlainText(property("CSQT_label").toString());
	textLayout->addWidget(m_textEdit, 1);
	tabs->addTab(textTab, tr("Text"));

	connect(m_formatCombo, &QComboBox::currentIndexChanged, this,
	        [this, attachHighlighter](int) { attachHighlighter(); });

	// ------------------------------------------------------------------ CSS tab
	auto *cssTab = new QWidget;
	auto *cssLayout = new QVBoxLayout(cssTab);
	cssLayout->setContentsMargins(6, 6, 6, 6);
	m_cssEdit = new QTextEdit(cssTab);
	m_cssEdit->setAcceptRichText(false);
	m_cssEdit->setPlainText(property("CSQT_css").toString());
	m_cssEdit->setFont(sourceFont);
	m_cssEdit->setToolTip(
	            tr("Qt rich-text stylesheet (a limited CSS subset) applied to the document."));
	cssLayout->addWidget(m_cssEdit, 1);

	auto *templateRow = new QHBoxLayout;
	templateRow->setContentsMargins(0, 0, 0, 0);
	templateRow->addStretch();
	auto *templateButton = new QPushButton(tr("Insert Template..."), cssTab);
	templateButton->setToolTip(tr("Insert a starting stylesheet using Qt's supported properties."));
	connect(templateButton, &QPushButton::clicked, this,
	        [this]() { m_cssEdit->insertPlainText(cssTemplate); });
	templateRow->addWidget(templateButton);
	cssLayout->addLayout(templateRow);

	// --------------------------------------------------------- Appearance tab
	auto *appearance = new QWidget;
	auto *form = new QGridLayout(appearance);
	form->setContentsMargins(6, 6, 6, 6);
	form->setHorizontalSpacing(6);
	form->setVerticalSpacing(8);
	form->setColumnStretch(3, 1);
	int row = 0;

	const auto addRightLabel = [form, appearance](int gridRow, int column,
	                                               const QString &text) {
		form->addWidget(new QLabel(text, appearance), gridRow, column,
		                Qt::AlignRight|Qt::AlignVCenter);
	};

	addRightLabel(row, 0, tr("Links"));
	m_linksCombo = new QComboBox(appearance);
	m_linksCombo->addItem(tr("Ignore", "Link action"), u"ignore"_s);
	m_linksCombo->addItem(tr("External", "Link action"), u"external"_s);
	m_linksCombo->setToolTip(
	            tr("Ignore keeps the panel self-contained; External opens web and mail links."));
	const QString links = property("CSQT_links").toString().trimmed().toLower();
	m_linksCombo->setCurrentIndex(m_linksCombo->findData(
	        links == u"external"_s ? u"external"_s : u"ignore"_s));
	form->addWidget(m_linksCombo, row, 1, 1, 3,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	addRightLabel(row, 0, tr("Font"));
	m_fontCombo = WidgetUi::createFontFamilyComboBox(appearance);
	m_fontCombo->setCurrentText(BundledFonts::resolveFamily(
	        property("CSQT_font").toString()));
	m_fontSizeSpin = WidgetUi::createPointSpinBox(appearance, 1.0, 999.0, 0.5);
	m_fontSizeSpin->setValue(qMax(0.1, property("CSQT_fontsize").toDouble()));
	m_paddingSpin = WidgetUi::createPointSpinBox(appearance, 0.0, 999.0);
	m_paddingSpin->setValue(qMax(0.0, property("CSQT_padding").toDouble()));
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(m_fontCombo);
	fontRow->addWidget(m_fontSizeSpin);
	fontRow->addSpacing(12);
	fontRow->addWidget(new QLabel(tr("Padding"), appearance));
	fontRow->addWidget(m_paddingSpin);
	fontRow->addStretch();
	form->addLayout(fontRow, row, 1, 1, 3,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Text | colour button
	addRightLabel(row, 0, tr("Text"));
	m_textColorButton = new SelectColorButton(appearance);
	m_textColorButton->setToolTip(tr("Text colour."));
	form->addWidget(m_textColorButton, row, 1,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Background checkbox | colour button
	m_bgCheckBox = new QCheckBox(tr("Background"), appearance);
	m_bgCheckBox->setToolTip(tr("Draw the widget background."));
	form->addWidget(m_bgCheckBox, row, 0,
	                Qt::AlignLeft|Qt::AlignVCenter);
	m_bgColorButton = new SelectColorButton(appearance);
	m_bgColorButton->setAlphaEnabled(true);
	m_bgColorButton->setToolTip(tr("Background colour and opacity."));
	form->addWidget(m_bgColorButton, row, 1,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Border | colour button
	addRightLabel(row, 0, tr("Border"));
	m_borderColorButton = new SelectColorButton(appearance);
	m_borderColorButton->setToolTip(tr("Border colour."));
	form->addWidget(m_borderColorButton, row, 1,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Border Width | spinbox | Radius | spinbox
	m_borderWidthSpin = WidgetUi::createPointSpinBox(appearance, 0.0, 99.0);
	m_borderWidthSpin->setValue(qMax(0.0, property("CSQT_borderwidth").toDouble()));
	m_borderRadiusSpin = WidgetUi::createPointSpinBox(appearance, 0.0, 999.0);
	m_borderRadiusSpin->setValue(qMax(0.0, property("CSQT_borderradius").toDouble()));
	addRightLabel(row, 0, tr("Border Width"));
	form->addWidget(m_borderWidthSpin, row, 1,
	                Qt::AlignLeft|Qt::AlignVCenter);
	addRightLabel(row, 2, tr("Radius"));
	form->addWidget(m_borderRadiusSpin, row, 3,
	                Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Absorb the remaining height below the last row so the controls stay at
	// the top instead of being spread evenly through the tab.
	form->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding),
	              row, 0, 1, -1);

	tabs->addTab(appearance, tr("Appearance"));
	tabs->addTab(cssTab, tr("CSS"));

	const QColor storedText = property("CSQT_color").value<QColor>();
	m_textColorButton->setColor(storedText.isValid()
	                            ? storedText
	                            : qApp->palette().color(QPalette::Text));
	const QColor storedBg = property("CSQT_bgcolor").value<QColor>();
	m_bgColorButton->setColor(storedBg.isValid()
	                          ? storedBg
	                          : qApp->palette().color(QPalette::Window));
	m_borderColorSet = property("CSQT_bordercolor").isValid()
	        && property("CSQT_bordercolor").value<QColor>().isValid();
	m_borderColorButton->setColor(m_borderColorSet
	                              ? property("CSQT_bordercolor").value<QColor>()
	                              : m_textColorButton->getColor());
	m_bgCheckBox->setChecked(property("CSQT_bgcolormode").toBool());
}

void QuteTextBrowser::applyProperties()
{
	if (m_textEdit != nullptr)
		setProperty("CSQT_label", m_textEdit->toPlainText());
	if (m_cssEdit != nullptr)
		setProperty("CSQT_css", m_cssEdit->toPlainText());
	if (m_visibleCheckBox != nullptr)
		setProperty("CSQT_visible", m_visibleCheckBox->isChecked());
	if (m_lockedCheckBox != nullptr)
		setProperty("CSQT_locked", m_lockedCheckBox->isChecked());
	if (m_formatCombo != nullptr)
		setProperty("CSQT_textformat", m_formatCombo->currentData().toString());
	if (m_linksCombo != nullptr)
		setProperty("CSQT_links", m_linksCombo->currentData().toString());
	if (m_fontCombo != nullptr)
		setProperty("CSQT_font", m_fontCombo->currentText());
	if (m_fontSizeSpin != nullptr)
		setProperty("CSQT_fontsize", m_fontSizeSpin->value());
	if (m_textColorButton != nullptr)
		setProperty("CSQT_color", m_textColorButton->getColor());
	if (m_bgColorButton != nullptr)
		setProperty("CSQT_bgcolor", m_bgColorButton->getColor());
	if (m_bgCheckBox != nullptr)
		setProperty("CSQT_bgcolormode", m_bgCheckBox->isChecked());
	if (m_borderColorButton != nullptr) {
		setProperty("CSQT_bordercolor", m_borderColorSet
		            ? m_borderColorButton->getColor() : QColor());
	}
	if (m_borderWidthSpin != nullptr)
		setProperty("CSQT_borderwidth", m_borderWidthSpin->value());
	if (m_borderRadiusSpin != nullptr)
		setProperty("CSQT_borderradius", m_borderRadiusSpin->value());
	if (m_paddingSpin != nullptr)
		setProperty("CSQT_padding", m_paddingSpin->value());
	setProperty("CSQT_bordermode", m_borderWidthSpin != nullptr
	            && m_borderWidthSpin->value() > 0 ? u"border"_s : u"noborder"_s);

	updateContent();
	updateAppearance();
	QuteWidget::applyProperties(); // must be last so widgetChanged() is last
}
