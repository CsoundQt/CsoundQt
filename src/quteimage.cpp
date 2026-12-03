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

#include "quteimage.h"

#include "embeddedfiles.h"
#include "widgetlayout.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSvgRenderer>
#include <QXmlStreamWriter>

using namespace Qt::StringLiterals;

namespace {

bool looksLikeSvg(const QByteArray &data)
{
	// Gzipped SVG (SVGZ) starts with the gzip magic; QSvgRenderer inflates it
	// itself. No raster image format uses these bytes.
	if (data.startsWith("\x1f\x8b"))
		return true;
	const QByteArray head = data.left(1024).trimmed().toLower();
	return head.startsWith("<?xml") || head.startsWith("<svg") || head.contains("<svg");
}

QSize svgSize(QSvgRenderer &renderer)
{
	QSize size = renderer.defaultSize();
	if (size.isEmpty()) {
		const QRectF box = renderer.viewBoxF();
		if (box.isValid() && !box.isEmpty())
			size = box.size().toSize();
	}
	return size;
}

} // namespace

// ------------------------------------------------------------------ ImageView

ImageView::ImageView(QWidget *parent) : QWidget(parent)
{
	setFocusPolicy(Qt::NoFocus);
	// The image is output only. Keeping this hint also means a panel overlay
	// on top of the image never swallows mouse clicks in performance mode.
	setAttribute(Qt::WA_TransparentForMouseEvents, true);
	m_svgRenderer = new QSvgRenderer(this);
}

void ImageView::invalidateCache()
{
	m_cache = QPixmap();
	m_cacheSize = QSize();
	m_cacheDpr = 0.0;
}

void ImageView::setImage(const QImage &image)
{
	m_image = image;
	if (m_svgRenderer != nullptr)
		m_svgRenderer->load(QByteArray());
	m_size = image.size();
	invalidateCache();
	update();
}

void ImageView::setSvg(const QByteArray &svgData)
{
	m_image = QImage();
	if (m_svgRenderer == nullptr)
		m_svgRenderer = new QSvgRenderer(this);
	m_svgRenderer->load(svgData);
	m_size = m_svgRenderer->isValid() ? svgSize(*m_svgRenderer) : QSize();
	if (m_size.isEmpty())
		m_size = QSize(300, 150);
	invalidateCache();
	update();
}

void ImageView::setSource(const ImageSource &source)
{
	if (source.isSvg())
		setSvg(source.svgData);
	else
		setImage(source.image);
}

bool ImageView::hasImage() const
{
	return !m_image.isNull()
	        || (m_svgRenderer != nullptr && m_svgRenderer->isValid());
}

void ImageView::paintEvent(QPaintEvent * /*event*/)
{
	if (size().isEmpty() || m_size.isEmpty())
		return;

	QSize target = m_size;
	target.scale(size(), Qt::KeepAspectRatio);
	if (target.isEmpty())
		return;

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

	// Centre the image; if the widget's aspect ratio no longer matches the
	// picture, the unused area stays empty instead of distorting it.
	const QPoint topLeft((width() - target.width()) / 2,
	                     (height() - target.height()) / 2);
	const QRect targetRect(topLeft, target);

	if (m_svgRenderer != nullptr && m_svgRenderer->isValid()) {
		// Vector rendering: the SVG is rasterised by the painter at the
		// current device resolution, so resizing never loses sharpness.
		m_svgRenderer->render(&painter, targetRect);
	} else {
		if (m_image.isNull())
			return;

		const qreal dpr = devicePixelRatioF();
		if (m_cache.isNull() || m_cacheSize != target || m_cacheDpr != dpr) {
			const QSize pixelSize(qMax(1, qRound(target.width() * dpr)),
			                      qMax(1, qRound(target.height() * dpr)));
			const QImage scaled = m_image.scaled(pixelSize, Qt::IgnoreAspectRatio,
			                                     Qt::SmoothTransformation);
			m_cache = QPixmap::fromImage(scaled);
			m_cache.setDevicePixelRatio(dpr);
			m_cacheSize = target;
			m_cacheDpr = dpr;
		}
		painter.drawPixmap(topLeft, m_cache);
	}

	if (!isEnabled())
		QuteWidget::paintDisabledOverlay(painter, rect());
}

// ------------------------------------------------------------------- QuteImage

QuteImage::QuteImage(QWidget *parent) : QuteWidget(parent)
{
	m_view = new ImageView(this);
	m_widget = m_view;

	// The path of the image to display, relative to the document or absolute.
	setProperty("CSQT_image", QString());
	// Name of the <CsFileB> entry when the picture is stored in the document.
	setProperty("CSQT_embedded", QString());

	canFocus(false);
}

QuteImage::~QuteImage() {}

QuteWidgetType QuteImage::getWidgetTypeID()
{
	return QuteWidgetType::IMAGE;
}

QString QuteImage::getWidgetType()
{
	return u"BSBImage"_s;
}

ImageSource QuteImage::loadImage(const QString &path)
{
	ImageSource source;
	if (path.isEmpty())
		return source;

	QFile file(path);
	if (file.open(QIODevice::ReadOnly)) {
		const QString suffix = QFileInfo(path).suffix().toLower();
		const bool svgName = suffix == u"svg"_s || suffix == u"svgz"_s;
		// Sniff only the start of the file so large raster images are not read
		// into memory just to decide whether they are SVG.
		const bool svgContent = looksLikeSvg(file.read(1024));
		if (svgName || svgContent) {
			file.seek(0);
			const QByteArray data = file.readAll();
			QSvgRenderer renderer;
			if (renderer.load(data)) {
				source.svgData = data;
				source.size = svgSize(renderer);
				if (source.size.isEmpty())
					source.size = QSize(300, 150);
				return source;
			}
		}
	}

	QImageReader reader(path);
	reader.setAutoTransform(true);
	source.image = reader.read();
	if (source.image.isNull()) {
		qWarning() << "QuteImage: could not load image" << path
		           << "-" << reader.errorString();
	} else {
		source.size = source.image.size();
	}
	return source;
}

ImageSource QuteImage::imageFromData(const QByteArray &data)
{
	ImageSource source;
	if (data.isEmpty())
		return source;

	if (looksLikeSvg(data)) {
		QSvgRenderer renderer;
		if (renderer.load(data)) {
			source.svgData = data;
			source.size = svgSize(renderer);
			if (source.size.isEmpty())
				source.size = QSize(300, 150);
			return source;
		}
	}

	if (source.image.loadFromData(data))
		source.size = source.image.size();
	return source;
}

QSize QuteImage::fittedSize(const QSize &imageSize, int maxWidth)
{
	if (imageSize.isEmpty())
		return QSize();
	if (maxWidth <= 0 || imageSize.width() <= maxWidth)
		return imageSize;
	const int height = qMax(1, qRound(double(imageSize.height()) * maxWidth
	                                 / double(imageSize.width())));
	return QSize(maxWidth, height);
}

QString QuteImage::resolvedImagePath(const QString &path) const
{
	if (path.isEmpty())
		return path;
	const QFileInfo info(path);
	if (info.isAbsolute())
		return path;
	return QDir(documentDirectory()).filePath(path);
}

QString QuteImage::documentDirectory() const
{
	if (WidgetLayout *layout = widgetLayout())
		return layout->documentDirectory();
	return QDir::currentPath();
}

WidgetLayout *QuteImage::widgetLayout() const
{
	return qobject_cast<WidgetLayout *>(parentWidget());
}

ImageSource QuteImage::embeddedImage() const
{
	const QString name = property("CSQT_embedded").toString();
	if (name.isEmpty())
		return ImageSource();

	bool found = false;
	QByteArray data;
	if (WidgetLayout *layout = widgetLayout())
		data = layout->embeddedFileData(name, &found);
	if (!found)
		return ImageSource();

	return imageFromData(data);
}

ImageSource QuteImage::displayedImage() const
{
	if (!m_pendingEmbeddedData.isEmpty()) {
		const ImageSource pending = imageFromData(m_pendingEmbeddedData);
		if (!pending.isNull())
			return pending;
	}
	const ImageSource embedded = embeddedImage();
	if (!embedded.isNull())
		return embedded;
	return loadImage(resolvedImagePath(property("CSQT_image").toString()));
}

int QuteImage::panelWidth() const
{
	// In a contained panel the layout itself grows with its widgets, so use
	// the visible scroll-area viewport instead. The standalone widget window
	// has no scroll area and falls back to the layout.
	QWidget *surface = parentWidget();
	for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
	     ancestor = ancestor->parentWidget()) {
		if (auto *area = qobject_cast<QScrollArea *>(ancestor)) {
			surface = area->viewport();
			break;
		}
	}
	return surface != nullptr ? surface->width() : 0;
}

void QuteImage::setImagePath(const QString & /*path*/)
{
	// The picture may come from the document's <CsFileB> data instead of the
	// file at CSQT_image, so let displayedImage() choose the source.
	m_view->setSource(displayedImage());
}

void QuteImage::setOriginalSize(const QSize &size)
{
	if (originalSizeLabel == nullptr)
		return;
	if (size.isEmpty()) {
		originalSizeLabel->setText(tr("Original size: -"));
	} else {
		originalSizeLabel->setText(tr("Original size: %1 x %2 px")
		                           .arg(size.width()).arg(size.height()));
	}
}

void QuteImage::clearPendingEmbedding()
{
	m_pendingEmbeddedName.clear();
	m_pendingEmbeddedPath.clear();
	m_pendingEmbeddedData.clear();
}

QString QuteImage::uniqueEmbeddedName(const QString &baseName) const
{
	QStringList existing;
	if (WidgetLayout *layout = widgetLayout())
		existing = layout->embeddedFileNames();

	QString candidate = baseName;
	if (!EmbeddedFiles::validateName(candidate).isEmpty()) {
		const QString suffix = QFileInfo(baseName).suffix();
		candidate = suffix.isEmpty() ? u"image"_s
		                             : u"image.%1"_s.arg(suffix);
	}
	if (!existing.contains(candidate))
		return candidate;

	const QFileInfo info(candidate);
	const QString stem = info.completeBaseName();
	const QString suffix = info.suffix();
	for (int number = 2; ; ++number) {
		const QString next = suffix.isEmpty()
		        ? u"%1_%2"_s.arg(stem).arg(number)
		        : u"%1_%2.%3"_s.arg(stem).arg(number).arg(suffix);
		if (!existing.contains(next))
			return next;
	}
}

void QuteImage::updateSizeForImage(const QString &path)
{
	if (!m_pendingEmbeddedData.isEmpty() && path != m_pendingEmbeddedPath)
		clearPendingEmbedding();

	const ImageSource source = loadImage(resolvedImagePath(path));
	if (source.isNull()) {
		setOriginalSize(QSize());
		updateEmbeddedUi();
		return;
	}

	setOriginalSize(source.size);

	const QSize target = fittedSize(source.size, panelWidth() / 2);
	if (target.isValid() && wSpinBox != nullptr && hSpinBox != nullptr) {
		wSpinBox->setValue(target.width());
		hSpinBox->setValue(target.height());
		m_sizedPath = path;
	}
	updateEmbeddedUi();
}

void QuteImage::updateEmbeddedUi()
{
	if (embedButton == nullptr || embeddedStatusLabel == nullptr)
		return;

	const QString path = imageLineEdit != nullptr
	        ? imageLineEdit->text().trimmed() : QString();
	const QString storedName = property("CSQT_embedded").toString();

	bool embedded = false;
	QString status;
	if (!m_pendingEmbeddedData.isEmpty()) {
		status = tr("Will be embedded as: %1").arg(m_pendingEmbeddedName);
		embedded = true;
	} else if (!storedName.isEmpty()) {
		bool present = false;
		if (WidgetLayout *layout = widgetLayout())
			present = layout->embeddedFileNames().contains(storedName);
		if (present) {
			status = tr("Embedded in the document as: %1").arg(storedName);
			embedded = true;
		} else {
			status = tr("Embedded file \"%1\" is missing from the document")
			        .arg(storedName);
		}
	} else {
		status = tr("Not embedded");
	}

	embeddedStatusLabel->setText(status);
	embedButton->setEnabled(!embedded && !path.isEmpty());
	relativePathButton->setEnabled(!path.isEmpty() && QFileInfo(path).isAbsolute());
}

void QuteImage::makePathRelative()
{
	QString path = imageLineEdit->text().trimmed();
	if (path.isEmpty())
		return;
	path = QFileInfo(resolvedImagePath(path)).absoluteFilePath();
	const QString relative = QDir(documentDirectory()).relativeFilePath(path);
	imageLineEdit->setText(relative);
	// The file did not change, only its spelling.
	if (!m_pendingEmbeddedData.isEmpty())
		m_pendingEmbeddedPath = relative;
	updateEmbeddedUi();
}

void QuteImage::chooseEmbeddedPicture()
{
	const QString path = imageLineEdit->text().trimmed();
	if (path.isEmpty()) {
		QMessageBox::warning(dialog, tr("No picture"),
		                     tr("Choose a picture before embedding it."));
		return;
	}

	QFile file(resolvedImagePath(path));
	if (!file.open(QIODevice::ReadOnly)) {
		QMessageBox::warning(dialog, tr("Cannot embed picture"),
		                     tr("The picture could not be read:\n%1")
		                     .arg(file.errorString()));
		return;
	}
	const QByteArray data = file.readAll();
	if (data.isEmpty()) {
		QMessageBox::warning(dialog, tr("Cannot embed picture"),
		                     tr("The picture file is empty."));
		return;
	}

	const ImageSource source = imageFromData(data);
	if (source.isNull()) {
		QMessageBox::warning(dialog, tr("Cannot embed picture"),
		                     tr("The selected file is not a readable image."));
		return;
	}

	m_pendingEmbeddedPath = path;
	m_pendingEmbeddedName = uniqueEmbeddedName(QFileInfo(path).fileName());
	m_pendingEmbeddedData = data;
	setOriginalSize(source.size);
	updateEmbeddedUi();
}

void QuteImage::refreshWidget()
{
	m_view->update();
	m_valueChanged = false;
}

void QuteImage::setWidgetGeometry(int x, int y, int width, int height)
{
	QuteWidget::setWidgetGeometry(x, y, width, height);
	// The base class may have adjusted the size to the picture ratio.
	setProperty("CSQT_width", this->width());
	setProperty("CSQT_height", this->height());
}

QSize QuteImage::constrainedWidgetSize(int w, int h) const
{
	const QSize imageSize = m_view != nullptr ? m_view->imageSize() : QSize();
	if (imageSize.isEmpty() || w <= 0 || h <= 0)
		return QSize(w, h);

	const double ratio = double(imageSize.width()) / double(imageSize.height());
	const double widthChange = width() > 0
	        ? qAbs(double(w) / double(width()) - 1.0) : 1.0;
	const double heightChange = height() > 0
	        ? qAbs(double(h) / double(height()) - 1.0) : 1.0;
	if (widthChange >= heightChange)
		h = qMax(1, qRound(double(w) / ratio));
	else
		w = qMax(1, qRound(double(h) * ratio));
	return QSize(w, h);
}

void QuteImage::applyInternalProperties()
{
	// Load the picture before applying the geometry: the size constraint uses
	// the current image ratio, so it must already be the new picture.
	setImagePath(property("CSQT_image").toString());
	QuteWidget::applyInternalProperties();
}

bool QuteImage::applyProperty(const QString &name)
{
	if (name == "CSQT_image" || name == "CSQT_embedded") {
		setImagePath(property("CSQT_image").toString());
		return true;
	}
	return QuteWidget::applyProperty(name);
}

QString QuteImage::getWidgetXmlText()
{
	xmlText = QString();
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

	s.writeTextElement("image", property("CSQT_image").toString());
	// Name of the <CsFileB> entry that carries the picture, if embedded.
	const QString embedded = property("CSQT_embedded").toString();
	if (!embedded.isEmpty())
		s.writeTextElement("embedded", embedded);

	s.writeEndElement();
	return xmlText;
}

void QuteImage::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();

	dialog->setWindowTitle(tr("Image"));
	clearPendingEmbedding();

	// Like a label, an image has no value channel. Hide the channel fields and
	// let the optional widget Name use the free left column.
	channelLabel->hide();
	nameLineEdit->hide();
	// Images never show tooltips, so the description has no effect.
	if (descriptionLabel != nullptr)
		descriptionLabel->hide();
	if (descriptionLineEdit != nullptr)
		descriptionLineEdit->hide();
	if (widgetGroup != nullptr && widgetNameLabel != nullptr
	        && widgetNameLineEdit != nullptr) {
		auto *groupLayout = qobject_cast<QGridLayout *>(widgetGroup->layout());
		if (groupLayout != nullptr) {
			groupLayout->removeWidget(widgetNameLabel);
			groupLayout->removeWidget(widgetNameLineEdit);
			groupLayout->addWidget(widgetNameLabel, 0, 0,
			                       Qt::AlignRight|Qt::AlignVCenter);
			groupLayout->addWidget(widgetNameLineEdit, 0, 1,
			                       Qt::AlignLeft|Qt::AlignVCenter);
		}
	}
	layout->setColumnStretch(5, 0);

	int row = 1;

	QLabel *imageLabel = new QLabel(tr("Image"), dialog);
	layout->addWidget(imageLabel, row, 0, Qt::AlignRight|Qt::AlignVCenter);

	imageLineEdit = new QLineEdit(dialog);
	imageLineEdit->setText(property("CSQT_image").toString());
	imageLineEdit->setMinimumWidth(360);
	imageLineEdit->setToolTip(tr("Path to the image file shown by this widget."));

	browseButton = new QPushButton(tr("Browse..."), dialog);
	browseButton->setToolTip(tr("Choose an image file."));

	auto *imageRow = new QHBoxLayout;
	imageRow->setContentsMargins(0, 0, 0, 0);
	imageRow->setSpacing(6);
	imageRow->addWidget(imageLineEdit, 1);
	imageRow->addWidget(browseButton);
	layout->addLayout(imageRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	QLabel *originalLabel = new QLabel(tr("Original"), dialog);
	layout->addWidget(originalLabel, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	originalSizeLabel = new QLabel(dialog);
	layout->addWidget(originalSizeLabel, row, 1, 1, 4,
	                  Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	relativePathButton = new QPushButton(tr("Make Path Relative"), dialog);
	relativePathButton->setToolTip(
	            tr("Rewrite the picture path relative to this .csd file."));
	embedButton = new QPushButton(tr("Embed Picture"), dialog);
	embedButton->setToolTip(
	            tr("Store the picture in the .csd as an embedded file."));

	auto *embedRow = new QHBoxLayout;
	embedRow->setContentsMargins(0, 0, 0, 0);
	embedRow->setSpacing(6);
	embedRow->addWidget(relativePathButton);
	embedRow->addWidget(embedButton);
	embedRow->addStretch();
	layout->addLayout(embedRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	QLabel *embeddedLabel = new QLabel(tr("Status"), dialog);
	layout->addWidget(embeddedLabel, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	embeddedStatusLabel = new QLabel(dialog);
	layout->addWidget(embeddedStatusLabel, row, 1, 1, 4,
	                  Qt::AlignLeft|Qt::AlignVCenter);

	connect(browseButton, &QPushButton::clicked, this, [this]() {
		const QString current = imageLineEdit->text().trimmed();
		QString startDir;
		if (!current.isEmpty())
			startDir = QFileInfo(resolvedImagePath(current)).absolutePath();
		if (startDir.isEmpty())
			startDir = QDir::homePath();

		// Offer the formats the installed image plugins can actually read.
		QStringList patterns;
		const QList<QByteArray> formats = QImageReader::supportedImageFormats();
		for (const QByteArray &format : formats)
			patterns << u"*.%1"_s.arg(QString::fromLatin1(format));
		// SVG is handled by QSvgRenderer rather than an image plugin, so it
		// must be added explicitly.
		for (const QString &svgPattern : {u"*.svg"_s, u"*.svgz"_s}) {
			if (!patterns.contains(svgPattern))
				patterns << svgPattern;
		}
		const QString filter = patterns.isEmpty()
		        ? tr("All files (*)")
		        : tr("Images (%1);;All files (*)").arg(patterns.join(' '));

		const QString path = QFileDialog::getOpenFileName(
		            this, tr("Select Image"), startDir, filter);
		if (path.isEmpty())
			return;
		imageLineEdit->setText(path);
		updateSizeForImage(path);
		updateEmbeddedUi();
	});

	// Typing a path and leaving the field sizes the widget like choosing a
	// file does. Applying the dialog also checks for a changed path.
	connect(imageLineEdit, &QLineEdit::editingFinished, this, [this]() {
		const QString path = imageLineEdit->text().trimmed();
		if (path != m_sizedPath)
			updateSizeForImage(path);
		updateEmbeddedUi();
	});

	connect(relativePathButton, &QPushButton::clicked,
	        this, &QuteImage::makePathRelative);
	connect(embedButton, &QPushButton::clicked,
	        this, &QuteImage::chooseEmbeddedPicture);

	m_sizedPath = property("CSQT_image").toString();
	setOriginalSize(displayedImage().size);
	updateEmbeddedUi();
}

void QuteImage::applyProperties()
{
	const QString path = imageLineEdit->text().trimmed();
	const QString oldPath = property("CSQT_image").toString();
	const QString oldEmbedded = property("CSQT_embedded").toString();

	if (path != m_sizedPath && !path.isEmpty())
		updateSizeForImage(path);

	const auto absolutePath = [this](const QString &value) {
		return value.isEmpty()
		        ? QString()
		        : QFileInfo(resolvedImagePath(value)).absoluteFilePath();
	};
	const bool sameFile = !path.isEmpty() && !oldPath.isEmpty()
	        && absolutePath(path) == absolutePath(oldPath);

	QString newEmbedded;
	if (!m_pendingEmbeddedData.isEmpty()) {
		WidgetLayout *layout = widgetLayout();
		QString error;
		if (layout == nullptr
		        || !layout->setEmbeddedFile(m_pendingEmbeddedName,
		                                    m_pendingEmbeddedData, &error)) {
			QMessageBox::warning(dialog, tr("Cannot embed picture"),
			                     error.isEmpty() ? tr("Unknown error.")
			                                     : error);
			return;
		}
		newEmbedded = m_pendingEmbeddedName;
	} else if (!oldEmbedded.isEmpty() && sameFile) {
		newEmbedded = oldEmbedded;
	}

	// Changing the picture makes an old embedded copy obsolete. Keep it only
	// while the widget still points at the same file.
	if (!oldEmbedded.isEmpty() && oldEmbedded != newEmbedded
	        && widgetLayout() != nullptr) {
		setProperty("CSQT_embedded", newEmbedded);
		widgetLayout()->removeEmbeddedFileIfUnused(oldEmbedded, this);
	} else {
		setProperty("CSQT_embedded", newEmbedded);
	}

	setProperty("CSQT_image", path);
	clearPendingEmbedding();
	updateEmbeddedUi();

	QuteWidget::applyProperties(); // Must be last
}
