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

#ifndef QUTEIMAGE_H
#define QUTEIMAGE_H

#include "qutewidget.h"

#include <QByteArray>
#include <QImage>
#include <QPixmap>
#include <QSize>

class QLineEdit;
class QPushButton;
class QSvgRenderer;
class WidgetLayout;

// A raster image or an SVG document. Keeping the SVG source lets the view
// render it at any widget size without losing sharpness.
struct ImageSource
{
	QImage image;
	QByteArray svgData;
	QSize size;

	bool isNull() const { return image.isNull() && svgData.isEmpty(); }
	bool isSvg() const { return !svgData.isEmpty(); }
};

// Paints a static image, scaled to the widget area while preserving the
// image's aspect ratio. The image is output only: it has no value and does
// not handle any user input.
class ImageView : public QWidget
{
public:
	explicit ImageView(QWidget *parent = nullptr);

	void setImage(const QImage &image);
	void setSvg(const QByteArray &svgData);
	void setSource(const ImageSource &source);
	bool hasImage() const;
	QSize imageSize() const { return m_size; }

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	void invalidateCache();

	QImage m_image;
	QSvgRenderer *m_svgRenderer = nullptr;
	QSize m_size;
	QPixmap m_cache;
	QSize m_cacheSize;
	qreal m_cacheDpr = 0.0;
};

class QuteImage : public QuteWidget
{
	Q_OBJECT
public:
	QuteImage(QWidget *parent);
	~QuteImage();

	QString getWidgetXmlText() override;
	QString getWidgetType() override;
	QuteWidgetType getWidgetTypeID() override;
	void refreshWidget() override;
	void setWidgetGeometry(int x, int y, int width, int height) override;
	QSize constrainedWidgetSize(int w, int h) const override;
	void applyInternalProperties() override;
	bool applyProperty(const QString &name) override;

protected:
	void createPropertiesDialog() override;
	void applyProperties() override;

private:
	static ImageSource loadImage(const QString &path);
	static ImageSource imageFromData(const QByteArray &data);
	// Largest widget size that keeps the image aspect ratio and does not
	// exceed maxWidth. An invalid/zero maxWidth means "use the image size".
	static QSize fittedSize(const QSize &imageSize, int maxWidth);
	QString resolvedImagePath(const QString &path) const;
	QString documentDirectory() const;
	WidgetLayout *widgetLayout() const;
	ImageSource embeddedImage() const;
	ImageSource displayedImage() const;
	void setImagePath(const QString &path);
	// Update the geometry fields when a different image is chosen.
	void updateSizeForImage(const QString &path);
	// Width of the visible widget panel, used to limit the initial size.
	int panelWidth() const;
	void setOriginalSize(const QSize &size);
	void updateEmbeddedUi();
	void clearPendingEmbedding();
	QString uniqueEmbeddedName(const QString &baseName) const;
	void makePathRelative();
	void chooseEmbeddedPicture();

	ImageView *m_view = nullptr;
	QLineEdit *imageLineEdit = nullptr;
	QPushButton *browseButton = nullptr;
	QPushButton *relativePathButton = nullptr;
	QPushButton *embedButton = nullptr;
	QLabel *originalSizeLabel = nullptr;
	QLabel *embeddedStatusLabel = nullptr;
	QString m_sizedPath;
	// Embedding is deferred until the dialog is applied so Cancel leaves no
	// orphaned <CsFileB> entry behind.
	QString m_pendingEmbeddedName;
	QString m_pendingEmbeddedPath;
	QByteArray m_pendingEmbeddedData;
};

#endif // QUTEIMAGE_H
