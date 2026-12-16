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

#ifndef QUTETEXTBROWSER_H
#define QUTETEXTBROWSER_H

#include "qutewidget.h"

#include <QHash>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QUrl>

class QCheckBox;
class QComboBox;
class QLabel;
class QSpinBox;
class QTextBrowser;
class QTextEdit;
class QTextDocument;
class MarkdownHighlighter;
class HtmlHighlighter;
class SelectColorButton;

// A read-only, scrollable text document. Unlike a Label it is interactive in
// performance mode (wheel, keyboard and, optionally, links) and has no value
// channel. Content can be plain text, GitHub-flavoured Markdown or HTML.
class QuteTextBrowser : public QuteWidget
{
	Q_OBJECT
public:
	explicit QuteTextBrowser(QWidget *parent);
	~QuteTextBrowser() override;

	QString getWidgetXmlText() override;
	QString getWidgetType() override;
	QuteWidgetType getWidgetTypeID() override;
	QString getQml() override;
	void applyInternalProperties() override;
	void applyZoomProperties() override;
	bool applyProperty(const QString &name) override;
	QStringList transitoryProperties() const override;
	QHash<QString, QString> propertyDescriptions() const override;
	void updateWidgetScrollBars() override { updateScrollBars(); }
	// Remember the reader's place before a zoom changes the document layout.
	void beginZoomScroll();

protected:
	void changeEvent(QEvent *event) override;
	void createPropertiesDialog() override;
	void applyProperties() override;

private slots:
	void anchorClicked(const QUrl &url);

private:
	void updateContent();
	// Images inside the document carry pixel sizes, so scale them with the
	// panel magnification just like the generated font sizes do.
	void scaleDocumentImages();
	void updateAppearance();
	void updateBrowserFont();
	void updateFrameStyle();
	void updateScrollBars();
	void setContent(const QString &text, const QString &format);

	QTextBrowser *m_browser = nullptr;
	// Markdown -> HTML conversion is comparatively expensive. Keep the result
	// so zooming (which only changes the stylesheet font sizes) does not have
	// to parse the Markdown again on every step.
	QString m_cachedSource;
	QString m_cachedFormat;
	QString m_cachedHtml;
	// Magnification at the last content import, used to keep the reader's
	// place in the document when a zoom changes the document layout.
	qreal m_contentScale = 0.0;
	qreal m_zoomScrollScale = 0.0;
	int m_zoomScrollVertical = 0;
	int m_zoomScrollHorizontal = 0;
	bool m_zoomScrollPending = false;
	// Zoom steps are coalesced: only the frame follows immediately.
	QTimer m_contentTimer;

	// Properties dialog controls.
	QTextEdit *m_textEdit = nullptr;
	QTextEdit *m_cssEdit = nullptr;
	QComboBox *m_formatCombo = nullptr;
	QComboBox *m_linksCombo = nullptr;
	QComboBox *m_fontCombo = nullptr;
	QDoubleSpinBox *m_fontSizeSpin = nullptr;
	SelectColorButton *m_textColorButton = nullptr;
	SelectColorButton *m_bgColorButton = nullptr;
	QCheckBox *m_bgCheckBox = nullptr;
	QCheckBox *m_visibleCheckBox = nullptr;
	QCheckBox *m_lockedCheckBox = nullptr;
	SelectColorButton *m_borderColorButton = nullptr;
	QDoubleSpinBox *m_borderWidthSpin = nullptr;
	QDoubleSpinBox *m_borderRadiusSpin = nullptr;
	QDoubleSpinBox *m_paddingSpin = nullptr;
	// Child of the dialog's QTextDocument: QPointer clears itself when the
	// base class deletes the closed dialog.
	QPointer<MarkdownHighlighter> m_markdownHighlighter;
	QPointer<HtmlHighlighter> m_htmlHighlighter;
	bool m_borderColorSet = false;
};

#endif // QUTETEXTBROWSER_H
