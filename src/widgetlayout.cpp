/*
        Copyright (C) 2010 Andres Cabrera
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

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <functional>

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMimeData>
#include <QMessageBox>
#include <QSet>
#include <QThread>
#include <QDockWidget>
#include <QDir>
#include <QFileInfo>
#include <QProxyStyle>
#include <QPainter>
#include <QPicture>
#include <QPixmap>
#include <QScrollBar>
#include <QScrollArea>
#include <QCursor>
#include <QSettings>
#include <QScreen>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <limits>

#include "widgetlayout.h"
#include "debuglog.h"
#include "externallauncher.h"
#include "presetsdialog.h"
#include "dockpanelutils.h"
#include "qutewidget.h"
#include "spinbox.h"
#include "bundledfonts.h"
#include "notification.h"
#include "widgetstyle.h"
#include "quteslider.h"
#include "qutetext.h"
#include "qutetextbrowser.h"
#include "qutetabcontainer.h"
#include "qutespinbox.h"
#include "qutebutton.h"
#include "quteknob.h"
#include "qutecheckbox.h"
#include "qutecombobox.h"
#include "qutemeter.h"
#include "quteconsole.h"
#include "qutegraph.h"
#include "quteimage.h"
#include "baseview.h"
#include "qutescope.h"
#include "qutespectrogram.h"
#include "qutespectrograph.h"
#include "qutewaveform.h"
#include "qutevumeter.h"
#include "framewidget.h"
#include "widgetwindow.h"

#include "csoundqt.h" // For passing the actions from button reserved channels
using namespace Qt::StringLiterals;

// Minimum fraction of the projected band slice through a widget's extent
// (full band across, widget's span along the jump direction) that the widget
// must cover for it to be considered a jump target.
constexpr double KeyboardBandMinOverlapFraction = 0.25;

// Icon theme selected by Settings/General/Colour Theme. CsoundQt mirrors the
// resolved theme name on qApp while loading documents (before applySettings()
// runs) as well as whenever the colour theme changes.
static QString activeIconTheme()
{
    const QVariant stored = qApp->property("iconTheme");
    if (stored.isValid()) {
        const QString name = stored.toString();
        if (name == u"breeze"_s || name == u"breeze-dark"_s)
            return name;
    }
    const QColor window = qApp->palette().color(QPalette::Window);
    return window.lightness() < 128 ? u"breeze-dark"_s : u"breeze"_s;
}

static QString iconThemePrefix()
{
    return u":/themes/%1/"_s.arg(activeIconTheme());
}

// Whether newly created flat-style-capable widgets should start flat. The
// application mirrors the setting on qApp when options are applied; fall back
// to the saved setting during startup (widgets may be created while loading
// command-line files before applySettings() runs).
static bool newWidgetsUseFlatStyle()
{
    const QVariant mirrored = qApp->property("flatStyleNewWidgets");
    if (mirrored.isValid())
        return mirrored.toBool();
    QSettings settings("csoundqt", "csoundqt");
    settings.beginGroup("Options");
    settings.beginGroup("Editor");
    return settings.value("flatStyleNewWidgets", true).toBool();
}

// Per-file panel zoom. This is deliberately session state: it is never
// written to the .csd, but it survives switching a document between the editor
// and Widget-Only mode because the key is its file name.
static QHash<QString, qreal> &sessionPanelZooms()
{
    static QHash<QString, qreal> zooms;
    return zooms;
}

// Rebuild the real widgets this long after the last panel zoom wheel input. Devices
// that report Qt::ScrollEnd do not need the timeout.
static constexpr int ZoomVectorCommitMs = 200;

// Resizing an inner scroll area while its content still has the old font size
// changes its scrollbar range and clamps the value. Keep the reader's place
// across a geometry-only zoom step; the widget itself scales the offset when
// its content is re-imported.
class ScrollPositionGuard
{
public:
	explicit ScrollPositionGuard(QWidget *panel, bool active = true)
	{
		if (!active)
			return;
		const QList<QAbstractScrollArea *> areas =
		        panel->findChildren<QAbstractScrollArea *>();
		for (QAbstractScrollArea *area : areas)
			m_positions.append({area, area->verticalScrollBar()->value(),
			                    area->horizontalScrollBar()->value()});
	}

	~ScrollPositionGuard()
	{
		for (const Entry &entry : m_positions) {
			if (entry.area.isNull())
				continue;
			entry.area->verticalScrollBar()->setValue(entry.vertical);
			entry.area->horizontalScrollBar()->setValue(entry.horizontal);
		}
	}

private:
	struct Entry {
		QPointer<QAbstractScrollArea> area;
		int vertical;
		int horizontal;
	};
	QVector<Entry> m_positions;
};

// Panel scale: points -> logical pixels. The application mirrors the setting
// on qApp when options are applied; fall back to the saved value during
// startup (layouts may be created before applySettings() runs).
static qreal configuredWidgetScale()
{
    const QVariant mirrored = qApp->property("widgetScale");
    const qreal scale = mirrored.isValid() ? mirrored.toDouble()
                                           : QSettings("csoundqt", "csoundqt")
                                             .value("Options/Editor/widgetScale", 1.0)
                                             .toDouble();
    return scale > 0.0 ? scale : 1.0;
}

static QString defaultWidgetFontFamily()
{
    const QString family = qApp->property("defaultWidgetFont").toString().trimmed();
    return family.isEmpty() ? u"Liberation Sans"_s : family;
}

// Every code path that moves a widget must also write its stored point
// position: the properties dialog, saving, copy/paste and undo read the
// properties, not the live widget geometry.
static void syncWidgetPosition(QuteWidget *widget)
{
    if (widget == nullptr)
        return;
    // Store the body origin: widgets that reserve painting room (the slider
    // ruler) have a live rect that is larger than the saved geometry.
    const QRect body = widget->bodyGeometry();
    widget->setProperty("CSQT_x", widget->pointsFromPixels(body.x()));
    widget->setProperty("CSQT_y", widget->pointsFromPixels(body.y()));
}


static void applyFlatStyleToNewWidget(QuteWidget *widget)
{
    if (widget == nullptr)
        return;
    const bool flat = newWidgetsUseFlatStyle();
    if (widget->property("CSQT_flatStyle").isValid()) {
        widget->setProperty("CSQT_flatStyle", flat);
        widget->applyInternalProperties();
    } else if (widget->property("CSQT_flatstyle").isValid()) {
        widget->setProperty("CSQT_flatstyle", flat);
        widget->applyInternalProperties();
    }
}

// Visual defaults for a newly created flat menu. Menu colours follow the panel
// background; the font family comes from the global widget-font option.
static void applyMenuCreationDefaults(QuteWidget *widget, bool darkPanel)
{
    if (widget == nullptr)
        return;
    widget->setProperty("CSQT_borderWidth", 2);
    if (darkPanel) {
        widget->setProperty("CSQT_bgcolor", QColor("#434343"));
        widget->setProperty("CSQT_foreground", QColor("#eff0f1"));
        widget->setProperty("CSQT_bordercolor", QColor("#747f81"));
    } else {
        widget->setProperty("CSQT_bgcolor", QColor("#eff0f1"));
        widget->setProperty("CSQT_foreground", QColor("#34393a"));
        widget->setProperty("CSQT_bordercolor", QColor("#adbdc2"));
    }
}

// Visual defaults for a newly created VU meter. The accent colour follows the
// panel background; the dark meter face is the same in both cases.
static void applyVUMeterCreationDefaults(QuteWidget *widget, bool darkPanel)
{
    if (widget == nullptr)
        return;
    widget->setProperty("CSQT_minimum", -90.0);
    widget->setProperty("CSQT_maximum", 0.0);
    widget->setProperty("CSQT_mode", "continuous");
    widget->setProperty("CSQT_ledsize", 6.0);
    widget->setProperty("CSQT_rulermode", "compact");
    widget->setProperty("CSQT_bgcolormode", true);
    widget->setProperty("CSQT_bgcolor", QColor("#202020"));
    const QColor accent(darkPanel ? QColor("#bcbdbe") : QColor("#5a5a5a"));
    widget->setProperty("CSQT_rulercolor", accent.name());
    widget->setProperty("CSQT_bordercolor", accent);
    widget->applyInternalProperties();
}

// Labels and images always pass mouse events through in performance mode.
// A Display is an overlay unless it has a description: a description makes it
// interactive so its tooltip can be shown. In edit mode everything is
// clickable/selectable.
static void setWidgetMouseTransparency(QuteWidget *widget, bool editMode)
{
    if (widget == nullptr)
        return;
    const QuteWidgetType type = widget->getWidgetTypeID();
    bool passThrough = false;
    if (!editMode) {
        switch (type) {
        case QuteWidgetType::LABEL:
        case QuteWidgetType::IMAGE:
            passThrough = true;
            break;
        case QuteWidgetType::DISPLAY:
            passThrough = widget->getDescription().trimmed().isEmpty();
            break;
        default:
            break;
        }
    }
    widget->setAttribute(Qt::WA_TransparentForMouseEvents, passThrough);
}

namespace {
// A small grid of widget types, shown below the pointer on a double-click on
// the panel background. Clicking an entry or pressing its shortcut triggers the
// corresponding create action after the popup has closed.
static QColor blendedColor(const QColor &foreground, const QColor &background,
                           qreal foregroundWeight)
{
    return QColor::fromRgbF(
        foreground.redF() * foregroundWeight
            + background.redF() * (1.0 - foregroundWeight),
        foreground.greenF() * foregroundWeight
            + background.greenF() * (1.0 - foregroundWeight),
        foreground.blueF() * foregroundWeight
            + background.blueF() * (1.0 - foregroundWeight));
}

} // namespace

namespace {
constexpr int WidgetOverlayWidth = 28;
constexpr int WidgetOverlayMinButtonHeight = 18;
constexpr int WidgetOverlayMaxButtonHeight = 28;
constexpr int WidgetOverlayMaxIconSize = 24;
// Private drag payload for creating widgets by dragging an overlay icon onto
// the panel. The data is the stable type id used by m_createWidgetIcons.
constexpr char WidgetCreateMimeType[] = "application/x-csoundqt-widget-create";
} // namespace

namespace {
// Focus indicator appearance (Settings / Widgets). Shared by every panel.
bool s_focusEnabled = true;
int s_focusSize = 8;
int s_focusLineWidth = 1;
int s_focusOffset = 0;
QColor s_focusColor; // invalid: follow the panel's foreground
double s_focusOpacity = 1.0;

// The configured colour supplies the hue. Derive a vivid tint/dark shade from
// the panel's own background so the indicator stays salient on any panel.
QColor focusIndicatorColorForBackground(const QColor &seed, const QColor &background)
{
    QColor base = seed.isValid() ? seed : QColor(u"#f57c00"_s);
    qreal hue = base.hslHueF();
    if (hue < 0.0)
        hue = 30.0 / 360.0;
    const qreal backgroundLightness = background.isValid()
            ? background.lightnessF() : 0.5;
    const qreal lightness = backgroundLightness < 0.5
            ? qBound(0.75, backgroundLightness + 0.42, 0.95)
            : qBound(0.15, backgroundLightness - 0.42, 0.30);
    return QColor::fromHslF(hue, 0.88, lightness);
}

bool acceptsFocusIndicator(QuteWidgetType type)
{
    switch (type) {
    case BUTTON:
    case SLIDER:
    case KNOB:
    case CHECKBOX:
    case DROPDOWN:
    case SPINBOX:
    case SCROLLNUMBER:
    case SCOPE:
    case SPECTROGRAM:
    case SPECTROGRAPH:
    case GRAPH:
    case TABLEDISPLAY:
    case LINEEDIT:
    case WAVEFORM:
    case TEXTBROWSER:
        return true;
    default:
        return false;
    }
}
} // namespace

// Two diagonal corner brackets drawn on top of the widget that has focus.
class FocusBracketOverlay : public QWidget
{
public:
    explicit FocusBracketOverlay(QWidget *parent) : QWidget(parent)
    {
        setObjectName(u"focusBracketOverlay"_s);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (s_focusSize <= 0 || s_focusOpacity <= 0.0)
            return;
        const qreal scale = WidgetUi::unitScale(this);
        const int lineWidth = qMax(1, qRound(s_focusLineWidth * scale));
        const int desiredSize = qMax(1, qRound(s_focusSize * scale));
        const int halfDimension = qMax(1, qMin(width(), height()) / 2);
        const int thickness = qMin(lineWidth, halfDimension);
        const int arm = qMin(qMax(desiredSize, thickness), halfDimension);
        if (arm <= 0)
            return;

        QColor color = m_color;
        color.setAlphaF(qBound(0.0, s_focusOpacity, 1.0));

        QPainter painter(this);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);

        // Each bracket is one filled L-shaped polygon so its two arms meet
        // without an overlapping corner being blended twice through opacity.
        const QPolygonF topLeft{
            QPointF(0, 0),
            QPointF(arm, 0),
            QPointF(arm, thickness),
            QPointF(thickness, thickness),
            QPointF(thickness, arm),
            QPointF(0, arm)
        };
        painter.drawPolygon(topLeft);

        const qreal right = width();
        const qreal bottom = height();
        const QPolygonF bottomRight{
            QPointF(right, bottom),
            QPointF(right - arm, bottom),
            QPointF(right - arm, bottom - thickness),
            QPointF(right - thickness, bottom - thickness),
            QPointF(right - thickness, bottom - arm),
            QPointF(right, bottom - arm)
        };
        painter.drawPolygon(bottomRight);
    }

public:
    void setColor(const QColor &color) { m_color = color; update(); }

private:
    QColor m_color;
};

// Debug marker for the keyboard navigation position (CSOUNDQT_DEBUG_KP).
// Drawn above the widget frames without intercepting any input.
class KeyboardPositionOverlay : public QWidget
{
public:
    explicit KeyboardPositionOverlay(QWidget *parent) : QWidget(parent)
    {
        setObjectName(u"keyboardPositionOverlay"_s);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(31, 31);
    }

    void setPosition(const QPoint &layoutPos)
    {
        setGeometry(layoutPos.x() - width() / 2,
                    layoutPos.y() - height() / 2,
                    width(), height());
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPoint center = rect().center();

        const int arm = 11;
        const QPen halo(QColor(0, 0, 0, 210), 5, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(halo);
        painter.drawLine(center.x() - arm, center.y(),
                         center.x() + arm, center.y());
        painter.drawLine(center.x(), center.y() - arm,
                         center.x(), center.y() + arm);

        const QPen marker(QColor(u"#ffeb3b"_s), 2, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(marker);
        painter.drawLine(center.x() - arm, center.y(),
                         center.x() + arm, center.y());
        painter.drawLine(center.x(), center.y() - arm,
                         center.x(), center.y() + arm);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(u"#ff1744"_s));
        painter.drawEllipse(center, 4, 4);
    }
};

// Watches the configured modifier chord at application level. It only observes
// key events and never consumes them, so normal shortcuts keep working.
class PeekKeyWatcher : public QObject
{
public:
    explicit PeekKeyWatcher(QObject *parent) : QObject(parent)
    {
        qApp->installEventFilter(this);
    }

    ~PeekKeyWatcher() override
    {
        if (qApp != nullptr)
            qApp->removeEventFilter(this);
    }

    // The chord is "all of these modifiers held". An empty mask disables it.
    // Qt only exposes the modifier family, not the left/right key that produced
    // it, so both sides match here.
    void setRequiredModifiers(Qt::KeyboardModifiers modifiers)
    {
        m_required = modifiers & Qt::KeyboardModifierMask;
        updateHeld(false);
    }

    std::function<void(bool)> onHeldChanged;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        Q_UNUSED(watched);
        if (event->type() != QEvent::KeyPress
                && event->type() != QEvent::KeyRelease
                && event->type() != QEvent::ApplicationStateChange)
            return false;

        if (event->type() == QEvent::ApplicationStateChange) {
            // A modifier held while the app loses focus must not stick.
            updateHeld(qApp->applicationState() == Qt::ApplicationActive
                       && matches(QGuiApplication::keyboardModifiers()));
            return false;
        }

        auto *keyEvent = static_cast<QKeyEvent *>(event);
        auto mods = keyEvent->modifiers();
        if (event->type() == QEvent::KeyPress) {
            // The event for a modifier key itself does not necessarily carry
            // that modifier yet, so add it explicitly. This also makes posted
            // test events behave like real key presses.
            switch (keyEvent->key()) {
            case Qt::Key_Control:
                mods |= Qt::ControlModifier;
                break;
            case Qt::Key_Alt:
            case Qt::Key_AltGr:
                mods |= Qt::AltModifier;
                break;
            case Qt::Key_Shift:
                mods |= Qt::ShiftModifier;
                break;
            case Qt::Key_Meta:
                mods |= Qt::MetaModifier;
                break;
            default:
                break;
            }
        } else {
            // Some platforms still report the modifier being released.
            switch (keyEvent->key()) {
            case Qt::Key_Control:
                mods &= ~Qt::ControlModifier;
                break;
            case Qt::Key_Alt:
            case Qt::Key_AltGr:
                mods &= ~Qt::AltModifier;
                break;
            case Qt::Key_Shift:
                mods &= ~Qt::ShiftModifier;
                break;
            case Qt::Key_Meta:
                mods &= ~Qt::MetaModifier;
                break;
            default:
                break;
            }
        }
        updateHeld(matches(mods));
        return false;
    }

private:
    bool matches(Qt::KeyboardModifiers mods) const
    {
        return m_required != Qt::NoModifier && (mods & m_required) == m_required;
    }

    void updateHeld(bool held)
    {
        if (held == m_held)
            return;
        m_held = held;
        if (onHeldChanged)
            onHeldChanged(held);
    }

    Qt::KeyboardModifiers m_required = Qt::ControlModifier | Qt::AltModifier;
    bool m_held = false;
};

// A FrameWidget that draws only the name/shortcut badges, without the edit
// frame, selection handles or resize corners.
class NamePeekFrame : public FrameWidget
{
public:
    NamePeekFrame(QWidget *parent, bool shortcutsOnly)
        : FrameWidget(parent), m_shortcutsOnly(shortcutsOnly) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        if (!m_shortcutsOnly)
            paintNameOverlay(painter);
        paintShortcutOverlay(painter);
    }

private:
    bool m_shortcutsOnly = false;
};

// Transparent overlay that draws the widget name/channel (and shortcut)
// badges in panel coordinates. It is used for the persistent overlay while
// editing and for the transient peek chord. A frame is normally widget-sized,
// but it is widened when the widget is too small to hold its badge, so the
// badge can extend to the left (or right, near the panel's left edge) instead
// of being suppressed. The extra area stays transparent: the badge only paints
// the width its text needs.
class NamePeekOverlay : public QWidget
{
public:
    explicit NamePeekOverlay(QWidget *parent) : QWidget(parent)
    {
        setObjectName(u"namePeekOverlay"_s);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
    }

    // Room a badge frame gets when the widget itself is narrower than the
    // badge. Never less than the widget's own width.
    static constexpr int kBadgeRoom = 96;

    void rebuild(const QList<QuteWidget *> &widgets, bool shortcutsOnly)
    {
        clear();
        for (QuteWidget *widget : widgets) {
            if (widget == nullptr)
                continue;
            auto *frame = new NamePeekFrame(this, shortcutsOnly);
            frame->setWidget(widget);
            frame->setShowNameOverlay(true);
            frame->setAttribute(Qt::WA_TransparentForMouseEvents);
            frame->setFocusPolicy(Qt::NoFocus);
            m_frames.insert(widget, frame);
            updateWidget(widget);
            frame->show();
            m_list.append(frame);
        }
    }

    void updateWidget(QuteWidget *widget)
    {
        FrameWidget *frame = m_frames.value(widget, nullptr);
        if (frame == nullptr)
            return;
        const QRect widgetRect = widget->geometry();
        const int lineHeight = FrameWidget::nameOverlayLineHeight();
        const int room = qMax(widgetRect.width(), kBadgeRoom);

        QRect frameRect = widgetRect;
        FrameWidget::BadgeAnchor anchor = FrameWidget::BadgeAnchor::Right;
        // Keep the badge's top-right corner on the widget when there is room to
        // the left; otherwise mirror it so it grows to the right of the widget.
        if (widgetRect.x() < room - widgetRect.width()) {
            frameRect.setWidth(room);
            anchor = FrameWidget::BadgeAnchor::Left;
        } else {
            frameRect.setLeft(widgetRect.right() - room + 1);
        }

        // A widget shorter than one line of badge text cannot show it inside;
        // place the badge directly above it instead.
        if (widgetRect.height() < lineHeight) {
            frameRect.setTop(widgetRect.top() - lineHeight);
            frameRect.setHeight(lineHeight);
        }

        frame->setGeometry(frameRect);
        QRect area(QPoint(widgetRect.x() - frameRect.x(),
                          widgetRect.y() - frameRect.y()),
                   widgetRect.size());
        if (widgetRect.height() < lineHeight)
            area = QRect(widgetRect.x() - frameRect.x(), 0,
                         widgetRect.width(), lineHeight);
        frame->setBadgeWidgetRect(area, anchor);
        // The caller only adds widgets that belong to the current state; a
        // frame that changed tab visibility is removed by the next rebuild.
        frame->setVisible(true);
    }

    void clear()
    {
        m_frames.clear();
        qDeleteAll(m_list);
        m_list.clear();
    }

private:
    QHash<QuteWidget *, FrameWidget *> m_frames;
    QList<FrameWidget *> m_list;
};

// Create button in the edit-mode overlay. A click creates the widget at the
// centre of the panel (as before); dragging it onto the panel creates it
// centred on the drop point.
class WidgetCreateButton : public QToolButton
{
public:
    WidgetCreateButton(QAction *action, WidgetLayout *layout, QWidget *parent)
        : QToolButton(parent), m_action(action), m_layout(layout)
    {
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            m_pressPosition = event->position().toPoint();
            m_maybeDrag = true;
        }
        QToolButton::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_maybeDrag && (event->buttons() & Qt::LeftButton)
                && (event->position().toPoint() - m_pressPosition)
                        .manhattanLength() >= QApplication::startDragDistance()) {
            if (startDrag()) {
                event->accept();
                return;
            }
        }
        QToolButton::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        const bool wasDragged = m_dragged;
        m_maybeDrag = false;
        m_dragged = false;
        if (wasDragged) {
            setDown(false);
            event->accept();
            return;
        }
        QToolButton::mouseReleaseEvent(event);
    }

private:
    bool startDrag()
    {
        if (m_layout == nullptr || m_action == nullptr)
            return false;
        const QString type = m_layout->widgetTypeForAction(m_action);
        if (type.isEmpty())
            return false;

        m_maybeDrag = false;
        m_dragged = true;

        auto *mime = new QMimeData;
        mime->setData(QString::fromLatin1(WidgetCreateMimeType), type.toUtf8());

        auto *drag = new QDrag(this);
        drag->setMimeData(mime);
        const QPixmap pixmap = icon().pixmap(iconSize());
        if (!pixmap.isNull()) {
            drag->setPixmap(pixmap);
            drag->setHotSpot(pixmap.rect().center());
        }
        drag->exec(Qt::CopyAction);
        setDown(false);
        update();
        return true;
    }

    QAction *m_action = nullptr;
    QPointer<WidgetLayout> m_layout;
    QPoint m_pressPosition;
    bool m_maybeDrag = false;
    bool m_dragged = false;
};

// Magnification indicator in the widget toolbar. Clicking it resets the panel
// zoom, so the current magnification doubles as a "reset" button.
class ZoomLabel : public QLabel
{
public:
    explicit ZoomLabel(QWidget *parent) : QLabel(parent)
    {
        setCursor(Qt::PointingHandCursor);
    }

    std::function<void()> onClick;

protected:
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton
                && rect().contains(event->position().toPoint())) {
            if (onClick)
                onClick();
            event->accept();
            return;
        }
        QLabel::mouseReleaseEvent(event);
    }
};

// Compact widget-type strip shown along the right edge of the panel in edit
// mode. It mirrors the New Widget palette, but is always visible while editing.
class WidgetCreateOverlay : public QWidget
{
public:
    WidgetCreateOverlay(WidgetLayout *layout, const QList<QAction *> &actions,
                        QWidget *parent)
        : QWidget(parent), m_layout(layout)
    {
        setObjectName("WidgetCreateOverlay");
        setFixedWidth(WidgetOverlayWidth);
        setFocusPolicy(Qt::NoFocus);

        m_column = new QVBoxLayout(this);
        m_column->setContentsMargins(0, 2, 0, 2);
        m_column->setSpacing(0);

        for (QAction *action : actions) {
            QToolButton *button = createButton(action, true);
            m_column->addWidget(button, 0, Qt::AlignHCenter);
        }
        m_column->addStretch(1);
        // Magnification indicator, kept below the name-overlay toggle. A click
        // resets the zoom.
        m_zoomLabel = new ZoomLabel(this);
        m_zoomLabel->setAlignment(Qt::AlignCenter);
        m_zoomLabel->onClick = [this]() {
            if (m_layout != nullptr)
                m_layout->setPanelZoom(1.0);
        };
        setZoomResetShortcut(QKeySequence());
        QFont zoomFont = m_zoomLabel->font();
        zoomFont.setPointSizeF(qMax(6.0, zoomFont.pointSizeF() - 2.0));
        m_zoomLabel->setFont(zoomFont);
        m_zoomLabel->setText(u"1.0x"_s);
        m_column->addWidget(m_zoomLabel, 0, Qt::AlignHCenter);
        updateIcons();
    }

    // The name-overlay toggle is not a widget-creation action: keep it at the
    // bottom of the strip and mirror the action's checked state.
    void setToggleAction(QAction *action)
    {
        if (m_toggleAction == action)
            return;
        if (m_toggleButton != nullptr) {
            for (int i = 0; i < m_buttons.size(); ++i) {
                if (m_buttons.at(i).second == m_toggleButton) {
                    m_buttons.removeAt(i);
                    break;
                }
            }
            delete m_toggleButton;
            m_toggleButton = nullptr;
        }
        m_toggleAction = action;
        if (action == nullptr) {
            updateButtonSizes();
            return;
        }
        m_toggleButton = createButton(action, false);
        m_column->addWidget(m_toggleButton, 0, Qt::AlignHCenter);
        // The magnification label is the last item in the strip.
        if (m_zoomLabel != nullptr) {
            m_column->removeWidget(m_zoomLabel);
            m_column->addWidget(m_zoomLabel, 0, Qt::AlignHCenter);
        }
        updateButtonSizes();
        updateIcons();
    }

    // Show the effective panel magnification (global widget scale times the
    // per-file panel zoom) below the name-overlay toggle.
    void setZoomScale(qreal scale)
    {
        if (m_zoomLabel != nullptr)
            m_zoomLabel->setText(u"%1x"_s.arg(scale, 0, 'f', 1));
    }

    // The reset shortcut is configurable; keep the label tooltip in sync.
    void setZoomResetShortcut(const QKeySequence &shortcut)
    {
        if (m_zoomLabel == nullptr)
            return;
        if (shortcut.isEmpty()) {
            m_zoomLabel->setToolTip(WidgetLayout::tr(
                "Widget Magnification. Ctrl++ / Ctrl+- to modify; "
                "no reset shortcut is assigned. Click to reset."));
            return;
        }
        m_zoomLabel->setToolTip(WidgetLayout::tr(
            "Widget Magnification. Ctrl++ / Ctrl+- to modify, "
            "%1 to reset. Click to reset.")
            .arg(shortcut.toString(QKeySequence::NativeText)));
    }

    void updateIcons()
    {
        for (const auto &entry : m_buttons) {
            QAction *action = entry.first;
            QToolButton *button = entry.second;
            button->setIcon(m_layout != nullptr
                            ? m_layout->iconForPanel(action)
                            : action->icon());
            if (button->isCheckable())
                button->setChecked(action->isChecked());
            QString tip = action->text();
            if (!action->shortcut().isEmpty()) {
                tip += u" (%1)"_s.arg(
                            action->shortcut().toString(QKeySequence::NativeText));
            }
            button->setToolTip(tip);
        }
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        updateButtonSizes();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        QColor background = palette().color(QPalette::Window);
        background.setAlpha(225);
        painter.fillRect(rect(), background);
        painter.setPen(QColor(128, 128, 128, 170));
        painter.drawLine(0, 0, 0, height() - 1);
    }

private:
    QToolButton *createButton(QAction *action, bool createsWidget)
    {
        QToolButton *button = createsWidget
                ? static_cast<QToolButton *>(
                      new WidgetCreateButton(action, m_layout.data(), this))
                : new QToolButton(this);
        button->setAutoRaise(true);
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setIconSize(QSize(WidgetOverlayMaxIconSize,
                                  WidgetOverlayMaxIconSize));
        button->setFixedSize(WidgetOverlayWidth, WidgetOverlayMaxButtonHeight);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        if (createsWidget) {
            connect(button, &QToolButton::clicked, this, [this, action]() {
                if (m_layout != nullptr)
                    m_layout->createWidgetFromOverlay(action);
            });
        } else {
            button->setCheckable(action->isCheckable());
            connect(button, &QToolButton::clicked, action, &QAction::trigger);
            connect(action, &QAction::toggled, this, [this]() { updateIcons(); });
        }
        connect(action, &QAction::changed, this, [this]() { updateIcons(); });
        m_buttons.append(qMakePair(action, button));
        return button;
    }

    void updateButtonSizes()
    {
        if (m_buttons.isEmpty())
            return;
        const int labelHeight = m_zoomLabel != nullptr
                ? m_zoomLabel->sizeHint().height() : 0;
        const int available = qMax(0, height() - 4 - labelHeight);
        const int buttonHeight = qBound(WidgetOverlayMinButtonHeight,
                                        available / m_buttons.size(),
                                        WidgetOverlayMaxButtonHeight);
        const int iconSize = qBound(12,
                                    qMin(WidgetOverlayWidth - 4, buttonHeight - 4),
                                    WidgetOverlayMaxIconSize);
        for (const auto &entry : m_buttons) {
            QToolButton *button = entry.second;
            button->setFixedSize(WidgetOverlayWidth, buttonHeight);
            button->setIconSize(QSize(iconSize, iconSize));
        }
    }

    QPointer<WidgetLayout> m_layout;
    QVBoxLayout *m_column = nullptr;
    QPointer<QAction> m_toggleAction;
    QToolButton *m_toggleButton = nullptr;
    ZoomLabel *m_zoomLabel = nullptr;
    QList<QPair<QAction *, QToolButton *>> m_buttons;
};

namespace {

// One widget type in the New Widget palette. It is painted as a focusable card
// with icon, name and shortcut; hover and keyboard focus share the same look.
class WidgetPaletteButton : public QAbstractButton
{
public:
    explicit WidgetPaletteButton(QAction *action, QWidget *parent = nullptr)
        : QAbstractButton(parent), m_action(action)
    {
        setText(action->text());
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_Hover, true);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        QString tip = action->text();
        if (!action->shortcut().isEmpty()) {
            tip += u" (%1)"_s.arg(action->shortcut().toString(QKeySequence::NativeText));
        }
        setToolTip(tip);
        connect(action, &QAction::changed, this, qOverload<>(&QWidget::update));
    }

    QAction *action() const { return m_action; }

    QSize sizeHint() const override
    {
        const int textHeight = fontMetrics().height();
        return QSize(104, 8 + 24 + 4 + textHeight + 2 + textHeight + 6);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const bool active = underMouse() || hasFocus();
        const QColor windowColor = palette().color(QPalette::Window);
        const QColor highlight = palette().color(QPalette::Highlight);
        QColor background = windowColor;
        if (active) {
            background = blendedColor(highlight, windowColor, 0.25);
            painter.setPen(QPen(highlight, 1.2));
        } else {
            painter.setPen(Qt::NoPen);
        }
        painter.setBrush(background);
        painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 4, 4);

        const int iconSize = 24;
        const qreal dpr = painter.device() ? painter.device()->devicePixelRatioF()
                                           : qApp->devicePixelRatio();
        const QPixmap pixmap = m_action->icon().pixmap(QSize(iconSize, iconSize), dpr);
        const QSize logicalIcon = pixmap.deviceIndependentSize().toSize();
        const QRect iconRect((width() - logicalIcon.width()) / 2, 8,
                             logicalIcon.width(), logicalIcon.height());
        painter.drawPixmap(iconRect.topLeft(), pixmap);

        const QFontMetrics fm(font());
        const QColor textColor = palette().color(
                    isEnabled() ? QPalette::Normal : QPalette::Disabled,
                    QPalette::WindowText);
        const int labelTop = 8 + iconSize + 4;
        const QString label = fm.elidedText(m_action->text(), Qt::ElideRight, width() - 8);
        painter.setPen(textColor);
        painter.drawText(QRect(4, labelTop, width() - 8, fm.height()),
                         Qt::AlignHCenter | Qt::AlignVCenter, label);

        const QString shortcut = m_action->shortcut().toString(QKeySequence::NativeText);
        if (!shortcut.isEmpty()) {
            painter.setPen(blendedColor(textColor, background, 0.65));
            painter.drawText(QRect(4, labelTop + fm.height() + 2,
                                   width() - 8, fm.height()),
                             Qt::AlignHCenter | Qt::AlignVCenter, shortcut);
        }
    }

    void enterEvent(QEnterEvent *event) override
    {
        QAbstractButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent *event) override
    {
        QAbstractButton::leaveEvent(event);
        update();
    }

    void focusInEvent(QFocusEvent *event) override
    {
        QAbstractButton::focusInEvent(event);
        update();
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        QAbstractButton::focusOutEvent(event);
        update();
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            animateClick();
            event->accept();
            return;
        default:
            // Let the popup handle shortcuts and arrow-key navigation.
            event->ignore();
            return;
        }
    }

private:
    QAction *m_action;
};

class NewWidgetPopup : public QDialog
{
public:
    NewWidgetPopup(const QList<QAction *> &actions, const QPoint &globalPos, QWidget *parent)
        : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAutoFillBackground(false);
        setModal(true);
        auto *grid = new QGridLayout(this);
        grid->setContentsMargins(8, 8, 8, 8);
        grid->setHorizontalSpacing(4);
        grid->setVerticalSpacing(4);

        int row = 0;
        int column = 0;
        for (QAction *action : actions) {
            auto *button = new WidgetPaletteButton(action, this);
            connect(button, &QAbstractButton::clicked, this, [this, action]() {
                m_chosen = action;
                accept();
            });
            m_buttons.append(button);
            grid->addWidget(button, row, column);
            if (++column == Columns) {
                column = 0;
                ++row;
            }
        }

        adjustSize();
        if (QScreen *screen = QGuiApplication::screenAt(globalPos)) {
            const QRect available = screen->availableGeometry();
            QPoint pos = globalPos + QPoint(0, 12);
            if (pos.x() + width() > available.right())
                pos.setX(qMax(available.left(), available.right() - width()));
            if (pos.y() + height() > available.bottom())
                pos.setY(qMax(available.top(), globalPos.y() - height() - 12));
            move(pos);
        } else {
            move(globalPos + QPoint(0, 12));
        }
        connect(qApp, &QGuiApplication::paletteChanged, this,
                [this](const QPalette &) { update(); });
    }

    QAction *chosenAction() const { return m_chosen; }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor(128, 128, 128), 1));
        painter.setBrush(palette().color(QPalette::Window));
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
    }

    void showEvent(QShowEvent *event) override
    {
        QDialog::showEvent(event);
        if (!m_buttons.isEmpty())
            m_buttons.first()->setFocus(Qt::OtherFocusReason);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        const int key = event->key();
        if (key == Qt::Key_Escape) {
            reject();
            return;
        }
        if (key == Qt::Key_Left || key == Qt::Key_Right
                || key == Qt::Key_Up || key == Qt::Key_Down) {
            int index = -1;
            QWidget *focused = focusWidget();
            for (int i = 0; i < m_buttons.size(); ++i) {
                if (m_buttons.at(i) == focused) {
                    index = i;
                    break;
                }
            }
            if (index < 0)
                index = 0;
            int target = index;
            switch (key) {
            case Qt::Key_Left:
                target = index - 1;
                break;
            case Qt::Key_Right:
                target = index + 1;
                break;
            case Qt::Key_Up:
                target = index - Columns;
                break;
            case Qt::Key_Down:
                target = index + Columns;
                break;
            default:
                break;
            }
            if (target >= 0 && target < m_buttons.size())
                m_buttons.at(target)->setFocus(Qt::TabFocusReason);
            event->accept();
            return;
        }

        const QKeySequence pressed(event->modifiers() | event->key());
        for (WidgetPaletteButton *button : m_buttons) {
            const QKeySequence shortcut = button->action()->shortcut();
            if (!shortcut.isEmpty() && shortcut == pressed) {
                button->setFocus(Qt::OtherFocusReason);
                button->animateClick();
                event->accept();
                return;
            }
        }
        QDialog::keyPressEvent(event);
    }

private:
    static constexpr int Columns = 4;
    QList<WidgetPaletteButton *> m_buttons;
    QAction *m_chosen = nullptr;
};

// The New Widget icons are detailed, so render them larger than Qt's default
// menu icon size.
class LargeMenuIconStyle : public QProxyStyle
{
public:
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override
    {
        if (metric == QStyle::PM_SmallIconSize)
            return 24;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption *option,
                           const QSize &size, const QWidget *widget) const override
    {
        QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
        if (type == CT_MenuItem) {
            const auto *menuItem = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
            if (menuItem != nullptr && !menuItem->icon.isNull()
                    && menuItem->menuItemType != QStyleOptionMenuItem::Separator) {
                // The styles add generous vertical padding around menu icons.
                // Keep just a little breathing room around our 24px icons.
                result.setHeight(qMax(24, menuItem->fontMetrics.height()) + 2);
            }
        }
        return result;
    }

    // Some styles (notably Klassy/Breeze) use their own fixed menu icon metric
    // when drawing CE_MenuItem, even when the widget's style reports a larger
    // PM_SmallIconSize. Paint the item background with the base style, then
    // draw the icon and text ourselves so the icon size is always honoured.
    void drawControl(ControlElement element, const QStyleOption *option,
                     QPainter *painter, const QWidget *widget) const override
    {
        if (element != CE_MenuItem) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        const auto *menuItem = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (menuItem == nullptr || menuItem->icon.isNull()
                || menuItem->menuItemType == QStyleOptionMenuItem::Separator) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }

        QStyleOptionMenuItem background = *menuItem;
        background.icon = QIcon();
        background.text.clear();
        QProxyStyle::drawControl(element, &background, painter, widget);

        const int iconSize = 24;
        const int iconLeft = menuItem->rect.left() + 6;
        const QRect iconRect(iconLeft,
                             menuItem->rect.top() + (menuItem->rect.height() - iconSize) / 2,
                             iconSize, iconSize);
        const bool enabled = menuItem->state & State_Enabled;
        const bool selected = enabled && (menuItem->state & State_Selected);
        const QIcon::Mode mode = !enabled ? QIcon::Disabled
                                          : (selected ? QIcon::Active : QIcon::Normal);
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF()
                                            : qApp->devicePixelRatio();
        const QPixmap pixmap = menuItem->icon.pixmap(
                    QSize(iconSize, iconSize), dpr, mode,
                    menuItem->state & State_On ? QIcon::On : QIcon::Off);
        painter->drawPixmap(iconRect.topLeft(), pixmap);

        const int tabPos = menuItem->text.indexOf(u'\t');
        const QString label = tabPos >= 0 ? menuItem->text.left(tabPos) : menuItem->text;
        const QString shortcut = tabPos >= 0 ? menuItem->text.mid(tabPos + 1) : QString();

        QRect textRect = menuItem->rect.adjusted(iconLeft + iconSize + 8, 0, -8, 0);
        QRect shortcutRect;
        if (!shortcut.isEmpty()) {
            const int shortcutWidth = menuItem->fontMetrics.horizontalAdvance(shortcut);
            shortcutRect = QRect(textRect.right() - shortcutWidth, textRect.top(),
                                 shortcutWidth, textRect.height());
            textRect.setRight(shortcutRect.left() - 12);
        }

        painter->setFont(menuItem->font);
        const QPalette::ColorGroup group = enabled ? QPalette::Normal : QPalette::Disabled;
        const QColor textColor = menuItem->palette.color(
                            group, selected ? QPalette::HighlightedText : QPalette::Text);
        painter->setPen(textColor);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                          label);
        if (!shortcut.isEmpty()) {
            const QColor shortcutBackground = menuItem->palette.color(
                        selected ? QPalette::Highlight : QPalette::Window);
            constexpr qreal foregroundWeight = 0.65;
            const QColor shortcutColor = QColor::fromRgbF(
                        textColor.redF() * foregroundWeight
                            + shortcutBackground.redF() * (1.0 - foregroundWeight),
                        textColor.greenF() * foregroundWeight
                            + shortcutBackground.greenF() * (1.0 - foregroundWeight),
                        textColor.blueF() * foregroundWeight
                            + shortcutBackground.blueF() * (1.0 - foregroundWeight));
            painter->setPen(shortcutColor);
            painter->drawText(shortcutRect,
                              Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine,
                              shortcut);
        }
    }
};
}


static void installHoverFilter(QObject *filter, QWidget *root)
{
    root->installEventFilter(filter);
    const QList<QWidget *> children = root->findChildren<QWidget *>();
    for (QWidget *child : children)
        child->installEventFilter(filter);
}

PanelScrollArea::PanelScrollArea(QWidget *parent)
    : QScrollArea(parent)
{
    // Widgets are placed manually by applyViewOffset(); default alignment is
    // top-left, matching QScrollArea's normal geometry when no scrollbars exist.
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
}

QPoint PanelScrollArea::scrollTarget() const
{
    return m_scrollTarget;
}

void PanelScrollArea::setScrollTarget(const QPoint &desiredScroll)
{
    applyScrollTarget(desiredScroll, true);
}

void PanelScrollArea::resetScrollTarget()
{
    QWidget *content = widget();
    if (content == nullptr)
        return;
    const QSize viewportSize = viewport()->size();
    const QSize contentSize = content->size();
    const int maxX = qMax(0, contentSize.width() - viewportSize.width());
    const int maxY = qMax(0, contentSize.height() - viewportSize.height());
    const QPoint standard(qBound(0, horizontalScrollBar()->value(), maxX),
                          qBound(0, verticalScrollBar()->value(), maxY));
    m_scrollTarget = standard;
    m_viewOffset = QPoint();
    applyScrollTarget(standard, false);
}

void PanelScrollArea::applyScrollTarget(const QPoint &desiredScroll, bool extendRange)
{
    if (m_applyingViewOffset)
        return;
    QWidget *content = widget();
    if (content == nullptr)
        return;
    m_applyingViewOffset = true;
    m_scrollTarget = desiredScroll;

    const QSize viewportSize = viewport()->size();
    const QSize contentSize = content->size();
    auto rangeFor = [extendRange](int contentLength, int viewportLength,
                                  int desired) -> QPair<int, int> {
        const int standardMax = qMax(0, contentLength - viewportLength);
        if (!extendRange)
            return {0, standardMax};
        if (contentLength > viewportLength) {
            // Standard pan range [0, content - viewport], extended only enough
            // to include the anchored position.
            return {qMin(0, desired), qMax(standardMax, desired)};
        }
        // Content fits: scroll values [content - viewport, 0] keep it wholly
        // visible with a margin. If an anchored zoom pushed it partly outside,
        // expose a range that lets the user scroll it back into view.
        const int rightMargin = contentLength - viewportLength; // <= 0
        if (desired > 0)
            return {0, desired};
        if (desired < rightMargin)
            return {desired, 0};
        return {0, 0};
    };
    auto applyDimension = [&](int contentLength, int viewportLength,
                              int desired, QScrollBar *bar) -> int {
        const QPair<int, int> range =
                rangeFor(contentLength, viewportLength, desired);
        if (bar->minimum() != range.first || bar->maximum() != range.second)
            bar->setRange(range.first, range.second);
        const int actual = qBound(range.first, desired, range.second);
        if (bar->value() != actual)
            bar->setValue(actual);
        return actual;
    };
    const int actualX = applyDimension(contentSize.width(), viewportSize.width(),
                                       desiredScroll.x(), horizontalScrollBar());
    const int actualY = applyDimension(contentSize.height(), viewportSize.height(),
                                       desiredScroll.y(), verticalScrollBar());
    m_viewOffset = QPoint(actualX - desiredScroll.x(),
                          actualY - desiredScroll.y());
    const QPoint targetPosition(-actualX + m_viewOffset.x(),
                                -actualY + m_viewOffset.y());
    if (content->pos() != targetPosition)
        content->move(targetPosition);
    m_applyingViewOffset = false;
}

void PanelScrollArea::refreshScrollRanges()
{
    if (m_applyingViewOffset)
        return;
    applyScrollTarget(m_scrollTarget, true);
}

void PanelScrollArea::applyViewOffset()
{
    if (m_applyingViewOffset)
        return;
    QWidget *content = widget();
    if (content == nullptr)
        return;
    m_applyingViewOffset = true;
    const QPoint base(-horizontalScrollBar()->value(),
                      -verticalScrollBar()->value());
    content->move(base + m_viewOffset);
    m_applyingViewOffset = false;
}

bool PanelScrollArea::event(QEvent *event)
{
    if (m_applyingViewOffset)
        return false;
    m_applyingViewOffset = true;
    const bool result = QScrollArea::event(event);
    m_applyingViewOffset = false;
    switch (event->type()) {
    case QEvent::LayoutRequest:
    case QEvent::Resize:
    case QEvent::Show:
        refreshScrollRanges();
        break;
    default:
        break;
    }
    return result;
}

bool PanelScrollArea::eventFilter(QObject *watched, QEvent *event)
{
    if (m_applyingViewOffset)
        return false;
    m_applyingViewOffset = true;
    const bool result = QScrollArea::eventFilter(watched, event);
    m_applyingViewOffset = false;
    if (watched == widget()) {
        switch (event->type()) {
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::Show:
        case QEvent::LayoutRequest:
            refreshScrollRanges();
            break;
        default:
            break;
        }
    }
    return result;
}

void PanelScrollArea::resizeEvent(QResizeEvent *event)
{
    if (m_applyingViewOffset)
        return;
    m_applyingViewOffset = true;
    QScrollArea::resizeEvent(event);
    m_applyingViewOffset = false;
    refreshScrollRanges();
}

void PanelScrollArea::scrollContentsBy(int dx, int dy)
{
    if (m_applyingViewOffset)
        return;
    m_applyingViewOffset = true;
    QScrollArea::scrollContentsBy(dx, dy);
    m_applyingViewOffset = false;
    m_scrollTarget = QPoint(horizontalScrollBar()->value() - m_viewOffset.x(),
                            verticalScrollBar()->value() - m_viewOffset.y());
    applyViewOffset();
}

WidgetLayout::WidgetLayout(QWidget* parent) : QWidget(parent)
{
    selectionFrame = new QRubberBand(QRubberBand::Rectangle, this);
    selectionFrame->hide();
    m_focusOverlay = new FocusBracketOverlay(this);
    m_focusOverlay->hide();
    // The configured chord peeks at widget names/channels without entering
    // edit mode. The default is Ctrl+Alt until the options are applied.
    m_peekKeyWatcher = new PeekKeyWatcher(this);
    m_peekKeyWatcher->onHeldChanged = [this](bool held) {
        // Only the active top-level window may show the peek overlay.
        if (held && window() != QApplication::activeWindow())
            return;
        setPeekNameOverlayVisible(held);
    };
    connect(qApp, &QApplication::focusChanged, this,
            &WidgetLayout::onAppFocusChanged);
    m_trackMouse = true;
    m_editMode = false;
    m_enableEdit = true;
    {
        const QByteArray debugKp = qgetenv("CSOUNDQT_DEBUG_KP");
        m_debugKeyboardPos = !debugKp.isEmpty() && debugKp != "0";
    }
    m_currentPreset = -1;
    m_activeWidgets = 0;
    m_updateRate = 30;
    m_loadingWidgets = false;

    const bool isLightTheme = activeIconTheme() == u"breeze"_s;

    m_modified = false;
    closing = 0;
    mouseX = mouseY = mouseRelX = mouseRelY = mouseBut1 = mouseBut2 = 0;
    m_posx = m_posy =  m_w =  m_h = 0;
    m_layoutZoom = configuredWidgetScale();
    m_panelPoints = true;
    xOffset = yOffset = 0;
    mouseRelX = mouseRelY = 0;
    m_contained = false;
    setAcceptDrops(true);

    midiWriteCounter = 0;
    midiReadCounter = 0;
    midiQueue.resize(CSQT_MAX_MIDI_QUEUE);
    for (int i = 0; i <CSQT_MAX_MIDI_QUEUE; i++ ) {
        midiQueue[i].resize(3);
    }

    curveUpdateBuffer.resize(CSQT_CURVE_BUFFER_SIZE);
    curveUpdateBufferCount = 0;

    createSliderAct = new QAction(tr("Slider"),this);
    connect(createSliderAct, SIGNAL(triggered()), this, SLOT(createNewSlider()));
    createLabelAct = new QAction(tr("Label"),this);
    connect(createLabelAct, SIGNAL(triggered()), this, SLOT(createNewLabel()));
    createDisplayAct = new QAction(tr("Display"),this);
    connect(createDisplayAct, SIGNAL(triggered()), this, SLOT(createNewDisplay()));
    createScrollNumberAct = new QAction(tr("ScrollNumber"),this);
    connect(createScrollNumberAct, SIGNAL(triggered()),
            this, SLOT(createNewScrollNumber()));
    createLineEditAct = new QAction(tr("LineEdit"),this);

    connect(createLineEditAct, SIGNAL(triggered()), this, SLOT(createNewLineEdit()));

    createSpinBoxAct = new QAction(tr("SpinBox"),this);
    connect(createSpinBoxAct, SIGNAL(triggered()), this, SLOT(createNewSpinBox()));

    createButtonAct = new QAction(tr("Button"),this);
    connect(createButtonAct, SIGNAL(triggered()), this, SLOT(createNewButton()));

    createKnobAct = new QAction(tr("Knob"),this);
    connect(createKnobAct, SIGNAL(triggered()), this, SLOT(createNewKnob()));

    createCheckBoxAct = new QAction(tr("Checkbox"),this);
    connect(createCheckBoxAct, SIGNAL(triggered()), this, SLOT(createNewCheckBox()));

    createMenuAct = new QAction(tr("Menu"),this);
    connect(createMenuAct, SIGNAL(triggered()), this, SLOT(createNewMenu()));

    createMeterAct = new QAction(tr("Controller"),this);
    connect(createMeterAct, SIGNAL(triggered()), this, SLOT(createNewMeter()));

    createConsoleAct = new QAction(tr("Console"),this);
    connect(createConsoleAct, SIGNAL(triggered()), this, SLOT(createNewConsole()));

    createGraphAct = new QAction(tr("Graph"),this);
    connect(createGraphAct, SIGNAL(triggered()), this, SLOT(createNewGraph()));

    createScopeAct = new QAction(tr("Scope"),this);
    connect(createScopeAct, SIGNAL(triggered()), this, SLOT(createNewScope()));

    createSpectrogramAct = new QAction(tr("Spectrogram"), this);
    connect(createSpectrogramAct, SIGNAL(triggered()),
            this, SLOT(createNewSpectrogram()));

    createSpectrographAct = new QAction(tr("Spectrograph"), this);
    connect(createSpectrographAct, SIGNAL(triggered()),
            this, SLOT(createNewSpectrograph()));

    createTableDisplayAct = new QAction(tr("Table Plot"), this);
    connect(createTableDisplayAct, SIGNAL(triggered()), this, SLOT(createNewTableDisplay()));

    createWaveformAct = new QAction(tr("Waveform"), this);
    connect(createWaveformAct, SIGNAL(triggered()), this, SLOT(createNewWaveform()));

    createVUMeterAct = new QAction(tr("VU Meter"), this);
    connect(createVUMeterAct, SIGNAL(triggered()), this, SLOT(createNewVUMeter()));

    createImageAct = new QAction(tr("Image"), this);
    connect(createImageAct, SIGNAL(triggered()), this, SLOT(createNewImage()));

    createTextBrowserAct = new QAction(tr("Text Browser"), this);
    connect(createTextBrowserAct, SIGNAL(triggered()),
            this, SLOT(createNewTextBrowser()));

    createTabContainerAct = new QAction(tr("Tab Container"), this);
    connect(createTabContainerAct, SIGNAL(triggered()),
            this, SLOT(createNewTabContainer()));

    m_createWidgetIcons = {
        {createSliderAct, u"slider"_s},
        {createLabelAct, u"label"_s},
        {createDisplayAct, u"display"_s},
        {createScrollNumberAct, u"scroll-number"_s},
        {createLineEditAct, u"line-edit"_s},
        {createSpinBoxAct, u"spinbox"_s},
        {createButtonAct, u"button"_s},
        {createKnobAct, u"knob"_s},
        {createCheckBoxAct, u"checkbox"_s},
        {createMenuAct, u"menu"_s},
        {createMeterAct, u"controller"_s},
        {createConsoleAct, u"console"_s},
        {createGraphAct, u"graph"_s},
        {createScopeAct, u"scope"_s},
        {createSpectrogramAct, u"spectrogram"_s},
        {createSpectrographAct, u"spectrograph"_s},
        {createTableDisplayAct, u"table-plot"_s},
        {createWaveformAct, u"waveform"_s},
        {createVUMeterAct, u"vu-meter"_s},
        {createImageAct, u"image"_s},
        {createTextBrowserAct, u"text-browser"_s},
        {createTabContainerAct, u"tab-container"_s},
    };
    updateCreateActionIcons();

    // The panel handles creation from its keyPressEvent(), but the shortcuts
    // are also attached to the actions so the New Widget submenu shows them.
    createButtonAct->setShortcut(QKeySequence(Qt::Key_B));
    createSliderAct->setShortcut(QKeySequence(Qt::Key_S));
    createVUMeterAct->setShortcut(QKeySequence(Qt::Key_V));
    createKnobAct->setShortcut(QKeySequence(Qt::Key_K));
    createCheckBoxAct->setShortcut(QKeySequence(Qt::Key_X));
    createMenuAct->setShortcut(QKeySequence(Qt::Key_M));
    createLabelAct->setShortcut(QKeySequence(Qt::Key_L));
    createDisplayAct->setShortcut(QKeySequence(Qt::Key_D));
    createSpinBoxAct->setShortcut(QKeySequence(Qt::Key_P));
    createScrollNumberAct->setShortcut(QKeySequence(Qt::Key_U));
    createMeterAct->setShortcut(QKeySequence(Qt::Key_C));
    createScopeAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_S));
    createGraphAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_G));
    createSpectrogramAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F));
    createSpectrographAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_R));
    createTableDisplayAct->setShortcut(QKeySequence(Qt::Key_T));
    createWaveformAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_W));
    createLineEditAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_L));
    createImageAct->setShortcut(QKeySequence(Qt::Key_I));
    createTextBrowserAct->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_I));

    propertiesAct = new QAction(tr("Properties"),this);
    connect(propertiesAct, SIGNAL(triggered()), this, SLOT(propertiesDialog()));

    cutAct = new QAction(tr("Cut"), this);
    //  cutAct->setShortcut(tr("Ctrl+X"));
    connect(cutAct, SIGNAL(triggered()), this, SLOT(cut()));
    copyAct = new QAction(tr("Copy"), this);
    //  copyAct->setShortcut(tr("Ctrl+C"));
    connect(copyAct, SIGNAL(triggered()), this, SLOT(copy()));
    pasteAct = new QAction(tr("Paste"), this);
    //  pasteAct->setShortcut(tr("Ctrl+V"));
    connect(pasteAct, SIGNAL(triggered()), this, SLOT(paste()));
    duplicateAct = new QAction(QIcon(iconThemePrefix() + "edit-copy.svg"), tr("Duplicate"), this);
    connect(duplicateAct, SIGNAL(triggered()), this, SLOT(duplicate()));
    clearAct = new QAction(tr("Clear all widgets"), this);
    connect(clearAct, SIGNAL(triggered()), this, SLOT(clearWidgets()));
    selectAllAct = new QAction(tr("Select all widgets"), this);
    connect(selectAllAct, SIGNAL(triggered()), this, SLOT(selectAll()));

    QString iconPrefix = iconThemePrefix();

    alignLeftAct = new QAction(QIcon(iconPrefix + "align-horizontal-left.svg"),
                               tr("Align Left"), this);
    connect(alignLeftAct, SIGNAL(triggered()), this, SLOT(alignLeft()));

    alignRightAct = new QAction(QIcon(iconPrefix + "align-horizontal-right.svg"),
                                tr("Align Right"), this);
    connect(alignRightAct, SIGNAL(triggered()), this, SLOT(alignRight()));

    alignTopAct = new QAction(QIcon(iconPrefix + "align-vertical-top.svg"),
                              tr("Align Top"), this);
    connect(alignTopAct, SIGNAL(triggered()), this, SLOT(alignTop()));

    alignBottomAct = new QAction(QIcon(iconPrefix + "align-vertical-bottom.svg"),
                                 tr("Align Bottom"), this);
    connect(alignBottomAct, SIGNAL(triggered()), this, SLOT(alignBottom()));

    sendToBackAct = new QAction(QIcon(iconPrefix + "object-order-back.svg"),
                                tr("Lower to Bottom"), this);
    connect(sendToBackAct, SIGNAL(triggered()), this, SLOT(sendToBack()));

    sendBackwardAct = new QAction(QIcon(iconPrefix + "object-order-lower.svg"),
                                  tr("Lower"), this);
    connect(sendBackwardAct, SIGNAL(triggered()), this, SLOT(sendBackward()));

    bringForwardAct = new QAction(QIcon(iconPrefix + "object-order-raise.svg"),
                                  tr("Raise"), this);
    connect(bringForwardAct, SIGNAL(triggered()), this, SLOT(bringForward()));

    sendToFrontAct = new QAction(QIcon(iconPrefix + "object-order-front.svg"),
                                 tr("Raise to Top"), this);
    connect(sendToFrontAct, SIGNAL(triggered()), this, SLOT(sendToFront()));

    // The keyboard shortcuts for these actions are owned and configured by
    // CsoundQt (panel-scoped actions registered on the active WidgetLayout).

    // Ctrl+arrows move the selection to the nearest widget in that direction;
    // Ctrl+Shift+arrows jump in the same way but add the new widget to the
    // selection. These override application-level Ctrl+Left/Right (browse
    // back/forward) while the widget panel is focused.
    auto makeSelectAct = [this](const QString &text, Qt::Key key,
                                int dx, int dy, bool addToSelection) {
        QAction *act = new QAction(text, this);
        const QKeySequence shortcut = addToSelection
                ? QKeySequence(Qt::CTRL | Qt::SHIFT | key)
                : QKeySequence(Qt::CTRL | key);
        act->setShortcut(shortcut);
        act->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        connect(act, &QAction::triggered, this,
                [this, dx, dy, addToSelection]() {
            selectInDirection(dx, dy, addToSelection);
        });
        addAction(act);
        return act;
    };
    selectLeftAct  = makeSelectAct(tr("Select widget to the left"),
                                   Qt::Key_Left,  -1,  0, false);
    selectRightAct = makeSelectAct(tr("Select widget to the right"),
                                   Qt::Key_Right,  1,  0, false);
    selectUpAct    = makeSelectAct(tr("Select widget above"),
                                   Qt::Key_Up,     0, -1, false);
    selectDownAct  = makeSelectAct(tr("Select widget below"),
                                   Qt::Key_Down,   0,  1, false);
    selectAddActs = {
        makeSelectAct(tr("Add widget to the left to selection"),
                      Qt::Key_Left,  -1,  0, true),
        makeSelectAct(tr("Add widget to the right to selection"),
                      Qt::Key_Right,  1,  0, true),
        makeSelectAct(tr("Add widget above to selection"),
                      Qt::Key_Up,     0, -1, true),
        makeSelectAct(tr("Add widget below to selection"),
                      Qt::Key_Down,   0,  1, true)
    };

    // Disabled until edit mode or a focused widget activates them.
    sendToFrontAct->setEnabled(false);
    sendToBackAct->setEnabled(false);
    bringForwardAct->setEnabled(false);
    sendBackwardAct->setEnabled(false);
    selectLeftAct->setEnabled(false);
    selectRightAct->setEnabled(false);
    selectUpAct->setEnabled(false);
    selectDownAct->setEnabled(false);
    for (QAction *act : selectAddActs)
        act->setEnabled(false);

    distributeHorizontalAct = new QAction(
                QIcon(iconPrefix + "distribute-horizontal.svg"),
                tr("Distribute Horizontally"), this);
    connect(distributeHorizontalAct, SIGNAL(triggered()),
            this, SLOT(distributeHorizontal()));

    distributeVerticalAct = new QAction(
                QIcon(iconPrefix + "distribute-vertical.svg"),
                tr("Distribute Vertically"), this);
    connect(distributeVerticalAct, SIGNAL(triggered()),
            this, SLOT(distributeVertical()));

    alignCenterHorizontalAct = new QAction(QIcon(iconPrefix + "align-horizontal-center.svg"),
                                           tr("Center Horizontally"), this);
    connect(alignCenterHorizontalAct, SIGNAL(triggered()),
            this, SLOT(alignCenterHorizontal()));

    alignCenterVerticalAct = new QAction(QIcon(iconPrefix + "align-vertical-center.svg"),
                                         tr("Center Vertically"), this);
    connect(alignCenterVerticalAct, SIGNAL(triggered()),
            this, SLOT(alignCenterVertical()));

    alignCenterHorizontalAct->setEnabled(false);
    alignCenterVerticalAct->setEnabled(false);
    distributeHorizontalAct->setEnabled(false);
    distributeVerticalAct->setEnabled(false);

    setFocusPolicy(Qt::StrongFocus);

    setMouseTracking(true);

    // Default values for properties
    m_objectName = "";
    m_uuid = "";
    m_visible = true;

    // We cannot set the title now since the widgetlayout is parentless. In some systems
    // this will cause a crash
    // setWindowTitle("Widgets");
    
    // Set background ON by default, since any change in the app's palette (light/dark
    // mode) will change this background and make many existing scripts/examples
    // unreadable.
    setBackground(true,  isLightTheme ? QColor(240, 240, 240) : QColor(53, 53, 53));
    // Per-panel default foreground colour for widgets which do not specify one.
    setProperty("CSQT_defaultForeground", QColor("#202020"));
    // A colour-theme change replaces the application palette. The panel's own
    // background is document data, so re-assert it after the new palette has
    // been installed instead of letting the theme alter the design.
    if (qApp) {
        connect(qApp, &QGuiApplication::paletteChanged, this,
                [this](const QPalette &) {
                    refreshThemeIcons();
                    restoreBackgroundFromProperties();
                    updateScrollBarStyle();
                });
    }
    connect(this, &WidgetLayout::presetsChanged, this,
            [this]() { syncPresetIndexWidgets(true); });
    connect(this, &WidgetLayout::currentPresetChanged, this,
            [this](int) { syncPresetIndexValues(); });
    // Ctrl++ / Ctrl+- zoom the panel when the panel background is focused;
    // focused widgets such as the Spectrograph keep them for their own zoom.
    // Ctrl+Alt++ / Ctrl+Alt+- remain available as an explicit panel chord.
    zoomInAct = new QAction(tr("Zoom In") + "\tCtrl++", this);
    zoomInAct->setStatusTip(tr("Zoom the widget panel in by 10 %"));
    connect(zoomInAct, &QAction::triggered, this,
            [this]() { setPanelZoom(m_panelZoom * 1.1); });
    zoomOutAct = new QAction(tr("Zoom Out") + "\tCtrl+-", this);
    zoomOutAct->setStatusTip(tr("Zoom the widget panel out by 10 %"));
    connect(zoomOutAct, &QAction::triggered, this,
            [this]() { setPanelZoom(m_panelZoom / 1.1); });
    zoomResetAct = new QAction(tr("Reset Zoom"), this);
    zoomResetAct->setStatusTip(tr("Reset the widget panel zoom to 100 %"));
    connect(zoomResetAct, &QAction::triggered, this,
            [this]() { setPanelZoom(1.0); });
    qApp->installEventFilter(this);
    m_updating = true;
    QTimer::singleShot(500, this, SLOT(updateData())); // Delay first update
    // updateData(); // Starts updateData timer

    m_widgetNameToType["BSBSpinBox"] = QuteWidgetType::SPINBOX;
    m_widgetNameToType["BSBLineEdit"] = QuteWidgetType::LINEEDIT;
    m_widgetNameToType["BSBCheckBox"] = QuteWidgetType::CHECKBOX;
    m_widgetNameToType["BSBSlider"] = QuteWidgetType::SLIDER;
    m_widgetNameToType["BSBKnob"] = QuteWidgetType::KNOB;
    m_widgetNameToType["BSBScrollNumber"] = QuteWidgetType::SCROLLNUMBER;
    m_widgetNameToType["BSBButton"] = QuteWidgetType::BUTTON;
    m_widgetNameToType["BSBDropDown"] = QuteWidgetType::DROPDOWN;
    m_widgetNameToType["BSBController"] = QuteWidgetType::CONTROLLER;
    m_widgetNameToType["BSBGraph"] = QuteWidgetType::GRAPH;
    m_widgetNameToType["BSBScope"] = QuteWidgetType::SCOPE;
    m_widgetNameToType["BSBSpectrogram"] = QuteWidgetType::SPECTROGRAM;
    m_widgetNameToType["BSBSpectrograph"] = QuteWidgetType::SPECTROGRAPH;
    m_widgetNameToType["BSBConsole"] = QuteWidgetType::CONSOLE;
    m_widgetNameToType["BSBTableDisplay"] = QuteWidgetType::TABLEDISPLAY;
    m_widgetNameToType["BSBWaveform"] = QuteWidgetType::WAVEFORM;
    m_widgetNameToType["BSBVUMeter"] = QuteWidgetType::VUMETER;
    m_widgetNameToType["BSBDisplay"] = QuteWidgetType::DISPLAY;
    m_widgetNameToType["BSBLabel"] = QuteWidgetType::LABEL;
    m_widgetNameToType["BSBImage"] = QuteWidgetType::IMAGE;
    m_widgetNameToType["BSBTextBrowser"] = QuteWidgetType::TEXTBROWSER;
    m_widgetNameToType["BSBTabContainer"] = QuteWidgetType::TABCONTAINER;
}

QString WidgetLayout::documentDirectory() const
{
	if (m_documentFileName.isEmpty()
			|| m_documentFileName.startsWith(":/"_L1)) {
		return QDir::currentPath();
	}
	return QFileInfo(m_documentFileName).absolutePath();
}

void WidgetLayout::locateFile(const QString &path)
{
	const QString value = path.trimmed();
	if (value.isEmpty()) {
		// An empty value re-arms the action for the same file later.
		m_lastLocatedPath.clear();
		m_lastLocateTimer.invalidate();
		return;
	}
	const QString resolved = QFileInfo(value).isAbsolute()
	        ? QDir::cleanPath(value)
	        : QDir::cleanPath(QDir(documentDirectory()).filePath(value));
	// outvalue runs at init and at every control cycle. Show the file manager
	// only once per burst of identical writes; a later call (after the window,
	// or with another path) opens it again.
	constexpr qint64 kLocateDebounceMs = 2000;
	if (resolved == m_lastLocatedPath && m_lastLocateTimer.isValid()
	        && m_lastLocateTimer.elapsed() < kLocateDebounceMs) {
		return;
	}
	m_lastLocatedPath = resolved;
	m_lastLocateTimer.restart();
	QString error;
	if (!ExternalLauncher::revealFile(resolved, &error, u"locate-channel"_s)) {
		QMessageBox::warning(this, tr("Locate"),
		                     error.isEmpty()
		                     ? tr("Could not open the folder:\n%1")
		                       .arg(QFileInfo(resolved).absolutePath())
		                     : error);
	}
}

QVector<EmbeddedFile> WidgetLayout::embeddedFiles() const
{
	return m_embeddedFilesView != nullptr
	        ? m_embeddedFilesView->embeddedFiles()
	        : QVector<EmbeddedFile>();
}

QStringList WidgetLayout::embeddedFileNames() const
{
	return m_embeddedFilesView != nullptr
	        ? m_embeddedFilesView->embeddedFileNames()
	        : QStringList();
}

QByteArray WidgetLayout::embeddedFileData(const QString &name, bool *found) const
{
	if (found != nullptr)
		*found = false;
	if (m_embeddedFilesView == nullptr || name.isEmpty())
		return QByteArray();

	const QVector<EmbeddedFile> files = m_embeddedFilesView->embeddedFiles();
	for (const EmbeddedFile &file : files) {
		if (file.name != name)
			continue;
		QByteArray data;
		if (EmbeddedFiles::decode(file, &data)) {
			if (found != nullptr)
				*found = true;
			return data;
		}
		break;
	}
	return QByteArray();
}

bool WidgetLayout::setEmbeddedFile(const QString &name, const QByteArray &data,
                                   QString *error)
{
	if (m_embeddedFilesView == nullptr) {
		if (error != nullptr)
			*error = tr("This widget is not attached to a document.");
		return false;
	}
	return m_embeddedFilesView->setEmbeddedFile(name, data, error);
}

bool WidgetLayout::removeEmbeddedFile(const QString &name)
{
	if (m_embeddedFilesView == nullptr || name.isEmpty())
		return false;
	const QVector<EmbeddedFile> files = m_embeddedFilesView->embeddedFiles();
	for (int i = 0; i < files.size(); ++i) {
		if (files[i].name == name)
			return m_embeddedFilesView->removeEmbeddedFile(i);
	}
	return false;
}

bool WidgetLayout::removeEmbeddedFileIfUnused(const QString &name,
                                              QuteWidget *except)
{
	if (name.isEmpty())
		return false;
	for (QuteWidget *widget : m_widgets) {
		if (widget == except)
			continue;
		if (widget->property("CSQT_embedded").toString() == name)
			return false;
	}
	return removeEmbeddedFile(name);
}

WidgetLayout::~WidgetLayout()
{
    // The document that owned this layout has already destroyed its Csound
    // engine. Stop the update timer before any pending timeout can reach a
    // widget and dereference that engine (see updateData()).
    updateTimer.stop();
    m_updating = false;
    // Drop the focus callback before QWidget starts deleting child widgets.
    // A child's QObject::destroyed signal would otherwise invoke a
    // WidgetLayout member while this destructor is already running, which is
    // undefined behaviour and corrupts the heap during kiosk shutdown.
    setFocusedWidget(nullptr);
    closePresetsDialog();
    if (m_createOverlay != nullptr)
        delete m_createOverlay;
    clearChannelHighlights();
    // QObject disconnects everything on destruction. A wildcard disconnect
    // here can run after the object's connections are already gone (notably
    // during shutdown) and is then unsafe.
    blockSignals(true);
    layoutMutex.lock();
    closing = 1;
    layoutMutex.unlock();
    clearGraphs();  // To free memory from curves.
    pruneRetiredWidgets();
    delete m_channelSnapshot.loadRelaxed();
    m_channelSnapshot.storeRelaxed(nullptr);
}

//unsigned int WidgetLayout::widgetCount()
//{
//  widgetsMutex.lock();
//  unsigned int number = m_widgets.size();
//  widgetsMutex.unlock();
//  return number;
//}

QuteWidgetType WidgetLayout::widgetNameToType(QString widgetName) {
    if(!m_widgetNameToType.contains(widgetName))
        return QuteWidgetType::UNKNOWN;
    return m_widgetNameToType[widgetName];
}

void WidgetLayout::loadXmlWidgets(QString xmlWidgets)
{
    // Keep the previously published channel snapshot alive while the panel is
    // being rebuilt (registerWidget() will not publish a new one); a fresh
    // snapshot is published at the end and on the early-return paths below.
    struct LoadingGuard {
        bool &flag;
        explicit LoadingGuard(bool &f) : flag(f) { flag = true; }
        ~LoadingGuard() { flag = false; }
    } loadingGuard(m_loadingWidgets);

    // Capture the runtime state (current values / latched buttons) of the
    // widgets that exist now, including previously retired ones (e.g. a widget
    // that was just deleted and is being restored by undo). The state is
    // restored into any widget with the same uuid after the reload, so a
    // structural undo/redo does not turn off running instruments or reset
    // display meters.
    const QHash<QString, RuntimeState> runtimeState = captureRuntimeState();

    m_unknownWidgetFonts.clear();
    m_uuidRemap.clear();
    m_label.clear();
    m_startupPresetId = -1;
    m_contextMenuInPerformance = true;
    m_mouseChngetSupport = MouseChngetSupport::DetectAtStart;
    clearWidgetLayout();
    QDomDocument doc;
    if (!doc.setContent(xmlWidgets)) {
        QMessageBox::warning(this, tr("Widget Error"),
                             tr("Widgets can't be read! No widgets created."));
        qDebug() << "WidgetLayout::loadXmlWidgets Error parsing xml text! Aborting.";
        m_hasPanel = false;
        m_panelXmlLoaded = false;
        publishChannelSnapshot();
        return;
    }
    QDomNodeList panel = doc.elementsByTagName("bsbPanel");
    if (panel.size() > 1) {
        QMessageBox::warning(this, tr("More than one panel"),
                             tr("The csd file contains more than one widget panel!\n"
                                "This is not supported by the current version,\n"
                                "Additional widget panels will be lost if the file is saved!"));
    }
    QDomNode p = panel.item(0);
    if (p.isNull()) {
        qDebug() << "WidgetLayout::loadXmlWidgets no bsbPanel element! Aborting.";
        m_hasPanel = false;
        m_panelXmlLoaded = false;
        publishChannelSnapshot();
        return;
    }
    m_hasPanel = true;
    const bool hasPanelForeground =
            !p.toElement().firstChildElement("foreground").isNull();
    m_panelPoints = p.toElement().attribute("units") == "pt";
    // Input compatibility only: files written by versions that used a
    // panel-wide slider flag instead of the per-widget marker. Their geometry
    // is already the new one, but the file is rewritten in the current format.
    const QDomElement panelElement = p.toElement();
    m_sliderBodySize = panelElement.attribute("sliderBodySize") == "true";
    m_geometryFormatUpgraded = panelElement.hasAttribute("sliderBodySize");
    QDomNodeList c = p.childNodes();
    int version = 0;
    for (int i = 0; i < c.size(); i++) {
        // auto t0 = std::chrono::high_resolution_clock::now();
        auto item = c.item(i);
        int ret = parseXmlNode(item);
        // auto t1 = std::chrono::high_resolution_clock::now();
        // auto diff = std::chrono::duration<double, std::milli>(t1-t0).count();
        // QDEBUG << "parseXmlNode" << item.toElement().attribute("type") << diff << "ms";
        if (ret == -1) {
            qDebug() << "WidgetLayout::loadXmlWidgets Error in Xml node parsing";
            QMessageBox::warning(this, tr("Unrecognized wigdet format"),
                                 tr("There is unrecognized widget information in the file\n"
                                    "It may be saved with errors."));
        }
        if (ret > version) {
            version = ret;
        }
    }
    if (!hasPanelForeground) {
        // Older panels did not store a foreground colour. Derive a sensible one
        // from this panel's own background.
        setProperty("CSQT_defaultForeground",
                    panelBackgroundIsDark() ? QColor("#f0f0f0")
                                            : QColor("#202020"));
    }
    restoreRuntimeState(runtimeState);
    if (version > QString(CSQT_CURRENT_XML_VERSION).toInt()) {
        qDebug() << "WidgetLayout::loadXmlWidgets Newer Widget Format version";
        QMessageBox::warning(this, tr("Newer Widget Format"),
                             tr("The file was saved by a more recent version of CsoundQt.\n"
                                "Some features may not be available and will not be saved!"));
    }
    else if (version < QString(CSQT_CURRENT_XML_VERSION).toInt()) {  // Just print a silent warning
        qDebug() << "Older widget format.";
    }
    if (m_editMode) {
        setEditMode(true);
    }

    //	if (m_contained) {
    //		adjustLayoutSize();
    //	}
    //	else {
    //		this->move(m_posx, m_posy);
    //		this->resize(m_w, m_h);
    //		//    setOuterGeometry();
    //	}
    // <label> is not used as the title any more; apply the document-based one
    // after loading in case the title was changed while parsing.
    updateWindowTitle();
    qDebug() << "Finished loading xml widgets";
    reportUnknownWidgetFonts();
    recomputeTabMembership();
    applyTabVisibility();
    m_panelXmlLoaded = true;
    if (m_zoomAppliedFromXml) {
        m_zoomAppliedFromXml = false;
        discardZoomVector();
        applyZoom();
    }
    rememberPanelZoom();
    if (m_geometryFormatUpgraded) {
        // The file uses (or needed) the body-size geometry format, so saving
        // rewrites it. Mark the document modified after the current load
        // completes, because a freshly opened document is marked unmodified by
        // the caller right after loading.
        m_geometryFormatUpgraded = false;
        QTimer::singleShot(0, this, [this]() { setModified(true); });
    }
    publishChannelSnapshot();
}

void WidgetLayout::clearPanel()
{
    m_unknownWidgetFonts.clear();
    m_uuidRemap.clear();
    m_label.clear();
    m_objectName.clear();
    m_uuid.clear();
    m_startupPresetId = -1;
    m_contextMenuInPerformance = true;
    m_mouseChngetSupport = MouseChngetSupport::DetectAtStart;
    m_visible = true;
    m_hasPanel = false;
    m_panelXmlLoaded = false;
    m_geometryFormatUpgraded = false;
    presets.clear();
    m_currentPreset = -1;
    clearWidgetLayout();
    m_history.clear();
    m_historyIndex = 0;
    emit presetsChanged();
    publishChannelSnapshot();
}

void WidgetLayout::ensurePanelInitialized()
{
    if (m_hasPanel)
        return;
    static const QString defaultPanel = QStringLiteral(
                "<bsbPanel units=\"pt\"><visible>true</visible>"
                "<x>100</x><y>100</y><width>320</width><height>240</height>"
                "</bsbPanel>");
    loadXmlWidgets(defaultPanel);
    if (m_hasPanel)
        markHistory();
}

void WidgetLayout::reportUnknownWidgetFonts()
{
    if (m_unknownWidgetFonts.isEmpty()) {
        return;
    }
    QStringList replacements;
    for (auto it = m_unknownWidgetFonts.constBegin();
         it != m_unknownWidgetFonts.constEnd(); ++it) {
        replacements << u"* %1 \u2192 %2"_s.arg(it.key(), it.value());
    }
    QString details = replacements.join(u"<br>"_s);
    if (details.size() > 300) {
        details = details.left(297) + u"..."_s;
    }
    // A transient banner is enough: this is informational, not something the
    // user has to act on. The headline is bold; details are escaped.
    const QString message =
        u"<b>%1</b><br>%2"_s
            .arg(tr("Unknown fonts were replaced").toHtmlEscaped(),
                 details.toHtmlEscaped());
    Notification::showTransient(this, message, 8000, true);
    m_unknownWidgetFonts.clear();
}

static QString uniquePresetName(const QString &base, QSet<QString> &usedNames)
{
    QString name = base.trimmed();
    if (name.isEmpty())
        name = u"Preset"_s;
    QString candidate = name;
    int suffix = 2;
    while (usedNames.contains(candidate.toLower())) {
        candidate = name + u" ("_s + QString::number(suffix++) + u")"_s;
    }
    usedNames.insert(candidate.toLower());
    return candidate;
}

void WidgetLayout::loadXmlPresets(QString xmlPresets)
{
    presets.clear();
    m_currentPreset = -1;

    QDomDocument doc;
    if (!doc.setContent(xmlPresets)) {
        qDebug() << "WidgetLayout::loadXmlPresets Error parsing preset text.";
        emit presetsChanged();
        return;
    }
    QDomElement pl = doc.firstChildElement("bsbPresets");
    QDomNodeList presetElements = pl.elementsByTagName("preset");

    // New files carry explicit id and sortOrder attributes. Files written
    // before the redesign only have "number": use it as the initial internal
    // sort order and stable id so old <startupPreset> references still match.
    int maxId = -1;
    for (int i = 0; i < presetElements.size(); i++) {
        const QDomElement presetElement = presetElements.item(i).toElement();
        const int fallback = presetElement.attribute("number", "0").toInt();
        const int id = presetElement.hasAttribute("id")
                ? presetElement.attribute("id", "0").toInt()
                : fallback;
        maxId = qMax(maxId, id);
    }
    int nextId = qMax(0, maxId + 1);
    QSet<int> usedIds;
    QSet<QString> usedNames;
    for (int i = 0; i < presetElements.size(); i++) {
        QDomElement presetElement = presetElements.item(i).toElement();
        const bool hasId = presetElement.hasAttribute("id");
        const bool hasSortOrder = presetElement.hasAttribute("sortOrder");
        const int legacyNumber = presetElement.attribute("number", "0").toInt();
        int presetId = hasId ? presetElement.attribute("id", "0").toInt()
                             : legacyNumber;
        const int sortOrder = hasSortOrder
                ? presetElement.attribute("sortOrder", "0").toInt()
                : (presetElement.hasAttribute("number") ? legacyNumber : presetId);
        if (usedIds.contains(presetId)) {
            if (!hasId) {
                // Preserve the old behaviour for duplicate legacy numbers.
                qDebug() << "WidgetLayout::loadXmlPresets duplicate number. Ignored. "
                         << legacyNumber;
                continue;
            }
            presetId = nextId++;
        }
        WidgetPreset newPreset;
        const QString storedName = presetElement.attribute("name", "");
        newPreset.setName(uniquePresetName(
                              storedName.isEmpty()
                                  ? u"Preset %1"_s.arg(presetId)
                                  : storedName,
                              usedNames));
        newPreset.setId(presetId);
        newPreset.setSortOrder(sortOrder);
        newPreset.setDescription(
                    presetElement.attribute("description", "").trimmed());
        newPreset.setShortcut(QuteWidget::normalizeWidgetShortcut(
                                  presetElement.attribute("shortcut", "")));
        newPreset.setCreated(QDateTime::fromString(
                                 presetElement.attribute("created", ""),
                                 Qt::ISODate));
        newPreset.setLastRecalled(QDateTime::fromString(
                                      presetElement.attribute("recalled", ""),
                                      Qt::ISODate));
        newPreset.setReadonly(
                    presetElement.attribute("readonly", "false").compare(
                        u"true"_s, Qt::CaseInsensitive) == 0);
        QDomNodeList presetValues = presetElement.elementsByTagName("value");
        for (int i = 0; i < presetValues.size(); i++) {
            QDomElement valueElement = presetValues.item(i).toElement();
            QString id = valueElement.attribute("id", "");
            int mode = valueElement.attribute("mode", "0").toInt();
            if (mode & 1) {
                double val = valueElement.text().toDouble();
                newPreset.addValue(id, val);
            }
            if (mode & 2) {
                double val = valueElement.text().toDouble();
                newPreset.addValue2(id, val);
            }
            if (mode & 4) {
                QString val = valueElement.text();
                newPreset.addStringValue(id, val);
            }
        }
        presets.append(newPreset);
        usedIds.insert(presetId);
    }
    sortPresetsByOrder();
    if (m_startupPresetId >= 0 && !presetExists(m_startupPresetId))
        m_startupPresetId = -1;
    emit presetsChanged();
}

QString WidgetLayout::getWidgetsText()
{
    if (!m_hasPanel)
        return QString();
    // This function must be used with care as it accesses the widgets, which
    // may cause crashing since widgets are not reentrant
    QStringList txts = {QStringLiteral("<bsbPanel units=\"pt\">\n")};
    layoutMutex.lock();
    txts << "<label>" << m_label << "</label>\n"
         << "<objectName>" << m_objectName << "</objectName>\n"
         << "<x>" << WidgetUi::formatPoints(m_posx) << "</x>\n"
         << "<y>" << WidgetUi::formatPoints(m_posy) << "</y>\n"
         << "<width>" << WidgetUi::formatPoints(m_w) << "</width>\n"
         << "<height>" << WidgetUi::formatPoints(m_h) << "</height>\n"
         << "<visible>" << (m_visible ? QString("true"):QString("false")) << "</visible>\n"
         << "<uuid>" << m_uuid << "</uuid>\n";
    if (m_startupPresetId >= 0) {
        txts << "<startupPreset>" << QString::number(m_startupPresetId)
             << "</startupPreset>\n";
    }

    QColor bgColor = this->property("CSQT_bgcolor").value<QColor>();
    auto bg = this->property("CSQT_bg").toBool()? QString("background"):QString("nobackground");
    txts << "<bgcolor mode=\"" << bg << "\">" << bgColor.name(QColor::HexRgb)
         << "</bgcolor>\n";
    QColor foregroundColor = property("CSQT_defaultForeground").value<QColor>();
    if (!foregroundColor.isValid())
        foregroundColor = QColor("#202020");
    txts << "<foreground>" << foregroundColor.name(QColor::HexRgb)
         << "</foreground>\n";
    const qreal zoom = property("CSQT_zoom").isValid()
            ? qBound(25.0, property("CSQT_zoom").toDouble(), 400.0) : 100.0;
    txts << "<zoom>" << WidgetUi::formatPoints(zoom) << "</zoom>\n";
    txts << "<contextMenuInPerformance>"
         << (m_contextMenuInPerformance ? "true" : "false")
         << "</contextMenuInPerformance>\n";
    QString chngetMode = "detect";
    if (m_mouseChngetSupport == MouseChngetSupport::Disabled)
        chngetMode = "disabled";
    else if (m_mouseChngetSupport == MouseChngetSupport::Always)
        chngetMode = "always";
    txts << "<mouseChngetSupport>" << chngetMode
         << "</mouseChngetSupport>\n";

    layoutMutex.unlock();
    widgetsMutex.lock();
    for (int i = 0; i < m_widgets.size(); i++) {
        txts << m_widgets[i]->getWidgetXmlText() << "\n";
    }
    widgetsMutex.unlock();
    txts << "</bsbPanel>";
    return txts.join("");
}

QString WidgetLayout::getPresetsText()
{
    QStringList txts;
    for (int i = 0; i < presets.size(); i++)
        txts << presets[i].getXmlText();
    if (txts.isEmpty())
        return QString();
    txts.prepend("<bsbPresets>\n");
    txts.append("</bsbPresets>");
    return txts.join("");
}

QString WidgetLayout::getSelectedWidgetsText()
{
    if (!m_hasPanel)
        return QString();
    QString l;
    l += "<bsbPanel units=\"pt\">\n";
    widgetsMutex.lock();
    for (int i = 0; i < editWidgets.size(); i++) {
        if (editWidgets[i]->isSelected()) {
            l += m_widgets[i]->getWidgetXmlText() + "\n";
        }
    }
    widgetsMutex.unlock();
    l += "</bsbPanel>";
    return l;
}

QRect WidgetLayout::getOuterGeometry()
{
    const qreal scale = unitScale();
    return QRect(qRound(m_posx * scale), qRound(m_posy * scale),
                 qRound(m_w * scale), qRound(m_h * scale));
}

QSize WidgetLayout::unzoomedSize() const
{
    if (m_panelZoom <= 0.0)
        return size();
    return QSize(qMax(1, qRound(qreal(width()) / m_panelZoom)),
                 qMax(1, qRound(qreal(height()) / m_panelZoom)));
}

void WidgetLayout::setKeyRepeatMode(bool repeat)
{
    m_repeatKeys = repeat;
}


void WidgetLayout::setDisplayValue(QString channelName, double value)
{
    // ensures unlock even on exception
    QMutexLocker locker(&widgetsMutex);

    // A VU meter's second channel is a cursor; anything else matching the
    // second channel must go through setValue2().
    auto applyValue = [&](QuteWidget *w) {
        const auto wtype = w->getWidgetTypeID();
        if (wtype != QuteWidgetType::DISPLAY && wtype != QuteWidgetType::TABLEDISPLAY
                && wtype != QuteWidgetType::VUMETER) {
            return;
        }
        if (!w->isWidgetEnabled()) {
            return; // Disabled widgets ignore updates from Csound
        }
        if (!channelName.isEmpty() && w->getChannel2Name() == channelName) {
            w->setValue2(value);
        } else {
            w->setValue(value);
        }
    };

    auto it = channelNameToWidgets.find(channelName);
    
    if (it == channelNameToWidgets.end()) {
        // First time seeing this channel - discover matching widgets
        QList<QuteWidget*> matchingWidgets;
        
        for (const auto widget : m_widgets) {
            auto wtype = widget->getWidgetTypeID();
            if (wtype != QuteWidgetType::DISPLAY && wtype != QuteWidgetType::TABLEDISPLAY
                    && wtype != QuteWidgetType::VUMETER) {
                continue;
            }
            // Only widgets actually bound to this channel (directly or through
            // their second channel). Without this check the cache entry for one
            // display channel would collect every display widget, so after the
            // cache is rebuilt (e.g. after a widget is added/removed) all meters
            // would receive each other's values.
            if (widget->getChannelName() != channelName
                    && widget->getChannel2Name() != channelName) {
                continue;
            }
            applyValue(widget);
            matchingWidgets.append(widget);
            QDEBUG << "Setting unknown display channel:" << channelName 
                   << "to" << value << "UUID: " << widget->getUuid();
        }
        
        channelNameToWidgets.insert(channelName, matchingWidgets);
    } else {
        const auto& widgets = it.value();
        for (const auto& w : widgets) {
            applyValue(w);
        }
    }
}

void WidgetLayout::setOuterGeometry(QRect r)
{
    if (!r.isValid())
        r = this->geometry();
    if (r.x() > 0 && r.y() > 0) {
        m_posx = r.x() >= 0 && r.x() < 4096
                ? WidgetUi::pixelsToPoints(this, r.x()) : m_posx;
        m_posy = r.y() >= 0 && r.y() < 4096
                ? WidgetUi::pixelsToPoints(this, r.y()) : m_posy;
        m_w = r.width() >= 0 && r.width() < 4096
                ? WidgetUi::pixelsToPoints(this, r.width()) : m_w;
        m_h = r.height() >= 0 && r.height() < 4096
                ? WidgetUi::pixelsToPoints(this, r.height()) : m_h;
    }
}

qreal WidgetLayout::unitScale() const
{
    return WidgetUi::unitScale(this);
}

void WidgetLayout::setLayoutZoom(qreal zoom)
{
    if (zoom <= 0.0 || qFuzzyCompare(zoom, m_layoutZoom))
        return;
    discardZoomVector();
    m_layoutZoom = zoom;
    applyZoom();
}

void WidgetLayout::setPanelZoom(qreal zoom)
{
    zoom = qBound(0.25, zoom, 4.0);
    if (qFuzzyCompare(zoom, m_panelZoom))
        return;
    // Zooming dismisses an open popup menu, like pressing Escape first.
    if (QWidget *popup = QApplication::activePopupWidget())
        popup->hide();
    // A discrete zoom (shortcut, menu, toolbar) ends a wheel gesture.
    resetWheelZoomGesture();
    commitZoomVector();
    captureFrozenPlots();
    suppressZoomFrames();
    for (QuteWidget *widget : m_widgets) {
        if (auto *browser = qobject_cast<QuteTextBrowser *>(widget))
            browser->beginZoomScroll();
    }
    m_panelZoom = zoom;
    const QString key = panelZoomKey();
    if (!key.isEmpty())
        sessionPanelZooms().insert(key, zoom);
    applyZoom();
    for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
         ancestor = ancestor->parentWidget()) {
        if (auto *area = qobject_cast<PanelScrollArea *>(ancestor)) {
            area->resetScrollTarget();
            break;
        }
    }
}

void WidgetLayout::applyZoom(bool full)
{
    ScrollPositionGuard scrollGuard(this, !full);
    QHash<QuteText *, QString> editorTexts;
    for (QuteWidget *widget : m_widgets) {
        auto *text = qobject_cast<QuteText *>(widget);
        if (text != nullptr) {
            const QString live = text->liveEditorText();
            if (!live.isNull())
                editorTexts.insert(text, live);
        }
    }
    // Re-applying a widget can reset its live value (e.g. a display's current
    // text), so preserve the runtime state across the re-render.
    const QHash<QString, RuntimeState> runtimeState = captureRuntimeState();
    // Re-render the whole panel at the new scale. The stored properties keep
    // their point values; only their pixel representation changes.
    for (QuteWidget *widget : m_widgets) {
        if (widget == nullptr)
            continue;
        if (full)
            widget->applyInternalProperties();
        else
            widget->applyZoomProperties();
    }
    const int count = qMin(m_widgets.size(), editWidgets.size());
    for (int i = 0; i < count; ++i) {
        if (m_widgets[i] != nullptr && editWidgets[i] != nullptr)
            editWidgets[i]->setGeometry(m_widgets[i]->geometry());
    }
    adjustWidgetSize();
    adjustLayoutSize();
    if (m_createOverlay != nullptr)
        updateCreateOverlayGeometry();
    updateZoomLabel();
    if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible())
        updateNameOverlay(true);
    restoreRuntimeState(runtimeState);
    // Geometry-only applies call setVisible() from the authored property;
    // reapply tab membership so widgets in hidden tabs stay invisible.
    for (auto it = editorTexts.constBegin(); it != editorTexts.constEnd(); ++it)
        it.key()->restoreZoomedEditorText(it.value());
    applyTabVisibility();
    setFrozenPlotsHidden(true);
}

void WidgetLayout::paintEvent(QPaintEvent *event)
{
	static bool firstVisiblePaintMarked = false;
	if (!firstVisiblePaintMarked && isVisible()) {
		firstVisiblePaintMarked = true;
		StartupTiming::mark("WidgetLayout: first visible paint");
	}
	if (m_zoomVectorActive && !m_zoomPictureSize.isEmpty()) {
		// Uniform scale of the recorded vector content. Text stays sharp and
		// never re-wraps, because geometry and content grow at the same rate.
		QPainter painter(this);
		painter.scale(qreal(width()) / m_zoomPictureSize.width(),
		              qreal(height()) / m_zoomPictureSize.height());
		m_zoomPicture.play(&painter);
		paintFrozenPlots(&painter);
		return;
	}
	QWidget::paintEvent(event);
	if (!m_frozenPlotPixmaps.isEmpty()) {
		QPainter painter(this);
		paintFrozenPlots(&painter);
	}
}

void WidgetLayout::captureFrozenPlots()
{
	if (!m_frozenPlotPixmaps.isEmpty())
		return;
	for (QuteScope *widget : scopeWidgets) {
		if (widget != nullptr && widget->isVisible())
			m_frozenPlotPixmaps.insert(widget, widget->grab());
	}
	for (QuteSpectrograph *widget : spectrographWidgets) {
		if (widget != nullptr && widget->isVisible())
			m_frozenPlotPixmaps.insert(widget, widget->grab());
	}
	// Controllers are QGraphicsView-backed like the plots above: recording
	// them into the zoom QPicture paints their viewports black. Freeze them
	// as pixmaps during the zoom gesture too so they scale with the panel.
	for (QuteWidget *widget : m_widgets) {
		if (widget != nullptr && widget->isVisible()
		        && widget->getWidgetTypeID() == QuteWidgetType::CONTROLLER) {
			m_frozenPlotPixmaps.insert(widget, widget->grab());
		}
	}
}

void WidgetLayout::clearFrozenPlots()
{
	m_frozenPlotPixmaps.clear();
}

void WidgetLayout::paintFrozenPlots(QPainter *painter)
{
	QWidget *surface = (m_contained && parentWidget() != nullptr)
	        ? parentWidget() : this;
	const QColor background = surface->palette().color(QPalette::Window);
	painter->save();
	painter->resetTransform();
	painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
	for (const QPointer<QuteWidget> &widget : m_hiddenPlotWidgets) {
		if (widget.isNull())
			continue;
		const QPixmap frame = m_frozenPlotPixmaps.value(widget.data());
		if (frame.isNull())
			continue;
		painter->fillRect(widget->geometry(), background);
		painter->drawPixmap(widget->geometry(), frame, frame.rect());
	}
	painter->restore();
}

void WidgetLayout::setFrozenPlotsHidden(bool hidden)
{
	if (hidden) {
		if (!m_frozenPlotsHidden) {
			m_hiddenPlotWidgets.clear();
			for (auto it = m_frozenPlotPixmaps.constBegin();
			     it != m_frozenPlotPixmaps.constEnd(); ++it) {
				QuteWidget *widget = it.key();
				if (widget == nullptr || !widget->isVisible()
				        || it.value().isNull())
					continue;
				m_hiddenPlotWidgets.append(widget);
				widget->hide();
			}
			m_frozenPlotsHidden = true;
		} else {
			// A property apply can show the widget again; keep it hidden.
			for (const QPointer<QuteWidget> &widget : m_hiddenPlotWidgets) {
				if (!widget.isNull())
					widget->hide();
			}
		}
		return;
	}
	if (!m_frozenPlotsHidden)
		return;
	const QVector<QPointer<QuteWidget>> restored = m_hiddenPlotWidgets;
	for (const QPointer<QuteWidget> &widget : restored) {
		if (!widget.isNull())
			widget->show();
	}
	m_hiddenPlotWidgets.clear();
	m_frozenPlotsHidden = false;
	// The caller drops the frozen pixmaps right after this. Repaint the real
	// widgets synchronously first, otherwise the newly exposed area can show
	// one frame of panel background before the live widget draws itself.
	for (const QPointer<QuteWidget> &widget : restored) {
		if (!widget.isNull())
			widget->repaint();
	}
	update();
}

void WidgetLayout::wheelZoom(qreal zoom, Qt::ScrollPhase phase,
                             const QPoint &globalAnchor)
{
	zoom = qBound(0.25, zoom, 4.0);
	if (qFuzzyCompare(zoom, m_panelZoom))
		return;
	// Zooming dismisses an open popup menu, like pressing Escape first.
	if (QWidget *popup = QApplication::activePopupWidget())
		popup->hide();
	const QString key = panelZoomKey();
	if (!key.isEmpty())
		sessionPanelZooms().insert(key, zoom);
	captureFrozenPlots();
	if (!beginZoomVector()) {
		m_panelZoom = zoom;
		applyZoom();
		return;
	}
	suppressZoomFrames();
	for (QuteWidget *widget : m_widgets) {
		if (auto *browser = qobject_cast<QuteTextBrowser *>(widget))
			browser->beginZoomScroll();
	}
	const qreal previousZoom = m_panelZoom;
	m_panelZoom = zoom;
	applyZoomGeometry(previousZoom, globalAnchor);
	if (phase == Qt::ScrollEnd)
		commitZoomVector();
	else
		m_zoomCommitTimer->start();
}

void WidgetLayout::applyZoomGeometry(qreal previousZoom,
                                     const QPoint &globalAnchor)
{
	ScrollPositionGuard scrollGuard(this);
	// Capture the pre-zoom scroll state and anchor point before widgets resize.
	QScrollArea *area = nullptr;
	for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
	     ancestor = ancestor->parentWidget()) {
		if ((area = qobject_cast<QScrollArea *>(ancestor)) != nullptr)
			break;
	}
	PanelScrollArea *panelArea = qobject_cast<PanelScrollArea *>(area);
	QPoint viewportAnchor;
	bool anchorInViewport = false;
	QPoint oldScrollTarget;
	QPoint oldPoint;
	if (area != nullptr) {
		QWidget *viewport = area->viewport();
		viewportAnchor = viewport->mapFromGlobal(globalAnchor);
		anchorInViewport = viewport->rect().contains(viewportAnchor);
		if (anchorInViewport) {
			oldScrollTarget = panelArea != nullptr
			        ? panelArea->scrollTarget()
			        : QPoint(area->horizontalScrollBar()->value(),
			                 area->verticalScrollBar()->value());
			oldPoint = mapFrom(viewport, viewportAnchor);
		}
	}
	QHash<QuteText *, QString> editorTexts;
	for (QuteWidget *widget : m_widgets) {
		auto *text = qobject_cast<QuteText *>(widget);
		if (text != nullptr) {
			const QString live = text->liveEditorText();
			if (!live.isNull())
				editorTexts.insert(text, live);
		}
	}
	// Only geometry follows the new scale while the gesture lasts. Calling
	// the base implementation explicitly keeps stylesheet and text rebuilds
	// (and thus reflow) out of the wheel path.
	for (QuteWidget *widget : m_widgets) {
		if (widget != nullptr)
			widget->QuteWidget::applyInternalProperties();
	}
	const int count = qMin(m_widgets.size(), editWidgets.size());
	for (int i = 0; i < count; ++i) {
		if (m_widgets[i] != nullptr && editWidgets[i] != nullptr)
			editWidgets[i]->setGeometry(m_widgets[i]->geometry());
	}
	adjustWidgetSize();
	adjustLayoutSize();
	if (m_createOverlay != nullptr)
		updateCreateOverlayGeometry();
	updateZoomLabel();

	// Keep the point under the cursor where it was, like zooming a document.
	// PanelScrollArea extends its scrollbar range when the anchored position
	// moves part of the logical view out of view, so scrollbars can bring the
	// hidden part back.
	if (area != nullptr && previousZoom > 0.0 && anchorInViewport) {
		const qreal change = m_panelZoom / previousZoom - 1.0;
		const QPoint desiredScroll(
		        qRound(double(oldScrollTarget.x()) + double(oldPoint.x()) * change),
		        qRound(double(oldScrollTarget.y()) + double(oldPoint.y()) * change));
		if (panelArea != nullptr) {
			panelArea->setScrollTarget(desiredScroll);
		} else {
			area->horizontalScrollBar()->setValue(desiredScroll.x());
			area->verticalScrollBar()->setValue(desiredScroll.y());
		}
	}
	for (auto it = editorTexts.constBegin(); it != editorTexts.constEnd(); ++it)
		it.key()->restoreZoomedEditorText(it.value());
	applyTabVisibility();
	setFrozenPlotsHidden(true);
	update();
}

bool WidgetLayout::beginZoomVector()
{
	if (m_zoomVectorActive)
		return true;
	if (!isVisible() || size().isEmpty())
		return false;
	m_zoomPicture = QPicture();
	QPainter painter(&m_zoomPicture);
	if (!painter.isActive())
		return false;
	// Record the content on transparent background: when the layout is inside
	// a scroll area the panel background belongs to the viewport.
	render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
	painter.end();
	m_zoomPictureSize = size();
	if (m_zoomCommitTimer == nullptr) {
		m_zoomCommitTimer = new QTimer(this);
		m_zoomCommitTimer->setSingleShot(true);
		m_zoomCommitTimer->setInterval(ZoomVectorCommitMs);
		connect(m_zoomCommitTimer, &QTimer::timeout,
		        this, &WidgetLayout::commitZoomVector);
	}
	// Suppress real child painting while the recording is replayed.
	for (QuteWidget *widget : m_widgets) {
		if (widget != nullptr)
			widget->setUpdatesEnabled(false);
	}
	m_zoomVectorActive = true;
	return true;
}

void WidgetLayout::commitZoomVector()
{
	if (!m_zoomVectorActive)
		return;
	m_zoomVectorActive = false;
	m_zoomCommitTimer->stop();
	for (QuteWidget *widget : m_widgets) {
		if (widget != nullptr)
			widget->setUpdatesEnabled(true);
	}
	m_zoomPicture = QPicture();
	m_zoomPictureSize = QSize();
	// Let deferred settles finish before the next live frame is drawn.
	suppressZoomFrames();
	applyZoom(true);
}

void WidgetLayout::suppressZoomFrames()
{
	m_zoomFramesSuppressed = true;
	setFrozenPlotsHidden(true);
	if (m_zoomFramesTimer == nullptr) {
		m_zoomFramesTimer = new QTimer(this);
		m_zoomFramesTimer->setSingleShot(true);
		m_zoomFramesTimer->setInterval(ZoomVectorCommitMs);
		connect(m_zoomFramesTimer, &QTimer::timeout, this, [this]() {
			m_zoomFramesSuppressed = false;
			setFrozenPlotsHidden(false);
			clearFrozenPlots();
			update();
		});
	}
	m_zoomFramesTimer->start();
}

void WidgetLayout::discardZoomVector()
{
	if (!m_zoomVectorActive)
		return;
	m_zoomVectorActive = false;
	m_zoomCommitTimer->stop();
	for (QuteWidget *widget : m_widgets) {
		if (widget != nullptr)
			widget->setUpdatesEnabled(true);
	}
	m_zoomPicture = QPicture();
	m_zoomPictureSize = QSize();
	if (m_zoomFramesTimer != nullptr)
		m_zoomFramesTimer->stop();
	m_zoomFramesSuppressed = false;
	setFrozenPlotsHidden(false);
	clearFrozenPlots();
}

void WidgetLayout::updateZoomLabel()
{
    const QKeySequence shortcut = m_zoomResetAction != nullptr
            ? m_zoomResetAction->shortcut() : QKeySequence();
    if (m_createOverlay != nullptr) {
        m_createOverlay->setZoomScale(unitScale());
        m_createOverlay->setZoomResetShortcut(shortcut);
    }
    if (zoomResetAct != nullptr) {
        // The context-menu entry advertises the configurable shortcut.
        zoomResetAct->setText(shortcut.isEmpty()
                ? tr("Reset Zoom")
                : tr("Reset Zoom") + u"\t"_s
                  + shortcut.toString(QKeySequence::NativeText));
    }
}

QString WidgetLayout::panelZoomKey() const
{
    if (m_documentFileName.isEmpty()
            || m_documentFileName.startsWith(':'_L1)) {
        return QString();
    }
    return QFileInfo(m_documentFileName).absoluteFilePath();
}

bool WidgetLayout::handleZoomKeyEvent(QObject *watched, QKeyEvent *event)
{
    const QEvent::Type type = event->type();
    if (type != QEvent::ShortcutOverride && type != QEvent::KeyPress)
        return false;
    auto *receiver = qobject_cast<QWidget *>(watched);
    if (receiver == nullptr)
        return false;
    // In the editor the panel shares its window with the editor, so only a
    // focused panel may zoom. A Widget-Only window owns the whole window, so
    // there the keys work wherever the focus is inside it.
    bool active = receiver == this || isAncestorOf(receiver);
    if (!active) {
        if (qobject_cast<WidgetWindow *>(window()) != nullptr)
            active = receiver->window() == window();
    }
    if (!active)
        return false;
    if (qApp->property("csoundRunning").toBool()
            && !qApp->property("zoomWhilePlaying").toBool()) {
        return false;
    }

    // Reset is configurable (Settings/Shortcuts). Handle it here so that a
    // widget-panel assignment is handled here, like the zoom keys below.
    if (m_zoomResetAction != nullptr) {
        const QKeySequence shortcut = m_zoomResetAction->shortcut();
        if (shortcut.count() == 1
                && shortcut.matches(QKeySequence(event->keyCombination()))
                   == QKeySequence::ExactMatch) {
            if (type == QEvent::ShortcutOverride) {
                event->accept();
                return true;
            }
            setPanelZoom(1.0);
            event->accept();
            return true;
        }
    }

    const Qt::KeyboardModifiers mods = event->modifiers()
            & (Qt::ControlModifier | Qt::ShiftModifier
               | Qt::AltModifier | Qt::MetaModifier);
    const bool panelFocused = (receiver == this)
            || (QApplication::focusWidget() == this);
    const bool plainCtrl = (mods & Qt::ControlModifier)
            && !(mods & (Qt::AltModifier | Qt::MetaModifier));
    const bool ctrlAlt = (mods & Qt::ControlModifier)
            && (mods & Qt::AltModifier)
            && !(mods & Qt::MetaModifier);
    if (!(plainCtrl && panelFocused) && !ctrlAlt)
        return false;
    // Prefer the produced character: on layouts where '+' is a shifted digit
    // the virtual key differs, while the text is exactly what the user typed.
    // Ctrl often clears the text, so fall back to key codes when it is empty
    // (or unrelated). Reset is a configurable action, not handled here.
    const QString text = event->text();
    const int key = event->key();
    const bool shift = mods & Qt::ShiftModifier;
    enum ZoomAction { None, ZoomIn, ZoomOut } action = None;
    if (text == "+"_L1)
        action = ZoomIn;
    else if (text == "-"_L1)
        action = ZoomOut;
    else if (key == Qt::Key_Plus || (key == Qt::Key_Equal && shift))
        action = ZoomIn;
    else if (key == Qt::Key_Minus && !shift)
        action = ZoomOut;
    if (action == None)
        return false;

    if (type == QEvent::ShortcutOverride) {
        // Claim the key so the editor's ApplicationShortcut is not ambiguous
        // with the panel zoom; the KeyPress is handled below.
        event->accept();
        return true;
    }

    switch (action) {
    case ZoomIn:  setPanelZoom(m_panelZoom * 1.1); break;
    case ZoomOut: setPanelZoom(m_panelZoom / 1.1); break;
    case None:    break;
    }
    event->accept();
    return true;
}

void WidgetLayout::setValue(QString channelName, double value)
{
    if (channelName == u"_PresetIndex"_s) {
        requestPresetIndex(value);
        return;
    }
    QMutexLocker locker(&widgetsMutex);

    auto it = channelNameToWidgets.find(channelName);
    if (it == channelNameToWidgets.end()) {
        // First time: discover all widgets bound to this channel
        QList<QuteWidget*> matches;
        matches.reserve(m_widgets.size());

        for (auto* w : m_widgets) {
            auto match = (w->getChannelName() == channelName) + (w->getChannel2Name() == channelName)*2;
            if(match > 0) {
                matches.append(w);
                if(!w->isWidgetEnabled())
                    continue;
                if(match & 1)
                    w->setValue(value);
                if(match & 2)
                    w->setValue2(value);
            }
        }

        // Insert once with the full list (fixes the overwrite bug)
        it = channelNameToWidgets.insert(channelName, matches);
    } else {
        for (auto* w : it.value()) {
            if(!w->isWidgetEnabled())
                continue;
            if (w->getChannelName() == channelName) {
                w->setValue(value);
            }
            if (w->getChannel2Name() == channelName) {
                w->setValue2(value);
            }
        }
    }
}


void WidgetLayout::setValue(QString channelName, QString value)
{
    if (channelName == u"_PresetName"_s) {
        requestPresetName(value);
        return;
    }
    widgetsMutex.lock();
    auto widgets = channelNameToWidgets.constFind(channelName);
    if(widgets == channelNameToWidgets.end()) {
        // First time: discover all widgets bound to this channel and cache the
        // full list. The map is normally built by setupChannels(), but that only
        // runs when Csound starts, so this path must also work without it.
        QList<QuteWidget *> matches;
        for (int i = 0; i < m_widgets.size(); i++) {
            auto w = m_widgets[i];
            if (w->getChannelName() == channelName) {
                if (w->isWidgetEnabled())
                    w->setValue(value);
                matches.append(w);
            }
        }
        if (!matches.isEmpty()) {
            channelNameToWidgets.insert(channelName, matches);
        }
    } else {
        for(const auto& w: widgets.value()) {
            if(!w->isWidgetEnabled())
                continue;
            if(w->getChannelName() == channelName) {
                w->setValue(value);
            }
        }
    }
    widgetsMutex.unlock();
}

void WidgetLayout::setValue(int index, double value)
{
    // there are two values for each widget
    widgetsMutex.lock();
    if (index < m_widgets.size() * 2) {
        if (m_widgets[index/2]->isWidgetEnabled())
            m_widgets[index/2]->setValue(value);
    }
    widgetsMutex.unlock();
}

void WidgetLayout::setValue(int index, QString value)
{
    // there are two values for each widget
    widgetsMutex.lock();
    if (index < m_widgets.size() * 2) {
        if (m_widgets[index/2]->isWidgetEnabled())
            m_widgets[index/2]->setValue(value);
    }
    widgetsMutex.unlock();
}

QString WidgetLayout::getStringForChannel(QString channelName, bool *modified)
{
    (void) modified;
    // Called from the Csound performance thread: read the lock-free snapshot
    // instead of the live widget containers.
    ChannelSnapshot *snapshot = m_channelSnapshot.loadAcquire();
    if (snapshot == nullptr) {
        return QString();
    }

    // "<channel>/<property>" addresses a string property; "<menu>/getitem" is
    // the menu's current-item method.
    QString path;
    const int slash = channelName.indexOf('/'_L1);
    if (slash >= 0) {
        path = channelName.mid(slash + 1);
        channelName = channelName.left(slash);
    }

    QuteWidget *widget = nullptr;
    auto widgets = snapshot->channelNameToWidgets.constFind(channelName);
    if (widgets != snapshot->channelNameToWidgets.constEnd()
            && !widgets.value().isEmpty()) {
        widget = widgets.value().constFirst();
    }
    if (widget == nullptr) {
        const int count = qMin(snapshot->activeWidgets, snapshot->widgets.size());
        for (int i = 0; i < count; ++i) {
            QuteWidget *w = snapshot->widgets[i];
            if (w->getChannelName() == channelName
                    || w->getChannel2Name() == channelName
                    || w->getWidgetName() == channelName) {
                widget = w;
                break;
            }
        }
    }
    if (widget == nullptr) {
        return QString();
    }

    if (!path.isEmpty()) {
        if (path.compare("getitem", Qt::CaseInsensitive) == 0
                && widget->getWidgetTypeID() == QuteWidgetType::DROPDOWN) {
            return widget->getStringValue();
        }
        if (path.compare("getselection", Qt::CaseInsensitive) == 0
                && widget->getWidgetTypeID() == QuteWidgetType::WAVEFORM) {
            return static_cast<QuteWaveform *>(widget)->selectionString();
        }
        if (path.compare("selection", Qt::CaseInsensitive) == 0
                && widget->getWidgetTypeID() == QuteWidgetType::WAVEFORM) {
            return static_cast<QuteWaveform *>(widget)->selectionValue();
        }
        const QByteArray key = "CSQT_" + path.toLatin1();
        return widget->property(key.constData()).toString();
    }
    return widget->getStringValue();
}

double WidgetLayout::getValueForChannel(QString channelName, bool *modified, double notfound)
{
    (void) modified;
    // Called from the Csound performance thread: read the lock-free snapshot
    // instead of the live widget containers.
    ChannelSnapshot *snapshot = m_channelSnapshot.loadAcquire();
    if (snapshot == nullptr) {
        return notfound;
    }

    // "<channel|widgetName>/<property>" addresses a numeric property.
    QString path;
    const int slash = channelName.indexOf('/'_L1);
    if (slash >= 0) {
        path = channelName.mid(slash + 1);
        channelName = channelName.left(slash);
    }

    QuteWidget *widget = nullptr;
    bool useValue2 = false;
    auto widgets = snapshot->channelNameToWidgets.constFind(channelName);
    if (widgets != snapshot->channelNameToWidgets.constEnd() && !widgets.value().isEmpty()) {
        widget = widgets.value().constFirst();
        useValue2 = widget->getChannelName() != channelName;
    }
    if (widget == nullptr) {
        // Fallback: scan the snapshot's widget list. This covers the window in
        // which the channel cache has not been rebuilt yet (e.g. right after a
        // reload), and also lets invalue address widgets by their Name.
        const int count = qMin(snapshot->activeWidgets, snapshot->widgets.size());
        for (int i = 0; i < count; i++) {
            QuteWidget *w = snapshot->widgets[i];
            if (w->getChannelName() == channelName) {
                widget = w;
                useValue2 = false;
                break;
            }
            if (w->getChannel2Name() == channelName) {
                widget = w;
                useValue2 = true;
                break;
            }
            if (w->getWidgetName() == channelName) {
                widget = w;
                useValue2 = false;
                break;
            }
        }
    }
    if (widget == nullptr) {
        return notfound;
    }
    if (!path.isEmpty()) {
        const QByteArray key = "CSQT_" + path.toLatin1();
        const QVariant value = widget->property(key.constData());
        if (!value.isValid()) {
            return notfound;
        }
        bool ok = false;
        const double number = value.toDouble(&ok);
        return ok ? number : notfound;
    }
    return useValue2 ? widget->getValue2() : widget->getValue();
}

void WidgetLayout::getMouseValues(QVector<double> *values)
{
    // values must have size of 6 for _MouseX _MouseY _MouseRelX _MouseRelY MouseBut1 and MouseBut2
    if (this->isEnabled()) {
        mouseLock.lockForRead();
        (*values)[0] = getMouseX();
        (*values)[1] = getMouseY();
        (*values)[2] = getMouseRelX();
        (*values)[3] = getMouseRelY();
        (*values)[4] = getMouseBut1();
        (*values)[5] = getMouseBut2();
        mouseLock.unlock();
    }
}

int WidgetLayout::getMouseX()
{
    Q_ASSERT(mouseX >= 0 && mouseX < 4096);
    return mouseX;
}

int WidgetLayout::getMouseY()
{
    Q_ASSERT(mouseY >= 0 && mouseY < 4096);
    return mouseY;
}
int WidgetLayout::getMouseRelX()
{
    if (mouseRelX >= 0 && mouseRelX < 4096)
        return mouseRelX;
    else return 0;
}

int WidgetLayout::getMouseRelY()
{
    if (mouseRelY >= 0 && mouseRelY < 4096)
        return mouseRelY;
    else return 0;
}

int WidgetLayout::getMouseBut1()
{
    return mouseBut1;
}

int WidgetLayout::getMouseBut2()
{
    return mouseBut2;
}

void WidgetLayout::setWidgetProperty(QString widgetid, QString property, QVariant value)
{
    bool changed = false;
    for (int i = 0; i < m_widgets.size(); i++) {
        if ( (m_widgets[i]->getUuid() == widgetid) || (m_widgets[i]->getChannelName() == widgetid) ) {
            m_widgets[i]->setProperty(property.toLocal8Bit(), value);
            m_widgets[i]->applyInternalProperties();
            changed = true;
            
        }
    }
    if(changed) {
        widgetChanged();
    }
}

QVariant WidgetLayout::getWidgetProperty(QString widgetid, QString property)
{
    for (int i = 0; i < m_widgets.size(); i++) {
        if ( (m_widgets[i]->getUuid() == widgetid) || (m_widgets[i]->getChannelName() == widgetid) ) {
            return m_widgets[i]->property(property.toLocal8Bit());
        }
    }
    return QVariant();
}

int WidgetLayout::newXmlWidget(QDomNode mainnode, bool offset, bool newId,
                               bool fromFile)
{
    if (mainnode.isNull()) {
        qDebug() << "WidgetLayout::newXmlWidget null element! Aborting.";
        return -1;
    }
    //auto t0 = std::chrono::high_resolution_clock::now();

    int ret = 0;
    auto element = mainnode.toElement();
    QuteWidget *widget = nullptr;
    QDomNodeList childNodes = mainnode.childNodes();
    QHash<QString, QString> idMap; // old UUID -> new UUID when pasting
    QString type = element.attribute("type");
    bool forceBackground = false;
    bool hasBorderWidth = false;
    ret = element.attribute("version").toInt();
    if (type == "BSBLabel" || type == "BSBDisplay") {

        QuteText *w = new QuteText(this);
        w->setType(type == "BSBLabel" ? "label" : "display");
        QDomElement ebg = element.firstChildElement("bgcolor");
        if (!ebg.isNull()) {
            if (element.attribute("mode")== "background") {
                w->setProperty("CSQT_bgcolormode", true);
            }
            w->setProperty("CSQT_bgcolor", QVariant(getColorFromElement(ebg)));
        }
        widget = static_cast<QuteWidget *>(w);
    }
    else if (type == "BSBTextBrowser") {
        widget = static_cast<QuteWidget *>(new QuteTextBrowser(this));
    }
    else if (type == "BSBTabContainer") {
        widget = static_cast<QuteWidget *>(new QuteTabContainer(this));
    }
    // Widgets report value changes through QuteWidget::newValue(); the signals are
    // connected centrally in registerWidget() so that every creation path (XML
    // loader and programmatic) is wired the same way.
    else if (type == "BSBSpinBox") {
        widget = static_cast<QuteSpinBox *>(new QuteSpinBox(this));
    }
    else if (type == "BSBLineEdit") {
        widget = static_cast<QuteLineEdit *>(new QuteLineEdit(this));
        forceBackground = true;
    }
    else if (type == "BSBCheckBox") {
        widget = static_cast<QuteWidget *>(new QuteCheckBox(this));
    }
    else if (type == "BSBSlider" || type == "BSBHSlider" || type == "BSBVSlider") {
        widget = static_cast<QuteWidget *>(new QuteSlider(this));
    }
    else if (type == "BSBKnob") {
        widget = static_cast<QuteWidget *>(new QuteKnob(this));
    }
    else if (type == "BSBScrollNumber") {
        QuteScrollNumber *w = new QuteScrollNumber(this);
        widget = static_cast<QuteWidget *>(w);
    }
    else if (type == "BSBButton") {
        QuteButton *w = new QuteButton(this);
        widget = static_cast<QuteWidget *>(w);
        connect(widget, SIGNAL(queueEventSignal(QString)),
                this, SLOT(queueEvent(QString)));
        emit registerButton(w);
    }
    else if (type == "BSBDropdown") {
        widget = static_cast<QuteWidget *>(new QuteComboBox(this));
    }
    else if (type == "BSBController") {
        //auto t0 = std::chrono::high_resolution_clock::now();
        auto w = new QuteMeter(this);
        widget = static_cast<QuteWidget *>(w);
    }
    else if (type == "BSBGraph") {
        QuteGraph *w = new QuteGraph(this);
        widget = static_cast<QuteWidget *>(w);
        connect(w, SIGNAL(requestUpdateCurve(Curve*)),
                this, SLOT(processUpdateCurve(Curve*)));
        for (int i = 0; i < curves.size(); i++) {
            w->addCurve(curves[i]);
        }
        graphWidgets.append(w);
        emit requestCsoundUserData(widget);
        emit registerGraph(w);
    }
    else if (type == "BSBScope") {
        QuteScope *w = new QuteScope(this);
        widget = static_cast<QuteWidget *>(w);
        scopeWidgets.append(w);
        emit registerScope(w);
    }
    else if (type == "BSBSpectrogram") {
        auto *w = new QuteSpectrogram(this);
        widget = static_cast<QuteWidget *>(w);
        spectrogramWidgets.append(w);
        emit requestCsoundUserData(widget);
    }
    else if (type == "BSBSpectrograph") {
        auto *w = new QuteSpectrograph(this);
        widget = static_cast<QuteWidget *>(w);
        spectrographWidgets.append(w);
        emit requestCsoundUserData(widget);
    }
    else if (type == "BSBConsole") {
        QuteConsole *w = new QuteConsole(this);
        widget = static_cast<QuteWidget *>(w);
        consoleWidgets.append(w);
    }
    else if (type == "BSBTableDisplay") {
        auto w = new QuteTable(this);
        widget = static_cast<QuteWidget *>(w);
        emit requestCsoundUserData(w);
    }
    else if (type == "BSBWaveform") {
        auto w = new QuteWaveform(this);
        widget = static_cast<QuteWidget *>(w);
        connect(widget, SIGNAL(queueEventSignal(QString)),
                this, SLOT(queueEvent(QString)));
        waveformWidgets.append(w);
        emit requestCsoundUserData(widget);
    }
    else if (type == "BSBVUMeter") {
        widget = static_cast<QuteWidget *>(new QuteVUMeter(this));
    }
    else if (type == "BSBImage") {
        widget = static_cast<QuteWidget *>(new QuteImage(this));
    }
    else {
        qDebug() << type << " not implemented";
    }
    if (widget == nullptr) {
        qDebug() << "WidgetLayout::newXmlWidget ERROR widget has not been created!";
        return -2;
    }
    if(forceBackground) {
        widget->setProperty("CSQT_bgcolormode", true);
        widget->setProperty("CSQT_bgcolor", QColor(240, 240, 240));
    }

    // Sliders and VU meters from files written before the body-size geometry
    // store the ruler space inside their rect. They are converted below, after
    // all their properties are known. The per-widget marker is authoritative;
    // the panel attribute is the default for files written by versions that
    // only had the panel-wide flag.
    bool legacyGeometry = false;
    const QuteWidgetType widgetType = widget->getWidgetTypeID();
    if (widgetType == QuteWidgetType::SLIDER
            || widgetType == QuteWidgetType::VUMETER) {
        const QDomElement bodySizeElement = element.firstChildElement("bodySize");
        bool storedAsBody = false;
        if (!bodySizeElement.isNull()) {
            storedAsBody = bodySizeElement.text() == "true";
        } else if (widgetType == QuteWidgetType::SLIDER && fromFile) {
            storedAsBody = m_sliderBodySize;
        }
        legacyGeometry = !storedAsBody;
    }

    for (int i = 0; i < childNodes.size() ; i++) {
        QDomElement node = childNodes.item(i).toElement();
        QString nodeName = node.nodeName();
        // Transitory ("method-like") properties are runtime-only: a stale copy
        // in the file must not be restored.
        if (widget->isTransitoryProperty(nodeName))
            continue;
        // <background> holds a string ("background"/"nobackground") for text
        // widgets, but a colour for table plots (the plot background).
        const bool tableBackground =
                nodeName == "background"
                && widget->getWidgetTypeID() == QuteWidgetType::TABLEDISPLAY;
        if (nodeName == "color" || nodeName == "bgcolor"
                || nodeName == "bordercolor"
                || nodeName == "cursorcolor"
                || nodeName == "foreground"
                || nodeName == "gridcolor"
                || nodeName == "axiscolor"
                || nodeName == "selectioncolor"
                || nodeName == "backgroundColor"
                || tableBackground) {  // COLOR type
            if (node.attribute("mode") == "background") {
                widget->setProperty("CSQT_bgcolormode", true);
            }
            // Table plots used to store the curve colour as <color>.
            if (nodeName == "color"
                    && widget->getWidgetTypeID() == QuteWidgetType::TABLEDISPLAY) {
                nodeName = "foreground";
            }
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), getColorFromElement(node));
        }
        // Older scroll numbers stored the value step per mouse pixel in
        // <resolution> and had no <step>. Move that into step and start at one
        // step per pixel so existing files keep their drag speed and decimals.
        else if (nodeName == "resolution"
                 && widget->getWidgetTypeID() == QuteWidgetType::SCROLLNUMBER
                 && mainnode.firstChildElement("step").isNull()) {
            const double legacyStep = node.firstChild().nodeValue().toDouble();
            widget->setProperty("CSQT_step", legacyStep);
            widget->setProperty("CSQT_resolution", 1.0);
        }
        // It's necessary to do a type conversion here rather than storing
        // the values as QVariant strings and then converting
        // because the property will be rightly typed, and that can be queried
        else if (nodeName == "value" || nodeName == "resolution"
                 || nodeName == "minimum" || nodeName == "maximum"
                 || nodeName == "pressedValue"
                 || nodeName == "exponent"
                 || nodeName == "step"
                 || nodeName == "zoom"
                 || nodeName == "samplerate"
                 || nodeName == "selectionchangeddur"
                 || nodeName == "beta"
                 || nodeName == "minfreq" || nodeName == "maxfreq"
                 || nodeName == "minamp" || nodeName == "maxamp"
                 || nodeName == "pointopacity" || nodeName == "gausswidth") {  // DOUBLE type
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), node.firstChild().nodeValue().toDouble());
        }
        else if (nodeName == "x") {
            qreal value = node.firstChild().nodeValue().toDouble();
            if (offset)
                value += 20; // offset for pasted widgets, in panel points
            widget->setProperty("CSQT_x", value);
        }
        else if (nodeName == "y") {
            qreal value = node.firstChild().nodeValue().toDouble();
            if (offset)
                value += 20;
            widget->setProperty("CSQT_y", value);
        }
        else if (nodeName == "width" || nodeName == "height"
                 || nodeName == "fontsize"
                 || nodeName == "padding"
                 || nodeName == "borderwidth"
                 || nodeName == "borderradius"
                 || nodeName == "borderWidth"
                 || nodeName == "borderRadius"
                 || nodeName == "border"
                 || nodeName == "baseline"
                 || nodeName == "thumbWidth"
                 || nodeName == "thumbPadding"
                 || nodeName == "thumbRadius"
                 || nodeName == "linewidth"
                 || nodeName == "pointradius"
                 || nodeName == "cursorwidth"
                 || nodeName == "ledsize"
                 || nodeName == "pointsize"
                 || nodeName == "tabHPadding"
                 || nodeName == "tabVPadding"
                 || nodeName == "tabBorderWidth"
                 || nodeName == "prefixBaseline") {  // LOGICAL DIMENSION
            QDomNode n = node.firstChild();
            if (nodeName == "borderWidth" || nodeName == "borderwidth")
                hasBorderWidth = true;
            qreal value = n.nodeValue().toDouble();
            if (!m_panelPoints && nodeName == "fontsize"
                    && (type == "BSBButton" || type == "BSBDropdown")) {
                // These two stored their font size in Qt typographic points.
                value = WidgetUi::legacyPointFontSize(value);
            }
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), value);
        }
        else if (nodeName == "fftsize"
                 || nodeName == "updatefreq"
                 || nodeName == "history"
                 || nodeName == "precision"
                 || nodeName == "pressTime"
                 || nodeName == "selectedIndex"
                 || nodeName == "prefixVSize"
                 || nodeName == "prefixHSize" ) {  // INTEGER, NOT A LENGTH
            QDomNode n = node.firstChild();
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), n.nodeValue().toInt());
        }
        else if (nodeName == "midichan") {
            auto value = node.firstChild().nodeValue().toInt();
            widget->setProperty("CSQT_midichan", value);
            registerWidgetChannel(widget, value);
        }
        else if (nodeName == "midicc") {
            auto value = node.firstChild().nodeValue().toInt();
            widget->setProperty("CSQT_midicc", value);
            registerWidgetController(widget, value);
        }
        else if (nodeName == "randomizable") {
            // Legacy CsoundQt tag; no longer stored or used.
            continue;
        }
        else if (nodeName == "selected"
                 || nodeName == "visible"
                 || nodeName == "enabled"
                 || nodeName == "locked"
                 || nodeName == "flatStyle"
                 || nodeName == "circle"
                 || nodeName == "antialias"
                 || nodeName == "showArrows"
                 || nodeName == "showPrefix"
                 || nodeName == "bold"
                 || nodeName == "usebackground"
                 || nodeName == "showoverlay"
                 || nodeName == "showruler"
                 || nodeName == "userealfreqs"
                 || nodeName == "decimate"
                 || nodeName == "gausspower"
                 || nodeName == "presetinclude"
                 || nodeName == "latched"
                 || nodeName == "instant" ) {  // BOOL type
            QDomNode n = node.firstChild();
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), n.nodeValue() == "true");

        }
        else if (nodeName == "bsbDropdownItemList") {  // MENU ITEM type
            if (node.attribute("mode") == "value") {
                qDebug() << "bsbDropdownItem modes not implemented!";
            }
            else if (node.attribute("mode") == "string") {
                qDebug() << "bsbDropdownItem modes not implemented!";
            }
            QDomElement item = node.firstChildElement("bsbDropdownItem");
            while (!item.isNull()) {
                QDomElement ename = item.firstChildElement("name");
                QDomElement evalue = item.firstChildElement("value");
                QDomElement estringvalue = item.firstChildElement("stringvalue");
                static_cast<QuteComboBox *>(widget)->addItem(ename.firstChild().nodeValue(),
                                                             evalue.firstChild().nodeValue().toDouble(),
                                                             estringvalue.firstChild().nodeValue());
                item = item.nextSiblingElement("bsbDropdownItem");
            }
        }
        else if (nodeName == "uuid")  {  // STRING type
            QDomNode n = node.firstChild();
            QString uuid = n.nodeValue();
            if (newId || uuid.isEmpty()) {
                const QString oldUuid = uuid;
                uuid = QUuid::createUuid().toString();
                idMap.insert(oldUuid, uuid);
                m_uuidRemap.insert(oldUuid, uuid);
            }
            while (!uuidFree(uuid)) {
                uuid = QUuid::createUuid().toString();
            }
            widget->setProperty("CSQT_uuid", uuid);
        }
        else if (nodeName == "bodySize") {
            // Geometry-format marker, handled before applying the properties.
            continue;
        }
        else if (nodeName == "tabs" && widget->getWidgetTypeID() == QuteWidgetType::TABCONTAINER) {
            QStringList labels;
            QDomElement tab = node.firstChildElement(u"tab"_s);
            while (!tab.isNull()) {
                labels << tab.firstChild().nodeValue();
                tab = tab.nextSiblingElement(u"tab"_s);
            }
            widget->setProperty("CSQT_tabs", labels);
            continue;
        }
        else if (nodeName == "assign" && widget->getWidgetTypeID() == QuteWidgetType::TABCONTAINER) {
            QString uuid = node.attribute(u"uuid"_s);
            if (newId && m_uuidRemap.contains(uuid))
                uuid = m_uuidRemap.value(uuid);
            static_cast<QuteTabContainer *>(widget)->setAssignment(
                        uuid, node.attribute(u"tab"_s).toInt());
            continue;
        }
        else if (nodeName == "widgetName")  {  // STRING type (unique within file, can be empty)
            QDomNode n = node.firstChild();
            QString widgetName = n.nodeValue().trimmed();
            if (!widgetNameFree(widgetName, widget)) {
                qDebug() << "WidgetLayout::newXmlWidget duplicate widget name" << widgetName << "- clearing it.";
                widgetName = "";
            }
            widget->setProperty("CSQT_widgetName", widgetName);
        }
        else {  // STRING type (all the rest)
            QDomNode n = node.firstChild();
            nodeName.prepend("CSQT_");
            widget->setProperty(nodeName.toLocal8Bit(), n.nodeValue());
        }
    }

    // Older controller files used a boolean <border> property or a
    // <bordermode>border|noborder</bordermode> tag. Current files use
    // <borderWidth>, where 0 means no border. Convert the old forms so old
    // panels do not suddenly grow a border.
    if (widget->getWidgetTypeID() == QuteWidgetType::CONTROLLER) {
        const QVariant oldBorder = widget->property("CSQT_border");
        if (oldBorder.isValid()) {
            widget->setProperty("CSQT_borderWidth", oldBorder.toBool() ? 1 : 0.0);
        } else {
            const QString oldMode = widget->property("CSQT_bordermode")
                    .toString().trimmed().toLower();
            if (oldMode == "noborder")
                widget->setProperty("CSQT_borderWidth", 0);
            else if (oldMode == "border" && !hasBorderWidth)
                widget->setProperty("CSQT_borderWidth", 1);
        }
    }

    // A widget font that is neither bundled nor a known equivalent will be
    // replaced by a bundled one (see QuteWidget::applyInternalProperties()).
    // Remember it so the user can be told when the file has finished loading.
    if (widget->property("CSQT_font").isValid()) {
        const QString requested = widget->property("CSQT_font").toString().trimmed();
        if (!requested.isEmpty() && !BundledFonts::isKnownEquivalent(requested)) {
            m_unknownWidgetFonts.insert(requested, BundledFonts::resolveFamily(requested));
        }
    }

    if (legacyGeometry) {
        // The conversion reproduces the old ruler layout, so the widget must
        // know its range and ruler mode first. Replace the old whole-widget
        // rect with the body that was visible in it, so the upgrade does not
        // move or resize the widget.
        widget->applyInternalProperties();
        if (auto *slider = qobject_cast<QuteSlider *>(widget)) {
            slider->upgradeLegacyGeometry();
        } else if (auto *meter = qobject_cast<QuteVUMeter *>(widget)) {
            meter->upgradeLegacyGeometry();
        }
        m_geometryFormatUpgraded = true;
    }

    widget->applyInternalProperties();
    registerWidget(widget);

    // auto t1 = std::chrono::high_resolution_clock::now();
    // auto diff = std::chrono::duration<double, std::milli>(t1-t0).count();
    // QDEBUG << "newXmlWidget type" << type << "took " << diff << "ms";

    return ret;
}

bool WidgetLayout::enqueueOutputValue(const char *channelName, double value,
                                      bool outvalue)
{
	OutputValueUpdate update;
	strncpy(update.channelName, channelName, sizeof(update.channelName) - 1);
	update.channelName[sizeof(update.channelName) - 1] = '\0';
	update.value = value;
	update.outvalue = outvalue;
	return m_outputValueQueue.push(update);
}

bool WidgetLayout::enqueueOutputString(const char *channelName, const char *value)
{
	OutputStringUpdate update;
	strncpy(update.channelName, channelName, sizeof(update.channelName) - 1);
	update.channelName[sizeof(update.channelName) - 1] = '\0';
	strncpy(update.value, value, sizeof(update.value) - 1);
	update.value[sizeof(update.value) - 1] = '\0';
	return m_outputStringQueue.push(update);
}

void WidgetLayout::processCsoundUpdates()
{
	// Caller #1 of newValue(): runs on the GUI thread, invoked from updateData()
	// (the GUI update timer). This is where outvalue updates queued by the Csound
	// performance thread via enqueueOutputValue()/enqueueOutputString() are applied.
	OutputValueUpdate valueUpdate;
	while (m_outputValueQueue.pop(valueUpdate)) {
		const QString channel = QString::fromLocal8Bit(valueUpdate.channelName);
		if (valueUpdate.outvalue) {
			newValue(QPair<QString, double>(channel, valueUpdate.value));
		} else {
			// chnset polling: a plain widget value, without the property-path
			// handling and chnget feedback of newValue().
			setValue(channel, valueUpdate.value);
		}
	}
	OutputStringUpdate stringUpdate;
	while (m_outputStringQueue.pop(stringUpdate)) {
		newValue(QPair<QString, QString>(QString::fromLocal8Bit(stringUpdate.channelName),
		                                 QString::fromLocal8Bit(stringUpdate.value)));
	}
}

bool WidgetLayout::widgetNameFree(const QString &name, QuteWidget *exclude)
{
    if (name.isEmpty()) {
        return true;
    }
    widgetsMutex.lock();
    auto it = m_widgetNameToWidget.constFind(name);
    bool isFree = (it == m_widgetNameToWidget.constEnd()) || (it.value() == exclude);
    widgetsMutex.unlock();
    return isFree;
}

bool WidgetLayout::renameWidget(QuteWidget *widget, const QString &newName)
{
    if (widget == nullptr) {
        return false;
    }
    widgetsMutex.lock();
    auto it = m_widgetNameToWidget.constFind(newName);
    if (!newName.isEmpty() && it != m_widgetNameToWidget.constEnd() && it.value() != widget) {
        widgetsMutex.unlock();
        return false; // Name taken by another widget
    }
    QString oldName = widget->getWidgetName();
    if (!oldName.isEmpty() && m_widgetNameToWidget.value(oldName) == widget) {
        m_widgetNameToWidget.remove(oldName);
    }
    if (!newName.isEmpty()) {
        m_widgetNameToWidget.insert(newName, widget);
    }
    widgetsMutex.unlock();
    widget->setProperty("CSQT_widgetName", newName);
    widget->setWidgetName(newName);
    return true;
}

bool WidgetLayout::uuidFree(QString uuid)
{
    bool isFree = true; // TODO need to check against uuid for widget panels and widget groups
    widgetsMutex.lock();
    for (int i = 0; i < m_widgets.size(); i++) {
        if (m_widgets[i]->getUuid() == uuid) {
            isFree = false;
            break;
        }
    }
    widgetsMutex.unlock();
    return isFree;
}

void WidgetLayout::registerWidget(QuteWidget * widget)
{
    if (!m_loadingWidgets && !m_hasPanel)
        ensurePanelInitialized();
    widgetsMutex.lock();
    connect(widget, SIGNAL(widgetChanged(QuteWidget *)),
            this, SLOT(widgetChanged(QuteWidget *)));
    connect(widget, SIGNAL(widgetPropertyChanged(QuteWidget *, QString)),
            this, SLOT(widgetPropertyApplied(QuteWidget *, QString)));
    connect(widget, SIGNAL(deleteThisWidget(QuteWidget *)),
            this, SLOT(deleteWidget(QuteWidget *)));
    connect(widget, &QuteWidget::propertiesAccepted, this,
            [this, widget]() {
                configurePresetIndexWidget(widget, true);
                markHistory();
            });
    connect(widget, SIGNAL(showMidiLearn(QuteWidget *)),
            this, SIGNAL(showMidiLearn(QuteWidget *)));
    // Forward user facing messages from widgets to the Csound console
    connect(widget, SIGNAL(logMessage(QString,int)),
            this, SIGNAL(logMessage(QString,int)) );
    // Widgets report value changes (from GUI interaction) through these signals,
    // and newValue() distributes the value to every widget sharing the channel.
    // Connected here so all creation paths are wired identically and widget
    // synchronization works even when Csound is not running.
    connect(widget, SIGNAL(newValue(QPair<QString,double>)),
            this, SLOT(newValue(QPair<QString,double>)));
    connect(widget, SIGNAL(newValue(QPair<QString,QString>)),
            this, SLOT(newValue(QPair<QString,QString>)));
    if (widget->getWidgetTypeID() == QuteWidgetType::TABCONTAINER) {
        connect(widget, SIGNAL(tabChanged(int)),
                this, SLOT(tabContainerChanged()));
    }
    widget->setDefaultValue(widget->getValue());
    m_widgets.append(widget);
    installHoverFilter(this, widget);
    channelNameToWidgets.clear();
    if (!widget->getWidgetName().isEmpty()) {
        m_widgetNameToWidget.insert(widget->getWidgetName(), widget);
    }
    //  qDebug() << "WidgetLayout::registerWidget " << m_widgets.size() << widget;
    if (m_editMode) {
        createEditFrame(widget);
        editWidgets.last()->select();
    }
    setWidgetToolTip(widget, m_tooltips);
    m_activeWidgets++;
    if (!m_loadingWidgets) {
        publishChannelSnapshotLocked();
    }
    widgetsMutex.unlock();
    configurePresetIndexWidget(widget, true);
    widget->setDefaultValue(widget->getValue());
    adjustLayoutSize();
    setWidgetMouseTransparency(widget, m_editMode);
    // Respect the stored visible flag. XML loading applies CSQT_visible in
    // applyInternalProperties(), and a plain show() would undo it. In edit
    // mode the frame represents a hidden widget, so keep the widget hidden.
    widget->setVisible(widget->property("CSQT_visible").toBool());
    if (!m_loadingWidgets && m_namePeekOverlay != nullptr
            && m_namePeekOverlay->isVisible()) {
        updateNameOverlay(true);
    }
}

void WidgetLayout::publishChannelSnapshotLocked()
{
    // widgetsMutex must be held (callers inside the layout guarantee this).
    auto *snapshot = new ChannelSnapshot;
    snapshot->channelNameToWidgets = channelNameToWidgets;
    snapshot->widgets = m_widgets;
    snapshot->activeWidgets = m_activeWidgets;
    ChannelSnapshot *old = m_channelSnapshot.fetchAndStoreRelease(snapshot);
    if (old != nullptr) {
        // An in-flight realtime read may still be using it; keep it until
        // pruneRetiredWidgets() runs.
        m_retiredSnapshots.append(old);
    }
}

void WidgetLayout::publishChannelSnapshot()
{
    QMutexLocker locker(&widgetsMutex);
    publishChannelSnapshotLocked();
}

void WidgetLayout::retireWidgetLocked(QuteWidget *widget)
{
    // Do not delete the widget: the Csound performance thread may still hold a
    // pointer to it through a published snapshot. Hide it and detach it from
    // the controller registry; it is freed by pruneRetiredWidgets().
    widget->blockSignals(true);
    widget->hide();
    unregisterWidgetController(widget);
    m_retiredWidgets.append(widget);
}

void WidgetLayout::retireFrameLocked(FrameWidget *frame)
{
    frame->blockSignals(true);
    frame->hide();
    m_retiredFrames.append(frame);
}

void WidgetLayout::pruneRetiredWidgets()
{
    // Only safe when no performance is running: the Csound performance thread
    // must not be reading retired widgets or snapshots. Called when the engine
    // stops (engineStopped()) and on destruction.
    QList<ChannelSnapshot *> snapshots;
    QList<QuteWidget *> widgets;
    QList<FrameWidget *> frames;
    widgetsMutex.lock();
    snapshots.swap(m_retiredSnapshots);
    widgets.swap(m_retiredWidgets);
    frames.swap(m_retiredFrames);
    widgetsMutex.unlock();
    qDeleteAll(snapshots);
    qDeleteAll(widgets);
    qDeleteAll(frames);
}

QHash<QString, WidgetLayout::RuntimeState> WidgetLayout::captureRuntimeState()
{
    QHash<QString, RuntimeState> state;
    widgetsMutex.lock();
    auto capture = [&state](QuteWidget *w) {
        RuntimeState s;
        s.value = w->getValue();
        s.value2 = w->getValue2();
        s.stringValue = w->getStringValue();
        state.insert(w->getUuid(), s);
    };
    // Retired first, live last: if a uuid is present in both (it normally is
    // not), the live widget wins.
    for (QuteWidget *w : m_retiredWidgets) {
        capture(w);
    }
    for (QuteWidget *w : m_widgets) {
        capture(w);
    }
    widgetsMutex.unlock();
    return state;
}

void WidgetLayout::restoreRuntimeState(const QHash<QString, RuntimeState> &state)
{
    if (state.isEmpty()) {
        return;
    }
    widgetsMutex.lock();
    for (QuteWidget *w : m_widgets) {
        auto it = state.constFind(w->getUuid());
        if (it == state.constEnd()) {
            continue;
        }
        const RuntimeState &s = it.value();
        const QuteWidgetType type = w->getWidgetTypeID();
        if (type == QuteWidgetType::LABEL || type == QuteWidgetType::IMAGE) {
            // Static content; it is not runtime state.
            continue;
        }
        if (type == QuteWidgetType::DISPLAY || type == QuteWidgetType::TABLEDISPLAY) {
            // Text-based display: restore the text. Setting the numeric value
            // would reformat the text (e.g. to "0.000").
            if (!s.stringValue.isEmpty()) {
                w->setValue(s.stringValue);
            }
            continue;
        }
        if (!s.stringValue.isEmpty()) {
            w->setValue(s.stringValue);
        }
        w->setValue(s.value);
        w->setValue2(s.value2);
    }
    widgetsMutex.unlock();
}

QString WidgetLayout::getMidiControllerInstrument()
{
	// returns full Csound instrument to pass CC values to channels
	// and/or start events (if eventButton)
	if (registeredControllers.isEmpty()) {
		qDebug() << "There are no registered controllers!";
	}

	QString instrLines ;
	for (int i = 0; i < registeredControllers.size(); i++) {
		if (registeredControllers[i].cc >= 0 && registeredControllers[i].chan>0) {
			QuteWidget * widget = registeredControllers[i].widget;

			// bool isEventButton = (widget->getWidgetType()=="BSBButton"  && widget->property("CSQT_type").toString() == "event" ); // type "event"
			bool isEventButton = (widget->getWidgetTypeID() == QuteWidgetType::BUTTON  && widget->property("CSQT_type").toString() == "event" ); // type "event"
			if ( isEventButton) {
				QString eventLine = widget->property("CSQT_eventLine").toString();

				// find out if event has negative p3
                QStringList lineElements = eventLine.split(QRegularExpression(uR"(\s)"_s),SKIP_EMPTY_PARTS);
				if (lineElements.size() > 0 && lineElements[0] == "i") {
					// Remove first element if it is "i"
					lineElements.removeAt(0);
				}
				else if (lineElements.size() > 0 && lineElements[0][0] == 'i') {
					lineElements[0] = lineElements[0].mid(1); // Remove "i" character
				}

				QString instrNo = lineElements[0].startsWith("\"") ?
							QString("nstrnum(%1)").arg(lineElements[0]) : lineElements[0];

				bool negative_p3;
				if (lineElements.size() > 2 && lineElements[2].toDouble() < 0 ) {
					negative_p3 = true;
				} else {
					negative_p3 = false;
				}

				if (!negative_p3) {
					instrLines += QString(R"(
	if (trigger:k(ctrl7:k(%1,%2,0,1),0.9, 0) == 1) then
		scoreline {{ %3 }}, 1 ; start
	endif)")
							.arg(registeredControllers[i].chan)
							.arg(registeredControllers[i].cc)
							.arg(eventLine) + "\n";
				} else {
					if (widget->property("CSQT_latch").toBool()) {
						// toggle button -  turn off on second press
						instrLines += QString(R"(
	if (trigger:k(ctrl7:k(%1,%2,0,1),0.9, 0)==1) then
		if (active:k(%3)>0) then
			turnoff2 %3, 4, 1 ; stop
		else
			scoreline {{ %4 }}, 1 ; start
		endif
	endif)")
							.arg(registeredControllers[i].chan)
							.arg(registeredControllers[i].cc)
							.arg(lineElements[0]) // lineElements[0] holds p1 (instrument name/number)
							.arg( eventLine )	+ "\n";
					} else { // pushbutton - turn off when released
						instrLines +=
								QString(R"(
	if (trigger:k(ctrl7:k(%1,%2,0,1),0.9, 0) == 1) then
		scoreline {{ %4 }}, 1 ; start
	endif

	if (trigger:k(ctrl7:k(%1,%2,0,1),0.1, 1) == 1) then
		turnoff2 %3, 4, 1 ; stop
	endif)")
								.arg(registeredControllers[i].chan)
								.arg(registeredControllers[i].cc)
								.arg( instrNo )
								.arg( eventLine ) + "\n";
					}
				}
			} else {
				if (widget->getWidgetTypeID()==QuteWidgetType::BUTTON &&
						widget->property("CSQT_type").toString().contains("value")) {
					instrLines += QString ("\tchnset ctrl7:k(%1, %2, 0, %3), \"%4\"\n")
							.arg(registeredControllers[i].chan)
							.arg(registeredControllers[i].cc)
							.arg( widget->property("CSQT_pressedValue").toDouble() )
							.arg(widget->getChannelName() );
				} else {
				instrLines += QString ("\tchnset ctrl7:k(%1, %2, %3, %4), \"%5\"\n")
				        .arg(registeredControllers[i].chan)
				        .arg(registeredControllers[i].cc)
				        .arg( widget->property("CSQT_minimum").toDouble() )
				        .arg( widget->property("CSQT_maximum").toDouble() )
				        .arg(widget->getChannelName() );
				}
			}
		}
	}

	QString instrString = instrLines.isEmpty() ? "" :
			"alwayson \"MidiControl\"\ninstr MidiControl\n" + instrLines + "endin\n";
	return instrString;
}

void WidgetLayout::appendMessage(QString message)
{
    appendMessage(message, (int) MessageRole::Auto);
}

void WidgetLayout::appendMessage(QString message, int role)
{

    for (int i=0; i < consoleWidgets.size(); i++) {
        if (!consoleWidgets[i]->isWidgetEnabled())
            continue;
        consoleWidgets[i]->appendMessage(message, role);
        consoleWidgets[i]->scrollToEnd();
    }
}


void WidgetLayout::flush()
{
    // Called when running Csound to flush queues. setupChannels() seeds both
    // numeric and string widget channels from the current widget values, so
    // stale queued updates must not be replayed before the performance starts.
    // In particular, a startup preset queues a string display value; pushing it
    // first would create a string channel for a display that the orchestra
    // writes numerically (e.g. chnset kpeak, "peakdisplay").
    newValues.clear();
    QMutexLocker locker(&stringValueMutex);
    newStringValues.clear();
}

void WidgetLayout::engineStopped()
{
    m_performanceRunning = false;
    flushGraphBuffer();
    // No performance is running now, so retired widgets and snapshots can be
    // freed safely (the realtime input callbacks are no longer invoked).
    pruneRetiredWidgets();
}

void WidgetLayout::showWidgetTooltips(WidgetTooltipMode mode)
{
    m_tooltips = mode;
    widgetsMutex.lock();
    for (int i=0; i < m_widgets.size(); i++) {
        setWidgetToolTip(m_widgets[i], mode);
    }
    widgetsMutex.unlock();
}

void WidgetLayout::setWidgetNameOverlayVisible(bool show)
{
    if (m_showWidgetNameOverlay == show)
        return;
    m_showWidgetNameOverlay = show;
    updateNameOverlay(true);
    // The overlay shows the widget name and channel, so the tooltip must be
    // rebuilt to drop that information while the overlay is enabled.
    showWidgetTooltips(m_tooltips);
}

void WidgetLayout::setWidgetKeyboardShortcutsOverlayVisible(bool show)
{
    if (m_showKeyboardShortcutsOverlay == show)
        return;
    m_showKeyboardShortcutsOverlay = show;
    updateNameOverlay(true);
}

void WidgetLayout::setNamePeekModifiers(Qt::KeyboardModifiers modifiers)
{
    if (m_peekKeyWatcher == nullptr)
        return;
    m_peekKeyWatcher->setRequiredModifiers(modifiers);
    if (modifiers == Qt::NoModifier)
        setPeekNameOverlayVisible(false);
}

void WidgetLayout::updateNameOverlay(bool rebuild)
{
    const bool wanted = (m_showWidgetNameOverlay && m_editMode)
            || m_peekNameOverlay || m_showKeyboardShortcutsOverlay;
    if (!wanted) {
        if (m_namePeekOverlay != nullptr)
            m_namePeekOverlay->hide();
        return;
    }
    if (m_namePeekOverlay == nullptr)
        m_namePeekOverlay = new NamePeekOverlay(this);
    auto *overlay = static_cast<NamePeekOverlay *>(m_namePeekOverlay);
    if (rebuild) {
        // While editing, a widget that is authored-invisible still has an edit
        // frame (so it can be selected and shown again); its badge must be
        // drawn too. A widget hidden by an inactive tab must not be.
        const bool persistent = m_editMode
                && (m_showWidgetNameOverlay || m_showKeyboardShortcutsOverlay);
        const bool shortcutsOnly = m_showKeyboardShortcutsOverlay;
        QList<QuteWidget *> visibleWidgets;
        widgetsMutex.lock();
        for (QuteWidget *widget : m_widgets) {
            if (widget == nullptr)
                continue;
            if (!(persistent ? widget->editFrameVisible() : widget->isVisible()))
                continue;
            if (shortcutsOnly
                    && widget->property("CSQT_keyboardShortcut").toString().isEmpty()) {
                continue;
            }
            visibleWidgets.append(widget);
        }
        widgetsMutex.unlock();
        overlay->rebuild(visibleWidgets, shortcutsOnly);
    }
    overlay->setGeometry(rect());
    overlay->raise();
    overlay->show();
}

void WidgetLayout::updateNameOverlayWidget(QuteWidget *widget)
{
    if (m_namePeekOverlay == nullptr || !m_namePeekOverlay->isVisible()
            || widget == nullptr) {
        return;
    }
    static_cast<NamePeekOverlay *>(m_namePeekOverlay)->updateWidget(widget);
    m_namePeekOverlay->raise();
}

void WidgetLayout::raiseNameOverlay()
{
    if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible())
        m_namePeekOverlay->raise();
}

void WidgetLayout::raiseSelectedFrames()
{
    for (FrameWidget *frame : editWidgets) {
        if (frame != nullptr)
            frame->raise();
    }
    for (FrameWidget *frame : editWidgets) {
        if (frame != nullptr && frame->isSelected())
            frame->raise();
    }
    raiseNameOverlay();
}

void WidgetLayout::setContextShortcutSource(QAction *contextAction,
                                            QAction *shortcutAction)
{
    if (contextAction == nullptr)
        return;
    if (shortcutAction == nullptr)
        m_contextShortcutSources.remove(contextAction);
    else
        m_contextShortcutSources.insert(contextAction, shortcutAction);
}

QAction *WidgetLayout::contextShortcutSource(QAction *contextAction) const
{
    const auto it = m_contextShortcutSources.constFind(contextAction);
    return it == m_contextShortcutSources.constEnd() ? nullptr : it.value().data();
}

void WidgetLayout::updateEditSelectionActions()
{
    const int selected = getSelectedWidgets().size();
    const bool centerEnabled = m_editMode && selected > 1;
    const bool distributeEnabled = m_editMode && selected > 2;
    if (alignCenterHorizontalAct != nullptr)
        alignCenterHorizontalAct->setEnabled(centerEnabled);
    if (alignCenterVerticalAct != nullptr)
        alignCenterVerticalAct->setEnabled(centerEnabled);
    if (distributeHorizontalAct != nullptr)
        distributeHorizontalAct->setEnabled(distributeEnabled);
    if (distributeVerticalAct != nullptr)
        distributeVerticalAct->setEnabled(distributeEnabled);
}

void WidgetLayout::setPeekNameOverlayVisible(bool visible)
{
    if (visible && window() != QApplication::activeWindow())
        visible = false;
    if (m_peekNameOverlay == visible)
        return;
    m_peekNameOverlay = visible;
    updateNameOverlay(true);
}

void WidgetLayout::setWidgetToolTip(QuteWidget *widget, WidgetTooltipMode mode)
{
    // This function must be protected/locked by the caller
    const QString description = widget->getDescription();
    FrameWidget *frame = getEditWidget(widget);

    // Labels and images are pure decoration: never show a tooltip for them.
    const QuteWidgetType type = widget->getWidgetTypeID();
    if (type == QuteWidgetType::LABEL || type == QuteWidgetType::IMAGE) {
        widget->setToolTip(QString());
        if (frame != nullptr)
            frame->setToolTip(QString());
        return;
    }

    // A display without a description is an overlay (click-through), so it
    // must not show a tooltip either.
    if (type == QuteWidgetType::DISPLAY && description.trimmed().isEmpty()) {
        widget->setToolTip(QString());
        if (frame != nullptr)
            frame->setToolTip(QString());
        return;
    }

    if (mode == WidgetTooltipMode::Disabled) {
        widget->setToolTip(QString());
        if (frame != nullptr)
            frame->setToolTip(QString());
        return;
    }

    // With the name/channel overlay enabled those names are already visible
    // on the widget; only a description adds anything to the tooltip then.
    if (mode == WidgetTooltipMode::Description || m_showWidgetNameOverlay) {
        widget->setToolTip(description);
        if (frame != nullptr)
            frame->setToolTip(description);
        return;
    }

    QStringList lines;
    if (!description.isEmpty()) {
        lines << description;
        lines << u" "_s;
    }

    const QString widgetName = widget->getWidgetName();
    if (!widgetName.isEmpty())
        lines << tr("Name: ") + widgetName;

    // Labels and images are static and have no channel, so there is nothing to show.
    if (widget->getWidgetTypeID() != QuteWidgetType::LABEL
            && widget->getWidgetTypeID() != QuteWidgetType::IMAGE) {
        const QString channelName = widget->getChannelName();
        const QString channel2Name = widget->getChannel2Name();
        if (!channelName.isEmpty() && channel2Name.isEmpty()) {
            lines << tr("Channel: ") + channelName;
        } else if (!channel2Name.isEmpty()) {
            lines << tr("ChannelH: ") + channelName + ", "
                     + tr("ChannelV: ") + channel2Name;
        }
    }

    const int midichan = widget->property("CSQT_midichan").toInt();
    if (midichan > 0) {
        const int midicc = widget->property("CSQT_midicc").toInt();
        lines << QString(tr("MIDI chan: %1 CC: %2")).arg(midichan).arg(midicc);
    }

    const QString tooltip = lines.join(u'\n');
    widget->setToolTip(tooltip);
    if (frame != nullptr)
        frame->setToolTip(tooltip);
}

void WidgetLayout::setDocumentFileName(const QString &fileName)
{
    m_documentFileName = fileName;
    updateWindowTitle();
    const QString key = panelZoomKey();
    if (key.isEmpty())
        return;
    const auto stored = sessionPanelZooms().constFind(key);
    if (stored != sessionPanelZooms().constEnd()) {
        if (!qFuzzyCompare(stored.value(), m_panelZoom)) {
            discardZoomVector();
            m_panelZoom = stored.value();
            applyZoom();
        }
    } else if (m_panelXmlLoaded) {
        // Rename/save-as after loading: keep the current magnification.
        rememberPanelZoom();
    }
    // On first sight the XML has not been read yet; remember the zoom after
    // loadXmlWidgets(), so the saved panel zoom can be the startup value.
}

void WidgetLayout::rememberPanelZoom()
{
    const QString key = panelZoomKey();
    if (!key.isEmpty())
        sessionPanelZooms().insert(key, m_panelZoom);
}

QString WidgetLayout::normalizeInstrumentIdentifier(const QString &identifier)
{
    QString id = identifier.trimmed();
    if (id.size() >= 2) {
        const QChar quote = id.at(0);
        if ((quote == '"' || quote == '\'') && id.at(id.size() - 1) == quote)
            id = id.mid(1, id.size() - 2).trimmed();
    }
    bool numeric = false;
    const double number = id.toDouble(&numeric);
    if (numeric && qIsFinite(number))
        return QString::number(number, 'g', 15);
    return id;
}

void WidgetLayout::setInstrumentIdentifiers(const QStringList &identifiers)
{
    QStringList list;
    list.reserve(identifiers.size());
    for (const QString &identifier : identifiers) {
        const QString id = normalizeInstrumentIdentifier(identifier);
        if (!id.isEmpty() && !list.contains(id))
            list.append(id);
    }
    list.sort(Qt::CaseInsensitive);
    m_instrumentIdentifiers = list;
}

bool WidgetLayout::hasInstrument(const QString &identifier) const
{
    const QString id = normalizeInstrumentIdentifier(identifier);
    return !id.isEmpty() && m_instrumentIdentifiers.contains(id);
}

void WidgetLayout::updateWindowTitle()
{
    // The window title identifies the document's widget window, independent of
    // any <label> stored in the file (that label is preserved for saving).
    const QFileInfo info(m_documentFileName);
    QString base = info.completeBaseName();
    if (base.isEmpty())
        base = info.fileName();
    if (base.isEmpty())
        base = tr("Untitled");
    setWindowTitle(tr("%1 - widgets").arg(base));
}

void WidgetLayout::setContained(bool contained)
{
    if (m_contained == contained) {
        return;
    }
//    qDebug() << "WidgetLayout::setContained " << contained;
    commitZoomVector();
    m_contained = contained;
    bool bg = this->property("CSQT_bg").toBool();
    QColor bgColor = this->property("CSQT_bgcolor").value<QColor>();
    setBackground(bg, bgColor);
    if (m_contained) {
        this->setAutoFillBackground(false);
        //    qDebug() << "WidgetLayout::setContained" << this->selectionFrame;
        this->selectionFrame->setParent(this->parentWidget());
    }
    else {
        this->selectionFrame->setParent(this); // To Avoid having it destroyed by parent
    }
    if (m_createOverlay != nullptr) {
        if (m_editMode)
            updateCreateOverlayVisibility();
        else
            m_createOverlay->hide();
    }
}

void WidgetLayout::setEditorAvailable(bool available)
{
    m_editorAvailable = available;
}

void WidgetLayout::setNewWidgetMenuAllowed(bool allowed)
{
    m_newWidgetMenuAllowed = allowed;
}

void WidgetLayout::setCurrentPosition(QPoint pos)
{
    currentPosition = pos;
}

void WidgetLayout::setWidgetsLocked(bool lock)
{
    widgetsMutex.lock();
    for (int i=0; i < m_widgets.size(); i++) {
        m_widgets[i]->setLocked(lock);
    }
    widgetsMutex.unlock();
}

void WidgetLayout::setToggleLockedAction(QAction *action)
{
    toggleLockedAct = action;
    if (toggleLockedAct != nullptr) {
        toggleLockedAct->setEnabled(m_editMode && !getSelectedWidgets().isEmpty());
    }
}

void WidgetLayout::setEditModeAction(QAction *action)
{
    m_editModeAction = action;
}

void WidgetLayout::setDockWidgetsAction(QAction *action)
{
    m_dockWidgetsAction = action;
}

void WidgetLayout::setWidgetNameOverlayAction(QAction *action)
{
    if (m_widgetNameOverlayAction == action)
        return;
    m_widgetNameOverlayAction = action;
    if (m_createOverlay != nullptr)
        m_createOverlay->setToggleAction(action);
}

void WidgetLayout::setZoomResetAction(QAction *action)
{
    if (m_zoomResetAction == action)
        return;
    if (m_zoomResetAction != nullptr)
        disconnect(m_zoomResetAction, nullptr, this, nullptr);
    m_zoomResetAction = action;
    if (action != nullptr) {
        // The shortcut is editable in Settings/Shortcuts; keep the toolbar
        // tooltip and the context-menu entry in sync.
        connect(action, &QAction::changed, this, [this]() {
            updateZoomLabel();
        });
    }
    updateZoomLabel();
}

void WidgetLayout::appendCurve(WINDAT *windat)
{
    // Called from the Csound callback, creates a curve and queues it for processing
    // Csound itself deletes the WINDAT structures, that's why we retain a copy of
    // the data for when Csound stops
    // It would be nice if Csound used a single windat for every f-table, but it reuses them...
    //  for (int i = 0; i < curves.size(); i++) {
    //    // Check if windat is already handled by one of the existing curves
    //    if (windat == curves[i]->getOriginal()) {
    //      return;
    //    }
    //  }
    for (int i = 0; i < curves.size(); i++) {
        // Check if caption is already present to replace curve rather than create a new one.
        if (curves[i]->get_caption() == windat->caption) {
            windat->windid = (uintptr_t) curves[i];
            return;
        }
    }
    if (curves.size() > CSQT_CURVE_BUFFER_MAX) {
        qDebug() << "WidgetLayout::appendCurve curve size exceeded. Curve discarded!";
        return;
    }
    windat->caption[CAPSIZE - 1] = 0; // Just in case...
    Polarity polarity;
    switch (windat->polarity) {
    case NEGPOL:
        polarity = POLARITY_NEGPOL;
        break;
    case POSPOL:
        polarity = POLARITY_POSPOL;
        break;
    case BIPOL:
        polarity = POLARITY_BIPOL;
        break;
    default:
        polarity = POLARITY_NOPOL;
    }
    int indexInBuffer = -1;
    //This is not working... makes fft graphs ge ignored...
    //  for (int i = 0; i < newCurveBuffer.size(); i++) {
    //    if (strcmp(newCurveBuffer[i]->getOriginal()->caption,windat->caption) && strlen(newCurveBuffer[i]->getOriginal()->caption) > 0) {
    //      indexInBuffer = i;
    //      break;
    //    }
    //  }
    if (indexInBuffer < 0) {
        auto curve = new Curve(windat->fdata,
                               (size_t)windat->npts,
                               windat->caption,
                               polarity,
                               windat->max,
                               windat->min,
                               windat->absmax,
                               windat->oabsmax,
                               windat->danflag,
                               windat);  //FIXME delete these when starting a new run
        windat->windid = (uintptr_t) curve;
        newCurveBuffer.append(curve);
        // qDebug() << "WidgetLayout::appendCurve " << curve << "__--__" << windat;
    }
    else {
        qDebug() << "WidgetLayout::appendCurve reusing curve buffer " << indexInBuffer;
        newCurveBuffer[indexInBuffer]->set_data(windat->fdata);
        newCurveBuffer[indexInBuffer]->setOriginal(windat);
    }
}

void WidgetLayout::killCurve(WINDAT *windat)
{
    qDebug() << "WidgetLayout::killCurve()";
    Curve *curve = (Curve *) getCurveById(windat->windid);
    curve->setOriginal(nullptr);
}

void WidgetLayout::newCurve(Curve* curve)
{
    // qDebug() << "WidgetPanel::newCurve" << curve << curve->get_caption();
    //  FIXME check if curve is a new curve for a old ftable
    //  for (int i = 0; i < curves.size(); i++) {
    //    if (curves[i]->get_caption() == curve->get_caption()) {
    //      return;
    //    }
    //  }

    curves.append(curve);
    for (int i = 0; i < graphWidgets.size(); i++) {
        graphWidgets[i]->addCurve(curve);
    }
}

void WidgetLayout::setCurveData(Curve *curve)
{
    //  qDebug() << "WidgetPanel::setCurveData" <<curve;
    for (int i = 0; i < graphWidgets.size(); i++) {
        if (graphWidgets[i]->isWidgetEnabled())
            graphWidgets[i]->setCurveData(curve);
    }
}

//void WidgetLayout::passWidgetClipboard(QString text)
//{
//  m_clipboard = text;
//}

uintptr_t WidgetLayout::getCurveById(uintptr_t id)
{
    //  qDebug() << "WidgetLayout::getCurveById ";
    foreach (Curve *thisCurve, curves) {
        // qDebug() << "WidgetLayout::getCurveById " << (uintptr_t)thisCurve << "id" << id;
        if ((uintptr_t) thisCurve == id)
            return (uintptr_t) thisCurve;
    }
    return 0;
}

void WidgetLayout::updateCurve(WINDAT *windat)
{
    //  qDebug() << "WidgetLayout::updateCurve(WINDAT *windat) " << windat->windid;
    if (curveUpdateBufferCount+1 < CSQT_CURVE_BUFFER_SIZE) {
        curveUpdateBufferCount++;
        curveUpdateBuffer[curveUpdateBufferCount] = *windat;
    }
}

void WidgetLayout::processUpdateCurve(Curve *curve) {
    WINDAT *orig = curve->getOriginal();
    this->updateCurve(orig);
}


int WidgetLayout::killCurves(CSOUND * /*csound*/)
{
    //  qDebug() << "qutecsound::killCurves";
    // TODO this is a great idea, to copy data from the tables at the end of run,
    // but the API is not working as expected
    //  for (int i = 0; i < curves.size(); i++) {
    //    WINDAT * windat = curves[i]->getOriginal();
    //    if (windat->npts > 0 && windat->windid == (uintptr_t)curves[i]) { // Check for sanity of pointer
    //      curves[i]->set_size(windat->npts);      // number of points
    //      curves[i]->set_data(windat->fdata);
    //      curves[i]->set_caption(QString(windat->caption)); // title of curve
    //      //    curves[i]->set_polarity(windat->polarity); // polarity
    //      curves[i]->set_max(windat->max);        // curve max
    //      curves[i]->set_min(windat->min);        // curve min
    //      curves[i]->set_absmax(windat->absmax);     // abs max of above
    //      //    curves[i]->set_y_scale(windat->y_scale);    // Y axis scaling factor
    //      curves[i]->setOriginal(0);
    //    }
    //  }

    // Curves are freed not when Csound finishes, but when Csound is run again,
    // to have them available even if Csound is stopped.
    return 0;
}

void WidgetLayout::clearGraphs()
{
    flushGraphBuffer();
    bool updating = m_updating;
    m_updating = false;
    QMutexLocker locker(&layoutMutex);
    for (int i = 0; i < graphWidgets.size(); i++) {
        graphWidgets[i]->clearCurves();
    }
    while (curves.size() > 0) {
        Curve * c = curves.takeFirst();
        delete c;
    }
    m_updating = updating;
}

void WidgetLayout::flushGraphBuffer()
{
    bool updating = m_updating;
    m_updating = false;
    if(!layoutMutex.tryLock(200)) {
        QDEBUG << "Could not acquire lock, not flushing...";
        m_updating = updating;
        return;
    }
    while (newCurveBuffer.size() > 0) {
        Curve * c = newCurveBuffer.takeFirst();
        delete c;
    }
    curveUpdateBufferCount = 0;
    layoutMutex.unlock();
    m_updating = updating;
}

void WidgetLayout::refreshWidgets()
{
    while (midiReadCounter != midiWriteCounter) {
        // TODO it is inefficient to have this per layout (when more than one
        // layout is available)
        int index =midiReadCounter;
        int status = midiQueue[index][0];
        if (status & 176) { // MIDI control change
            int channel = (status ^ 176) + 1;
            for (int i = 0; i < registeredControllers.size(); i++) {
                if (registeredControllers[i].cc == midiQueue[index][1]) {
					if ( channel == registeredControllers[i].chan) {
                        if (registeredControllers[i].widget->isWidgetEnabled())
                            registeredControllers[i].widget->setMidiValue(midiQueue[index][2]);
                    }
                }
            }
        }
        midiReadCounter++;
        midiReadCounter = midiReadCounter%CSQT_MAX_MIDI_QUEUE;
    }
    QMutexLocker locker(&widgetsMutex);

    // Fetch mouse values once per refresh if any widget is driven by them.
    int mouseX = 0, mouseY = 0, mouseRelX = 0, mouseRelY = 0;
    int mouseBut1 = 0, mouseBut2 = 0;
    if (m_trackMouse) {
        mouseX    = getMouseX();
        mouseY    = getMouseY();
        mouseRelX = getMouseRelX();
        mouseRelY = getMouseRelY();
        mouseBut1 = getMouseBut1();
        mouseBut2 = getMouseBut2();
    }

    // the lambda should be inlined and optimized by the compiler, so it should not be a performance issue
    auto mouseValue = [&](MouseParam p) -> int {
        switch (p) {
        case MouseParam::X:    return mouseX;
        case MouseParam::Y:    return mouseY;
        case MouseParam::RelX: return mouseRelX;
        case MouseParam::RelY: return mouseRelY;
        case MouseParam::But1: return mouseBut1;
        case MouseParam::But2: return mouseBut2;
        default:               return 0;
        }
    };

    for (int i=0; i < m_widgets.size(); i++) {
        if (m_drawingEnabled && !m_zoomFramesSuppressed
                && m_widgets[i]->isWidgetEnabled()
                && (m_widgets[i]->m_valueChanged || m_widgets[i]->m_value2Changed)) {
            // A focused line edit must keep its live entry while zooming:
            // refreshing would reset it to the stored label value (e.g. 0.000).
            m_widgets[i]->refreshWidget();
        }
        if (m_trackMouse) {
            if (m_widgets[i]->isWidgetEnabled() && m_widgets[i]->mouseParam1 != MouseParam::None) {
                m_widgets[i]->setValue(mouseValue(m_widgets[i]->mouseParam1));
            }
            if (m_widgets[i]->isWidgetEnabled() && m_widgets[i]->mouseParam2 != MouseParam::None) {
                m_widgets[i]->setValue2(mouseValue(m_widgets[i]->mouseParam2));
            }
        }
    }
}

QString WidgetLayout::getQml()
{
    QString qml = "import QtQuick 2.0\nimport QtQuick.Controls 2.0 // NB! Requires Qt 5.7 or later. Rewrite with QtQuick.Controls 1.X if using older Qt versions \n\n";
    //QString s2 = QString(R"()");
    qml += "Rectangle {\n";
    QColor bgcolor = this->palette().color(QWidget::backgroundRole());
    qml+=QString("\tcolor: \"%1\"\n").arg(bgcolor.name());

    // get width and hight currently from panel size, maybe not best method -
    // test how if works if some of the window is hidden
    int w = this->geometry().width() + 20;
    int h = this->geometry().height() +20;

    qml += QString("\twidth: %1\n").arg(w);
    qml += QString("\theight: %1\n").arg(h);

    qml += "\tanchors.fill: parent\n";
    qml += "\n\n\tFlickable {\n\tanchors.fill: parent\n";
    qml += QString("\tcontentWidth: %1\n").arg(w);
    qml += QString("\tcontentHeight: %1\n").arg(h);

    qml += "\n";

    qml += QString(
        R"(
            Item {
                id: scaleItem
                anchors.fill: parent
            }

            PinchArea {
                anchors.fill: parent
                pinch.maximumScale: 2.5
                pinch.minimumScale: 0.6
                pinch.target: scaleItem

               MouseArea {  // necessary for co-existense of flickable an pincharea
                   anchors.fill: parent
                   onClicked: console.log("Clicked tiny")
                   propagateComposedEvents: true
               }
           }
        )");


    int unsupported = 0;
    widgetsMutex.lock();
    foreach(QuteWidget *widget, m_widgets) {
        QString line = widget->getQml();
        if (line != "") {
            qml += line + "\n";
        }
        else {
            unsupported++;
        }
    }
    widgetsMutex.unlock();
    qDebug() << "WidgetPanel:getQml() " << unsupported << " Unsupported widgets";
    qml += "\t} // end Flickable\n";
    qml += "} // end Rectangle\n"; // end Rectangle
    //qDebug() << qml;
    return qml;
}

bool WidgetLayout::isModified()
{
    return m_modified;
}

void WidgetLayout::updateCreateActionIcons()
{
    const QString theme = activeIconTheme();
    auto widgetIcon = [theme](const QString &name) {
        const QString path = u":/themes/%1/widgets/%2.svg"_s.arg(theme, name);
        if (QFileInfo::exists(path))
            return QIcon(path);
        return QIcon(u":/themes/breeze/widgets/%1.svg"_s.arg(name));
    };
    for (const auto &entry : m_createWidgetIcons)
        entry.first->setIcon(widgetIcon(entry.second));
}

void WidgetLayout::refreshThemeIcons()
{
    const QString prefix = iconThemePrefix();
    const auto setIcon = [&prefix](QAction *action, const QString &fileName) {
        if (action != nullptr)
            action->setIcon(QIcon(prefix + fileName));
    };
    setIcon(alignLeftAct, u"align-horizontal-left.svg"_s);
    setIcon(alignRightAct, u"align-horizontal-right.svg"_s);
    setIcon(alignTopAct, u"align-vertical-top.svg"_s);
    setIcon(alignBottomAct, u"align-vertical-bottom.svg"_s);
    setIcon(alignCenterHorizontalAct, u"align-horizontal-center.svg"_s);
    setIcon(alignCenterVerticalAct, u"align-vertical-center.svg"_s);
    setIcon(distributeHorizontalAct, u"distribute-horizontal.svg"_s);
    setIcon(distributeVerticalAct, u"distribute-vertical.svg"_s);
    setIcon(sendToBackAct, u"object-order-back.svg"_s);
    setIcon(sendBackwardAct, u"object-order-lower.svg"_s);
    setIcon(bringForwardAct, u"object-order-raise.svg"_s);
    setIcon(sendToFrontAct, u"object-order-front.svg"_s);
    setIcon(duplicateAct, u"edit-copy.svg"_s);
    updateCreateActionIcons();
    if (m_createOverlay != nullptr)
        m_createOverlay->updateIcons();
}

void WidgetLayout::ensureCreateOverlay()
{
    QWidget *targetParent = (m_contained && parentWidget() != nullptr)
            ? parentWidget() : this;
    if (m_createOverlay == nullptr) {
        QList<QAction *> overlayActions;
        for (QAction *action : createWidgetActionList()) {
            // The console is only available through the palette and context
            // menu; the graph widget is deprecated in favour of the table
            // display and spectrograph, so keep it out of the toolbar too.
            if (action == createConsoleAct || action == createGraphAct)
                continue;
            overlayActions.append(action);
        }
        m_createOverlay = new WidgetCreateOverlay(this, overlayActions,
                                                  targetParent);
        m_createOverlay->setToggleAction(m_widgetNameOverlayAction);
        targetParent->installEventFilter(this);
    } else if (m_createOverlay->parentWidget() != targetParent) {
        if (m_createOverlay->parentWidget() != nullptr)
            m_createOverlay->parentWidget()->removeEventFilter(this);
        m_createOverlay->setParent(targetParent);
        targetParent->installEventFilter(this);
    }
    updateCreateOverlayGeometry();
    m_createOverlay->raise();
    updateZoomLabel();
}

void WidgetLayout::updateCreateOverlayVisibility()
{
    const QVariant option = qApp->property("showWidgetToolbar");
    const bool show = !option.isValid() || option.toBool();
    if (!m_editMode || !show) {
        if (m_createOverlay != nullptr)
            m_createOverlay->hide();
        return;
    }
    ensureCreateOverlay();
    m_createOverlay->show();
    m_createOverlay->raise();
}

void WidgetLayout::updateScrollBarStyle()
{
    QScrollArea *area = nullptr;
    for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
         ancestor = ancestor->parentWidget()) {
        if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
            area = scrollArea;
            break;
        }
    }
    if (area != nullptr)
        updateFlatScrollBarStyle(area);
    // Widgets with their own scrollbars (e.g. the Text Browser) follow the
    // same Fusion + "Flat scrollbars" rule.
    for (QuteWidget *widget : m_widgets) {
        if (widget != nullptr)
            widget->updateWidgetScrollBars();
    }
}

QIcon WidgetLayout::iconForPanel(QAction *action) const
{
    QString iconName;
    for (const auto &entry : m_createWidgetIcons) {
        if (entry.first == action) {
            iconName = entry.second;
            break;
        }
    }
    if (iconName.isEmpty() && action != nullptr
            && action == m_widgetNameOverlayAction) {
        iconName = u"widget-name-overlay"_s;
    }
    if (iconName.isEmpty())
        return action != nullptr ? action->icon() : QIcon();

    // Light panel background -> dark artwork, dark panel -> light artwork.
    const QString path = panelBackgroundIsDark()
            ? u":/themes/breeze-dark/widgets/%1.svg"_s.arg(iconName)
            : u":/themes/breeze/widgets/%1.svg"_s.arg(iconName);
    if (!QFileInfo::exists(path))
        return QIcon(u":/themes/breeze/widgets/%1.svg"_s.arg(iconName));
    return QIcon(path);
}

QString WidgetLayout::widgetTypeForAction(QAction *action) const
{
    for (const auto &entry : m_createWidgetIcons) {
        if (entry.first == action)
            return entry.second;
    }
    return {};
}

QAction *WidgetLayout::actionForWidgetType(const QString &type) const
{
    if (type.isEmpty())
        return nullptr;
    for (const auto &entry : m_createWidgetIcons) {
        if (entry.second == type)
            return entry.first;
    }
    return nullptr;
}

bool WidgetLayout::panelBackgroundIsDark() const
{
    QColor background;
    if (property("CSQT_bg").toBool())
        background = property("CSQT_bgcolor").value<QColor>();
    if (!background.isValid()) {
        const QWidget *surface = (m_contained && parentWidget() != nullptr)
                ? parentWidget() : this;
        background = surface->palette().color(QPalette::Window);
    }
    return background.lightness() < 128;
}

void WidgetLayout::updateCreateOverlayGeometry()
{
    if (m_createOverlay == nullptr)
        return;
    QWidget *targetParent = (m_contained && parentWidget() != nullptr)
            ? parentWidget() : this;
    m_createOverlay->setGeometry(targetParent->width() - WidgetOverlayWidth, 0,
                                 WidgetOverlayWidth, targetParent->height());
    m_createOverlay->raise();
}

void WidgetLayout::createWidgetFromOverlay(QAction *action)
{
    if (action == nullptr)
        return;
    QWidget *targetParent = (m_contained && parentWidget() != nullptr)
            ? parentWidget() : this;
    const QPoint center = mapFromGlobal(targetParent->mapToGlobal(
                                            targetParent->rect().center()));
    createWidgetAt(action, center);
}

QSize WidgetLayout::defaultWidgetSize(QAction *action) const
{
    // Keep in sync with the sizes used by the createNew*() functions: the drop
    // point is the centre of the new widget.
    if (action == createSliderAct)
        return QSize(20, 100);
    if (action == createButtonAct)
        return QSize(100, 30);
    if (action == createKnobAct)
        return QSize(80, 80);
    if (action == createCheckBoxAct)
        return QSize(20, 20);
    if (action == createMenuAct)
        return QSize(80, 30);
    if (action == createMeterAct)
        return QSize(30, 80);
    if (action == createLineEditAct)
        return QSize(100, 25);
    if (action == createDisplayAct)
        return QSize(60, 25);
    if (action == createScrollNumberAct)
        return QSize(60, 25);
    if (action == createSpinBoxAct)
        return QSize(60, 25);
    if (action == createVUMeterAct)
        return QSize(32, 140);
    if (action == createGraphAct || action == createScopeAct
            || action == createTableDisplayAct)
        return QSize(350, 150);
    if (action == createSpectrogramAct)
        return QSize(500, 300);
    if (action == createSpectrographAct)
        return QSize(500, 220);
    if (action == createWaveformAct)
        return QSize(500, 160);
    if (action == createConsoleAct)
        return QSize(320, 400);
    if (action == createImageAct)
        return QSize(160, 120);
    if (action == createTextBrowserAct)
        return QSize(300, 200);
    if (action == createTabContainerAct)
        return QSize(300, 200);
    return QSize(80, 25);
}

void WidgetLayout::createWidgetAt(QAction *action, const QPoint &dropPoint)
{
    if (action == nullptr || !m_editMode || !action->isEnabled())
        return;
    const QSize size = defaultWidgetSize(action);
    currentPosition = QPoint(qMax(0, dropPoint.x() - size.width() / 2),
                             qMax(0, dropPoint.y() - size.height() / 2));
    QTimer::singleShot(0, action, &QAction::trigger);
}

bool WidgetLayout::canCreateWidgetFromMime(const QMimeData *mime) const
{
    if (!m_editMode || mime == nullptr)
        return false;
    const QByteArray type = mime->data(QString::fromLatin1(WidgetCreateMimeType));
    if (type.isEmpty())
        return false;
    const QAction *action = actionForWidgetType(QString::fromUtf8(type));
    return action != nullptr && action->isEnabled();
}

void WidgetLayout::createWidgetFromMime(const QMimeData *mime,
                                        const QPoint &globalDropPos)
{
    if (!canCreateWidgetFromMime(mime))
        return;
    QAction *action = actionForWidgetType(
                QString::fromUtf8(mime->data(QString::fromLatin1(WidgetCreateMimeType))));
    createWidgetAt(action, mapFromGlobal(globalDropPos));
}

void WidgetLayout::dragEnterEvent(QDragEnterEvent *event)
{
    if (canCreateWidgetFromMime(event->mimeData())) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void WidgetLayout::dragMoveEvent(QDragMoveEvent *event)
{
    if (canCreateWidgetFromMime(event->mimeData())) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void WidgetLayout::dragLeaveEvent(QDragLeaveEvent *event)
{
    event->accept();
}

void WidgetLayout::dropEvent(QDropEvent *event)
{
    if (!canCreateWidgetFromMime(event->mimeData())) {
        event->ignore();
        return;
    }
    event->setDropAction(Qt::CopyAction);
    event->accept();
    createWidgetFromMime(event->mimeData(),
                         mapToGlobal(event->position().toPoint()));
}

QList<QAction *> WidgetLayout::createWidgetActionList() const
{
    return {
        createButtonAct,
        createSliderAct,
        createVUMeterAct,
        createKnobAct,
        createCheckBoxAct,
        createMenuAct,
        createLabelAct,
        createDisplayAct,
        createSpinBoxAct,
        createScrollNumberAct,
        createMeterAct,
        createScopeAct,
        createSpectrogramAct,
        createSpectrographAct,
        createGraphAct,
        createTableDisplayAct,
        createWaveformAct,
        createLineEditAct,
        createConsoleAct,
        createImageAct,
        createTextBrowserAct,
        createTabContainerAct,
    };
}

void WidgetLayout::addCreateWidgetActionsToMenu(QMenu &menu) {
    for (QAction *action : createWidgetActionList()) {
        QAction *proxy = menu.addAction(action->icon(), action->text());
        proxy->setShortcut(action->shortcut());
        connect(proxy, &QAction::triggered, this, [this, action]() {
            // Creating from the panel context menu may enter edit mode. This
            // only happens when the action is enabled (see createContextMenu).
            if (!m_editMode) {
                if (m_editModeAction == nullptr)
                    return;
                if (!m_editModeAction->isChecked())
                    m_editModeAction->trigger();
                if (!m_editMode)
                    return;
            }
            action->trigger();
        });
    }
}

void WidgetLayout::createContextMenu(QContextMenuEvent *event)
{
    createContextMenu(event->pos(), event->globalPos());
}

void WidgetLayout::createContextMenu(const QPoint &position, const QPoint &globalPos)
{
    QMenu menu;
    const bool editing = m_editMode;
    const bool hasSelection = !getSelectedWidgets().isEmpty();
    const bool hasWidgets = !m_widgets.isEmpty();

    const QString iconPrefix = iconThemePrefix();
    auto menuIcon = [&iconPrefix](const char *fileName) {
        return QIcon(iconPrefix + QLatin1String(fileName));
    };

    // New widgets can be added from the panel in every mode except full kiosk.
    // A Widget-Only window has no editor, but the user can still enter edit mode
    // and add widgets, so this is independent of m_editorAvailable.
    if (m_newWidgetMenuAllowed) {
        // Owned by the popup: a stack local would be destroyed at the end of
        // this block, which removes its action from the menu before exec().
        auto *newMenu = new QMenu(
                    tr("New Widget", "New Widget submenu in widget layout popup"), &menu);
        newMenu->setIcon(menuIcon("list-add.svg"));
        auto *newMenuStyle = new LargeMenuIconStyle;
        newMenuStyle->setParent(newMenu);
        newMenu->setStyle(newMenuStyle);
        // Creating a widget from the menu enters edit mode when needed
        // (see addCreateWidgetActionsToMenu()). Keep the submenu enabled in
        // every mode except full kiosk: Qt hides a disabled submenu entirely.
        this->addCreateWidgetActionsToMenu(*newMenu);
        menu.addMenu(newMenu);
    }

    // Presets are useful both while editing and during performance. Manage
    // opens the preset list, New asks for a name and stores the current state,
    // and the stored presets follow as direct recall actions, by name.
    QMenu presetMenu(tr("Presets", "Preset submenu in widget layout popup"), &menu);
    presetMenu.setIcon(menuIcon("presets.svg"));
    QAction *managePresetsAct = presetMenu.addAction(
                menuIcon("settings.svg"), tr("Manage"));
    connect(managePresetsAct, &QAction::triggered,
            this, &WidgetLayout::managePresets);
    QAction *newPresetAct = presetMenu.addAction(
                menuIcon("list-add.svg"), tr("New"));
    connect(newPresetAct, &QAction::triggered,
            this, &WidgetLayout::newPreset);
    const QVector<WidgetPreset> userPresets = explicitPresets();
    if (!userPresets.isEmpty()) {
        presetMenu.addSeparator();
        for (const WidgetPreset &preset : userPresets) {
            QAction *recallAct = presetMenu.addAction(preset.getName());
            const int presetId = preset.getId();
            connect(recallAct, &QAction::triggered, this,
                    [this, presetId]() { loadPreset(presetId); });
        }
    }
    menu.addMenu(&presetMenu);

    // Panel properties (background colour and visibility) belong to the panel
    // itself, not to the selected widgets, so they are available regardless of
    // the edit mode and selection state.
    propertiesAct->setEnabled(true);
    propertiesAct->setIcon(menuIcon("settings.svg"));
    menu.addAction(propertiesAct);

    if (m_editModeAction != nullptr || zoomInAct != nullptr)
        menu.addSeparator();

    if (m_editModeAction != nullptr) {
        QAction *toggleEditAct = menu.addAction(tr("Toggle Edit Mode"));
        toggleEditAct->setShortcut(m_editModeAction->shortcut());
        toggleEditAct->setShortcutVisibleInContextMenu(true);
        toggleEditAct->setCheckable(true);
        toggleEditAct->setChecked(m_editModeAction->isChecked());
        connect(toggleEditAct, &QAction::triggered,
                m_editModeAction, &QAction::trigger);
    }

    if (editing) {
        QMenu editMenu(tr("Edit", "Edit menu in widget layout right-click menu"), &menu);
        selectAllAct->setEnabled(hasWidgets);
        clearAct->setEnabled(hasWidgets);
        editMenu.addAction(selectAllAct);
        // Shortcut from the duplicate action is not working from some reason...
        //  menu.addAction(duplicateAct);
        editMenu.addAction(clearAct);
        editMenu.addSeparator();
        if (toggleLockedAct != nullptr) {
            toggleLockedAct->setEnabled(hasSelection);
            editMenu.addAction(toggleLockedAct);
        }
        menu.addMenu(&editMenu);
    }

    // Panel zoom belongs to the panel background context menu, not to the
    // context menu of individual widgets.
    if (zoomInAct != nullptr) {
        zoomInAct->setIcon(menuIcon("zoom-in.svg"));
        zoomOutAct->setIcon(menuIcon("zoom-out.svg"));
        zoomResetAct->setIcon(menuIcon("zoom-original.svg"));
        menu.addAction(zoomInAct);
        menu.addAction(zoomOutAct);
        menu.addAction(zoomResetAct);
    }

    // Offer Float/Dock when this layout is contained in a dock widget
    // (the dock title bar is hidden when docked, so this is the way to float it).
    QDockWidget *dock = nullptr;
    if (m_contained) {
        QWidget *p = parentWidget();
        while (p != nullptr) {
            dock = qobject_cast<QDockWidget *>(p);
            if (dock != nullptr) {
                break;
            }
            p = p->parentWidget();
        }
    }
    if (dock != nullptr) {
        if (dock->property("csqtWidgetPanel").toBool()) {
            DockPanelUtils::addPanelActions(dock, menu, false,
                    [this, iconPrefix](QMenu &panelMenu) {
                QAction *detachAct = panelMenu.addAction(
                            QIcon(iconPrefix + u"window.svg"_s),
                            tr("Detach as Window"));
                if (m_dockWidgetsAction != nullptr) {
                    detachAct->setShortcut(m_dockWidgetsAction->shortcut());
                    detachAct->setShortcutVisibleInContextMenu(true);
                }
                connect(detachAct, &QAction::triggered, this, [this]() {
                    QTimer::singleShot(0, this, [this]() {
                        emit detachRequested();
                    });
                });
            }, menuIcon("edit-close.svg"));
        } else {
            DockPanelUtils::addPanelActions(dock, menu, false, {},
                                            menuIcon("edit-close.svg"));
        }
    } else if (property("csqtDetached").toBool()) {
        menu.addSeparator();
        QAction *attachAct = menu.addAction(tr("Attach as Panel"));
        if (m_dockWidgetsAction != nullptr) {
            attachAct->setShortcut(m_dockWidgetsAction->shortcut());
            attachAct->setShortcutVisibleInContextMenu(true);
        }
        connect(attachAct, &QAction::triggered, this, [this]() {
            QTimer::singleShot(0, this, [this]() {
                emit attachRequested();
            });
        });
    }

    currentPosition = position;
    menu.exec(globalPos);
}

void WidgetLayout::deselectAll()
{
    for (int i = 0; i< editWidgets.size(); i++) {
        editWidgets[i]->deselect();
    }
}

void WidgetLayout::selectWidget(QuteWidget *widget)
{
    deselectAll();
    if (widget != nullptr) {
        if (FrameWidget *frame = getEditWidget(widget))
            frame->select();
    }
}

void WidgetLayout::selectAll()
{
    // Locked widgets are not caught by "Select All" either; use an individual
    // click or Ctrl+click to select them.
    const int count = qMin(editWidgets.size(), m_widgets.size());
    for (int i = 0; i < count; i++) {
        if (m_widgets[i]->property("CSQT_locked").toBool())
            continue;
        editWidgets[i]->select();
    }
}

QList<QuteWidget *> WidgetLayout::getSelectedWidgets()
{
    // m_widgets and editWidgets are kept parallel; a widget is selected when its
    // edit frame is. Returns an empty list when not in edit mode.
    QList<QuteWidget *> selected;
    const int count = qMin(editWidgets.size(), m_widgets.size());
    for (int i = 0; i < count; i++) {
        if (editWidgets[i]->isSelected()) {
            selected.append(m_widgets[i]);
        }
    }
    return selected;
}

void WidgetLayout::widgetMoved(QPair<int, int> delta)
{
    widgetsMutex.lock();
    QList<QuteWidget *> selectedWidgets;
    QList<QuteWidget *> memberWidgets;
    for (int i = 0; i < m_widgets.size() && i < editWidgets.size(); i++) {
        if (!editWidgets[i]->isSelected())
            continue;
        selectedWidgets.append(m_widgets[i]);
        if (m_widgets[i]->getWidgetTypeID() == QuteWidgetType::TABCONTAINER)
            memberWidgets.append(tabRecursiveMembers(m_widgets[i]));
    }
    // Members of a moved container move with it even when they are not part of
    // the selection. Other selected widgets are moved by the same delta, so
    // they keep their relative position to the container.
    for (QuteWidget *widget : memberWidgets) {
        if (!selectedWidgets.contains(widget))
            selectedWidgets.append(widget);
    }
    for (QuteWidget *widget : selectedWidgets) {
        const int i = m_widgets.indexOf(widget);
        if (i < 0)
            continue;
        if (!memberWidgets.contains(widget)
                && widget->property("CSQT_locked").toBool()) {
            // Locked widgets keep their position in a group drag, but a
            // container's own members always follow it.
            continue;
        }
        const int newx = widget->x() + delta.first;
        const int newy = widget->y() + delta.second;
        widget->move(newx, newy);
        if (i < editWidgets.size())
            editWidgets[i]->move(newx, newy);
        // The stored position is the body origin, which can differ from the
        // live rect for widgets that reserve ruler space.
        syncWidgetPosition(widget);
    }
    widgetsMutex.unlock();
    adjustLayoutSize();
}

void WidgetLayout::widgetResized(QPair<int, int> delta)
{
    //   qDebug("WidgetPanel::widgetResized %i  %i", delta.first, delta.second);
    widgetsMutex.lock();
    for (int i = 0; i< editWidgets.size(); i++) {
        if (editWidgets[i]->isSelected()) {
            // Resize the stored body, not the live rect (which can include
            // extra room for a ruler).
            const QRect body = m_widgets[i]->bodyGeometry();
            const int w = body.width();
            const int h = body.height();
            int neww = w + delta.first;
            int newh = h + delta.second;
            neww = neww > 5 ? neww : 5;
            newh = newh > 5 ? newh : 5;
            if (m_widgets[i]->hasSquareSize()) {
                // Use the axis the pointer moved along most in this step, so
                // both dragging right and dragging down grow the square.
                const int side = qMax(5, qAbs(delta.first) >= qAbs(delta.second)
                                      ? w + delta.first : h + delta.second);
                neww = newh = side;
            }
            m_widgets[i]->setWidgetGeometry(body.x(), body.y(), neww, newh);
            editWidgets[i]->setGeometry(m_widgets[i]->geometry());
            const QRect resized = m_widgets[i]->bodyGeometry();
            // set the position to properties otherwis MidiLearn -> applyInetrnalProperties sets it to wrong (old) position
            m_widgets[i]->setProperty("CSQT_width", m_widgets[i]->pointsFromPixels(resized.width()));
            m_widgets[i]->setProperty("CSQT_height", m_widgets[i]->pointsFromPixels(resized.height()));
            syncWidgetPosition(m_widgets[i]);
        }
    }
    widgetsMutex.unlock();
    adjustLayoutSize();
}

void WidgetLayout::widgetResizedTopLeft(QPair<int, int> delta)
{
    // Dragging the top-left corner moves the origin and resizes from the opposite
    // (right/bottom) edges, which stay fixed. All of this works in stored body
    // coordinates; the live rect may be larger because of ruler margins.
    widgetsMutex.lock();
    for (int i = 0; i < editWidgets.size(); i++) {
        if (!editWidgets[i]->isSelected())
            continue;
        const QRect body = m_widgets[i]->bodyGeometry();
        const int x = body.x();
        const int y = body.y();
        const int w = body.width();
        const int h = body.height();
        // Clamp so the size stays >= 5 and the opposite edges do not move.
        int dx = qMin(delta.first, qMax(0, w - 5));
        int dy = qMin(delta.second, qMax(0, h - 5));
        int newx = x + dx;
        int newy = y + dy;
        int neww = w - dx;
        int newh = h - dy;
        if (m_widgets[i]->hasSquareSize()) {
            // Keep the opposite corner fixed while both sides follow the
            // dominant axis of this drag step.
            const int side = qMax(5, qAbs(delta.first) >= qAbs(delta.second)
                                  ? w - dx : h - dy);
            neww = newh = side;
            newx = x + w - side;
            newy = y + h - side;
        }
        m_widgets[i]->setWidgetGeometry(newx, newy, neww, newh);
        QRect resized = m_widgets[i]->bodyGeometry();
        // Keep the opposite (bottom-right) corner fixed when an aspect ratio
        // constraint changed one of the dimensions.
        const int constrainedX = newx + neww - resized.width();
        const int constrainedY = newy + newh - resized.height();
        if (constrainedX != resized.x() || constrainedY != resized.y()) {
            m_widgets[i]->setWidgetGeometry(constrainedX, constrainedY,
                                            resized.width(), resized.height());
            resized = m_widgets[i]->bodyGeometry();
        }
        editWidgets[i]->setGeometry(m_widgets[i]->geometry());
        // Keep the properties in sync (see widgetResized()).
        m_widgets[i]->setProperty("CSQT_x", m_widgets[i]->pointsFromPixels(resized.x()));
        m_widgets[i]->setProperty("CSQT_y", m_widgets[i]->pointsFromPixels(resized.y()));
        m_widgets[i]->setProperty("CSQT_width", m_widgets[i]->pointsFromPixels(resized.width()));
        m_widgets[i]->setProperty("CSQT_height", m_widgets[i]->pointsFromPixels(resized.height()));
    }
    widgetsMutex.unlock();
    adjustLayoutSize();
}

void WidgetLayout::mousePressEventParent(QMouseEvent *event)
{
    WidgetLayout::mousePressEvent(event);
}

void WidgetLayout::mouseReleaseEventParent(QMouseEvent *event)
{
    WidgetLayout::mouseReleaseEvent(event);
}

void WidgetLayout::mouseMoveEventParent(QMouseEvent *event)
{
    WidgetLayout::mouseMoveEvent(event);
}

QList<QuteWidget *> WidgetLayout::tabRecursiveMembers(QuteWidget *container) const
{
	QList<QuteWidget *> result;
	auto *tab = qobject_cast<QuteTabContainer *>(container);
	if (tab == nullptr)
		return result;
	const int containerIndex = m_widgets.indexOf(container);
	if (containerIndex < 0)
		return result;
	const QHash<QString, int> assignments = tab->assignments();
	for (QuteWidget *widget : m_widgets) {
		const int index = m_widgets.indexOf(widget);
		if (index <= containerIndex)
			continue;
		if (!assignments.contains(widget->getUuid()))
			continue;
		result.append(widget);
		if (widget->getWidgetTypeID() == QuteWidgetType::TABCONTAINER)
			result.append(tabRecursiveMembers(widget));
	}
	return result;
}

void WidgetLayout::recomputeTabMembership()
{
	QVector<QuteTabContainer *> containers;
	QHash<QuteTabContainer *, QHash<QString, int>> saved;
	for (QuteWidget *widget : m_widgets) {
		if (widget->getWidgetTypeID() != QuteWidgetType::TABCONTAINER)
			continue;
		auto *tab = static_cast<QuteTabContainer *>(widget);
		containers.append(tab);
		QHash<QString, int> assignments = tab->assignments();
		if (!m_uuidRemap.isEmpty()) {
			QHash<QString, int> remapped;
			for (auto it = assignments.constBegin(); it != assignments.constEnd(); ++it)
				remapped.insert(m_uuidRemap.value(it.key(), it.key()), it.value());
			assignments = remapped;
			tab->setAssignments(assignments);
		}
		saved.insert(tab, assignments);
		tab->setAssignments({});
	}
	if (containers.isEmpty())
		return;
	for (int i = 0; i < m_widgets.size(); ++i) {
		QuteWidget *widget = m_widgets.at(i);
		QuteTabContainer *best = nullptr;
		for (QuteTabContainer *tab : containers) {
			const int tabIndex = m_widgets.indexOf(tab);
			if (tabIndex >= i || tabIndex < 0)
				continue;
			if (tab->geometry().contains(widget->geometry()))
				best = tab; // containers are iterated bottom -> top
		}
		if (best == nullptr)
			continue;
		const QString uuid = widget->getUuid();
		int tabIndex = saved.value(best).value(uuid, -1);
		if (tabIndex < 0 || tabIndex >= best->tabs().size())
			tabIndex = best->currentTab();
		// A widget belongs to at most the topmost container that contains it.
		for (QuteTabContainer *other : containers) {
			if (other != best)
				other->removeAssignment(uuid);
		}
		best->setAssignment(uuid, tabIndex);
	}
}

void WidgetLayout::applyTabVisibility()
{
	// Compute the tab-visibility separately from the authored "visible"
	// property: an authored-invisible widget must keep its edit frame, while a
	// widget hidden by an inactive tab must not.
	QHash<QuteWidget *, bool> containerTabVisible;
	for (QuteWidget *widget : m_widgets) {
		if (widget->getWidgetTypeID() != QuteWidgetType::TABCONTAINER)
			continue;
		bool tabVisible = true;
		const int index = m_widgets.indexOf(widget);
		for (QuteWidget *candidate : m_widgets) {
			if (candidate == nullptr || candidate->getWidgetTypeID() != QuteWidgetType::TABCONTAINER)
				continue;
			auto *parentTab = static_cast<QuteTabContainer *>(candidate);
			const int parentIndex = m_widgets.indexOf(candidate);
			if (parentIndex >= index || parentIndex < 0)
				continue;
			const int assigned = parentTab->assignment(widget->getUuid());
			if (assigned < 0 || !parentTab->geometry().contains(widget->geometry()))
				continue;
			tabVisible = containerTabVisible.value(candidate, true)
			        && assigned == parentTab->currentTab();
			break;
		}
		containerTabVisible.insert(widget, tabVisible);
		widget->setEditFrameVisible(tabVisible);
		widget->setVisible(widget->property("CSQT_visible").toBool() && tabVisible);
	}

	for (QuteWidget *widget : m_widgets) {
		if (widget->getWidgetTypeID() == QuteWidgetType::TABCONTAINER)
			continue;
		bool tabVisible = true;
		for (QuteWidget *candidate : m_widgets) {
			if (candidate == nullptr || candidate->getWidgetTypeID() != QuteWidgetType::TABCONTAINER)
				continue;
			auto *tabWidget = static_cast<QuteTabContainer *>(candidate);
			const int assigned = tabWidget->assignment(widget->getUuid());
			if (assigned < 0 || !tabWidget->geometry().contains(widget->geometry()))
				continue;
			tabVisible = containerTabVisible.value(candidate, true)
			        && assigned == tabWidget->currentTab();
			break;
		}
		widget->setEditFrameVisible(tabVisible);
		widget->setVisible(widget->property("CSQT_visible").toBool() && tabVisible);
	}

	for (int i = 0; i < m_widgets.size() && i < editWidgets.size(); ++i) {
		editWidgets[i]->setVisible(m_widgets[i]->editFrameVisible());
	}
	if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible())
		updateNameOverlay(true);
}

void WidgetLayout::tabContainerChanged()
{
	recomputeTabMembership();
	applyTabVisibility();
}

QSize WidgetLayout::getUsedSize()
{
    int width = 30, height = 30;
    for (int i = 0; i< m_widgets.size(); i++) {
        if (m_widgets[i]->x() + m_widgets[i]->width() > width) {
            width = m_widgets[i]->x() + m_widgets[i]->width();
        }
        if (m_widgets[i]->y() + m_widgets[i]->height() > height) {
            height = m_widgets[i]->y() + m_widgets[i]->height();
        }
    }
    return QSize(width, height);
}

void WidgetLayout::adjustLayoutSize()
{
    if (m_contained) {
        // childrenRect() ignores hidden widgets, so a widget with visible=false
        // could end up outside the panel's area and its edit frame got clipped.
        // Reserve space for every widget regardless of its visibility.
        QRect rect = this->childrenRect();
        for (QuteWidget *widget : m_widgets) {
            if (widget != nullptr)
                rect |= QRect(widget->x(), widget->y(),
                              widget->width(), widget->height());
        }
        QSize s = rect.size();
        QPoint pos = rect.topLeft();
        s.rwidth() += pos.x();
        s.rheight() += pos.y();
        if (this->size() != s) {
            this->resize(s);
        }
    }
    if (m_createOverlay != nullptr)
        updateCreateOverlayGeometry();
}

void WidgetLayout::adjustWidgetSize()
{
    if (m_contained) {
        // Contained in the widget panel's scroll area: the effective size is
        // derived from the children (the containing scroll area owns the
        // geometry otherwise). adjustWidgetSize() is called when a document is
        // shown, so make it a no-op only for the standalone-window case.
        adjustLayoutSize();
    } else {
        this->resize(qRound(m_w * unitScale()), qRound(m_h * unitScale()));
        this->move(qRound(m_posx * unitScale()), qRound(m_posy * unitScale()));
    }
}

void WidgetLayout::selectionChanged(QRect selection)
{
    //   qDebug("WidgetLayout::selectionChanged %i %i %i %i", selection.x(), selection.y(), selection.width(), selection.height());
    if (editWidgets.isEmpty())
        return; //not in edit mode

    // Only toggle widgets whose selection actually changed. Selecting/clearing
    // selection repolishes the widget's stylesheet, so doing it for every widget
    // on every mouse move made rubber-band dragging very slow.
    QVector<int> toSelect;
    QVector<int> toDeselect;
    widgetsMutex.lock();
    for (int i = 0; i< m_widgets.size(); i++) {
        int x = m_widgets[i]->x();
        int y = m_widgets[i]->y();
        int w = m_widgets[i]->width();
        int h = m_widgets[i]->height();
        bool inSelection = (x > selection.x() - w && x < selection.x() + selection.width() &&
                            y > selection.y() - h && y < selection.y() + selection.height());
        // Locked widgets are not picked up by the rubber band; they can still be
        // selected individually or toggled with Ctrl+click.
        if (inSelection && !m_widgets[i]->property("CSQT_locked").toBool()
                && !editWidgets[i]->isSelected())
            toSelect.append(i);
        else if (!inSelection && editWidgets[i]->isSelected())
            toDeselect.append(i);
    }
    widgetsMutex.unlock();

    // Apply outside the lock: select()/deselect() emit signals that may call back.
    for (int i : toDeselect)
        editWidgets[i]->deselect();
    for (int i : toSelect)
        editWidgets[i]->select();
}

QString WidgetLayout::createNewSlider(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "slider" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createSlider(posx, posy, 20, 100, channel, 0.0, 1.0, 0.0);
    applyFlatStyleToNewWidget(m_widgets.last());
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}


QString WidgetLayout::createNewLabel(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "label" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    QColor fgColor = property("CSQT_defaultForeground").value<QColor>();
    if (!fgColor.isValid())
        fgColor = QColor("#202020");
    QColor bgColor = qApp->palette().color(QPalette::Window);
    uuid = createText(posx, posy, 80, 25, "label", QString(),
                      "left", defaultWidgetFontFamily(), 10, fgColor, bgColor,
                      false, "noborder", channel);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewDisplay(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "display" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    QColor fgColor("#34393a");
    QColor bgColor("#eff0f1");
    uuid = createText(posx, posy, 60, 25, "display", channel,
                      "left", defaultWidgetFontFamily(), 12, fgColor, bgColor,
                      true, "border", "");
    if (QuteWidget *widget = m_widgets.last()) {
        widget->setProperty("CSQT_borderradius", 4);
        widget->setProperty("CSQT_borderwidth", 1);
        widget->setProperty("CSQT_bordermode", "border");
        widget->setProperty("CSQT_bordercolor", QColor("#aebdc2"));
        widget->setProperty("CSQT_bgcolormode", true);
        widget->setProperty("CSQT_bgcolor", QColor("#eff0f1"));
        widget->setProperty("CSQT_color", QColor("#34393a"));
        widget->setProperty("CSQT_padding", 4);
        widget->applyInternalProperties();
    }
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewScrollNumber(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "scroll" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    QColor fgColor("#34393a");
    QColor bgColor("#eff0f1");
    uuid = createScrollNumber(posx, posy, 60, 25, channel,
                              "left", defaultWidgetFontFamily(), 12, fgColor, bgColor,
                              true, "border", 0.1, 1.0, 0.0);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewLineEdit(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "line" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    QColor fgColor = qApp->palette().color(QPalette::WindowText);
    QColor bgColor = qApp->palette().color(QPalette::Window);
    uuid = createLineEdit(posx, posy, 100, 25, channel,
                          "left", defaultWidgetFontFamily(), 10, fgColor, bgColor,
                          true, "border", QString());
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewSpinBox(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "spinbox" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    const bool darkPanel = panelBackgroundIsDark();
    const QColor fgColor(darkPanel ? QColor("#f0f0f0") : QColor("#303030"));
    const QColor bgColor(darkPanel ? QColor("#434343") : QColor("#eff0f1"));
    const QColor borderColor(darkPanel ? QColor("#f0f0f0") : QColor("#303030"));
    uuid = createSpinBox(posx, posy, 60, 25, channel,
                         "left", defaultWidgetFontFamily(), 11, fgColor, bgColor,
                         true, "noborder", 0.01, 0.0);
    if (QuteWidget *spinBox = m_widgets.last()) {
        spinBox->setProperty("CSQT_bordercolor", borderColor);
        spinBox->setProperty("CSQT_showArrows", true);
        spinBox->applyInternalProperties();
    }
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewButton(int x, int y, QString channel)
{
    qDebug() << "WidgetLayout::createNewButton";
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "button" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    //IS IT OK if the channel name is alsoset as the text of the button?
    uuid = createButton(posx, posy, 100, 30, channel, "event", 1.0, channel, "");
    m_widgets.last()->setProperty("CSQT_font", defaultWidgetFontFamily());
    applyFlatStyleToNewWidget(m_widgets.last());
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewKnob(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "knob" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createKnob(posx, posy, 80, 80, channel, 0.0, 1.0, 0.01, 0.0);
    if (panelBackgroundIsDark()) {
        QuteWidget *widget = m_widgets.last();
        if (widget != nullptr) {
            widget->setProperty("CSQT_textcolor", QColor("#f57c00").name());
            widget->setProperty("CSQT_border", 1);
            widget->setProperty("CSQT_borderColor", QString("#f57c00"));
            widget->applyInternalProperties();
        }
    }
    applyFlatStyleToNewWidget(m_widgets.last());
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewCheckBox(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "checkbox" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createCheckBox(posx, posy, 20, 20, channel, false);
    applyFlatStyleToNewWidget(m_widgets.last());
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewMenu(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "menu" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createMenu(posx, posy, 80, 30, channel, "item1,item2,item3", 1);
    QuteWidget *menu = m_widgets.last();
    menu->setProperty("CSQT_font", defaultWidgetFontFamily());
    applyMenuCreationDefaults(menu, panelBackgroundIsDark());
    applyFlatStyleToNewWidget(menu);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewMeter(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "meter" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    QString channel2 = "hor" + QString::number(m_widgets.size());
    // Legacy default meter color {0, 60000, 0} in 0-65535 range
    uuid = createMeter(posx, posy, 30, 80, channel, channel2,
                       QColor(0, 234, 0), "fill", 0.0, 0.0, 1);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}


QString WidgetLayout::createNewConsole(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "console" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createConsole(posx, posy, 320, 400);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewGraph(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "graph" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createGraph(posx, posy, 350, 150);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewTableDisplay(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "graph" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    uuid = createTableDisplay(posx, posy, 350, 150);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewWaveform(int x, int y, QString channel)
{
    Q_UNUSED(channel);
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    QString uuid = createWaveform(posx, posy, 500, 160);
    widgetChanged();
    if (getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewVUMeter(int x, int y, QString channel)
{
    Q_UNUSED(channel);
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    QString uuid = createVUMeter(posx, posy, 32, 140);
    applyVUMeterCreationDefaults(m_widgets.last(), panelBackgroundIsDark());
    // New meters always show a ruler, whose reserved space may extend to the
    // left/above the body. Keep that space inside the panel when the meter is
    // created at the panel edge.
    QuteWidget *meter = m_widgets.last();
    if (meter->x() < 0 || meter->y() < 0) {
        const QRect body = meter->bodyGeometry();
        meter->setWidgetGeometry(body.x() - qMin(0, meter->x()),
                                 body.y() - qMin(0, meter->y()),
                                 body.width(), body.height());
        if (!editWidgets.isEmpty())
            editWidgets.last()->setGeometry(meter->geometry());
        syncWidgetPosition(meter);
    }
    widgetChanged();
    if (getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewImage(int x, int y, QString channel)
{
    Q_UNUSED(channel);
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    QString uuid = createImage(posx, posy, 160, 120);
    widgetChanged();
    // A new image has nothing to show yet: always ask for a picture, even
    // when the generic "open properties on create" option is off.
    m_widgets.last()->openProperties();
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewTextBrowser(int x, int y, QString channel)
{
    Q_UNUSED(channel);
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();

    auto *widget = new QuteTextBrowser(this);
    widget->setProperty("CSQT_x", posx);
    widget->setProperty("CSQT_y", posy);
    widget->setProperty("CSQT_width", 300);
    widget->setProperty("CSQT_height", 200);
    QColor fg = property("CSQT_defaultForeground").value<QColor>();
    if (!fg.isValid())
        fg = qApp->palette().color(QPalette::Text);
    widget->setProperty("CSQT_color", fg);
    widget->setProperty("CSQT_bgcolor", qApp->palette().color(QPalette::Window));
    widget->setProperty("CSQT_fontsize", 10);
    widget->applyInternalProperties();
    registerWidget(widget);
    widgetChanged();
    if (getOpenProperties())
        widget->openProperties();
    markHistory();
    return widget->getUuid();
}

QString WidgetLayout::createNewTabContainer(int x, int y, QString channel)
{
	const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
	const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
	deselectAll();

	auto *widget = new QuteTabContainer(this);
	widget->setProperty("CSQT_x", posx);
	widget->setProperty("CSQT_y", posy);
	widget->setProperty("CSQT_width", 300);
	widget->setProperty("CSQT_height", 200);
	if (!channel.isEmpty())
		widget->setProperty("CSQT_objectName", channel);
	widget->applyInternalProperties();
	registerWidget(widget);

	// Containers are always created at the back, so existing widgets are
	// above them and can be assigned to a tab simply by being placed inside.
	const int index = m_widgets.indexOf(widget);
	if (index > 0) {
		m_widgets.move(index, 0);
		if (index < editWidgets.size())
			editWidgets.move(index, 0);
		for (QuteWidget *w : m_widgets)
			w->raise();
		for (FrameWidget *frame : editWidgets)
			frame->raise();
	}

	recomputeTabMembership();
	widgetChanged();
	if (getOpenProperties())
		widget->openProperties();
	markHistory();
	return widget->getUuid();
}

QString WidgetLayout::createNewScope(int x, int y, QString channel)
{
    QString uuid;
    bool dialog;
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    if (channel.isEmpty()) {
        channel = "scope" + QString::number(m_widgets.size());
        dialog = true;
    } else {
        dialog = false;
    }
    // Output channel 1 is the default (see QuteScope channel box)
    uuid = createScope(posx, posy, 350, 150, "scope", 2.0, 1);
    widgetChanged();
    if (dialog && getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewSpectrogram(int x, int y, QString channel)
{
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    const QString uuid = createSpectrogram(posx, posy, 500, 300, channel);
    widgetChanged();
    if (getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

QString WidgetLayout::createNewSpectrograph(int x, int y, QString channel)
{
    const qreal posx = WidgetUi::pixelsToPoints(this, x >= 0 ? x : currentPosition.x());
    const qreal posy = WidgetUi::pixelsToPoints(this, y >= 0 ? y : currentPosition.y());
    deselectAll();
    const QString uuid = createSpectrograph(posx, posy, 500, 220, channel);
    widgetChanged();
    if (getOpenProperties()) {
        m_widgets.last()->openProperties();
    }
    markHistory();
    return uuid;
}

void WidgetLayout::clearWidgets()
{
    // Removing a widget also removes an embedded picture it owned, unless
    // another widget still refers to the same <CsFileB> entry.
    QStringList embeddedNames;
    for (QuteWidget *widget : m_widgets) {
        const QString name = widget->property("CSQT_embedded").toString();
        if (!name.isEmpty() && !embeddedNames.contains(name))
            embeddedNames << name;
    }
    clearWidgetLayout();
    for (const QString &name : embeddedNames)
        removeEmbeddedFile(name);
    widgetChanged();
}

void WidgetLayout::clearWidgetLayout()
{
    //   qDebug("WidgetLayout::clearWidgetLayout()");
    // Drop the badge frames before their widgets go away; a reload rebuilds
    // the overlay when it finishes.
    if (m_namePeekOverlay != nullptr) {
        static_cast<NamePeekOverlay *>(m_namePeekOverlay)->clear();
        m_namePeekOverlay->hide();
    }
    widgetsMutex.lock();
    m_activeWidgets = 0;
    // A hovered widget is about to leave the panel; clear it before retiring
    // the widgets so later highlight updates never touch a retired/deleted
    // widget.
    m_hoveredWidget = nullptr;
    // Retire the widgets instead of deleting them: the Csound performance
    // thread may still be reading them through the published channel snapshot.
    // They are actually freed by pruneRetiredWidgets() when no performance is
    // running (see engineStopped()).
    foreach (QuteWidget *widget, m_widgets) {
        retireWidgetLocked(widget);
    }
    m_widgets.clear();
    channelNameToWidgets.clear();
    m_widgetNameToWidget.clear();
    foreach (FrameWidget *frame, editWidgets) {
        //     qDebug("WidgetLayout::clearWidgetLayout() removed editWidget");
        retireFrameLocked(frame);
    }
    editWidgets.clear();
    consoleWidgets.clear();
    graphWidgets.clear();
    scopeWidgets.clear();
    spectrogramWidgets.clear();
    spectrographWidgets.clear();
    waveformWidgets.clear();
    if (!m_loadingWidgets) {
        publishChannelSnapshotLocked();
    }
    widgetsMutex.unlock();
}


QStringList WidgetLayout::getUuids()
{   QStringList uuids = QStringList();
    for (int i=0; i<m_widgets.size(); i++) {
        uuids.append( m_widgets[i]->getUuid() );
    }
    return uuids;
}

QStringList WidgetLayout::listProperties(QString widgetid)
{

    QStringList prop_names = QStringList();
    for (int i = 0; i < m_widgets.size(); i++) {
        if ( (m_widgets[i]->getUuid() == widgetid) || (m_widgets[i]->getChannelName() == widgetid) ) {
            QList<QByteArray> props= m_widgets[i]->dynamicPropertyNames();

            foreach (QByteArray prop, props) {
                prop_names << QString(prop);
            }
            return prop_names;

        }
    }
    return QStringList();

}


bool WidgetLayout::destroyWidget(QString widgetid)
{
    for (int i = 0; i < m_widgets.size(); i++) {
        if ( (m_widgets[i]->getUuid() == widgetid) || (m_widgets[i]->getChannelName() == widgetid) ) {
            // is it necessary to use widgetsMutex.lock(); / unlock?
            deleteWidget(m_widgets[i]);
            markHistory();  // is it necessary here? probably yes, possible to undo
            return true;
        }
    }

    return false;
}

void WidgetLayout::propertiesDialog()
{
    QDialog *dialog = new QDialog(this);
    dialog->resize(380, 250);
    dialog->setModal(true);
    dialog->setWindowTitle("Widget Panel");
    QGridLayout *layout = new QGridLayout(dialog);
    QLabel *label = new QLabel(dialog);
    label->setText(tr("Background"));
    label->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    layout->addWidget(label, 0, 0, Qt::AlignRight|Qt::AlignVCenter);
    bgButton = new QPushButton(dialog);
    QPixmap pixmap = QPixmap(64,64);
    QColor color = property("CSQT_bgcolor").value<QColor>();
    if (!color.isValid()) {
        color = m_contained ? parentWidget()->palette().button().color()
                            : this->palette().button().color();
    }
    bgButton->setProperty("CSQT_color",QVariant(color));
    pixmap.fill(color);
    bgButton->setIcon(pixmap);
    layout->addWidget(bgButton, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);

    label = new QLabel(dialog);
    label->setText(tr("Foreground"));
    label->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    layout->addWidget(label, 1, 0, Qt::AlignRight|Qt::AlignVCenter);
    fgButton = new QPushButton(dialog);
    QColor foreground = property("CSQT_defaultForeground").value<QColor>();
    if (!foreground.isValid())
        foreground = QColor("#202020");
    fgButton->setProperty("CSQT_color", QVariant(foreground));
    pixmap.fill(foreground);
    fgButton->setIcon(pixmap);
    layout->addWidget(fgButton, 1, 1, Qt::AlignLeft|Qt::AlignVCenter);

    label = new QLabel(tr("Zoom"));
    label->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    layout->addWidget(label, 2, 0, Qt::AlignRight|Qt::AlignVCenter);
    zoomSpin = new CompactDoubleSpinBox(dialog);
    zoomSpin->setRange(25.0, 400.0);
    zoomSpin->setSingleStep(10.0);
    zoomSpin->setDecimals(0);
    zoomSpin->setSuffix(u" %"_s);
    zoomSpin->setValue(property("CSQT_zoom").isValid()
                       ? property("CSQT_zoom").toDouble() : 100.0);
    zoomSpin->setToolTip(tr("Startup magnification of this panel, multiplied "
                            "with the global widget scale."));
    layout->addWidget(zoomSpin, 2, 1, Qt::AlignLeft|Qt::AlignVCenter);

    label = new QLabel(tr("Mouse support via chnget"), dialog);
    label->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    layout->addWidget(label, 3, 0, Qt::AlignRight|Qt::AlignVCenter);
    mouseChngetSupportComboBox = new QComboBox(dialog);
    mouseChngetSupportComboBox->addItem(
                tr("Detect at start"), int(MouseChngetSupport::DetectAtStart));
    mouseChngetSupportComboBox->addItem(
                tr("Disabled"), int(MouseChngetSupport::Disabled));
    mouseChngetSupportComboBox->addItem(
                tr("Always"), int(MouseChngetSupport::Always));
    int chngetModeIndex = mouseChngetSupportComboBox->findData(
                int(m_mouseChngetSupport));
    if (chngetModeIndex < 0)
        chngetModeIndex = 0;
    mouseChngetSupportComboBox->setCurrentIndex(chngetModeIndex);
    mouseChngetSupportComboBox->setToolTip(
                tr("Controls whether the _Mouse* channels are available through "
                   "the chnget opcode. Detect at start scans the document for "
                   "chnget \"_Mouse*\" usages before playing."));
    layout->addWidget(mouseChngetSupportComboBox, 3, 1, 1, 3,
                      Qt::AlignLeft|Qt::AlignVCenter);

    contextMenuInPerformanceCheckBox = new QCheckBox(
                tr("Enable Context Menu in Performance"), dialog);
    contextMenuInPerformanceCheckBox->setChecked(m_contextMenuInPerformance);
    contextMenuInPerformanceCheckBox->setToolTip(
                tr("When disabled, right-clicking the widget panel during "
                   "performance does not open the context menu, so the right "
                   "mouse button can be read through the _MouseBut2 channel."));
    layout->addWidget(contextMenuInPerformanceCheckBox, 4, 0, 1, 4,
                      Qt::AlignLeft|Qt::AlignVCenter);

    QPushButton *applyButton = new QPushButton(tr("Apply"));
    layout->addWidget(applyButton, 5, 1, Qt::AlignCenter|Qt::AlignVCenter);
    QPushButton *cancelButton = new QPushButton(tr("Cancel"));
    layout->addWidget(cancelButton, 5, 2, Qt::AlignCenter|Qt::AlignVCenter);
    QPushButton *acceptButton = new QPushButton(tr("Ok"));
    layout->addWidget(acceptButton, 5, 3, Qt::AlignCenter|Qt::AlignVCenter);
    connect(acceptButton, SIGNAL(released()), dialog, SLOT(accept()));
    connect(dialog, SIGNAL(accepted()), this, SLOT(applyProperties()));
    connect(applyButton, SIGNAL(released()), this, SLOT(applyProperties()));
    connect(cancelButton, SIGNAL(released()), dialog, SLOT(close()));
    connect(bgButton, SIGNAL(released()), this, SLOT(selectBgColor()));
    connect(fgButton, SIGNAL(released()), this, SLOT(selectFgColor()));
    dialog->exec();
}

void WidgetLayout::applyProperties()
{
    QColor color = bgButton->property("CSQT_color").value<QColor>();
    setBackground(true, color);
    QColor foreground = fgButton->property("CSQT_color").value<QColor>();
    if (foreground.isValid())
        setProperty("CSQT_defaultForeground", foreground);
    if (zoomSpin != nullptr) {
        const qreal zoom = qBound(25.0, zoomSpin->value(), 400.0);
        setProperty("CSQT_zoom", zoom);
        if (!qFuzzyCompare(m_panelZoom, zoom / 100.0)) {
            m_panelZoom = zoom / 100.0;
            applyZoom();
        }
        rememberPanelZoom();
    }
    if (mouseChngetSupportComboBox != nullptr) {
        const MouseChngetSupport mode = static_cast<MouseChngetSupport>(
                    mouseChngetSupportComboBox->currentData().toInt());
        if (mode != m_mouseChngetSupport) {
            m_mouseChngetSupport = mode;
            setModified(true);
        }
    }
    if (contextMenuInPerformanceCheckBox != nullptr
            && m_contextMenuInPerformance
                != contextMenuInPerformanceCheckBox->isChecked()) {
        m_contextMenuInPerformance =
                contextMenuInPerformanceCheckBox->isChecked();
        setModified(true);
    }
    widgetChanged();
    mouseBut2 = 0;  // Button un clicked is not propagated after opening the edit dialog. Do it artificially here
}

void WidgetLayout::selectBgColor()
{
    QColor current = property("CSQT_bgcolor").value<QColor>();
    if (!current.isValid()) {
        current = m_contained ? parentWidget()->palette().button().color()
                              : this->palette().button().color();
    }
    QColor color = QColorDialog::getColor(current, this);
    if (color.isValid()) {
        bgButton->setProperty("CSQT_color",QVariant(color));
        QPixmap pixmap(64,64);
        pixmap.fill(color);
        bgButton->setIcon(pixmap);
    }
}

void WidgetLayout::selectFgColor()
{
    QColor current = property("CSQT_defaultForeground").value<QColor>();
    if (!current.isValid())
        current = QColor("#202020");
    QColor color = QColorDialog::getColor(current, this);
    if (color.isValid()) {
        fgButton->setProperty("CSQT_color", QVariant(color));
        QPixmap pixmap(64, 64);
        pixmap.fill(color);
        fgButton->setIcon(pixmap);
    }
}

void WidgetLayout::alignLeft()
{
    int leftmost = 99999;
    if (m_editMode) {
        widgetsMutex.lock();
        int size = editWidgets.size();
        for (int i = 0; i < size ; i++) { // First find leftmost
            if (editWidgets[i]->isSelected())
                leftmost =  qMin(leftmost, editWidgets[i]->x());
        }
        if(leftmost == 99999) {
            // no widgets selected

            widgetsMutex.unlock();
            return;
        }
        for (int i = 0; i < size ; i++) { // Then put all x values to that
            if (editWidgets[i]->isSelected()) {
                editWidgets[i]->move(leftmost, editWidgets[i]->y());
                m_widgets[i]->move(leftmost, editWidgets[i]->y());
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::alignRight()
{
    int rightmost = -1;
    if (m_editMode) {
        widgetsMutex.lock();
        int size = editWidgets.size();
        for (int i = 0; i < size ; i++) { // First find leftmost
            if (editWidgets[i]->isSelected())
                rightmost = qMax(rightmost, editWidgets[i]->x() + editWidgets[i]->width());
        }
        if(rightmost < 0) {
            // no widgets selected
            widgetsMutex.unlock();
            return;
        }
        for (int i = 0; i < size ; i++) { // Then put all x values to that
            if (editWidgets[i]->isSelected()) {
                int x = rightmost - editWidgets[i]->width();
                editWidgets[i]->move(x, editWidgets[i]->y());
                m_widgets[i]->move(x, editWidgets[i]->y());
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::alignTop()
{
    int top = 99999;
    if (m_editMode) {
        widgetsMutex.lock();
        int size = editWidgets.size();
        for (int i = 0; i < size ; i++) { // First find uppermost
            if (editWidgets[i]->isSelected())
                top = editWidgets[i]->y() < top ? editWidgets[i]->y(): top;
        }
        if(top == 99999) {
            // no widgets selected
            widgetsMutex.unlock();
            return;
        }
        for (int i = 0; i < size ; i++) { // Then put all y values to that
            if (editWidgets[i]->isSelected()) {
                editWidgets[i]->move(editWidgets[i]->x(), top);
                m_widgets[i]->move(editWidgets[i]->x(), top);
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::alignBottom()
{
    int bottom = -1;
    if (m_editMode) {
        widgetsMutex.lock();
        int size = editWidgets.size();
        for (int i = 0; i < size ; i++) {
            if (editWidgets[i]->isSelected())
                bottom = qMax(bottom, editWidgets[i]->y()+editWidgets[i]->height());
        }
        if(bottom < 0) {
            // no widgets selected
            widgetsMutex.unlock();
            return;
        }
        for (int i = 0; i < size ; i++) {
            if (editWidgets[i]->isSelected()) {
                int y = bottom - editWidgets[i]->height();
                editWidgets[i]->move(editWidgets[i]->x(), y);
                m_widgets[i]->move(editWidgets[i]->x(), y);
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::sendToBack()
{
    if (!m_editMode)
        return;

    QVector<QuteWidget *> selWidgets;
    QVector<FrameWidget *> selFrames;
    widgetsMutex.lock();
    for (int i = 0; i < qMin(m_widgets.size(), editWidgets.size()); ++i) {
        if (editWidgets[i]->isSelected()) {
            selWidgets.append(m_widgets[i]);
            selFrames.append(editWidgets[i]);
        }
    }
    if (selWidgets.isEmpty()) {
        widgetsMutex.unlock();
        return;
    }
    for (int i = m_widgets.size() - 1; i >= 0; --i) {
        if (editWidgets[i]->isSelected()) {
            m_widgets.removeAt(i);
            editWidgets.removeAt(i);
        }
    }
    // Put the selection at the bottom (front of the bottom->top list).
    for (int k = selWidgets.size() - 1; k >= 0; --k) {
        m_widgets.prepend(selWidgets[k]);
        editWidgets.prepend(selFrames[k]);
    }
    // Restack bottom -> top; frames are raised last so they stay above widgets.
    for (QuteWidget *w : m_widgets) w->raise();
    for (FrameWidget *f : editWidgets) f->raise();
    widgetsMutex.unlock();
    raiseSelectedFrames();

    markHistory();
    setModified(true);
}

void WidgetLayout::sendBackward()
{
    if (!m_editMode)
        return;

    bool changed = false;
    widgetsMutex.lock();
    const int count = qMin(m_widgets.size(), editWidgets.size());
    // Move selected widgets one position toward the bottom, preserving their
    // relative order. Selected neighbours stay together as a block.
    for (int i = 1; i < count; ++i) {
        if (editWidgets[i]->isSelected() && !editWidgets[i - 1]->isSelected()) {
            m_widgets.swapItemsAt(i, i - 1);
            editWidgets.swapItemsAt(i, i - 1);
            changed = true;
        }
    }
    if (changed) {
        for (QuteWidget *w : m_widgets) w->raise();
        for (FrameWidget *f : editWidgets) f->raise();
    }
    widgetsMutex.unlock();
    if (!changed)
        return;
    raiseSelectedFrames();
    markHistory();
    setModified(true);
}

void WidgetLayout::bringForward()
{
    if (!m_editMode)
        return;

    bool changed = false;
    widgetsMutex.lock();
    const int count = qMin(m_widgets.size(), editWidgets.size());
    // Move selected widgets one position toward the front, preserving their
    // relative order. Selected neighbours stay together as a block.
    for (int i = count - 2; i >= 0; --i) {
        if (editWidgets[i]->isSelected() && !editWidgets[i + 1]->isSelected()) {
            m_widgets.swapItemsAt(i, i + 1);
            editWidgets.swapItemsAt(i, i + 1);
            changed = true;
        }
    }
    if (changed) {
        for (QuteWidget *w : m_widgets) w->raise();
        for (FrameWidget *f : editWidgets) f->raise();
    }
    widgetsMutex.unlock();
    if (!changed)
        return;
    raiseSelectedFrames();
    markHistory();
    setModified(true);
}

void WidgetLayout::sendToFront()
{
    if (!m_editMode)
        return;

    QVector<QuteWidget *> selWidgets;
    QVector<FrameWidget *> selFrames;
    widgetsMutex.lock();
    for (int i = 0; i < qMin(m_widgets.size(), editWidgets.size()); ++i) {
        if (editWidgets[i]->isSelected()) {
            selWidgets.append(m_widgets[i]);
            selFrames.append(editWidgets[i]);
        }
    }
    if (selWidgets.isEmpty()) {
        widgetsMutex.unlock();
        return;
    }
    for (int i = m_widgets.size() - 1; i >= 0; --i) {
        if (editWidgets[i]->isSelected()) {
            m_widgets.removeAt(i);
            editWidgets.removeAt(i);
        }
    }
    // Put the selection on top (end of the bottom->top list).
    for (QuteWidget *w : selWidgets) m_widgets.append(w);
    for (FrameWidget *f : selFrames) editWidgets.append(f);
    // Restack bottom -> top; frames are raised last so they stay above widgets.
    for (QuteWidget *w : m_widgets) w->raise();
    for (FrameWidget *f : editWidgets) f->raise();
    widgetsMutex.unlock();
    raiseSelectedFrames();

    markHistory();
    setModified(true);
}


void WidgetLayout::distributeHorizontal()
{
    if (m_editMode) {
        int spacing, emptySpace, max = -9999, min = 9999, widgetWidth = 0;
        int num = 0;
        QVector<int> order;
        widgetsMutex.lock();
        for (int i = 0; i < editWidgets.size() ; i++) { // First check free space
            if (editWidgets[i]->isSelected()) {
                widgetWidth += editWidgets[i]->width();
                num++;
                if (min > editWidgets[i]->x()) { // Left most widget
                    min = editWidgets[i]->x();
                    order.prepend(i);
                }
                if (max < editWidgets[i]->x() + editWidgets[i]->width()) { // Right most widget
                    max = editWidgets[i]->x() + editWidgets[i]->width();
                    if (!order.contains(i))
                        order.append(i);
                }
                if (!order.contains(i)) {
                    int j = 0;
                    while (j < order.size()) {
                        if (editWidgets[order[j]]->x() > editWidgets[i]->x()) {
                            break;
                        }
                        j++;
                    }
                    order.insert(j++, i);
                }
            }
        }
        if (num < 3) {
            widgetsMutex.unlock();  // do nothing for less than three selected
            return;
        }
        emptySpace = max - min - widgetWidth;
        int accum = min;
        for (int i = 1; i < order.size() - 1 ; i++) { // Don't touch first and last
            spacing = emptySpace / (num- i);
            emptySpace -= spacing;
            accum += spacing + editWidgets[order[i-1]]->width();
            editWidgets[order[i]]->move(accum, editWidgets[order[i]]->y());
            m_widgets[order[i]]->move(accum, editWidgets[order[i]]->y());
            syncWidgetPosition(m_widgets[order[i]]);
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::distributeVertical()
{
    if (m_editMode) {
        int spacing, emptySpace, max = -9999, min = 9999, widgetHeight = 0;
        int num = 0;
        QVector<int> order;
        widgetsMutex.lock();
        for (int i = 0; i < editWidgets.size() ; i++) { // First check free space
            if (editWidgets[i]->isSelected()) {
                num++;
                widgetHeight += editWidgets[i]->height();
                if (min > editWidgets[i]->y()) { // Bottom widget
                    min = editWidgets[i]->y();
                    order.prepend(i);
                }
                if (max < editWidgets[i]->y() + editWidgets[i]->height()) { // Topmost widget
                    max = editWidgets[i]->y() + editWidgets[i]->height();
                    if (!order.contains(i))
                        order.append(i);
                }
                if (!order.contains(i)) {
                    int j = 0;
                    while (j < order.size()) {
                        if (editWidgets[order[j]]->y() > editWidgets[i]->y()) {
                            break;
                        }
                        j++;
                    }
                    order.insert(j++, i);
                }
            }
        }
        if (num < 3) {
            widgetsMutex.unlock();  // do nothing for less than three selected
            return;
        }
        emptySpace = max - min - widgetHeight;
        //    qDebug() << "WidgetLayout::distributeHorizontal " << emptySpace <<  "---" << order;
        int accum = min;
        for (int i = 1; i < order.size() - 1 ; i++) { // Don't touch first and last
            spacing = emptySpace / (num - i);
            emptySpace -= spacing;
            accum += spacing + editWidgets[order[i-1]]->height();
            editWidgets[order[i]]->move(editWidgets[order[i]]->x(), accum);
            m_widgets[order[i]]->move(editWidgets[order[i]]->x(), accum);
            syncWidgetPosition(m_widgets[order[i]]);
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::alignCenterHorizontal()
{
    if (m_editMode) {
        int center = 0, min = 9999;
        widgetsMutex.lock();
        for (int i = 0; i < editWidgets.size() ; i++) { // First find center
            if (editWidgets[i]->isSelected()) {
                if (min > editWidgets[i]->y()) { // Upper widget
                    min = editWidgets[i]->y();
                    center = editWidgets[i]->x() + (editWidgets[i]->width()/2);
                }
            }
        }
        for (int i = 0; i < editWidgets.size() ; i++) {
            if (editWidgets[i]->isSelected()) {
                int newx = center -  (editWidgets[i]->width()/2);
                editWidgets[i]->move(newx, editWidgets[i]->y());
                m_widgets[i]->move(newx, m_widgets[i]->y());
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::alignCenterVertical()
{
    if (m_editMode) {
        int center = 0, min = 9999;
        widgetsMutex.lock();
        for (int i = 0; i < editWidgets.size() ; i++) { // First find center
            if (editWidgets[i]->isSelected()) {
                if (min > editWidgets[i]->x()) { // Leftmost widget
                    min = editWidgets[i]->x();
                    center = editWidgets[i]->y() + (editWidgets[i]->height()/2);
                }
            }
        }
        for (int i = 0; i < editWidgets.size() ; i++) {
            if (editWidgets[i]->isSelected()) {
                int newy = center -  (editWidgets[i]->height()/2);
                editWidgets[i]->move(editWidgets[i]->x(), newy);
                m_widgets[i]->move(m_widgets[i]->x(), newy);
                syncWidgetPosition(m_widgets[i]);
            }
        }
        widgetsMutex.unlock();
        markHistory();
        setModified(true);
    }
}

void WidgetLayout::keyPressEvent(QKeyEvent *event)
{
    int key = event->key();
    if(m_editMode) {
        int quant = (event->modifiers() & Qt::AltModifier) ? 1 : 5;
        // Keyboard-created widgets appear at the mouse pointer when it is over
        // the visible panel; otherwise use the last context-menu position.
        const QPoint cursorGlobal = QCursor::pos();
        QWidget *panelSurface = this;
        for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
             ancestor = ancestor->parentWidget()) {
            if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
                panelSurface = scrollArea->viewport();
                break;
            }
        }
        const QRect panelRect(panelSurface->mapToGlobal(QPoint(0, 0)),
                              panelSurface->size());
        const QPoint newPos = panelRect.contains(cursorGlobal)
                ? mapFromGlobal(cursorGlobal) : currentPosition;
        const bool plainKey = (event->modifiers()
                               & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0;
        const bool noMods = event->modifiers() == Qt::NoModifier;
        switch(key) {
        case Qt::Key_Escape:
            // Escape clears the selection and any widget-derived line
            // highlights while editing the panel.
            setHoveredWidget(nullptr);
            this->deselectAll();
            emit editingEscapePressed();
            event->accept();
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter: {
            // With exactly one widget selected, Enter opens its properties dialog.
            const QList<QuteWidget *> selected = getSelectedWidgets();
            if (selected.size() == 1) {
                selected.first()->openProperties();
                event->accept();
                return;
            }
            break;
        }
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down: {
            const Qt::KeyboardModifiers mods = event->modifiers();
            const bool resize = (mods & Qt::ShiftModifier)
                    && !(mods & (Qt::ControlModifier | Qt::MetaModifier));
            const int step = WidgetUi::pointsToPixels(this, quant);
            int hx = 0;
            int vy = 0;
            if (key == Qt::Key_Left) hx = -step;
            else if (key == Qt::Key_Right) hx = step;
            else if (key == Qt::Key_Up) vy = -step;
            else vy = step;
            if (resize)
                this->resizeSelected(hx, vy, step);
            else
                this->moveSelected(hx, vy, step);
            event->accept();
            return;
        }
        case Qt::Key_S:
            if (plainKey) {
                if (event->modifiers() & Qt::ShiftModifier)
                    this->createNewScope(newPos.x(), newPos.y());
                else
                    this->createNewSlider(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_K:
            if (noMods) {
                this->createNewKnob(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_B:
            if (noMods) {
                this->createNewButton(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_P:
            if (noMods) {
                this->createNewSpinBox(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_U:
            if (noMods) {
                this->createNewScrollNumber(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_C:
            if (noMods) {
                this->createNewMeter(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_T:
            if (noMods) {
                this->createNewTableDisplay(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_G:
            if (plainKey && (event->modifiers() & Qt::ShiftModifier)) {
                this->createNewGraph(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_F:
            if (plainKey && (event->modifiers() & Qt::ShiftModifier)) {
                this->createNewSpectrogram(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_R:
            if (plainKey && (event->modifiers() & Qt::ShiftModifier)) {
                this->createNewSpectrograph(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_W:
            if (plainKey && (event->modifiers() & Qt::ShiftModifier)) {
                this->createNewWaveform(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_L:
            if (plainKey) {
                if (event->modifiers() & Qt::ShiftModifier)
                    this->createNewLineEdit(newPos.x(), newPos.y());
                else
                    this->createNewLabel(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_V:
            if (plainKey) {
                this->createNewVUMeter(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_I:
            if (plainKey) {
                this->createNewImage(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_X:
            if (plainKey) {
                this->createNewCheckBox(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_M:
            if (plainKey) {
                this->createNewMenu(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_D:
            if (plainKey) {
                this->createNewDisplay(newPos.x(), newPos.y());
                event->accept();
                return;
            }
            break;
        case Qt::Key_A:
            if(event->modifiers() & Qt::ControlModifier) {
                this->selectAll();
                event->accept();
                return;
            }
        }

    }

    if (!event->isAutoRepeat() || m_repeatKeys) {
        QString keyText = event->text();
        if (key == Qt::Key_D && (event->modifiers() & Qt::ControlModifier )) {
            // TODO why is this necessary? The shortcut from the duplicate
            // action in the main app is not working!
            this->duplicate();
            event->accept();
            return;
        }

        //    if (event->key() == Qt::Key_X && (event->modifiers() & Qt::ControlModifier )) {
        //      this->cut();
        //      event->accept();
        //      return;
        //    }
        //    else if (event->key() == Qt::Key_C && (event->modifiers() & Qt::ControlModifier )) {
        //      this->copy();
        //      event->accept();
        //      return;
        //    }
        //    else if (event->key() == Qt::Key_V && (event->modifiers() & Qt::ControlModifier )) {
        //      this->paste();
        //      event->accept();
        //      return;
        //    }
        if (key == Qt::Key_Delete || key == Qt::Key_Backspace) {
            this->deleteSelected();
            event->accept();
            return;
        }
        //    else if (event->matches(QKeySequence::Undo)) {
        //      this->undo();
        //      event->accept();
        //    }
        //    else if (event->matches(QKeySequence::Redo)) {
        //      this->redo();
        //      event->accept();
        //    }
        else { //else if (key != "") {
            //      qDebug() << "WidgetLayout::keyPressEvent" <convolve< key;
            //           appendMessage(key);
            QWidget::keyPressEvent(event); // Propagate event if not used
            if (!keyText.isEmpty()) {
                int key = static_cast<int>( keyText[0].toLatin1() ); // if simple character send ASCII code
                emit keyPressed(key);
            } else {
                emit keyPressed(event->key()); // else send keycode and let CsoundEngine process it
            }
            //      event->accept();
        }
    }
}

void WidgetLayout::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat() || m_repeatKeys) {
        QString keyText = event->text();
        int key = -1;
        if (!keyText.isEmpty()) {
            key = (int) keyText[0].toLatin1(); // if simple character send ASCII code
        } else {
            key = event->key();
        }
        emit keyReleased(key);
    }
    QWidget::keyReleaseEvent(event); // Propagate event
}

// Ctrl+wheel belongs to the widget under the pointer when that widget has its
// own plot zoom; elsewhere it zooms the widget panel. The decision is locked
// for the whole gesture (see handleWheelZoomEvent) so pointer movement cannot
// switch targets mid-zoom.
static constexpr int WheelZoomGestureMs = 250;

static bool hasPanelZoomModifiers(QWheelEvent *event)
{
    const Qt::KeyboardModifiers mods = event->modifiers();
    return (mods & Qt::ControlModifier)
            && !(mods & (Qt::AltModifier | Qt::MetaModifier));
}

static QWidget *zoomWheelTargetFor(QObject *watched,
                                   const QPointF &globalPosition)
{
    // Prefer the actual wheel receiver: it is authoritative for synthetic and
    // real events. Fall back to the widget under the global cursor when the
    // event is delivered to a non-widget object.
    QWidget *start = qobject_cast<QWidget *>(watched);
    if (start == nullptr)
        start = QApplication::widgetAt(globalPosition.toPoint());
    for (QWidget *widget = start; widget != nullptr;
         widget = widget->parentWidget()) {
        if (qobject_cast<SpectrographView *>(widget) != nullptr
                || qobject_cast<SpectrogramView *>(widget) != nullptr
                || qobject_cast<QuteTableWidget *>(widget) != nullptr) {
            return widget;
        }
    }
    return nullptr;
}

void WidgetLayout::resetWheelZoomGesture()
{
    m_wheelZoomTarget = WheelZoomTarget::None;
    m_wheelZoomWidgetTarget.clear();
    m_wheelZoomGestureTimer.invalidate();
}

bool WidgetLayout::handleWheelZoomEvent(QObject *watched, QWheelEvent *event)
{
    if (m_forwardingWheelZoom || !hasPanelZoomModifiers(event))
        return false;

    bool onPanel = false;
    const QWidget *panelParent = parentWidget();
    for (const QObject *ancestor = watched; ancestor != nullptr;
         ancestor = ancestor->parent()) {
        if (ancestor == this || ancestor == panelParent) {
            onPanel = true;
            break;
        }
    }
    if (!onPanel)
        return false;

    if (m_wheelZoomTarget != WheelZoomTarget::None) {
        const bool lostWidget = m_wheelZoomTarget == WheelZoomTarget::Widget
                && m_wheelZoomWidgetTarget.isNull();
        if (lostWidget || !m_wheelZoomGestureTimer.isValid()
                || m_wheelZoomGestureTimer.elapsed() > WheelZoomGestureMs) {
            resetWheelZoomGesture();
        }
    }
    if (m_wheelZoomTarget == WheelZoomTarget::None) {
        if (QWidget *target = zoomWheelTargetFor(watched, event->globalPosition())) {
            m_wheelZoomTarget = WheelZoomTarget::Widget;
            m_wheelZoomWidgetTarget = target;
        } else {
            m_wheelZoomTarget = WheelZoomTarget::Panel;
        }
    }
    m_wheelZoomGestureTimer.restart();

    bool consume = false;
    if (m_wheelZoomTarget == WheelZoomTarget::Widget) {
        QWidget *target = m_wheelZoomWidgetTarget.data();
        QWidget *receiver = qobject_cast<QWidget *>(watched);
        const bool direct = target != nullptr && receiver != nullptr
                && (receiver == target || target->isAncestorOf(receiver));
        if (direct) {
            consume = false; // let the widget handle its own plot zoom
        } else if (target != nullptr) {
            // The pointer drifted off the widget during the same gesture:
            // forward the event so the locked target keeps zooming.
            const QPointF localPos =
                    target->mapFromGlobal(event->globalPosition().toPoint());
            QWheelEvent forwarded(localPos, event->globalPosition(),
                                  event->pixelDelta(), event->angleDelta(),
                                  event->buttons(), event->modifiers(),
                                  event->phase(), event->inverted());
            m_forwardingWheelZoom = true;
            QCoreApplication::sendEvent(target, &forwarded);
            m_forwardingWheelZoom = false;
            consume = true;
        } else {
            m_wheelZoomTarget = WheelZoomTarget::Panel;
            zoomFromWheel(event);
            consume = true;
        }
    } else {
        zoomFromWheel(event);
        consume = true;
    }

    if (event->phase() == Qt::ScrollEnd)
        resetWheelZoomGesture();
    return consume;
}

void WidgetLayout::wheelEvent(QWheelEvent *event)
{
    // Ctrl+wheel over the panel background changes the panel magnification.
    // Widgets that use the wheel (sliders, spin boxes, ...) consume it
    // themselves, so this only sees the bare panel.
    if (!zoomFromWheel(event))
        QWidget::wheelEvent(event);
}

bool WidgetLayout::zoomFromWheel(QWheelEvent *event)
{
    if (!hasPanelZoomModifiers(event))
        return false;
    // Touchpads and high-resolution wheels delimit the gesture explicitly.
    if (event->phase() == Qt::ScrollEnd) {
        commitZoomVector();
        event->accept();
        return true;
    }
    if (qApp->property("csoundRunning").toBool()
            && !qApp->property("zoomWhilePlaying").toBool()) {
        return false;
    }
    int delta = event->angleDelta().y();
    if (delta == 0)
        delta = event->pixelDelta().y();
    if (delta == 0)
        return false;
    // Fine-grained, proportional zoom: one classic 120-unit wheel notch changes
    // the magnification by 3 %. High-resolution wheels and touchpads send
    // smaller deltas per event, so they zoom smoothly instead of jumping 10 %
    // per event. Clamp a single event so a large flick cannot skip the range.
    delta = qBound(-240, delta, 240);
    const qreal factor = 1.0 + 0.03 * delta / 120.0;
    wheelZoom(m_panelZoom * factor, event->phase(),
              event->globalPosition().toPoint());
    event->accept();
    return true;
}

void WidgetLayout::widgetChanged(QuteWidget* widget)
{
    if (widget != nullptr && !m_widgets.contains(widget)) {
        // The widget has been removed from the panel. Do not re-register it as
        // a controller/channel owner; just refresh the layout.
        adjustLayoutSize();
        return;
    }
    if (widget != nullptr) {
        //    widgetsMutex.lock();
        // check if this is an unknown channel
        
        int index = m_widgets.indexOf(widget);
        if (index >= 0 && editWidgets.size() > index) {
            int newx = widget->x();
            int newy = widget->y();
            int neww = widget->width();
            int newh = widget->height();
            editWidgets[index]->move(newx, newy);
            editWidgets[index]->resize(neww, newh);
            // The name/channel overlay text may have changed.
            editWidgets[index]->update();
        }
        setWidgetToolTip(widget, m_tooltips);
        setWidgetMouseTransparency(widget, m_editMode);
        //    widgetsMutex.unlock();
        int cc = widget->property("CSQT_midicc").toInt();  // Is it safe to query these here?
        int chan = widget->property("CSQT_midichan").toInt();
        registerWidgetController(widget, cc);
        registerWidgetChannel(widget, chan);
        setModified(true);
    }
    adjustLayoutSize();
}

void WidgetLayout::widgetPropertyApplied(QuteWidget* widget, const QString &property)
{
    // Focused counterpart of widgetChanged() for runtime "<channel>/<property>"
    // messages. Only the things the changed property can actually affect are
    // updated, and the document is deliberately NOT marked modified: these are
    // transient runtime changes (e.g. driven by outvalue), not edits to the file.
    int index = m_widgets.indexOf(widget);
    if (index < 0) {
        return;
    }
    if (property == "CSQT_x" || property == "CSQT_y"
            || property == "CSQT_width" || property == "CSQT_height") {
        if (editWidgets.size() > index) {
            editWidgets[index]->move(widget->x(), widget->y());
            editWidgets[index]->resize(widget->width(), widget->height());
        }
        adjustLayoutSize();
    }
    else if (property == "CSQT_objectName" || property == "CSQT_objectName2"
             || property == "CSQT_widgetName"
             || property == "CSQT_description") {
        if (property == "CSQT_objectName" || property == "CSQT_objectName2"
                || property == "CSQT_widgetName")
            configurePresetIndexWidget(widget, true);
        setWidgetToolTip(widget, m_tooltips);
        setWidgetMouseTransparency(widget, m_editMode);
        if (editWidgets.size() > index)
            editWidgets[index]->update();
    }
    else if (property == "CSQT_midicc") {
        registerWidgetController(widget, widget->property("CSQT_midicc").toInt());
    }
    else if (property == "CSQT_midichan") {
        registerWidgetChannel(widget, widget->property("CSQT_midichan").toInt());
    }
    else if (property == "CSQT_locked") {
        // Locked widgets get a dashed frame while unselected.
        if (editWidgets.size() > index) {
            editWidgets[index]->refreshFrameAppearance();
        }
    }
    else if (property == "CSQT_visible") {
        // Runtime visibility messages must not override an inactive tab.
        applyTabVisibility();
    }
}

void WidgetLayout::setHoveredWidget(QuteWidget *widget)
{
	if (m_hoveredWidget == widget)
		return;
	m_hoveredWidget = widget;
	emit widgetHovered(widget);
}

QuteWidget *WidgetLayout::hoveredWidgetFor(QObject *watched) const
{
	QWidget *widget = qobject_cast<QWidget *>(watched);
	while (widget) {
		if (auto *quteWidget = qobject_cast<QuteWidget *>(widget))
			return quteWidget;
		if (auto *frame = qobject_cast<FrameWidget *>(widget))
			return frame->getWidget();
		widget = widget->parentWidget();
	}
	return nullptr;
}

void WidgetLayout::setFocusIndicatorAppearance(bool enabled, int size,
                                              int lineWidth, int offset,
                                              const QColor &color, double opacity)
{
	s_focusEnabled = enabled;
	s_focusSize = size;
	s_focusLineWidth = lineWidth;
	s_focusOffset = offset;
	s_focusColor = color;
	s_focusOpacity = opacity;
}

void WidgetLayout::setFocusedWidget(QuteWidget *widget)
{
	if (m_focusOverlay == nullptr)
		return;
	if (m_focusedWidget == widget) {
		if (widget != nullptr && !m_editMode && s_focusEnabled) {
			const int off = qMax(0, qRound(s_focusOffset * unitScale()));
			m_focusOverlay->setGeometry(widget->geometry().adjusted(-off, -off, off, off));
			m_focusOverlay->raise();
		}
		return;
	}
	if (m_focusedWidget != nullptr) {
		QObject *previous = m_focusedWidget.data();
		if (previous != nullptr) {
			disconnect(previous, &QObject::destroyed,
			           this, &WidgetLayout::clearFocusedWidget);
		}
	}
	m_focusedWidget = widget;
	if (!m_editMode && !m_keyboardNavigationInProgress) {
		// A new externally focused widget starts at its center. A Ctrl+Arrow
		// jump keeps the intersection point computed by selectInDirection().
		m_keyboardPos = widget != nullptr ? widget->geometry().center()
		                                  : QPoint(0, 0);
		updateKeyboardPositionOverlay();
	}
	updateSelectActionsEnabled();
	if (widget == nullptr || m_editMode || !s_focusEnabled) {
		m_focusOverlay->hide();
		return;
	}
	QColor panelBackground;
	if (property("CSQT_bg").toBool())
		panelBackground = property("CSQT_bgcolor").value<QColor>();
	if (!panelBackground.isValid()) {
		QWidget *backgroundWidget = (m_contained && parentWidget() != nullptr)
		        ? parentWidget() : this;
		panelBackground = backgroundWidget->palette().color(QPalette::Window);
	}
	const QColor color = focusIndicatorColorForBackground(s_focusColor,
	                                                       panelBackground);
	m_focusOverlay->setColor(color);
	const int off = qMax(0, qRound(s_focusOffset * unitScale()));
	m_focusOverlay->setGeometry(widget->geometry().adjusted(-off, -off, off, off));
	m_focusOverlay->show();
	m_focusOverlay->raise();
	connect(widget, &QObject::destroyed, this,
	        &WidgetLayout::clearFocusedWidget);
}

void WidgetLayout::clearFocusedWidget()
{
	m_focusedWidget = nullptr;
	if (m_focusOverlay != nullptr)
		m_focusOverlay->hide();
	if (!m_editMode) {
		m_keyboardPos = QPoint(0, 0);
		updateKeyboardPositionOverlay();
	}
	updateSelectActionsEnabled();
}

void WidgetLayout::beginShiftFocus(QuteWidget *widget, QWidget *target,
                                   const QMouseEvent &event)
{
	clearShiftFocus();
	m_shiftFocus.widget = widget;
	m_shiftFocus.target = target;
	m_shiftFocus.pressEvent = new QMouseEvent(
	            QEvent::MouseButtonPress, event.position(), event.globalPosition(),
	            event.button(), event.buttons(), event.modifiers());
	m_shiftFocus.globalPos = event.globalPosition().toPoint();
	m_shiftFocus.dragging = false;
	widget->setWidgetFocus();
}

void WidgetLayout::clearShiftFocus()
{
	delete m_shiftFocus.pressEvent;
	m_shiftFocus.pressEvent = nullptr;
	m_shiftFocus.widget = nullptr;
	m_shiftFocus.target = nullptr;
	m_shiftFocus.dragging = false;
}

void WidgetLayout::onAppFocusChanged(QWidget *, QWidget *)
{
	// Tab navigation can emit a transient null/foreign focus before settling on
	// the next control. Re-check on the next event-loop turn instead of hiding
	// the indicator in the middle of the switch.
	QTimer::singleShot(0, this, [this]() {
		if (m_peekNameOverlay && window() != QApplication::activeWindow())
			setPeekNameOverlayVisible(false);
		if (m_editMode) {
			setFocusedWidget(nullptr);
			return;
		}
		QuteWidget *widget = hoveredWidgetFor(QApplication::focusWidget());
		// Only the widget that actually owns the focus counts; any panel widget
		// is acceptable, so the indicator never vanishes on an internal child.
		if (widget == nullptr || !isAncestorOf(widget)) {
			setFocusedWidget(nullptr);
			return;
		}
		setFocusedWidget(widget);
	});
}

void WidgetLayout::refreshFocusIndicator()
{
	QuteWidget *widget = m_focusedWidget.data();
	if (widget == nullptr)
		return;
	setFocusedWidget(nullptr);
	setFocusedWidget(widget);
}

void WidgetLayout::highlightWidgetChannels(QuteWidget *widget)
{
	QStringList channels;
	auto addWidget = [&channels](QuteWidget *w) {
		if (!w)
			return;
		if (!w->getChannelName().isEmpty())
			channels.append(w->getChannelName());
		if (!w->getChannel2Name().isEmpty())
			channels.append(w->getChannel2Name());
		// Widget names are also valid addresses in "<name>/<property>"
		// outvalue/invalue messages, so highlight those references too.
		if (!w->getWidgetName().isEmpty())
			channels.append(w->getWidgetName());
	};
	if (widget) {
		addWidget(widget);
	} else if (m_hoveredWidget) {
		addWidget(m_hoveredWidget.data());
	} else {
		for (QuteWidget *selected : getSelectedWidgets())
			addWidget(selected);
	}
	channels.removeDuplicates();
	emit widgetChannelsHighlightRequested(channels);
}

void WidgetLayout::highlightChannel(const QString &channel)
{
	// The cursor may be on "<channel>/<property>" or "<widgetName>/<property>".
	// The outline is for the widget, so look it up by the part before the slash.
	QString address = channel;
	const int slash = address.indexOf('/'_L1);
	if (slash > 0)
		address = address.left(slash);
	if (m_channelHighlightActive && m_channelHighlightChannel == address)
		return;
	clearChannelHighlights();
	if (address.isEmpty())
		return;

	// The layout already maintains a channel -> widgets map for value
	// distribution. Reuse it here instead of scanning every widget on each
	// hover change. Entries are cleared when widgets are added or removed.
	QList<QuteWidget *> widgets;
	{
		QMutexLocker locker(&widgetsMutex);
		auto it = channelNameToWidgets.constFind(address);
		if (it != channelNameToWidgets.constEnd()) {
			widgets = it.value();
		} else {
			// Widget names are valid addresses for property messages too. Keep
			// them out of channelNameToWidgets: that map is also used for value
			// distribution and must only contain real channels.
			auto nameIt = m_widgetNameToWidget.constFind(address);
			if (nameIt != m_widgetNameToWidget.constEnd()
					&& nameIt.value() != nullptr) {
				widgets.append(nameIt.value());
			} else {
				for (QuteWidget *widget : m_widgets) {
					if (widget
							&& (widget->getChannelName() == address
								|| widget->getChannel2Name() == address)) {
						widgets.append(widget);
					}
				}
				channelNameToWidgets.insert(address, widgets);
			}
		}
	}

	for (QuteWidget *widget : widgets) {
		if (!widget)
			continue;

		auto *frame = new QFrame(this);
		frame->setObjectName(u"channelHighlight"_s);
		frame->setAttribute(Qt::WA_TransparentForMouseEvents);
		frame->setFocusPolicy(Qt::NoFocus);
		frame->setStyleSheet(
					"QFrame { background-color: rgba(255, 200, 40, 36);"
					" border: 2px solid rgba(220, 150, 0, 230); }");
		frame->setGeometry(widget->geometry());
		frame->show();
		frame->raise();
		m_channelHighlightFrames.append(frame);
	}
	if (m_channelHighlightFrames.isEmpty())
		return;

	m_channelHighlightChannel = address;
	m_channelHighlightActive = true;
	const QPoint cursor = QCursor::pos();
	m_channelHighlightMouseInside = false;
	for (QFrame *frame : m_channelHighlightFrames) {
		if (frame->rect().contains(frame->mapFromGlobal(cursor))) {
			m_channelHighlightMouseInside = true;
			break;
		}
	}
}

void WidgetLayout::clearChannelHighlights()
{
	if (!m_channelHighlightActive && m_channelHighlightFrames.isEmpty())
		return;
	m_channelHighlightActive = false;
	m_channelHighlightChannel.clear();
	m_channelHighlightMouseInside = false;
	while (!m_channelHighlightFrames.isEmpty())
		delete m_channelHighlightFrames.takeLast();
}

bool WidgetLayout::eventFilter(QObject *watched, QEvent *event)
{
	// Interacting with the panel ends the zoom gesture, so the click hits the
	// real widgets rather than the recorded appearance.
	if (event->type() == QEvent::MouseButtonPress) {
		resetWheelZoomGesture();
		if (m_zoomVectorActive)
			commitZoomVector();
	}
	if (event->type() == QEvent::Wheel) {
		auto *wheelEvent = static_cast<QWheelEvent *>(event);
		if (!hasPanelZoomModifiers(wheelEvent)) {
			resetWheelZoomGesture();
			if (!(wheelEvent->modifiers() & Qt::ControlModifier)
			        && m_zoomVectorActive) {
				commitZoomVector();
			}
		}
	}
	if (event->type() == QEvent::Wheel
	        && handleWheelZoomEvent(watched, static_cast<QWheelEvent *>(event))) {
		return true;
	}
	if (m_shiftPressReplaying)
		return QWidget::eventFilter(watched, event);

	if ((event->type() == QEvent::ShortcutOverride
	     || event->type() == QEvent::KeyPress)
	        && handleZoomKeyEvent(watched, static_cast<QKeyEvent *>(event))) {
		return true;
	}

	// Keep the panel-level name/channel badges aligned while widgets move,
	// resize or change visibility. Only the edit frames are tracked (their
	// badges are drawn by the overlay, not by the frame itself).
	if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible()
	        && (event->type() == QEvent::Move || event->type() == QEvent::Resize
	            || event->type() == QEvent::Show
	            || event->type() == QEvent::Hide)) {
		if (watched == this) {
			m_namePeekOverlay->setGeometry(rect());
			m_namePeekOverlay->raise();
		} else if (auto *frame = qobject_cast<FrameWidget *>(watched);
		           frame != nullptr && frame->parentWidget() == this) {
			updateNameOverlayWidget(frame->getWidget());
		}
	}

	// A Shift+click outside edit mode is a focus gesture. Hold the press back
	// until we know whether it was a click or the start of a drag.
	if (!m_editMode && event->type() == QEvent::MouseButtonPress) {
		auto *press = static_cast<QMouseEvent *>(event);
		if (press->button() == Qt::LeftButton
		        && (press->modifiers() & Qt::ShiftModifier)
		        && !(press->modifiers() & Qt::ControlModifier)) {
			QuteWidget *widget = hoveredWidgetFor(watched);
			// The waveform uses Shift+drag for its selection overlay, so it
			// must receive the press instead of the focus gesture.
			if (widget != nullptr
			        && widget->getWidgetTypeID() != QuteWidgetType::WAVEFORM
			        && acceptsFocusIndicator(widget->getWidgetTypeID())) {
				beginShiftFocus(widget, qobject_cast<QWidget *>(watched), *press);
				return true;
			}
		}
	}
	if (!m_editMode && m_shiftFocus.widget != nullptr) {
		if (event->type() == QEvent::MouseMove && !m_shiftFocus.dragging) {
			auto *move = static_cast<QMouseEvent *>(event);
			if ((move->buttons() & Qt::LeftButton)
			        && (move->globalPosition().toPoint() - m_shiftFocus.globalPos)
			                   .manhattanLength() >= QApplication::startDragDistance()
			        && m_shiftFocus.target != nullptr && m_shiftFocus.pressEvent != nullptr) {
				m_shiftFocus.dragging = true;
				QMouseEvent *saved = m_shiftFocus.pressEvent;
				m_shiftFocus.pressEvent = nullptr;
				m_shiftPressReplaying = true;
				QCoreApplication::sendEvent(m_shiftFocus.target.data(), saved);
				m_shiftPressReplaying = false;
				delete saved;
			}
		} else if (event->type() == QEvent::MouseButtonRelease) {
			auto *release = static_cast<QMouseEvent *>(event);
			if (release->button() == Qt::LeftButton) {
				const bool wasDrag = m_shiftFocus.dragging;
				clearShiftFocus();
				if (!wasDrag)
					return true; // plain click: the widget must not see it
			}
		}
	}
	if (m_focusedWidget != nullptr && !m_editMode && m_focusOverlay != nullptr
	        && (event->type() == QEvent::Move || event->type() == QEvent::Resize)) {
		QuteWidget *widget = hoveredWidgetFor(watched);
		if (widget == m_focusedWidget.data()) {
			const int off = qMax(0, qRound(s_focusOffset * unitScale()));
			m_focusOverlay->setGeometry(widget->geometry().adjusted(-off, -off, off, off));
		}
	}
	if (!m_editMode && event->type() == QEvent::MouseButtonPress) {
		auto *mouseEvent = static_cast<QMouseEvent *>(event);
		if (mouseEvent->button() == Qt::LeftButton
				&& (mouseEvent->modifiers() & Qt::ControlModifier)) {
			QuteWidget *widget = hoveredWidgetFor(watched);
			if (widget != nullptr) {
				switch (widget->getWidgetTypeID()) {
				case QuteWidgetType::SPINBOX:
				case QuteWidgetType::LINEEDIT:
				case QuteWidgetType::CHECKBOX:
				case QuteWidgetType::SLIDER:
				case QuteWidgetType::KNOB:
				case QuteWidgetType::SCROLLNUMBER:
				case QuteWidgetType::BUTTON:
				case QuteWidgetType::DROPDOWN:
				case QuteWidgetType::CONTROLLER:
				case QuteWidgetType::VUMETER:
				case QuteWidgetType::DISPLAY:
					widget->resetToDefault();
					return true;
				default:
					break;
				}
			}
		}
	}
	if (m_createOverlay != nullptr && event->type() == QEvent::Resize
			&& watched == m_createOverlay->parentWidget()) {
		updateCreateOverlayGeometry();
	}
	if (event->type() == QEvent::Enter || event->type() == QEvent::Leave) {
		QuteWidget *widget = hoveredWidgetFor(watched);
		if (widget) {
			if (event->type() == QEvent::Enter) {
				setHoveredWidget(widget);
			} else if (widget == m_hoveredWidget) {
				const QRect widgetRect(widget->mapToGlobal(QPoint(0, 0)),
				                       widget->size());
				if (!widgetRect.contains(QCursor::pos()))
					setHoveredWidget(nullptr);
			}
		}
	}
	if (m_channelHighlightActive) {
		if (event->type() == QEvent::KeyPress) {
			auto *keyEvent = static_cast<QKeyEvent *>(event);
			if (keyEvent->key() == Qt::Key_Escape)
				clearChannelHighlights();
		} else if (event->type() == QEvent::MouseButtonPress) {
			clearChannelHighlights();
		} else if (event->type() == QEvent::MouseMove) {
			auto *mouseEvent = static_cast<QMouseEvent *>(event);
			const QPoint global = mouseEvent->globalPosition().toPoint();
			bool inside = false;
			for (QFrame *frame : m_channelHighlightFrames) {
				if (frame->rect().contains(frame->mapFromGlobal(global))) {
					inside = true;
					break;
				}
			}
			if (inside)
				m_channelHighlightMouseInside = true;
			else if (m_channelHighlightMouseInside)
				clearChannelHighlights();
		} else if (watched == this && event->type() == QEvent::Hide) {
			clearChannelHighlights();
		}
	}
	return QWidget::eventFilter(watched, event);
}

void WidgetLayout::mousePressEvent(QMouseEvent *event)
{
    auto evbutton = event->button();
    if (evbutton & Qt::LeftButton)
        this->setFocus(Qt::MouseFocusReason);
    if (m_editMode && (evbutton & Qt::LeftButton)) {
        beginSelection(event->globalPosition().toPoint());
    }
    mouseLock.lockForWrite();
    if (evbutton == Qt::LeftButton)
        mouseBut1 = 1;
    else if (evbutton == Qt::RightButton)
        mouseBut2 = 1;
    mouseLock.unlock();
    // Accept so the layout takes the mouse grab and receives the move/release
    // events that drive the rubber-band selection started here.
    event->accept();
    //  QWidget::mousePressEvent(event);
}

// The rubber-band overlay is reparented to the viewport while the layout is
// contained in a scroll area. Selection coordinates are kept in layout
// coordinates; translate the frame rectangle to its actual parent so it stays
// on the pointer regardless of scrolling or the hosting window geometry.
static QRect selectionFrameGeometry(const QWidget *layout, QWidget *frameParent,
                                    const QRect &layoutRect)
{
    if (frameParent == nullptr || frameParent == layout)
        return layoutRect;
    const QPoint topLeft = layout->mapTo(frameParent, layoutRect.topLeft());
    return QRect(topLeft, layoutRect.size());
}

void WidgetLayout::beginSelection(QPoint globalPos)
{
    if (!m_editMode) {
        return;
    }
    this->setFocus(Qt::MouseFocusReason);
    selectionFrame->show();
    selectionFrame->raise();
    const QPoint pos = mapFromGlobal(globalPos);
    startx = pos.x();
    starty = pos.y();
    selectionFrame->setGeometry(selectionFrameGeometry(
                this, selectionFrame->parentWidget(), QRect(startx, starty, 0, 0)));
    m_selectionPendingDeselect = false;
    deselectAll();
}

void WidgetLayout::beginWidgetSelection(QPoint globalPos)
{
    // Shift+press on a widget. Keep the current selection for now: if the
    // gesture turns out to be a click, the frame adds itself on release; if it
    // becomes a drag, continueSelection() replaces the selection.
    if (!m_editMode) {
        return;
    }
    this->setFocus(Qt::MouseFocusReason);
    selectionFrame->show();
    selectionFrame->raise();
    const QPoint pos = mapFromGlobal(globalPos);
    startx = pos.x();
    starty = pos.y();
    selectionFrame->setGeometry(selectionFrameGeometry(
                this, selectionFrame->parentWidget(), QRect(startx, starty, 0, 0)));
    m_selectionPendingDeselect = true;
}

void WidgetLayout::continueSelection(QPoint globalPos)
{
    if (m_selectionPendingDeselect) {
        m_selectionPendingDeselect = false;
        deselectAll();
    }
    const QPoint pos = mapFromGlobal(globalPos);
    const int relx = pos.x();
    const int rely = pos.y();
    const int x = qMin(startx, relx);
    const int y = qMin(starty, rely);
    const int width = qAbs(relx - startx);
    const int height = qAbs(rely - starty);
    const QRect selection(x, y, width, height);
    selectionFrame->setGeometry(selectionFrameGeometry(
                this, selectionFrame->parentWidget(), selection));
    selectionChanged(selection);
}

void WidgetLayout::endSelection()
{
    m_selectionPendingDeselect = false;
    selectionFrame->hide();
    markHistory();
}

bool WidgetLayout::focusNextPrevChild(bool next)
{
    // In edit mode Tab / Shift+Tab walk the widget selection instead of moving
    // keyboard focus.
    if (m_editMode && !m_widgets.isEmpty()) {
        selectNextWidget(next);
        return true;
    }
    // During performance, keep Tab focus inside this widget panel. Without
    // this, focus eventually escapes to the editor, docks or toolbars and the
    // focus indicator disappears.
    if (!m_editMode) {
        QVector<QWidget *> stops;
        for (QuteWidget *widget : m_widgets) {
            QWidget *control = widget != nullptr ? widget->focusableControl() : nullptr;
            if (control != nullptr && isAncestorOf(control))
                stops.append(control);
        }
        if (!stops.isEmpty()) {
            QWidget *current = QApplication::focusWidget();
            int index = stops.indexOf(current);
            // The real focus may sit on a child of the control (e.g. a scroll
            // viewport); walk up until one of our stops is reached.
            while (index < 0 && current != nullptr && current != this) {
                current = current->parentWidget();
                index = stops.indexOf(current);
            }
            if (index < 0)
                index = next ? stops.size() - 1 : 0;
            else
                index = (index + (next ? 1 : -1) + stops.size()) % stops.size();
            stops[index]->setFocus(Qt::TabFocusReason);
            return true;
        }
    }
    return QWidget::focusNextPrevChild(next);
}

void WidgetLayout::selectNextWidget(bool forward)
{
    const int count = qMin(editWidgets.size(), m_widgets.size());
    if (count == 0) {
        return;
    }
    int current = -1;
    if (forward) {
        // Next widget after the last selected one.
        for (int i = 0; i < count; ++i) {
            if (editWidgets[i]->isSelected()) {
                current = i;
            }
        }
    } else {
        // Previous widget before the first selected one.
        for (int i = count - 1; i >= 0; --i) {
            if (editWidgets[i]->isSelected()) {
                current = i;
            }
        }
    }
    int next;
    if (current < 0) {
        next = forward ? 0 : count - 1;
    } else {
        next = (current + (forward ? 1 : -1) + count) % count;
    }
    deselectAll();
    editWidgets[next]->select();
}

void WidgetLayout::updateKeyboardPositionOverlay()
{
    if (!m_debugKeyboardPos)
        return;
    if (!m_editMode && m_focusedWidget == nullptr) {
        if (m_keyboardPosOverlay != nullptr)
            m_keyboardPosOverlay->hide();
        return;
    }
    if (m_keyboardPosOverlay == nullptr)
        m_keyboardPosOverlay = new KeyboardPositionOverlay(this);
    m_keyboardPosOverlay->setPosition(m_keyboardPos);
    m_keyboardPosOverlay->show();
    m_keyboardPosOverlay->raise();
}

void WidgetLayout::updateSelectActionsEnabled()
{
    // Edit mode always has the selection actions available. Outside edit mode
    // they are active only while the focus indicator is on a widget.
    const bool jumpEnabled = m_editMode || m_focusedWidget != nullptr;
    for (QAction *act : {selectLeftAct, selectRightAct,
                         selectUpAct, selectDownAct}) {
        if (act != nullptr)
            act->setEnabled(jumpEnabled);
    }
    for (QAction *act : selectAddActs) {
        if (act != nullptr)
            act->setEnabled(m_editMode);
    }
}

void WidgetLayout::syncKeyboardPositionFromSelection()
{
    const int count = qMin(editWidgets.size(), m_widgets.size());
    QRect bounds;
    bool any = false;
    for (int i = 0; i < count; ++i) {
        if (!editWidgets[i]->isSelected())
            continue;
        const QRect r = m_widgets[i]->geometry();
        bounds = any ? bounds.united(r) : r;
        any = true;
    }
    if (any)
        m_keyboardPos = bounds.center();
    else
        m_keyboardPos = QPoint(0, 0);
    updateKeyboardPositionOverlay();
}

void WidgetLayout::selectInDirection(int dx, int dy, bool addToSelection)
{
    const int count = m_widgets.size();
    if (count == 0) {
        m_keyboardPos = QPoint(0, 0);
        updateKeyboardPositionOverlay();
        return;
    }

    QRect current;
    QuteWidget *focusedSource = nullptr;
    if (m_editMode) {
        const int editCount = qMin(editWidgets.size(), count);
        bool anySelected = false;
        for (int i = 0; i < editCount; ++i) {
            if (!editWidgets[i]->isSelected())
                continue;
            const QRect r = m_widgets[i]->geometry();
            current = anySelected ? current.united(r) : r;
            anySelected = true;
        }
        if (!anySelected) {
            // No selection: the keyboard position is the panel origin.
            m_keyboardPos = QPoint(0, 0);
            updateKeyboardPositionOverlay();
            current = rect();
        } else if (current.isEmpty()) {
            return;
        }
    } else {
        // During performance, Ctrl+arrow navigates from the widget carrying
        // the focus indicator to the next focusable widget.
        focusedSource = m_focusedWidget.data();
        if (focusedSource == nullptr)
            return;
        current = focusedSource->geometry();
        if (current.isEmpty())
            return;
    }

    // Project a band from the keyboard position in the jump direction. Its
    // cross-axis span is the selected widget's span on that axis, so the band
    // covers the full cross-section of the selection while still allowing
    // nested widgets inside a container to be reached.
    const QPoint kp = m_keyboardPos;
    const int bandMin = (dx != 0) ? current.top() : current.left();
    const int bandMax = (dx != 0) ? current.bottom() : current.right();

    int best = -1;
    QPoint bestHit = kp;
    qint64 bestDistance2 = 0;
    int bestAlong = 0;
    int bestPerp = 0;
    for (int i = 0; i < count; ++i) {
        if (m_editMode) {
            if (i >= editWidgets.size() || editWidgets[i]->isSelected())
                continue;
        } else {
            QuteWidget *candidate = m_widgets[i];
            if (candidate == nullptr || candidate == focusedSource
                    || !candidate->isVisible()
                    || candidate->focusableControl() == nullptr) {
                continue;
            }
        }
        const QRect c = m_widgets[i]->geometry();
        // Do not jump back to a parent container that encloses the current
        // selection; its child widgets remain reachable with the band.
        if (c.contains(current))
            continue;
        int along = 0;
        int perp = 0;
        QPoint hit;
        int overlapWidth = 0;
        int overlapHeight = 0;
        if (dx > 0) {
            // The candidate must start at or ahead of kp in the jump
            // direction. A widget merely enclosing kp (typically the parent
            // container of the selection) is not in the projected band.
            if (c.left() < kp.x())
                continue;
            const int y0 = qMax(c.top(), bandMin);
            const int y1 = qMin(c.bottom(), bandMax);
            if (y0 > y1)
                continue;
            overlapWidth = c.width();
            overlapHeight = y1 - y0 + 1;
            hit = QPoint(c.left(), qBound(y0, kp.y(), y1));
            along = hit.x() - kp.x();
            perp = qAbs(hit.y() - kp.y());
        } else if (dx < 0) {
            if (c.right() > kp.x())
                continue;
            const int y0 = qMax(c.top(), bandMin);
            const int y1 = qMin(c.bottom(), bandMax);
            if (y0 > y1)
                continue;
            overlapWidth = c.width();
            overlapHeight = y1 - y0 + 1;
            hit = QPoint(c.right(), qBound(y0, kp.y(), y1));
            along = kp.x() - hit.x();
            perp = qAbs(hit.y() - kp.y());
        } else if (dy > 0) {
            if (c.top() < kp.y())
                continue;
            const int x0 = qMax(c.left(), bandMin);
            const int x1 = qMin(c.right(), bandMax);
            if (x0 > x1)
                continue;
            overlapWidth = x1 - x0 + 1;
            overlapHeight = c.height();
            hit = QPoint(qBound(x0, kp.x(), x1), c.top());
            along = hit.y() - kp.y();
            perp = qAbs(hit.x() - kp.x());
        } else {
            if (c.bottom() > kp.y())
                continue;
            const int x0 = qMax(c.left(), bandMin);
            const int x1 = qMin(c.right(), bandMax);
            if (x0 > x1)
                continue;
            overlapWidth = x1 - x0 + 1;
            overlapHeight = c.height();
            hit = QPoint(qBound(x0, kp.x(), x1), c.bottom());
            along = kp.y() - hit.y();
            perp = qAbs(hit.x() - kp.x());
        }
        const qint64 overlapArea = qint64(overlapWidth) * overlapHeight;
        const int bandCrossSpan = bandMax - bandMin + 1;
        const int widgetAlongSpan = (dx != 0) ? c.width() : c.height();
        const qint64 bandSliceArea = qint64(bandCrossSpan) * widgetAlongSpan;
        if (overlapArea
                < KeyboardBandMinOverlapFraction * double(bandSliceArea)) {
            continue;
        }
        // Pick the candidate whose intersection with the band is nearest to
        // kp, not merely the one whose leading edge is first along the jump
        // direction: a widget straight below kp should beat a higher widget
        // far to the side. Tie-break by along-axis distance, then perpendicular.
        const qint64 distance2 = qint64(along) * along + qint64(perp) * perp;
        if (best < 0 || distance2 < bestDistance2
                || (distance2 == bestDistance2
                    && (along < bestAlong
                        || (along == bestAlong && perp < bestPerp)))) {
            best = i;
            bestHit = hit;
            bestDistance2 = distance2;
            bestAlong = along;
            bestPerp = perp;
        }
    }

    if (best >= 0) {
        if (m_editMode) {
            m_keyboardNavigationInProgress = true;
            if (!addToSelection)
                deselectAll();
            editWidgets[best]->select();
            m_keyboardNavigationInProgress = false;
            m_keyboardPos = bestHit;
            updateKeyboardPositionOverlay();
        } else {
            QuteWidget *target = m_widgets[best];
            // Set the indicator and keyboard position before moving Qt focus:
            // the asynchronous focus-change notification then sees the same
            // widget and leaves the intersection point intact.
            m_keyboardNavigationInProgress = true;
            setFocusedWidget(target);
            target->setWidgetFocus();
            m_keyboardNavigationInProgress = false;
            m_keyboardPos = bestHit;
            updateKeyboardPositionOverlay();
        }
    }
}

void WidgetLayout::selectThroughWidgets(QPoint globalPos)
{
    if (!m_editMode) {
        return;
    }
    const QPoint pos = mapFromGlobal(globalPos);
    // Widgets under the point, front-most first (later widgets are on top).
    QVector<int> stack;
    const int count = qMin(editWidgets.size(), m_widgets.size());
    for (int i = count - 1; i >= 0; --i) {
        if (!m_widgets[i]->editFrameVisible())
            continue;
        const QRect r(m_widgets[i]->x(), m_widgets[i]->y(),
                      m_widgets[i]->width(), m_widgets[i]->height());
        if (r.contains(pos)) {
            stack.append(i);
        }
    }
    if (stack.isEmpty()) {
        return;
    }
    int current = -1;
    for (int k = 0; k < stack.size(); ++k) {
        if (editWidgets[stack[k]]->isSelected()) {
            current = k;
            break;
        }
    }
    // First Alt+click goes one level below the front-most widget; further clicks
    // go deeper, wrapping around at the bottom.
    int next;
    if (current < 0) {
        next = (stack.size() > 1) ? 1 : 0;
    } else {
        next = (current + 1) % stack.size();
    }
    deselectAll();
    editWidgets[stack[next]]->select();
}

void WidgetLayout::updateMousePosition(const QPointF &globalPosition,
                                       const QPointF &layoutPosition)
{
    mouseLock.lockForWrite();
    mouseX = globalPosition.x();
    mouseY = globalPosition.y();
    mouseRelX = layoutPosition.x() + xOffset;
    mouseRelY = layoutPosition.y() + yOffset;
    mouseLock.unlock();
}

void WidgetLayout::setMouseButtonState(Qt::MouseButton button, bool pressed)
{
    mouseLock.lockForWrite();
    if (button == Qt::LeftButton)
        mouseBut1 = pressed ? 1 : 0;
    else if (button == Qt::RightButton)
        mouseBut2 = pressed ? 1 : 0;
    mouseLock.unlock();
}

void WidgetLayout::mouseMoveEvent(QMouseEvent *event)
{
    //  QWidget::mouseMoveEvent(event);
    if (event->buttons() & Qt::LeftButton) {
        continueSelection(event->globalPosition().toPoint());
    }
    updateMousePosition(event->globalPosition(), event->position());
}

void WidgetLayout::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() & Qt::LeftButton) {
        endSelection(); // Hides the frame and records history.
    }
    mouseLock.lockForWrite();
    if (event->button() == Qt::LeftButton)
        mouseBut1 = 0;
    else if (event->button() == Qt::RightButton) {
        emit deselectAll();
        mouseBut2 = 0;
    }
    mouseLock.unlock();
    if (!(event->button() & Qt::LeftButton)) {
        markHistory();
    }
    //  QWidget::mouseReleaseEvent(event);
}

void WidgetLayout::showNewWidgetPopup(const QPoint &globalPos)
{
    NewWidgetPopup popup(createWidgetActionList(), globalPos, this);
    if (popup.exec() == QDialog::Accepted) {
        if (QAction *action = popup.chosenAction()) {
            // Create at the point where the palette was opened (the double-click
            // position, or the pointer for the keyboard shortcut).
            currentPosition = mapFromGlobal(globalPos);
            QTimer::singleShot(0, action, &QAction::trigger);
        }
    }
}

void WidgetLayout::mouseDoubleClickEvent(QMouseEvent *event)
{
    // A double click on the empty panel background opens a small widget
    // palette below the pointer. Widgets and their edit frames receive their
    // own double-click events, so this only runs for the empty background.
    if (m_editMode && event->button() == Qt::LeftButton) {
        showNewWidgetPopup(event->globalPosition().toPoint());
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void WidgetLayout::contextMenuEvent(QContextMenuEvent *event)
{
    if (shouldSuppressContextMenu()) {
        event->accept();
        return;
    }
    if (m_enableEdit) {
        createContextMenu(event);
        event->accept();
    }
}

void WidgetLayout::closeEvent(QCloseEvent *event) {
    Q_UNUSED(event);
    emit this->windowStatus(false);
}

int WidgetLayout::parseXmlNode(QDomNode node)
{
    int ret = 0;
    QString name = node.nodeName();
    if (name == "objectName") {
        m_objectName = node.firstChild().nodeValue();
        //    this->setProperty("CSQT_objectName", node.firstChild().nodeValue());
    }
    else if (name == "label") {
        auto child = node.firstChild();
        if(!child.isNull()) {
            // Keep the stored label for round-tripping, but the visible title
            // comes from the document file name (see updateWindowTitle()).
            m_label = child.nodeValue();
        }
    }
    else if (name == "x") {
        qreal newx = node.firstChild().nodeValue().toDouble();
        m_posx = newx >= 0 && newx < 4096? newx : m_posx;
    }
    else if (name == "y") {
        qreal newy = node.firstChild().nodeValue().toDouble();
        m_posy = newy >= 0 && newy < 4096? newy : m_posy;
    }
    else if (name == "width") {
        qreal neww = node.firstChild().nodeValue().toDouble();
        m_w = neww >= 0 && neww < 4096? neww : m_w;
    }
    else if (name == "height") {
        qreal newh = node.firstChild().nodeValue().toDouble();
        m_h = newh >= 0 && newh < 4096? newh : m_h;
    }
    else if (name == "visible") {
        m_visible = node.firstChild().nodeValue() == "true";
    }
    else if (name == "uuid") {
        m_uuid = node.firstChild().nodeValue();
    }
    else if (name == "startupPreset") {
        m_startupPresetId = node.firstChild().nodeValue().toInt();
    }
    else if (name == "bgcolor") {
        auto nodeElement = node.toElement();
        // Widget panels always have a background colour; ignore legacy
        // "nobackground" settings.
        setBackground(true, getColorFromElement(nodeElement));
    }
    else if (name == "foreground") {
        QColor color = getColorFromElement(node.toElement());
        if (color.isValid())
            setProperty("CSQT_defaultForeground", color);
    }
    else if (name == "contextMenuInPerformance") {
        m_contextMenuInPerformance =
                node.firstChild().nodeValue().compare(u"true"_s,
                                                       Qt::CaseInsensitive) == 0;
    }
    else if (name == "mouseChngetSupport") {
        const QString value = node.firstChild().nodeValue().trimmed().toLower();
        if (value == "disabled")
            m_mouseChngetSupport = MouseChngetSupport::Disabled;
        else if (value == "always")
            m_mouseChngetSupport = MouseChngetSupport::Always;
        else
            m_mouseChngetSupport = MouseChngetSupport::DetectAtStart;
    }
    else if (name == "zoom") {
        const qreal zoom = qBound(25.0,
                                  node.firstChild().nodeValue().toDouble(),
                                  400.0);
        setProperty("CSQT_zoom", zoom);
        // An interactive zoom from this session takes precedence; otherwise
        // the saved magnification is the startup zoom.
        if (!sessionPanelZooms().contains(panelZoomKey())) {
            m_panelZoom = zoom / 100.0;
            m_zoomAppliedFromXml = true;
        }
    }
    else if (name == "bsbObject") {
        ret = newXmlWidget(node, false, false, true);
    }
    else if (name == "bsbGroup") {
        qDebug() << "bsbGroup not implemented";
    }
    else {
        qDebug() << "WidgetLayout::parseXmlNode unknown node name: "<< name;
        return -1;
    }
    return ret;
}

QString WidgetLayout::createSlider(qreal x, qreal y, qreal width, qreal height,
                                   const QString &channel,
                                   double minimum, double maximum, double value)
{
    QuteSlider *widget = new QuteSlider(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_minimum", minimum);
    widget->setProperty("CSQT_maximum", maximum);
    widget->setProperty("CSQT_value", value);
    widget->setProperty("CSQT_objectName", channel);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createText(qreal x, qreal y, qreal width, qreal height,
                                 const QString &textType,
                                 const QString &channel,
                                 const QString &alignment,
                                 const QString &font,
                                 qreal fontSize,
                                 const QColor &fgColor,
                                 const QColor &bgColor,
                                 bool bgMode,
                                 const QString &borderMode,
                                 const QString &labelText)
{
    QuteText *widget = new QuteText(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setType(textType);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_alignment", alignment);
    widget->setProperty("CSQT_font", font);
    widget->setProperty("CSQT_fontsize", fontSize);
    widget->setProperty("CSQT_color", fgColor);
    widget->setProperty("CSQT_bgcolor", bgColor);
    widget->setProperty("CSQT_bgcolormode", bgMode);
    widget->setProperty("CSQT_bordermode", borderMode);
    widget->setProperty("CSQT_precision", 3);
    widget->setProperty("CSQT_label", labelText);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createScrollNumber(qreal x, qreal y, qreal width, qreal height,
                                                 const QString &channel,
                                                 const QString &alignment,
                                                 const QString &font,
                                                 qreal fontSize,
                                                 const QColor &fgColor,
                                                 const QColor &bgColor,
                                                 bool bgMode,
                                                 const QString &borderMode,
                                                 double step,
                                                 double resolution,
                                                 double value)
{
    QuteScrollNumber *widget = new QuteScrollNumber(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setType("scroll");
    widget->setProperty("CSQT_step", step);
    widget->setProperty("CSQT_resolution", resolution);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_alignment", alignment);
    widget->setProperty("CSQT_font", font);
    widget->setProperty("CSQT_fontsize", fontSize);
    widget->setProperty("CSQT_color", fgColor);
    widget->setProperty("CSQT_bgcolor", bgColor);
    widget->setProperty("CSQT_bgcolormode", bgMode);
    widget->setProperty("CSQT_bordermode", borderMode);
    widget->setProperty("CSQT_value", value);
    // New scroll numbers show the Max/MSP-style triangle prefix by default.
    widget->setProperty("CSQT_showPrefix", true);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createLineEdit(qreal x, qreal y, qreal width, qreal height,
                                             const QString &channel,
                                             const QString &alignment,
                                             const QString &font,
                                             qreal fontSize,
                                             const QColor &fgColor,
                                             const QColor &bgColor,
                                             bool bgMode,
                                             const QString &borderMode,
                                             const QString &labelText)
{
    QuteLineEdit *widget = new QuteLineEdit(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setType("edit");
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_alignment", alignment);
    widget->setProperty("CSQT_font", font);
    widget->setProperty("CSQT_fontsize", fontSize);
    widget->setProperty("CSQT_color", fgColor);
    widget->setProperty("CSQT_bgcolor", bgColor);
    widget->setProperty("CSQT_bgcolormode", bgMode);
    widget->setProperty("CSQT_bordermode", borderMode);
    widget->setProperty("CSQT_label", labelText);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createSpinBox(qreal x, qreal y, qreal width, qreal height,
                                           const QString &channel,
                                           const QString &alignment,
                                           const QString &font,
                                           qreal fontSize,
                                           const QColor &fgColor,
                                           const QColor &bgColor,
                                           bool bgMode,
                                           const QString &borderMode,
                                           double resolution,
                                           double value)
{
    QuteSpinBox *widget = new QuteSpinBox(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setType("editnum");
    widget->setProperty("CSQT_resolution", resolution);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_alignment", alignment);
    widget->setProperty("CSQT_font", font);
    widget->setProperty("CSQT_fontsize", fontSize);
    widget->setProperty("CSQT_color", fgColor);
    widget->setProperty("CSQT_bgcolor", bgColor);
    widget->setProperty("CSQT_bgcolormode", bgMode);
    widget->setProperty("CSQT_bordermode", borderMode);
    widget->setProperty("CSQT_value", value);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createButton(qreal x, qreal y, qreal width, qreal height,
                                   const QString &channel,
                                   const QString &buttonType,
                                   double pressedValue,
                                   const QString &text,
                                   const QString &eventLine)
{
    qDebug("WidgetPanel::createButton");
    QuteButton *widget = new QuteButton(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_type", buttonType);
    widget->setProperty("CSQT_pressedValue", pressedValue);
    widget->setText(text);
    widget->setProperty("CSQT_eventLine", eventLine);
    connect(widget, SIGNAL(queueEventSignal(QString)), this, SLOT(queueEvent(QString)));
    emit registerButton(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createKnob(qreal x, qreal y, qreal width, qreal height,
                                 const QString &channel,
                                 double minimum, double maximum,
                                 double resolution, double value)
{
    QuteKnob *widget = new QuteKnob(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_minimum", minimum);
    widget->setProperty("CSQT_maximum", maximum);
    widget->setProperty("CSQT_resolution", resolution);
    widget->setProperty("CSQT_value", value);
    widget->setProperty("CSQT_objectName", channel);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createCheckBox(qreal x, qreal y, qreal width, qreal height,
                                         const QString &channel, bool checked)
{
    QuteCheckBox *widget = new QuteCheckBox(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setValue(checked);
    widget->setProperty("CSQT_objectName", channel);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createMenu(qreal x, qreal y, qreal width, qreal height,
                                 const QString &channel,
                                 const QString &items, int selectedIndex)
{
    QuteComboBox *widget = new QuteComboBox(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_selectedIndex", selectedIndex);
    widget->setText(items);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createMeter(qreal x, qreal y, qreal width, qreal height,
                                  const QString &channel,
                                  const QString &channel2,
                                  const QColor &color,
                                  const QString &meterType,
                                  double xValue, double yValue,
                                  qreal pointSize)
{
    QuteMeter *widget = new QuteMeter(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_color", color);
    widget->setProperty("CSQT_type", meterType);
    widget->setProperty("CSQT_objectName2", channel2);
    widget->setProperty("CSQT_yValue", yValue);
    widget->setProperty("CSQT_xValue", xValue);
    widget->setProperty("CSQT_objectName", channel);
    widget->setProperty("CSQT_pointsize", pointSize);
    widget->setProperty("CSQT_xMin", 0.0);
    widget->setProperty("CSQT_xMax", 1.0);
    widget->setProperty("CSQT_yMin", 0.0);
    widget->setProperty("CSQT_yMax", 1.0);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createConsole(qreal x, qreal y, qreal width, qreal height)
{
    QuteConsole *widget = new QuteConsole(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->applyInternalProperties();
    consoleWidgets.append(widget);
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createGraph(qreal x, qreal y, qreal width, qreal height)
{
    QuteGraph *widget = new QuteGraph(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_zoomx", 1.0);
    for (int i = 0; i < curves.size(); i++) {
        widget->addCurve(curves[i]);
    }
    graphWidgets.append(widget);
    emit requestCsoundUserData(widget);
    emit registerGraph(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createScope(qreal x, qreal y, qreal width, qreal height,
                                  const QString &scopeType, double zoom, int channels)
{
    QuteScope *widget = new QuteScope(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_type", scopeType);
    widget->setProperty("CSQT_zoomx", zoom);
    widget->setProperty("CSQT_value", channels);
    emit registerScope(widget);
    scopeWidgets.append(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createSpectrogram(qreal x, qreal y, qreal width, qreal height,
                                        const QString &channel)
{
    auto *widget = new QuteSpectrogram(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_objectName",
                        channel.isEmpty()
                        ? u"spectrogram%1"_s.arg(m_widgets.size())
                        : channel);
    widget->setProperty("CSQT_fftsize", 2048);
    widget->setProperty("CSQT_updatefreq", 20);
    widget->setProperty("CSQT_history", 10);
    widget->setProperty("CSQT_windowtype", u"hann"_s);
    widget->setProperty("CSQT_beta", 8.6);
    widget->setProperty("CSQT_minfreq", 0.0);
    widget->setProperty("CSQT_maxfreq", 0.0);
    widget->setProperty("CSQT_colormap", u"viridis"_s);
    widget->setProperty("CSQT_minamp", -90.0);
    widget->setProperty("CSQT_maxamp", 0.0);
    spectrogramWidgets.append(widget);
    emit requestCsoundUserData(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createSpectrograph(qreal x, qreal y, qreal width, qreal height,
                                         const QString &channel)
{
    auto *widget = new QuteSpectrograph(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_objectName",
                        channel.isEmpty()
                        ? u"spectrograph%1"_s.arg(m_widgets.size())
                        : channel);
    widget->setProperty("CSQT_fftsize", 2048);
    widget->setProperty("CSQT_updatefreq", 20);
    widget->setProperty("CSQT_windowtype", u"hann"_s);
    widget->setProperty("CSQT_beta", 8.6);
    widget->setProperty("CSQT_minfreq", 0.0);
    widget->setProperty("CSQT_maxfreq", 0.0);
    widget->setProperty("CSQT_minamp", -90.0);
    widget->setProperty("CSQT_maxamp", 0.0);
    widget->setProperty("CSQT_peakchannel", QString());
    widget->setProperty("CSQT_bgcolor", QColor("#101010"));
    widget->setProperty("CSQT_foreground", QColor("#40ff40"));
    widget->setProperty("CSQT_gridcolor", QColor("#ffff7f"));
    spectrographWidgets.append(widget);
    emit requestCsoundUserData(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createTableDisplay(qreal x, qreal y, qreal width, qreal height)
{
    QuteTable *widget = new QuteTable(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_tableNumber", 0);

    emit requestCsoundUserData(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createWaveform(qreal x, qreal y, qreal width, qreal height)
{
    auto *widget = new QuteWaveform(this);
    connect(widget, SIGNAL(queueEventSignal(QString)),
            this, SLOT(queueEvent(QString)));
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    const QString base = "wave" + QString::number(m_widgets.size());
    widget->setProperty("CSQT_objectName", base + "Table");
    widget->setProperty("CSQT_objectName2", base + "Cursor");
    emit requestCsoundUserData(widget);
    widget->applyInternalProperties();
    registerWidget(widget);
    waveformWidgets.append(widget);
    return widget->getUuid();
}

QString WidgetLayout::createVUMeter(qreal x, qreal y, qreal width, qreal height)
{
    auto *widget = new QuteVUMeter(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

QString WidgetLayout::createImage(qreal x, qreal y, qreal width, qreal height)
{
    auto *widget = new QuteImage(this);
    widget->setProperty("CSQT_x", x);
    widget->setProperty("CSQT_y", y);
    widget->setProperty("CSQT_width", width);
    widget->setProperty("CSQT_height", height);
    widget->setProperty("CSQT_image", QString());
    widget->applyInternalProperties();
    registerWidget(widget);
    return widget->getUuid();
}

void WidgetLayout::setBackground(bool bg, QColor bgColor)
{
    // Setting the palette/background role sends palette-change events. Block
    // the changeEvent() handler while doing so: it would call back into this
    // function while layoutMutex is held and deadlock.
    const bool wasRestoring = m_restoringBackground;
    m_restoringBackground = true;

    QWidget *w;
    layoutMutex.lock();
    w = m_contained ?  this->parentWidget() : this;  // If contained, set background of parent widget

    if (bg) // to get rid of pink backgrounds
        w->setPalette(QPalette(bgColor));
    else
        w->setPalette(QPalette());
    w->setBackgroundRole(QPalette::Window);
    w->setAutoFillBackground(bg);
    if (m_contained) {
        // Some styles paint the scroll area itself, not only its viewport.
        // Keep both the same colour so the panel background covers the whole
        // area (including the space behind the scroll bars).
        if (QWidget *container = w->parentWidget()) {
            if (qobject_cast<QScrollArea *>(container) != nullptr) {
                container->setPalette(bg ? QPalette(bgColor) : QPalette());
                container->setBackgroundRole(QPalette::Window);
                container->setAutoFillBackground(bg);
            }
        }
    }
    layoutMutex.unlock();
    this->setProperty("CSQT_bg", QVariant(bg));
    this->setProperty("CSQT_bgcolor", QVariant(bgColor));

    if (m_createOverlay != nullptr)
        m_createOverlay->updateIcons();

    updateScrollBarStyle();

    m_restoringBackground = wasRestoring;
}

void WidgetLayout::restoreBackgroundFromProperties()
{
    if (m_restoringBackground) {
        return;
    }
    const QColor bgColor = property("CSQT_bgcolor").value<QColor>();
    if (!bgColor.isValid()) {
        return;
    }
    m_restoringBackground = true;
    setBackground(property("CSQT_bg").toBool(), bgColor);
    m_restoringBackground = false;
}

void WidgetLayout::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    restoreBackgroundFromProperties();
}

void WidgetLayout::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    // The panel background belongs to the document, not to the application
    // style. A style change can reset the palette or auto-fill state of the
    // container, so restore the saved background afterwards. Colour-theme
    // changes are handled by the qApp paletteChanged connection, which avoids
    // re-entering setBackground() from the palette events it generates itself.
    if (event->type() == QEvent::StyleChange) {
        restoreBackgroundFromProperties();
        updateScrollBarStyle();
    }
}

FrameWidget *WidgetLayout::getEditWidget(QuteWidget *widget)
{
    // This function is only called from setWidgetTooltip, so it should not be locked,
    // because it already is
    FrameWidget *out = 0;
    for (int i  = 0 ; i < m_widgets.size(); i++) {
        if (m_widgets[i] == widget) {
            if (editWidgets.size() > i) {
                return editWidgets[i];
            }
        }
    }
    return out;
}

void WidgetLayout::registerWidgetController(QuteWidget *widget, int cc)
{
    for (int i = 0; i < registeredControllers.size(); i++) {
        if (registeredControllers[i].widget == widget) {
            registeredControllers[i].cc = cc;
            return;
        }
    }
    // right order of parameters: RegisteredController(QuteWidget * _widget, int _chan, int _cc)
    registeredControllers << RegisteredController(widget, 0, cc);
}

void WidgetLayout::registerWidgetChannel(QuteWidget *widget, int chan)
{
    if (chan < 0) { // No control
        return;
    }
    for (int i = 0; i < registeredControllers.size(); i++) {
        if (registeredControllers[i].widget == widget) {
            registeredControllers[i].chan = chan;
            return;
        }
    }
    // RegisteredController(QuteWidget * _widget, int _chan,int  _cc)
    registeredControllers << RegisteredController(widget, chan, 1);
}

void WidgetLayout::unregisterWidgetController(QuteWidget *widget)
{
    for (int i = 0; i < registeredControllers.size(); i++) {
        if (registeredControllers[i].widget == widget) {
            registeredControllers.removeAt(i);
            return;
        }
    }
}

void WidgetLayout::clearWidgetControllers()
{
    registeredControllers.clear();
}

void WidgetLayout::setModified(bool mod)
{
    m_modified = mod;
    if (mod) {
        emit changed();
    }
}

void WidgetLayout::setMouseOffset(int x, int y)
{
    xOffset = -x;
    yOffset = -y;
}

void WidgetLayout::clearHistory()
{
    m_history.clear();
    m_history.append(HistoryEntry());
    m_historyIndex = 0;
}

int WidgetLayout::presetVectorIndexForId(int id) const
{
    for (int i = 0; i < presets.size(); i++) {
        if (presets[i].getId() == id)
            return i;
    }
    return -1;
}

int WidgetLayout::nextPresetId() const
{
    int next = 0;
    for (const WidgetPreset &preset : presets)
        next = qMax(next, preset.getId() + 1);
    return next;
}

int WidgetLayout::nextPresetSortOrder() const
{
    int next = 0;
    for (const WidgetPreset &preset : presets)
        next = qMax(next, preset.getSortOrder() + 1);
    return next;
}

void WidgetLayout::sortPresetsByOrder()
{
    std::sort(presets.begin(), presets.end(),
              [](const WidgetPreset &a, const WidgetPreset &b) {
        if (a.getSortOrder() != b.getSortOrder())
            return a.getSortOrder() < b.getSortOrder();
        if (a.getId() != b.getId())
            return a.getId() < b.getId();
        return QString::compare(a.getName(), b.getName(),
                                Qt::CaseInsensitive) < 0;
    });
}

int WidgetLayout::currentVisiblePresetIndex() const
{
    const int id = currentPresetId();
    if (id < 0)
        return 0;
    const QVector<WidgetPreset> visible = explicitPresets();
    for (int i = 0; i < visible.size(); ++i) {
        if (visible.at(i).getId() == id)
            return i;
    }
    return 0;
}

void WidgetLayout::configurePresetIndexWidget(QuteWidget *widget, bool updateItems)
{
    if (widget == nullptr)
        return;
    const bool primary = widget->getChannelName() == u"_PresetIndex"_s;
    const bool secondary = widget->getChannel2Name() == u"_PresetIndex"_s;
    const bool namePrimary = widget->getChannelName() == u"_PresetName"_s;
    const bool nameSecondary = widget->getChannel2Name() == u"_PresetName"_s;
    if (!primary && !secondary && !namePrimary && !nameSecondary)
        return;
    const QVector<WidgetPreset> visible = explicitPresets();
    const int presetCount = visible.size();
    const int maxIndex = qMax(0, presetCount - 1);
    const int currentIndex = currentVisiblePresetIndex();
    if (updateItems && (primary || secondary)) {
        if (auto *combo = qobject_cast<QuteComboBox *>(widget)) {
            combo->clearItems();
            for (int i = 0; i < presetCount; ++i)
                combo->addItem(visible.at(i).getName(), double(i), QString());
        }
        if (widget->property("CSQT_minimum").isValid()
                || widget->property("CSQT_maximum").isValid()) {
            widget->setProperty("CSQT_minimum", 0.0);
            widget->setProperty("CSQT_maximum", double(maxIndex));
            if (widget->getWidgetTypeID() == QuteWidgetType::SPINBOX) {
                widget->setProperty("CSQT_resolution", 1.0);
                widget->applyInternalProperties();
            } else {
                widget->applyProperty("CSQT_minimum");
                widget->applyProperty("CSQT_maximum");
            }
        }
        if (widget->getWidgetTypeID() == QuteWidgetType::SCROLLNUMBER) {
            widget->setProperty("CSQT_step", 1.0);
            widget->applyProperty("CSQT_step");
        }
    }
    if (primary) {
        widget->setValue(double(currentIndex));
        widget->refreshWidget();
    }
    if (secondary) {
        widget->setValue2(double(currentIndex));
        widget->refreshWidget();
    }
    if (namePrimary || nameSecondary) {
        widget->setValue(currentPresetChannelName());
        widget->refreshWidget();
    }
}

void WidgetLayout::syncPresetIndexWidgets(bool updateItems)
{
    if (!updateItems) {
        syncPresetIndexValues();
        return;
    }
    widgetsMutex.lock();
    const QList<QuteWidget *> widgets = m_widgets;
    widgetsMutex.unlock();
    for (QuteWidget *widget : widgets)
        configurePresetIndexWidget(widget, true);
    syncPresetIndexValues();
}

void WidgetLayout::syncPresetIndexValues()
{
    const int currentIndex = currentVisiblePresetIndex();
    widgetsMutex.lock();
    const QList<QuteWidget *> widgets = m_widgets;
    widgetsMutex.unlock();
    for (QuteWidget *widget : widgets) {
        const bool primary = widget->getChannelName() == u"_PresetIndex"_s;
        const bool secondary = widget->getChannel2Name() == u"_PresetIndex"_s;
        if (!primary && !secondary)
            continue;
        if (primary) {
            widget->setValue(double(currentIndex));
            widget->refreshWidget();
        }
        if (secondary) {
            widget->setValue2(double(currentIndex));
            widget->refreshWidget();
        }
    }
    valueMutex.lock();
    if (newValues.contains(u"_PresetIndex"_s))
        newValues[u"_PresetIndex"_s] = double(currentIndex);
    else
        newValues.insert(u"_PresetIndex"_s, double(currentIndex));
    valueMutex.unlock();
    syncPresetNameValues();
}

QString WidgetLayout::currentPresetChannelName() const
{
    const QVector<WidgetPreset> visible = explicitPresets();
    if (visible.isEmpty())
        return QString();
    const int index = qBound(0, currentVisiblePresetIndex(), visible.size() - 1);
    return visible.at(index).getName();
}

void WidgetLayout::syncPresetNameValues()
{
    const QString name = currentPresetChannelName();
    widgetsMutex.lock();
    const QList<QuteWidget *> widgets = m_widgets;
    widgetsMutex.unlock();
    for (QuteWidget *widget : widgets) {
        const bool primary = widget->getChannelName() == u"_PresetName"_s;
        const bool secondary = widget->getChannel2Name() == u"_PresetName"_s;
        if (!primary && !secondary)
            continue;
        widget->setValue(name);
        widget->refreshWidget();
    }
    stringValueMutex.lock();
    if (newStringValues.contains(u"_PresetName"_s))
        newStringValues[u"_PresetName"_s] = name;
    else
        newStringValues.insert(u"_PresetName"_s, name);
    stringValueMutex.unlock();
}

void WidgetLayout::requestPresetIndex(double value)
{
    const QVector<WidgetPreset> visible = explicitPresets();
    const int index = int(std::lround(value));
    if (index < 0 || index >= visible.size()) {
        syncPresetIndexValues();
        return;
    }
    const int presetId = visible.at(index).getId();
    if (presetId == currentPresetId()) {
        syncPresetIndexValues();
        return;
    }
    loadPreset(presetId);
}

void WidgetLayout::requestPresetName(const QString &value)
{
    const QString name = value.trimmed();
    const QVector<WidgetPreset> visible = explicitPresets();
    for (const WidgetPreset &preset : visible) {
        if (preset.getName().compare(name, Qt::CaseInsensitive) == 0) {
            if (preset.getId() != currentPresetId())
                loadPreset(preset.getId());
            else
                syncPresetIndexValues();
            return;
        }
    }
    // Unknown name: keep the widget and Csound channel in sync with the
    // currently selected preset instead of showing invalid text.
    syncPresetIndexValues();
}

void WidgetLayout::fillPresetFromWidgets(WidgetPreset &preset)
{
    preset.clear();
    widgetsMutex.lock();
    for (int i = 0; i < m_widgets.size(); i++) {
        auto w = m_widgets[i];
        if (!w->isPresetIncluded())
            continue;
        if (w->getChannelName() == u"_PresetIndex"_s
                || w->getChannelName() == u"_PresetName"_s
                || w->getChannel2Name() == u"_PresetIndex"_s
                || w->getChannel2Name() == u"_PresetName"_s)
            continue;
        QString id = w->getUuid();
        auto mtype = w->getWidgetTypeID();
        if (mtype != QuteWidgetType::LABEL
                && mtype != QuteWidgetType::IMAGE
                && mtype != QuteWidgetType::TEXTBROWSER
                && mtype != QuteWidgetType::LINEEDIT
                && mtype != QuteWidgetType::BUTTON
                && mtype != QuteWidgetType::CONSOLE) {
            preset.addValue(id, w->getValue());
        }
        if (mtype == QuteWidgetType::BUTTON) {
            if (static_cast<QuteButton *>(m_widgets[i])->property("CSQT_latch").toBool())
                preset.addValue(id, m_widgets[i]->getValue());
        }
        if (mtype == QuteWidgetType::CONTROLLER)
            preset.addValue2(id, m_widgets[i]->getValue2());
        if (mtype == QuteWidgetType::BUTTON
                || mtype == QuteWidgetType::LINEEDIT
                || mtype == QuteWidgetType::DISPLAY)
            preset.addStringValue(id, m_widgets[i]->getStringValue());
        // BSBLabel is left out from presets.
    }
    widgetsMutex.unlock();
}

void WidgetLayout::loadPresetFromIndex(int index)
{
    const QVector<WidgetPreset> visible = explicitPresets();
    if (index < 0 || index >= visible.size()) {
        qDebug() << "WidgetLayout::loadPresetFromIndex invalid index.";
        return;
    }
    loadPreset(visible.at(index).getId());
}

void WidgetLayout::loadPreset(int id)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0) {
        qDebug() << "WidgetLayout::loadPreset invalid id.";
        return;
    }
    presets[index].setLastRecalled(QDateTime::currentDateTimeUtc());
    m_currentPreset = index;
    WidgetPreset p = presets[index];
    QStringList ids = p.getWidgetIds();
    widgetsMutex.lock();
    for (int i = 0; i < ids.size(); i++) {
        QString savedId = ids[i];
        for (int j = 0; j < m_widgets.size(); j++) {
            QString id = m_widgets[j]->getUuid();
            if (savedId != id)
                continue;
            if (!m_widgets[j]->isPresetIncluded())
                continue;
            if (m_widgets[j]->getChannelName() == u"_PresetIndex"_s
                    || m_widgets[j]->getChannelName() == u"_PresetName"_s
                    || m_widgets[j]->getChannel2Name() == u"_PresetIndex"_s
                    || m_widgets[j]->getChannel2Name() == u"_PresetName"_s)
                continue;
            int mode = p.getMode(i);
            if (mode & 1) {
                m_widgets[j]->setValue(p.getValue(i));
                QString channel = m_widgets[j]->getChannelName();
                // Store the value in the changes buffer to read from chnget
                if (!channel.isEmpty()) {
                    valueMutex.lock();
                    if(newValues.contains(channel))
                        newValues[channel] = p.getValue(i);
                    else
                        newValues.insert(channel, p.getValue(i));
                    valueMutex.unlock();
                }
            }
            if (mode & 2) {
                m_widgets[j]->setValue2(p.getValue2(i));
                QString channel = m_widgets[j]->getChannelName();
                // store the value in the changes buffer to read from chnget
                if (!channel.isEmpty()) {
                    valueMutex.lock();
                    if(newValues.contains(channel))
                        newValues[channel] = p.getValue2(i);
                    else
                        newValues.insert(channel, p.getValue2(i));
                    valueMutex.unlock();
                }
            }
            if (mode & 4) {
                m_widgets[j]->setValue(p.getStringValue(i));
                QString channel = m_widgets[j]->getChannelName();
                // Store the value in the changes buffer to read from chnget
                if (!channel.isEmpty()) {
                    stringValueMutex.lock();
                    if(newStringValues.contains(channel))
                        newStringValues[channel] = p.getStringValue(i);
                    else
                        newStringValues.insert(channel, p.getStringValue(i));
                    stringValueMutex.unlock();
                }
            }
        }
    }
    widgetsMutex.unlock();
    emit currentPresetChanged(p.getId());
}

void WidgetLayout::clearCurrentPreset()
{
    if (m_currentPreset == -1)
        return;
    m_currentPreset = -1;
    emit currentPresetChanged(-1);
}

int WidgetLayout::currentPresetId() const
{
    if (m_currentPreset >= 0 && m_currentPreset < presets.size())
        return presets[m_currentPreset].getId();
    return -1;
}

QVector<WidgetPreset> WidgetLayout::getPresets() const
{
    return presets;
}

bool WidgetLayout::presetNameExists(const QString &name, int excludeId) const
{
    const QString candidate = name.trimmed();
    if (candidate.isEmpty())
        return false;
    for (const WidgetPreset &preset : presets) {
        if (preset.getId() == excludeId)
            continue;
        if (preset.getName().compare(candidate, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

int WidgetLayout::addPreset(const QString &name, const QString &description)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty() || presetNameExists(trimmedName))
        return -1;

    WidgetPreset preset;
    preset.setName(trimmedName);
    preset.setDescription(description.trimmed());
    preset.setId(nextPresetId());
    preset.setSortOrder(nextPresetSortOrder());
    preset.setCreated(QDateTime::currentDateTimeUtc());
    fillPresetFromWidgets(preset);

    presets.append(preset);
    m_currentPreset = presets.size() - 1;
    setModified(true);
    emit presetsChanged();
    return preset.getId();
}

bool WidgetLayout::isOriginalPresetName(const QString &name)
{
    return name.compare(u"Original"_s, Qt::CaseInsensitive) == 0;
}

bool WidgetLayout::isInternalPreset(const WidgetPreset &preset) const
{
    return m_enforceReadonlyPresets && isOriginalPresetName(preset.getName());
}

bool WidgetLayout::isOriginalPreset(int id) const
{
    const int index = presetVectorIndexForId(id);
    return index >= 0 && isOriginalPresetName(presets[index].getName());
}

bool WidgetLayout::hasOriginalPreset() const
{
    for (const WidgetPreset &preset : presets) {
        if (isOriginalPresetName(preset.getName()))
            return true;
    }
    return false;
}

bool WidgetLayout::isPresetReadonly(int id) const
{
    const int index = presetVectorIndexForId(id);
    return index >= 0 && presets[index].isReadonly();
}

void WidgetLayout::setPresetReadonlyEnforced(bool enforced)
{
    m_enforceReadonlyPresets = enforced;
}

bool WidgetLayout::setPresetReadonly(int id, bool readonly)
{
    // Changing the readonly flag is not possible in Widget-Only mode.
    if (m_enforceReadonlyPresets)
        return false;
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index]))
        return false;
    if (presets[index].isReadonly() == readonly)
        return true;
    presets[index].setReadonly(readonly);
    setModified(true);
    emit presetsChanged();
    return true;
}

bool WidgetLayout::togglePresetReadonly(int id)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0)
        return false;
    return setPresetReadonly(id, !presets[index].isReadonly());
}

QVector<WidgetPreset> WidgetLayout::explicitPresets() const
{
    QVector<WidgetPreset> result;
    for (const WidgetPreset &preset : presets) {
        if (!isInternalPreset(preset))
            result.append(preset);
    }
    return result;
}

bool WidgetLayout::movePreset(int id, int newIndex)
{
    return movePresets({id}, newIndex);
}

bool WidgetLayout::movePresets(const QList<int> &ids, int newIndex)
{
    if (ids.isEmpty())
        return false;
    const QVector<WidgetPreset> visible = explicitPresets();
    QSet<int> movingIds;
    QVector<WidgetPreset> moving;
    for (int id : ids) {
        if (movingIds.contains(id))
            continue;
        for (const WidgetPreset &preset : visible) {
            if (preset.getId() == id) {
                if (isInternalPreset(preset))
                    return false;
                movingIds.insert(id);
                moving.append(preset);
                break;
            }
        }
    }
    if (moving.isEmpty())
        return false;

    QVector<WidgetPreset> remaining;
    for (const WidgetPreset &preset : visible) {
        if (!movingIds.contains(preset.getId()))
            remaining.append(preset);
    }
    newIndex = qBound(0, newIndex, remaining.size());
    QVector<WidgetPreset> reordered;
    reordered.reserve(visible.size());
    for (int i = 0; i <= remaining.size(); ++i) {
        if (i == newIndex) {
            for (const WidgetPreset &preset : moving)
                reordered.append(preset);
        }
        if (i < remaining.size())
            reordered.append(remaining.at(i));
    }

    bool sameOrder = reordered.size() == visible.size();
    if (sameOrder) {
        for (int i = 0; i < reordered.size(); ++i) {
            if (reordered.at(i).getId() != visible.at(i).getId()) {
                sameOrder = false;
                break;
            }
        }
    }
    if (sameOrder)
        return false;

    const int activeId = currentPresetId();
    QVector<WidgetPreset> internalPresets;
    for (const WidgetPreset &preset : presets) {
        if (isInternalPreset(preset))
            internalPresets.append(preset);
    }
    int order = 0;
    for (WidgetPreset &preset : reordered)
        preset.setSortOrder(order++);
    for (WidgetPreset &preset : internalPresets)
        preset.setSortOrder(order++);
    presets = reordered;
    presets += internalPresets;
    m_currentPreset = activeId >= 0 ? presetVectorIndexForId(activeId) : -1;
    setModified(true);
    emit presetsChanged();
    return true;
}

QList<int> WidgetLayout::insertPresets(int position,
                                       const QVector<WidgetPreset> &source)
{
    QList<int> inserted;
    if (source.isEmpty())
        return inserted;

    QVector<WidgetPreset> visible = explicitPresets();
    QVector<WidgetPreset> internalPresets;
    QSet<int> usedIds;
    QSet<QString> usedNames;
    int nextIdValue = 0;
    for (const WidgetPreset &preset : presets) {
        if (isInternalPreset(preset))
            internalPresets.append(preset);
        usedIds.insert(preset.getId());
        usedNames.insert(preset.getName().toLower());
        nextIdValue = qMax(nextIdValue, preset.getId() + 1);
    }
    for (const WidgetPreset &preset : source)
        nextIdValue = qMax(nextIdValue, preset.getId() + 1);

    QVector<WidgetPreset> copies;
    copies.reserve(source.size());
    for (const WidgetPreset &preset : source) {
        WidgetPreset copy = preset;
        if (copy.getId() < 0 || usedIds.contains(copy.getId()))
            copy.setId(nextIdValue++);
        usedIds.insert(copy.getId());
        copy.setName(uniquePresetName(copy.getName(), usedNames));
        copies.append(copy);
        inserted.append(copy.getId());
    }

    position = qBound(0, position, visible.size());
    QVector<WidgetPreset> combined;
    combined.reserve(visible.size() + copies.size());
    for (int i = 0; i <= visible.size(); ++i) {
        if (i == position) {
            for (const WidgetPreset &preset : copies)
                combined.append(preset);
        }
        if (i < visible.size())
            combined.append(visible.at(i));
    }

    const int activeId = currentPresetId();
    int order = 0;
    for (WidgetPreset &preset : combined)
        preset.setSortOrder(order++);
    for (WidgetPreset &preset : internalPresets)
        preset.setSortOrder(order++);
    presets = combined;
    presets += internalPresets;
    m_currentPreset = activeId >= 0 ? presetVectorIndexForId(activeId) : -1;
    setModified(true);
    emit presetsChanged();
    return inserted;
}

void WidgetLayout::restorePresetsSnapshot(const QVector<WidgetPreset> &snapshot,
                                          int startupId)
{
    const int currentId = currentPresetId();

    QVector<WidgetPreset> internalPresets;
    for (const WidgetPreset &preset : presets) {
        if (isInternalPreset(preset))
            internalPresets.append(preset);
    }

    presets = snapshot;
    presets += internalPresets;
    sortPresetsByOrder();

    // Keep the active preset if it still exists after the revert.
    m_currentPreset = currentId != -1 ? presetVectorIndexForId(currentId) : -1;

    m_startupPresetId = startupId;
    if (m_startupPresetId >= 0 && !presetExists(m_startupPresetId))
        m_startupPresetId = -1;

    setModified(true);
    emit presetsChanged();
}

int WidgetLayout::startupPresetId() const
{
    return m_startupPresetId;
}

bool WidgetLayout::setStartupPreset(int id)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index]))
        return false;
    if (m_startupPresetId == id)
        return true;
    m_startupPresetId = id;
    setModified(true);
    emit presetsChanged();
    return true;
}

void WidgetLayout::clearStartupPreset()
{
    if (m_startupPresetId < 0)
        return;
    m_startupPresetId = -1;
    setModified(true);
    emit presetsChanged();
}

void WidgetLayout::applyStartupPreset()
{
    if (m_startupPresetId < 0)
        return;
    if (!presetExists(m_startupPresetId)) {
        m_startupPresetId = -1;
        return;
    }
    loadPreset(m_startupPresetId);
}

void WidgetLayout::createOriginalPreset()
{
    if (hasOriginalPreset())
        return;

    WidgetPreset preset;
    preset.setName(u"Original"_s);
    preset.setId(nextPresetId());
    preset.setSortOrder(nextPresetSortOrder());
    preset.setCreated(QDateTime::currentDateTimeUtc());
    fillPresetFromWidgets(preset);
    presets.append(preset);
    setModified(true);
    emit presetsChanged();
}

void WidgetLayout::resetToOriginalState()
{
    for (const WidgetPreset &preset : std::as_const(presets)) {
        if (isOriginalPresetName(preset.getName())) {
            loadPreset(preset.getId());
            return;
        }
    }
}

bool WidgetLayout::updatePreset(int id)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index])
            || (m_enforceReadonlyPresets && presets[index].isReadonly()))
        return false;

    WidgetPreset updated;
    updated.setName(presets[index].getName());
    updated.setId(id);
    updated.setSortOrder(presets[index].getSortOrder());
    updated.setDescription(presets[index].getDescription());
    updated.setShortcut(presets[index].getShortcut());
    updated.setCreated(presets[index].getCreated());
    updated.setLastRecalled(presets[index].getLastRecalled());
    fillPresetFromWidgets(updated);

    presets[index] = updated;
    m_currentPreset = index;
    setModified(true);
    emit presetsChanged();
    return true;
}

int WidgetLayout::removePreset(int id)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index])
            || (m_enforceReadonlyPresets && presets[index].isReadonly()))
        return -1;

    const int removedId = presets[index].getId();
    presets.removeAt(index);
    if (m_startupPresetId == removedId)
        m_startupPresetId = -1;
    if (m_currentPreset == index)
        m_currentPreset = -1;
    else if (m_currentPreset > index)
        --m_currentPreset;
    setModified(true);
    emit presetsChanged();
    return index;
}

int WidgetLayout::restorePreset(int position, const WidgetPreset &preset)
{
    WidgetPreset restored = preset;
    if (presetExists(restored.getId()))
        restored.setId(nextPresetId());
    if (presetNameExists(restored.getName(), restored.getId())) {
        QSet<QString> usedNames;
        for (const WidgetPreset &existing : presets)
            usedNames.insert(existing.getName().toLower());
        restored.setName(uniquePresetName(restored.getName(), usedNames));
    }

    position = qBound(0, position, presets.size());
    presets.insert(position, restored);
    for (int i = 0; i < presets.size(); ++i)
        presets[i].setSortOrder(i);
    if (m_currentPreset >= position)
        ++m_currentPreset;
    setModified(true);
    emit presetsChanged();
    return restored.getId();
}

int WidgetLayout::newPreset()
{
    QStringList names;
    for (const WidgetPreset &preset : presets)
        names << preset.getName();

    PresetNameDialog dialog(this);
    dialog.setExistingNames(names);
    if (dialog.exec() != QDialog::Accepted)
        return -1;
    const int id = addPreset(dialog.presetName(), dialog.description());
    if (id >= 0 && dialog.startup())
        setStartupPreset(id);
    return id;
}

void WidgetLayout::managePresets()
{
    if (auto *existing = findChild<PresetsDialog *>()) {
        existing->show();
        existing->raise();
        existing->activateWindow();
        return;
    }
    auto *dialog = new PresetsDialog(this, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void WidgetLayout::closePresetsDialog()
{
    const QList<PresetsDialog *> dialogs = findChildren<PresetsDialog *>();
    for (PresetsDialog *dialog : dialogs) {
        if (dialog == nullptr)
            continue;
        dialog->hide();
        delete dialog;
    }
}

bool WidgetLayout::setPresetName(int id, QString name)
{
    const int index = presetVectorIndexForId(id);
    const QString trimmed = name.trimmed();
    if (index < 0 || isInternalPreset(presets[index]) || trimmed.isEmpty()
            || (m_enforceReadonlyPresets && presets[index].isReadonly())
            || presetNameExists(trimmed, id))
        return false;
    if (presets[index].getName() == trimmed)
        return true;
    presets[index].setName(trimmed);
    setModified(true);
    emit presetsChanged();
    return true;
}

bool WidgetLayout::setPresetDescription(int id, const QString &description)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index])
            || (m_enforceReadonlyPresets && presets[index].isReadonly()))
        return false;
    const QString trimmed = description.trimmed();
    if (presets[index].getDescription() == trimmed)
        return true;
    presets[index].setDescription(trimmed);
    setModified(true);
    emit presetsChanged();
    return true;
}

bool WidgetLayout::setPresetShortcut(int id, const QString &shortcut)
{
    const int index = presetVectorIndexForId(id);
    if (index < 0 || isInternalPreset(presets[index])
            || (m_enforceReadonlyPresets && presets[index].isReadonly()))
        return false;
    const QString trimmed = shortcut.trimmed();
    const QString normalized = trimmed.isEmpty()
            ? QString() : QuteWidget::normalizeWidgetShortcut(trimmed);
    if (!trimmed.isEmpty() && normalized.isEmpty())
        return false;
    if (presets[index].getShortcut() == normalized)
        return true;
    presets[index].setShortcut(normalized);
    setModified(true);
    emit presetsChanged();
    return true;
}

QString WidgetLayout::getPresetName(int id) const
{
    const int index = presetVectorIndexForId(id);
    if (index >= 0)
        return presets[index].getName();
    qDebug() << "WidgetLayout::getPresetName invalid id.";
    return QString();
}

QString WidgetLayout::getPresetDescription(int id) const
{
    const int index = presetVectorIndexForId(id);
    if (index >= 0)
        return presets[index].getDescription();
    return QString();
}

QString WidgetLayout::getPresetShortcut(int id) const
{
    const int index = presetVectorIndexForId(id);
    if (index >= 0)
        return presets[index].getShortcut();
    return QString();
}

int WidgetLayout::presetIdForShortcut(const QString &shortcut) const
{
    const QString normalized = QuteWidget::normalizeWidgetShortcut(shortcut);
    if (normalized.isEmpty())
        return -1;
    for (const WidgetPreset &preset : presets) {
        if (isInternalPreset(preset))
            continue;
        if (preset.getShortcut() == normalized)
            return preset.getId();
    }
    return -1;
}

bool WidgetLayout::presetExists(int id) const
{
    return presetVectorIndexForId(id) >= 0;
}

QColor WidgetLayout::getColorFromElement(QDomElement elem)
{
    // Current format: the element's own text is the colour ("#RRGGBB").
    // Only direct text nodes count; QDomElement::text() would also concatenate
    // the digits of the old <r>/<g>/<b> children.
    QString text;
    for (QDomNode node = elem.firstChild(); !node.isNull();
         node = node.nextSibling()) {
        if (node.isText() || node.isCDATASection())
            text += node.nodeValue();
    }
    const QColor textColor(text.trimmed());
    if (textColor.isValid())
        return textColor;
    // Old format: separate <r>, <g>, <b> child elements.
    QDomElement er = elem.firstChildElement("r");
    QDomElement eg = elem.firstChildElement("g");
    QDomElement eb = elem.firstChildElement("b");
    return QColor(er.firstChild().nodeValue().toInt(),
                  eg.firstChild().nodeValue().toInt(),
                  eb.firstChild().nodeValue().toInt());
}

void WidgetLayout::copy()
{
    if (!m_editMode)
        return;
    QString text;
    widgetsMutex.lock();
    const int count = qMin(editWidgets.size(), m_widgets.size());
    for (int i = 0; i < count; ++i) {
        if (editWidgets[i]->isSelected())
            text += m_widgets[i]->getWidgetXmlText() + "\n";
    }
    widgetsMutex.unlock();
    if (!text.isEmpty())
        qApp->clipboard()->setText(text);
}

void WidgetLayout::cut()
{
    if (!m_editMode)
        return;
    WidgetLayout::copy();
    widgetsMutex.lock();
    for (int i = editWidgets.size() - 1; i >= 0 ; i--) {
        if (editWidgets[i]->isSelected()) {
            widgetsMutex.unlock();
            deleteWidget(m_widgets[i]);
            widgetsMutex.lock();
        }
    }
    widgetsMutex.unlock();
    markHistory();
    setModified(true);
}

void WidgetLayout::paste()
{
    if (!m_editMode)
        return;
    QClipboard *clipboard = qApp->clipboard();
    const QString clipboardText = clipboard->text();
    if (clipboardText.trimmed().isEmpty())
        return;
    QDomDocument doc;
    const QDomDocument::ParseResult parse =
            doc.setContent("<doc>" + clipboardText + "</doc>");
    if (!parse) {
        qDebug() << "WidgetLayout::paste Parsing Error:" << parse.errorMessage
                 << parse.errorLine << parse.errorColumn << clipboardText;
        return;
    }
    QDomElement docElement = doc.firstChildElement("doc");
    QDomElement pl = docElement.firstChildElement("bsbObject");
    if (pl.isNull())
        return;
    deselectAll();
    // Pasting into another document (or pasting twice) needs fresh UUIDs and
    // remapped tab-container assignments. Offset stays false so a copied
    // widget keeps its authored position when moved between files.
    m_uuidRemap.clear();
    bool pasted = false;
    while (!pl.isNull()) {
        const int before = m_widgets.size();
        newXmlWidget(pl, false, true);
        if (m_widgets.size() > before) {
            if (!editWidgets.isEmpty())
                editWidgets.last()->select();
            pasted = true;
        }
        pl = pl.nextSiblingElement("bsbObject");
    }
    m_uuidRemap.clear();
    if (pasted) {
        markHistory();
        setModified(true);
    }
}

bool WidgetLayout::hasFocusWithin() const
{
    QWidget *focus = QApplication::focusWidget();
    if (focus == nullptr)
        return false;
    for (QWidget *widget = focus; widget != nullptr; widget = widget->parentWidget()) {
        if (widget == this)
            return true;
        if (auto *scrollArea = qobject_cast<QScrollArea *>(widget)) {
            if (scrollArea->widget() == this)
                return true;
        }
    }
    return false;
}

namespace {
QString widgetXmlValue(const QDomElement &object, const QString &tag,
                       const QString &fallback = QString())
{
    const QDomElement child = object.firstChildElement(tag);
    return child.isNull() ? fallback : child.text();
}

void setWidgetXmlValue(QDomDocument &doc, QDomElement &object,
                       const QString &tag, const QString &text)
{
    QDomElement child = object.firstChildElement(tag);
    if (child.isNull()) {
        child = doc.createElement(tag);
        object.appendChild(child);
    }
    while (!child.firstChild().isNull())
        child.removeChild(child.firstChild());
    child.appendChild(doc.createTextNode(text));
}

void removeWidgetXmlChildren(QDomElement &object, const QStringList &tags)
{
    for (const QString &tag : tags) {
        QDomElement child = object.firstChildElement(tag);
        while (!child.isNull()) {
            QDomElement next = child.nextSiblingElement(tag);
            object.removeChild(child);
            child = next;
        }
    }
}

void appendWidgetXmlText(QDomDocument &doc, QDomElement &object,
                         const QString &tag, const QString &text)
{
    QDomElement child = doc.createElement(tag);
    child.appendChild(doc.createTextNode(text));
    object.appendChild(child);
}

void appendCopiedWidgetXml(QDomDocument &doc, QDomElement &object,
                           const QDomElement &source, const QString &sourceTag,
                           const QString &targetTag = QString())
{
    const QDomElement sourceChild = source.firstChildElement(sourceTag);
    if (sourceChild.isNull())
        return;
    QDomElement child = doc.createElement(
                targetTag.isEmpty() ? sourceTag : targetTag);
    const QDomNamedNodeMap attributes = sourceChild.attributes();
    for (int i = 0; i < attributes.count(); ++i) {
        const QDomAttr attribute = attributes.item(i).toAttr();
        child.setAttribute(attribute.name(), attribute.value());
    }
    child.appendChild(doc.createTextNode(sourceChild.text()));
    object.appendChild(child);
}
} // namespace

bool WidgetLayout::replaceWidgetWithXml(QuteWidget *widget,
                                        const QDomElement &object)
{
    if (widget == nullptr || object.isNull())
        return false;
    int oldIndex = -1;
    bool wasSelected = false;
    widgetsMutex.lock();
    oldIndex = m_widgets.indexOf(widget);
    if (oldIndex >= 0 && oldIndex < editWidgets.size())
        wasSelected = editWidgets.at(oldIndex)->isSelected();
    widgetsMutex.unlock();
    if (oldIndex < 0)
        return false;

    deleteWidget(widget);
    m_uuidRemap.clear();
    const int before = m_widgets.size();
    newXmlWidget(object, false, false);
    m_uuidRemap.clear();
    if (m_widgets.size() != before + 1)
        return false;

    // Keep the replacement at the old z-order position instead of appending
    // it on top of the other widgets.
    widgetsMutex.lock();
    QuteWidget *replacement = m_widgets.takeLast();
    m_widgets.insert(qMin(oldIndex, m_widgets.size()), replacement);
    if (!editWidgets.isEmpty()) {
        FrameWidget *frame = editWidgets.takeLast();
        editWidgets.insert(qMin(oldIndex, editWidgets.size()), frame);
        if (wasSelected)
            frame->select();
        else
            frame->deselect();
    }
    for (QuteWidget *w : m_widgets)
        w->raise();
    for (FrameWidget *f : editWidgets)
        f->raise();
    widgetsMutex.unlock();
    raiseSelectedFrames();
    if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible())
        updateNameOverlay(true);
    markHistory();
    setModified(true);
    return true;
}

void WidgetLayout::transformLabelToTextBrowser(QuteWidget *widget)
{
    if (widget == nullptr || widget->getWidgetTypeID() != QuteWidgetType::LABEL)
        return;
    QDomDocument doc;
    const QDomDocument::ParseResult parse = doc.setContent(widget->getWidgetXmlText());
    if (!parse) {
        qDebug() << "WidgetLayout::transformLabelToTextBrowser parse error:"
                 << parse.errorMessage << parse.errorLine << parse.errorColumn;
        return;
    }
    QDomElement object = doc.documentElement();
    if (object.isNull() || object.tagName() != "bsbObject")
        return;
    object.setAttribute("type", "BSBTextBrowser");

    // Label-only presentation fields are not part of a TextBrowser.
    for (QDomElement child = object.firstChildElement(); !child.isNull(); ) {
        const QString tag = child.tagName();
        QDomElement next = child.nextSiblingElement();
        if (tag == u"alignment"_s || tag == u"valignment"_s
                || tag == u"precision"_s || tag == u"textorientation"_s) {
            object.removeChild(child);
        }
        child = next;
    }
    // The label text becomes Markdown content.
    QDomElement textFormat = object.firstChildElement("textformat");
    if (textFormat.isNull()) {
        textFormat = doc.createElement("textformat");
        object.appendChild(textFormat);
    }
    while (!textFormat.firstChild().isNull())
        textFormat.removeChild(textFormat.firstChild());
    textFormat.appendChild(doc.createTextNode("markdown"));

    replaceWidgetWithXml(widget, object);
}

void WidgetLayout::transformSpinBoxToScrollNumber(QuteWidget *widget)
{
    if (widget == nullptr || widget->getWidgetTypeID() != QuteWidgetType::SPINBOX)
        return;
    QDomDocument doc;
    const QDomDocument::ParseResult parse = doc.setContent(widget->getWidgetXmlText());
    if (!parse) {
        qDebug() << "WidgetLayout::transformSpinBoxToScrollNumber parse error:"
                 << parse.errorMessage << parse.errorLine << parse.errorColumn;
        return;
    }
    QDomElement object = doc.documentElement();
    if (object.isNull() || object.tagName() != "bsbObject")
        return;
    // A spin box's resolution is its value increment; for a scroll number that
    // is the step. One step per mouse pixel is the natural mapping.
    const QString spinStep = widgetXmlValue(object, u"resolution"_s, u"0.01000000"_s);
    object.setAttribute("type", "BSBScrollNumber");
    removeWidgetXmlChildren(object, {u"showArrows"_s});
    setWidgetXmlValue(doc, object, u"resolution"_s, u"1.00000000"_s);
    setWidgetXmlValue(doc, object, u"step"_s,
                      spinStep.isEmpty() ? u"0.01000000"_s : spinStep);
    if (object.firstChildElement(u"mouseControl"_s).isNull()) {
        QDomElement mouseControl = doc.createElement(u"mouseControl"_s);
        mouseControl.setAttribute(u"act"_s, u""_s);
        object.appendChild(mouseControl);
    }
    replaceWidgetWithXml(widget, object);
}

void WidgetLayout::transformScrollNumberToSpinBox(QuteWidget *widget)
{
    if (widget == nullptr || widget->getWidgetTypeID() != QuteWidgetType::SCROLLNUMBER)
        return;
    QDomDocument doc;
    const QDomDocument::ParseResult parse = doc.setContent(widget->getWidgetXmlText());
    if (!parse) {
        qDebug() << "WidgetLayout::transformScrollNumberToSpinBox parse error:"
                 << parse.errorMessage << parse.errorLine << parse.errorColumn;
        return;
    }
    QDomElement object = doc.documentElement();
    if (object.isNull() || object.tagName() != "bsbObject")
        return;
    // The scroll number's step becomes the spin box resolution.
    const QString step = widgetXmlValue(object, u"step"_s);
    const QString legacyResolution = widgetXmlValue(object, u"resolution"_s, u"1.00000000"_s);
    const QString resolution = step.isEmpty() ? legacyResolution : step;
    object.setAttribute("type", "BSBSpinBox");
    removeWidgetXmlChildren(object,
                            {u"step"_s, u"padding"_s, u"bordercolor"_s,
                             u"bordermode"_s, u"borderradius"_s, u"borderwidth"_s,
                             u"showPrefix"_s, u"prefixBaseline"_s,
                             u"prefixVSize"_s, u"prefixHSize"_s,
                             u"mouseControl"_s});
    setWidgetXmlValue(doc, object, u"resolution"_s,
                      resolution.isEmpty() ? u"1.00000000"_s : resolution);
    if (object.firstChildElement(u"showArrows"_s).isNull())
        setWidgetXmlValue(doc, object, u"showArrows"_s, u"true"_s);
    replaceWidgetWithXml(widget, object);
}

void WidgetLayout::transformControllerToSlider(QuteWidget *widget)
{
    if (widget == nullptr || widget->getWidgetTypeID() != QuteWidgetType::CONTROLLER)
        return;
    QDomDocument sourceDoc;
    const QDomDocument::ParseResult parse =
            sourceDoc.setContent(widget->getWidgetXmlText());
    if (!parse) {
        qDebug() << "WidgetLayout::transformControllerToSlider parse error:"
                 << parse.errorMessage << parse.errorLine << parse.errorColumn;
        return;
    }
    const QDomElement source = sourceDoc.documentElement();
    if (source.isNull() || source.tagName() != "bsbObject")
        return;
    const QString controllerType = widgetXmlValue(source, u"type"_s)
            .trimmed().toLower();
    if (controllerType != u"fill"_s && controllerType != u"line"_s)
        return;

    const QRect body = widget->bodyGeometry();
    const bool horizontal = body.width() > body.height();
    const QString channel = horizontal
            ? widgetXmlValue(source, u"objectName"_s)
            : widgetXmlValue(source, u"objectName2"_s);
    const QString minimum = horizontal
            ? widgetXmlValue(source, u"xMin"_s, u"0.00000000"_s)
            : widgetXmlValue(source, u"yMin"_s, u"0.00000000"_s);
    const QString maximum = horizontal
            ? widgetXmlValue(source, u"xMax"_s, u"1.00000000"_s)
            : widgetXmlValue(source, u"yMax"_s, u"1.00000000"_s);
    const QString value = horizontal
            ? widgetXmlValue(source, u"xValue"_s, u"0.00000000"_s)
            : widgetXmlValue(source, u"yValue"_s, u"0.00000000"_s);
    const QString color = widgetXmlValue(source, u"color"_s, u"#00ff00"_s);
    const QString borderColor = widgetXmlValue(source, u"borderColor"_s, color);
    const QString backgroundColor =
            widgetXmlValue(source, u"bgcolor"_s, u"#202020"_s);
    const QString borderWidth =
            widgetXmlValue(source, u"borderWidth"_s, u"0.00000000"_s);
    const QString pointSize =
            widgetXmlValue(source, u"pointsize"_s, u"1.00000000"_s);
    const QString exponent =
            widgetXmlValue(source, u"exponent"_s, u"1.00000000"_s);

    // Build a clean slider XML document. The slider body matches the
    // controller body; the ruler stays hidden so it does not enlarge the body.
    QDomDocument doc;
    QDomElement object = doc.createElement(u"bsbObject"_s);
    object.setAttribute(u"type"_s, horizontal ? u"BSBHSlider"_s : u"BSBVSlider"_s);
    const QString version = source.attribute(u"version"_s);
    object.setAttribute(u"version"_s, version.isEmpty() ? u"2"_s : version);
    doc.appendChild(object);

    appendWidgetXmlText(doc, object, u"objectName"_s, channel);
    for (const QString &tag : {u"x"_s, u"y"_s, u"width"_s, u"height"_s,
                               u"uuid"_s, u"widgetName"_s, u"visible"_s,
                               u"enabled"_s, u"midichan"_s, u"midicc"_s,
                               u"description"_s}) {
        appendCopiedWidgetXml(doc, object, source, tag);
    }
    appendWidgetXmlText(doc, object, u"minimum"_s, minimum);
    appendWidgetXmlText(doc, object, u"maximum"_s, maximum);
    appendWidgetXmlText(doc, object, u"exponent"_s, exponent);
    appendWidgetXmlText(doc, object, u"step"_s, u"0.00000000"_s);
    appendWidgetXmlText(doc, object, u"value"_s, value);
    appendWidgetXmlText(doc, object, u"mode"_s, u"lin"_s);
    {
        QDomElement mouseControl = doc.createElement(u"mouseControl"_s);
        mouseControl.setAttribute(u"act"_s, u"jump"_s);
        mouseControl.appendChild(doc.createTextNode(u"continuous"_s));
        object.appendChild(mouseControl);
    }
    appendWidgetXmlText(doc, object, u"resolution"_s, u"-1.00000000"_s);
    appendWidgetXmlText(doc, object, u"flatStyle"_s, u"true"_s);
    appendWidgetXmlText(doc, object, u"bgcolor"_s, backgroundColor);
    appendWidgetXmlText(doc, object, u"foreground"_s, color);
    appendWidgetXmlText(doc, object, u"fillcolor"_s, color);
    appendWidgetXmlText(doc, object, u"bordercolor"_s, borderColor);
    appendWidgetXmlText(doc, object, u"borderWidth"_s, borderWidth);
    appendWidgetXmlText(doc, object, u"borderRadius"_s, u"0.00000000"_s);
    appendWidgetXmlText(doc, object, u"thumbWidth"_s,
                        controllerType == u"line"_s ? pointSize
                                                    : u"0.00000000"_s);
    appendWidgetXmlText(doc, object, u"thumbPadding"_s, u"0.00000000"_s);
    appendWidgetXmlText(doc, object, u"thumbRadius"_s, u"0.00000000"_s);
    appendWidgetXmlText(doc, object, u"fillMode"_s,
                        controllerType == u"line"_s ? u"thumb"_s : u"fill"_s);
    appendWidgetXmlText(doc, object, u"backgroundMode"_s, u"jump"_s);
    appendWidgetXmlText(doc, object, u"rulermode"_s, u"hide"_s);
    appendWidgetXmlText(doc, object, u"rulerscale"_s, u"linear"_s);
    appendWidgetXmlText(doc, object, u"rulercolor"_s, borderColor);
    appendWidgetXmlText(doc, object, u"bodySize"_s, u"true"_s);

    replaceWidgetWithXml(widget, object);
}
void WidgetLayout::setEditEnabled(bool enabled)
{
    // Enabling edit capability must not enter edit mode by itself; disabling it
    // leaves edit mode if it was active.
    m_enableEdit = enabled;
    if (!enabled && m_editMode)
        setEditMode(false);
}

void WidgetLayout::setEditMode(bool active)
{
    if (!m_enableEdit) {
        return;
    }
    const bool changed = m_editMode != active;
    setHoveredWidget(nullptr);
    if (active) {
        widgetsMutex.lock();
        foreach (FrameWidget *frame, editWidgets) {
            retireFrameLocked(frame);
        }
        editWidgets.clear();
        foreach (QuteWidget * widget, m_widgets) {
            createEditFrame(widget);
            setWidgetToolTip(widget,m_tooltips);
        }
        widgetsMutex.unlock();
        applyTabVisibility();
    }
    else {
        widgetsMutex.lock();
        foreach (FrameWidget *frame, editWidgets) {
            retireFrameLocked(frame);
        }
        editWidgets.clear();
        widgetsMutex.unlock();
    }
    m_editMode = active;
    m_keyboardPos = QPoint(0, 0);
    updateKeyboardPositionOverlay();
    if (active)
        setFocusedWidget(nullptr);
    widgetsMutex.lock();
    for (QuteWidget *widget : m_widgets)
        setWidgetMouseTransparency(widget, active);
    widgetsMutex.unlock();
    // Showing hidden widgets/frames changes childrenRect(); recompute the
    // contained layout size so their frames are inside the active area.
    adjustLayoutSize();
    updateCreateOverlayVisibility();
    if (changed)
        emit editModeChanged(active);
    // These shortcuts are only meaningful while editing; disabling them outside
    // edit mode keeps Page Up/Down free for scrolling or focused widgets.
    sendToFrontAct->setEnabled(active);
    sendToBackAct->setEnabled(active);
    bringForwardAct->setEnabled(active);
    sendBackwardAct->setEnabled(active);
    updateSelectActionsEnabled();
    updateEditSelectionActions();
    if (toggleLockedAct != nullptr)
        toggleLockedAct->setEnabled(active && !getSelectedWidgets().isEmpty());
    updateNameOverlay(true);
}

void WidgetLayout::setDrawingEnabled(bool enabled)
{
    if (m_drawingEnabled == enabled) {
        return;
    }
    m_drawingEnabled = enabled;
    // Suppressing updates for the layout also suppresses paint events for all
    // child widgets. Values and channel snapshots keep flowing; only the
    // visible representation is frozen.
    setUpdatesEnabled(enabled);
    if (!enabled) {
        return;
    }
    // Bring pending values and the latest graph data back on screen.
    refreshWidgets();
    QMutexLocker locker(&layoutMutex);
    for (Curve *curve : curves) {
        setCurveData(curve);
    }
    update();
}

void WidgetLayout::setFrameColors(const QColor &unselected, const QColor &selected)
{
    FrameWidget::setFrameColors(unselected, selected);
    for (FrameWidget *frame : editWidgets)
        frame->refreshFrameAppearance();
}

void WidgetLayout::setNameOverlayOpacity(double opacity)
{
    FrameWidget::setNameOverlayOpacity(opacity);
    for (FrameWidget *frame : editWidgets) {
        if (frame != nullptr)
            frame->update();
    }
    if (m_namePeekOverlay != nullptr) {
        m_namePeekOverlay->update();
        for (QWidget *child : m_namePeekOverlay->findChildren<QWidget *>())
            child->update();
        updateNameOverlay(true);
    }
}

void WidgetLayout::setNameOverlayCrisp(bool crisp)
{
    FrameWidget::setNameOverlayCrisp(crisp);
    for (FrameWidget *frame : editWidgets) {
        if (frame != nullptr)
            frame->update();
    }
    if (m_namePeekOverlay != nullptr) {
        m_namePeekOverlay->update();
        for (QWidget *child : m_namePeekOverlay->findChildren<QWidget *>())
            child->update();
        updateNameOverlay(true);
    }
}

void WidgetLayout::createEditFrame(QuteWidget* widget)
{
    // This function should be locked from outside always
    FrameWidget * frame = new FrameWidget(this);
    frame->setWidget(widget);
    // Badges are drawn by the panel-level name overlay, which can extend them
    // beyond widgets that are too small to hold them.
    frame->setShowNameOverlay(false);
    installHoverFilter(this, frame);
    // The constructor runs before the widget is bound, so refresh now that the
    // locked flag is known (locked widgets get a dotted frame).
    frame->refreshFrameAppearance();
    frame->setFocusProxy(this);
    frame->setGeometry(widget->x(), widget->y(), widget->width(), widget->height());
    //       frame->setMouseTracking(false);  //Only track mouse when buttons are pressed
    frame->show();
    frame->setVisible(widget->editFrameVisible());
    editWidgets.append(frame);
    connect(frame, SIGNAL(popUpMenu(QPoint)), widget, SLOT(popUpMenu(QPoint)));
    connect(frame, SIGNAL(deselectAllSignal()), this, SLOT(deselectAll()));
    connect(frame, SIGNAL(moved( QPair<int, int> )),
            this, SLOT(widgetMoved( QPair<int, int> )));
    connect(frame, SIGNAL(resized( QPair<int, int> )),
            this, SLOT(widgetResized( QPair<int, int> )));
    connect(frame, SIGNAL(resizedTopLeft( QPair<int, int> )),
            this, SLOT(widgetResizedTopLeft( QPair<int, int> )));
    connect(frame, SIGNAL(mouseReleased()), this, SLOT(markHistoryGeometry()));
    connect(frame, SIGNAL(selectionStarted(QPoint)), this, SLOT(beginWidgetSelection(QPoint)));
    connect(frame, SIGNAL(selectionMoved(QPoint)), this, SLOT(continueSelection(QPoint)));
    connect(frame, SIGNAL(selectionFinished()), this, SLOT(endSelection()));
    connect(frame, SIGNAL(selectThrough(QPoint)), this, SLOT(selectThroughWidgets(QPoint)));
    connect(frame, SIGNAL(editWidget()), widget, SLOT(openProperties()));
    connect(frame, SIGNAL(widgetSelected(QuteWidget*)),
            this, SLOT(widgetSelected(QuteWidget*)));
    connect(frame, SIGNAL(widgetUnselected(QuteWidget*)),
            this, SLOT(widgetUnselected(QuteWidget*)));

}

void WidgetLayout::markHistory()
{
    markHistoryInternal(false);
}

void WidgetLayout::markHistoryGeometry()
{
    // A move or resize has finished: recompute which widgets now belong to a
    // tab container before the geometry is captured in the undo history.
    recomputeTabMembership();
    applyTabVisibility();
    // Keep the keyboard navigation point on the selection after it has moved.
    syncKeyboardPositionFromSelection();
    markHistoryInternal(true);
}

void WidgetLayout::markHistoryInternal(bool geometryOnly)
{
    // Z-order changes also change tab membership, so keep assignments in sync
    // before the XML snapshot is taken.
    recomputeTabMembership();
    applyTabVisibility();
    const QString text = getWidgetsText();
    const QHash<QString, QRect> geometry = currentWidgetGeometry();
    if (m_history.isEmpty()) {
        m_history.append(HistoryEntry());
        m_historyIndex = 0;
    }
    const QString currentXml = m_history[m_historyIndex].xml;
    if (currentXml == text) {
        return;  // nothing changed
    }
    if (!currentXml.isEmpty()) {
        m_historyIndex++;
    }
    if (m_historyIndex >= CSQT_MAX_UNDO) {
        m_history.pop_front();
        m_historyIndex--;
    }
    if (m_history.size() != m_historyIndex + 1) {
        m_history.resize(m_historyIndex + 1);
    }
    HistoryEntry entry;
    entry.xml = text;
    entry.geometryOnly = geometryOnly;
    entry.geometry = geometry;
    m_history[m_historyIndex] = entry;
}

QHash<QString, QRect> WidgetLayout::currentWidgetGeometry()
{
    QHash<QString, QRect> geometry;
    widgetsMutex.lock();
    geometry.reserve(m_widgets.size());
    for (QuteWidget *widget : m_widgets) {
        const QRect body = widget->bodyGeometry();
        geometry.insert(widget->getUuid(), body);
    }
    widgetsMutex.unlock();
    return geometry;
}

void WidgetLayout::applyHistoryGeometry(const QHash<QString, QRect> &geometry)
{
    // Restore geometry in place (no widget is destroyed or created). Used to
    // undo/redo move and resize actions without reloading the whole panel.
    widgetsMutex.lock();
    for (int i = 0; i < m_widgets.size(); i++) {
        QuteWidget *widget = m_widgets[i];
        auto it = geometry.constFind(widget->getUuid());
        if (it == geometry.constEnd()) {
            continue;
        }
        const QRect r = it.value();
        if (r.width() <= 0 || r.height() <= 0) {
            continue;
        }
        widget->setProperty("CSQT_x", widget->pointsFromPixels(r.x()));
        widget->setProperty("CSQT_y", widget->pointsFromPixels(r.y()));
        widget->setProperty("CSQT_width", widget->pointsFromPixels(r.width()));
        widget->setProperty("CSQT_height", widget->pointsFromPixels(r.height()));
        widget->setWidgetGeometry(r.x(), r.y(), r.width(), r.height());
        if (i < editWidgets.size()) {
            editWidgets[i]->setGeometry(widget->geometry());
        }
    }
    widgetsMutex.unlock();
    adjustLayoutSize();
    syncKeyboardPositionFromSelection();
    widgetChanged();
    setModified(true);
}

void WidgetLayout::deleteWidget(QuteWidget *widget)
{
    if (m_hoveredWidget == widget)
        setHoveredWidget(nullptr);
    const QString embeddedName = widget->property("CSQT_embedded").toString();
    widgetsMutex.lock();
    int index = m_widgets.indexOf(widget);
    if (index < 0) {
        // Already removed (e.g. during a reload); nothing to do.
        widgetsMutex.unlock();
        return;
    }
    m_activeWidgets = index;  // Allow all widgets before this one to be active
    m_widgets.remove(index);
    for (QuteWidget *candidate : m_widgets) {
        if (candidate != nullptr
                && candidate->getWidgetTypeID() == QuteWidgetType::TABCONTAINER) {
            static_cast<QuteTabContainer *>(candidate)->removeAssignment(widget->getUuid());
        }
    }
    // Remove only this widget from the channel cache. Clearing the whole cache
    // would make every other channel briefly fall back to discovery, which has
    // side effects on widgets that are not being removed.
    for (auto it = channelNameToWidgets.begin(); it != channelNameToWidgets.end(); ) {
        it.value().removeAll(widget);
        if (it.value().isEmpty()) {
            it = channelNameToWidgets.erase(it);
        } else {
            ++it;
        }
    }
    if (!widget->getWidgetName().isEmpty()
            && m_widgetNameToWidget.value(widget->getWidgetName()) == widget) {
        m_widgetNameToWidget.remove(widget->getWidgetName());
    }
    if (!editWidgets.isEmpty()) {
        retireFrameLocked(editWidgets[index]);
        editWidgets.remove(index);
    }
    index = consoleWidgets.indexOf(dynamic_cast<QuteConsole *>(widget));
    if (index >= 0) {
        consoleWidgets.remove(index);
    }
    index = graphWidgets.indexOf(dynamic_cast<QuteGraph *>(widget));
    if (index >= 0)
        graphWidgets.remove(index);
    index = scopeWidgets.indexOf(dynamic_cast<QuteScope *>(widget));
    if (index >= 0)
        scopeWidgets.remove(index);
    index = spectrogramWidgets.indexOf(
                dynamic_cast<QuteSpectrogram *>(widget));
    if (index >= 0)
        spectrogramWidgets.remove(index);
    index = spectrographWidgets.indexOf(
                dynamic_cast<QuteSpectrograph *>(widget));
    if (index >= 0)
        spectrographWidgets.remove(index);
    index = waveformWidgets.indexOf(dynamic_cast<QuteWaveform *>(widget));
    if (index >= 0)
        waveformWidgets.remove(index);
    m_activeWidgets = m_widgets.size();  // Allow all widgets again
    retireWidgetLocked(widget);
    publishChannelSnapshotLocked();
    widgetsMutex.unlock();
    if (m_namePeekOverlay != nullptr && m_namePeekOverlay->isVisible())
        updateNameOverlay(true);
    widgetChanged(widget);
    // An image that carried its picture in the document leaves no orphaned
    // <CsFileB> entry behind. Another widget may share the same entry.
    if (!embeddedName.isEmpty())
        removeEmbeddedFileIfUnused(embeddedName);
}

void WidgetLayout::newValue(QPair<QString, double> channelValue)
{
    // THREADING CONTRACT: this slot must only be called on the GUI thread.
    // See the QString overload of newValue() for the full explanation: the Csound
    // performance thread only enqueues raw values (enqueueOutputValue()), which are
    // applied later via processCsoundUpdates() on the GUI thread, and widget signals
    // are emitted during GUI interaction.
    if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
        qWarning() << Q_FUNC_INFO << "called from a non-GUI thread!"
                   << "This should never happen. Dropping update for channel"
                   << channelValue.first;
        return;
    }

    auto channelName = channelValue.first;
    if(channelName.isEmpty())
        return;
        
    if(channelName[0] == '_') {
        if (channelName == "_PresetIndex") {
            requestPresetIndex(channelValue.second);
            return;
        }
    }
        
    QString path;
    auto idx = channelName.indexOf("/");
    if (idx >= 0) {
        path = channelName.mid(idx+1);
        channelName = channelName.left(idx);
    }

    // Mirror the string overload of newValue(): when a path is given, e.g.
    // outvalue "b1/CSQT_x", 10, the value addresses a property of the widget(s)
    // bound to the address, not the widget's value.
    bool sentAsMessage = false;
    if (!path.isEmpty() && !channelName.isEmpty()) {
        if (!widgetsMutex.tryLock(1)) {
            QDEBUG << "Could not acquire widgets lock";
            return;
        }
        for (int i = 0; i < m_widgets.size(); i++) {
            QuteWidget *w = m_widgets[i];
            // Properties can be addressed through the widget's Name or through
            // either of its channels (e.g. a controller's x/y channels). A channel
            // may be shared by several widgets; a Name is unique within the file
            // and identifies exactly one widget (see m_widgetNameToWidget).
            const bool matchesName = !w->getWidgetName().isEmpty()
                    && w->getWidgetName() == channelName;
            const bool matchesChannel = w->getChannelName() == channelName
                    || w->getChannel2Name() == channelName;
            if (!matchesName && !matchesChannel)
                continue;
            // A label or image is addressed by its Name only; its channel must
            // never modify it (see also QuteText::setValue()).
            if ((w->getWidgetTypeID() == QuteWidgetType::LABEL
                 || w->getWidgetTypeID() == QuteWidgetType::IMAGE)
                    && !matchesName)
                continue;
            w->widgetMessage(path, channelValue.second);
            sentAsMessage = true;
        }
        widgetsMutex.unlock();
    }

    if (sentAsMessage) {
        // A message to the widget, not a value change: do not set the value and
        // do not feed it back to Csound (mirrors the string overload).
        return;
    }

    setValue(channelName, channelValue.second);

    // Now store the value in the changes buffer to read from chnget
    valueMutex.lock();
    if(newValues.contains(channelName))
        newValues[channelName] = channelValue.second;
    else
        newValues.insert(channelName, channelValue.second);
    valueMutex.unlock();
}

void WidgetLayout::newValue(QPair<QString, QString> channelValue)
{
    // THREADING CONTRACT: this slot must only be called on the GUI thread.
    // There are exactly two kinds of callers, both on the GUI thread:
    //   1. processCsoundUpdates(), which drains the outvalue queue from updateData()
    //      (the GUI update timer). The Csound performance thread only enqueues raw
    //      values (enqueueOutputString()); it never calls this directly.
    //   2. Signal connections from the widgets themselves (e.g. QuteLineEdit,
    //      QuteButton, see registerWidget()), which are emitted during GUI
    //      interaction and therefore also arrive on the GUI thread.
    // Touching widgets from any other thread is undefined behaviour, so fail loudly
    // instead of silently corrupting state.
    if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
        qWarning() << Q_FUNC_INFO << "called from a non-GUI thread!"
                   << "This should never happen. Dropping update for channel"
                   << channelValue.first;
        return;
    }

    const QString fullName = channelValue.first;
    // Reserved action channel: outvalue "_Locate", "path/to/file" reveals the
    // file in the system file manager. Relative paths are relative to the
    // document, not to CsoundQt's working directory.
    if (fullName == u"_Locate"_s) {
        locateFile(channelValue.second);
        return;
    }
    if (fullName == u"_PresetName"_s) {
        requestPresetName(channelValue.second);
        return;
    }
    const int slashIdx = fullName.indexOf("/");
    const bool hasPath = slashIdx >= 0;
    QString channelName = hasPath ? fullName.left(slashIdx) : fullName;
    const QString path = hasPath ? fullName.mid(slashIdx + 1) : QString();
    // Send value to a widget if channel matches
    if(!widgetsMutex.tryLock(1)) {
        QDEBUG << "Could not acquire widgets lock";
        return;
    }
    bool updateValue = true;
    if (!channelName.isEmpty()) {
        for (int i = 0; i < m_widgets.size(); i++){
            QuteWidget *w = m_widgets[i];
            // Match the widget's Name or either of its channels (see the numeric
            // overload of newValue()).
            const bool matchesName = !w->getWidgetName().isEmpty()
                    && w->getWidgetName() == channelName;
            const bool matchesChannel = w->getChannelName() == channelName
                    || w->getChannel2Name() == channelName;
            if (!matchesName && !matchesChannel)
                continue;
            const bool isStatic = w->getWidgetTypeID() == QuteWidgetType::LABEL
                    || w->getWidgetTypeID() == QuteWidgetType::IMAGE
                    || w->getWidgetTypeID() == QuteWidgetType::TEXTBROWSER;
            if (!hasPath) {
                // Plain value update: a label or image is not a value widget.
                if (isStatic)
                    continue;
                w->setValue(channelValue.second);
            } else {
                // A "<name|channel>/<property>" message (e.g. "b1/color") modifies
                // the widget via widgetMessage() -> applyInternalProperties().
                // Labels and images are addressable by their Name only.
                if (isStatic && !matchesName)
                    continue;
                w->widgetMessage(path, channelValue.second);
                // This is a message to the widget, not a value change, so it must
                // not be stored in the channel changes buffer below.
                updateValue = false;
            }
        }
    }
    widgetsMutex.unlock();
    // Now store the value in the changes buffer to read from chnget
    if (updateValue && !channelName.isEmpty()) {
        if (!stringValueMutex.tryLock(1)) {
            QDEBUG << "Could not acquire string value mutex";
            return;
        }
        if(newStringValues.contains(channelValue.first))
            newStringValues[channelValue.first] = channelValue.second;
        else
            newStringValues.insert(channelValue.first, channelValue.second);
        stringValueMutex.unlock();
    }
}


void WidgetLayout::queueEvent(QString eventLine)
{
    emit queueEventSignal(eventLine);
}

void WidgetLayout::duplicate()
{
    if(!m_editMode)
        return;
    widgetsMutex.lock();
    QList<int> selectedWidgets;
    for (int i = 0; i < editWidgets.size() ; i++) {
        if (editWidgets[i]->isSelected()) {
            selectedWidgets << i;
        }
    }
    m_uuidRemap.clear();
    for (int i = 0; i < selectedWidgets.size() ; i++) {
        int index = selectedWidgets[i];
        editWidgets[index]->deselect();
        QDomDocument doc;
        doc.setContent(m_widgets[index]->getWidgetXmlText());
        widgetsMutex.unlock();
        newXmlWidget(doc.firstChildElement("bsbObject"), true, true);
        widgetsMutex.lock();
        // editWidgets.last()->select();
    }
    widgetsMutex.unlock();
    markHistory();
    // The UUID remap is only for this duplicate operation. Keeping it would
    // remap the original widget's tab assignment again on the next tab change.
    m_uuidRemap.clear();
    setModified(true);
}

void WidgetLayout::deleteSelected()
{
    widgetsMutex.lock();
    for (int i = editWidgets.size() - 1; i >= 0 ; i--) {
        if (!editWidgets[i]->isSelected())
            continue;
        widgetsMutex.unlock();
        deleteWidget(m_widgets[i]);
        widgetsMutex.lock();
    }
    widgetsMutex.unlock();
    markHistory();
    setModified(true);
}

void WidgetLayout::toggleSelectedWidgetsLocked()
{
    if (!m_editMode)
        return;
    const QList<QuteWidget *> selected = getSelectedWidgets();
    if (selected.isEmpty())
        return;

    bool changed = false;
    for (QuteWidget *widget : selected) {
        // Only widgets that expose the property can be locked (labels and
        // text browsers). Do not create it on widgets that do not support it.
        if (!widget->property("CSQT_locked").isValid())
            continue;
        widget->setProperty("CSQT_locked",
                            !widget->property("CSQT_locked").toBool());
        changed = true;
    }
    if (!changed)
        return;

    // Locked/unlocked frames use different border styles (dotted vs solid).
    widgetsMutex.lock();
    const int count = qMin(editWidgets.size(), m_widgets.size());
    for (int i = 0; i < count; i++) {
        if (editWidgets[i]->isSelected())
            editWidgets[i]->refreshFrameAppearance();
    }
    widgetsMutex.unlock();
    markHistory();
    setModified(true);
}

void WidgetLayout::moveSelected(int horiz, int vert, int grid) {
    widgetsMutex.lock();

    // Determine a single movement delta for the whole selection by snapping the
    // bounding-box top-left to the grid. Snapping each widget on its own would
    // change the relative positions within a multi-widget selection.
    int minx = 0;
    int miny = 0;
    bool anySelected = false;
    for (int i = 0; i < editWidgets.size(); i++) {
        if (!editWidgets[i]->isSelected())
            continue;
        QPoint pos = m_widgets[i]->pos();
        if (!anySelected) {
            minx = pos.x();
            miny = pos.y();
            anySelected = true;
        } else {
            minx = qMin(minx, pos.x());
            miny = qMin(miny, pos.y());
        }
    }
    if (!anySelected) {
        widgetsMutex.unlock();
        return;
    }

    int dx = horiz;
    int dy = vert;
    if (grid > 1) {
        dx = int(round((minx + horiz) / (double)grid)) * grid - minx;
        dy = int(round((miny + vert) / (double)grid)) * grid - miny;
    }

    for (int i = editWidgets.size() - 1; i >= 0 ; i--) {
        if(!editWidgets[i]->isSelected())
            continue;
        widgetsMutex.unlock();
        QPoint pos = m_widgets[i]->pos();
        int x = pos.x() + dx;
        int y = pos.y() + dy;
        m_widgets[i]->move(x, y);
        editWidgets[i]->move(x, y);
        // Keep the stored geometry in sync, as mouse dragging does in
        // widgetMoved().
        syncWidgetPosition(m_widgets[i]);
        widgetsMutex.lock();
    }
    widgetsMutex.unlock();
    // Moving a widget past the current extent must grow the panel, just as a
    // mouse drag does (see widgetMoved()).
    adjustLayoutSize();
    markHistoryGeometry();
    setModified(true);
}

void WidgetLayout::resizeSelected(int horiz, int vert, int grid)
{
    widgetsMutex.lock();
    bool anySelected = false;
    int right = 0;
    int bottom = 0;
    for (int i = 0; i < editWidgets.size(); ++i) {
        if (!editWidgets[i]->isSelected())
            continue;
        const QRect body = m_widgets[i]->bodyGeometry();
        const int widgetRight = body.x() + body.width();
        const int widgetBottom = body.y() + body.height();
        if (!anySelected) {
            right = widgetRight;
            bottom = widgetBottom;
            anySelected = true;
        } else {
            right = qMax(right, widgetRight);
            bottom = qMax(bottom, widgetBottom);
        }
    }
    if (!anySelected) {
        widgetsMutex.unlock();
        return;
    }

    int dx = 0;
    int dy = 0;
    if (horiz != 0) {
        dx = horiz;
        if (grid > 1)
            dx = int(round((right + horiz) / double(grid))) * grid - right;
    }
    if (vert != 0) {
        dy = vert;
        if (grid > 1)
            dy = int(round((bottom + vert) / double(grid))) * grid - bottom;
    }
    widgetsMutex.unlock();
    if (dx == 0 && dy == 0)
        return;

    // widgetResized applies the same delta to every selected widget from its
    // bottom-right corner, clamps minimum sizes and keeps properties/frames in
    // sync, just like dragging the corner handle.
    widgetResized(qMakePair(dx, dy));
    markHistoryGeometry();
    setModified(true);
}

void WidgetLayout::undo()
{
    if(m_historyIndex <= 0)
        return;
    // If the change being undone only moved/resized widgets, restore the
    // geometry in place instead of reloading (and destroying) the whole panel.
    const bool geometryOnly = m_history[m_historyIndex].geometryOnly;
    m_historyIndex--;
    applyHistoryEntry(m_historyIndex, geometryOnly);
}

void WidgetLayout::redo()
{
    if (m_historyIndex >= m_history.size() - 1)
        return;
    m_historyIndex++;
    applyHistoryEntry(m_historyIndex, m_history[m_historyIndex].geometryOnly);
}

void WidgetLayout::applyHistoryEntry(int targetIndex, bool geometryOnly)
{
    if (geometryOnly) {
        applyHistoryGeometry(m_history[targetIndex].geometry);
        return;
    }
    // If only widgets were added or removed, apply the change incrementally so
    // that the widgets that stay are neither destroyed nor recreated (undoing a
    // removal must not disturb the widgets that are still there).
    if (tryApplyStructuralChange(targetIndex)) {
        return;
    }
    loadXmlWidgets(m_history[targetIndex].xml);
}

bool WidgetLayout::tryApplyStructuralChange(int targetIndex)
{
    if (targetIndex < 0 || targetIndex >= m_history.size()) {
        return false;
    }
    const HistoryEntry &target = m_history[targetIndex];
    if (target.geometry.isEmpty()) {
        return false;  // no state information; use the full reload
    }

    QSet<QString> targetUuids;
    for (auto it = target.geometry.constBegin(); it != target.geometry.constEnd(); ++it) {
        targetUuids.insert(it.key());
    }
    QSet<QString> currentUuids;
    widgetsMutex.lock();
    for (QuteWidget *w : m_widgets) {
        currentUuids.insert(w->getUuid());
    }
    widgetsMutex.unlock();

    if (currentUuids == targetUuids) {
        // Same set of widgets: this was not a structural change (e.g. a
        // property edit); let the caller do a full reload.
        return false;
    }

    const QHash<QString, RuntimeState> runtime = captureRuntimeState();

    // Remove widgets that do not exist in the target state.
    const QVector<QuteWidget *> live = m_widgets;
    for (QuteWidget *w : live) {
        if (!targetUuids.contains(w->getUuid())) {
            deleteWidget(w);
        }
    }

    // Re-create widgets that exist in the target state but are missing now.
    QSet<QString> liveUuids;
    widgetsMutex.lock();
    for (QuteWidget *w : m_widgets) {
        liveUuids.insert(w->getUuid());
    }
    widgetsMutex.unlock();
    const QSet<QString> missing = targetUuids - liveUuids;
    if (!missing.isEmpty()) {
        QDomDocument doc;
        if (!doc.setContent(target.xml)) {
            return false;
        }
        QDomNodeList panel = doc.elementsByTagName("bsbPanel");
        QDomNode p = panel.item(0);
        if (p.isNull()) {
            return false;
        }
        const QDomNodeList children = p.childNodes();
        for (int i = 0; i < children.size(); ++i) {
            QDomElement element = children.item(i).toElement();
            if (element.isNull() || element.tagName() != "bsbObject") {
                continue;
            }
            QString uuid;
            for (QDomNode n = element.firstChild(); !n.isNull(); n = n.nextSibling()) {
                if (n.toElement().tagName() == "uuid") {
                    uuid = n.toElement().text();
                    break;
                }
            }
            if (missing.contains(uuid)) {
                newXmlWidget(element);
            }
        }
    }

    restoreRuntimeState(runtime);
    return true;
}


void WidgetLayout::updateData()
{
    if (closing == 1) {
        closing = 0;
        return;
    }

    if(!m_updating)
        return;

    processCsoundUpdates(); // Apply outvalue updates queued by the performance thread
    refreshWidgets();
    // Scope, waveform, spectrogram and spectrograph push their own live
    // frames from here. During a zoom the panel (and their backing content)
    // is being resized, so hold those frames until it settles.
    const bool renderFrames = m_drawingEnabled && !m_zoomFramesSuppressed;

    int const refresh_rate = m_updateRate;
    int const msec = 1000 / refresh_rate;
    
    if (!layoutMutex.tryLock(1)) {
        updateTimer.singleShot(msec, this, SLOT(updateData()));
        return;
    }
    while (!newCurveBuffer.isEmpty()) {
        Curve * curve = newCurveBuffer.takeFirst();
        newCurve(curve);  // Register new curve
    }
    // Check for graph updates after creating new curves.
    // Csound calls the draw callback once per display update and reuses the
    // data buffer, so every queued WINDAT for a curve points at the same latest
    // data. The buffer is a stack drained newest-first, so keep only the first
    // (newest) entry per curve instead of redrawing once per queued update.
    QSet<uintptr_t> updatedCurves;
    while (curveUpdateBufferCount > 0) {
        WINDAT * curveData = &curveUpdateBuffer[curveUpdateBufferCount--];
        if (updatedCurves.contains(curveData->windid)) {
            continue;
        }
        updatedCurves.insert(curveData->windid);
        Curve *curve = (Curve *) getCurveById(curveData->windid);
        if (curve != nullptr) {
            curve->set_size(curveData->npts);    // number of points
            curve->set_data(curveData->fdata);
            curve->set_caption(curveData->caption);
            curve->set_max(curveData->max);
            curve->set_min(curveData->min);
            curve->set_absmax(curveData->absmax);
            // Y axis scaling factor
            // curve->set_y_scale(windat->y_scale);
            if (renderFrames)
                setCurveData(curve);
        }
        // delete curveData; //FIXME don't do this deleting here...
    }
    if (renderFrames) {
        for (int i = 0; i < scopeWidgets.size(); i++) {
            if (scopeWidgets[i]->isWidgetEnabled())
                scopeWidgets[i]->updateData();
        }
        for (int i = 0; i < waveformWidgets.size(); i++) {
            if (waveformWidgets[i]->isWidgetEnabled())
                waveformWidgets[i]->updateData();
        }
        for (int i = 0; i < spectrogramWidgets.size(); i++) {
            if (spectrogramWidgets[i]->isWidgetEnabled())
                spectrogramWidgets[i]->updateData();
        }
        for (int i = 0; i < spectrographWidgets.size(); i++) {
            if (spectrographWidgets[i]->isWidgetEnabled())
                spectrographWidgets[i]->updateData();
        }
    }
    layoutMutex.unlock();
    closing = 0;
    updateTimer.singleShot(msec, this, SLOT(updateData()));
}

void WidgetLayout::widgetSelected(QuteWidget *widget)
{
    if (!m_keyboardNavigationInProgress)
        syncKeyboardPositionFromSelection();
    if (toggleLockedAct != nullptr)
        toggleLockedAct->setEnabled(m_editMode && !getSelectedWidgets().isEmpty());
    updateEditSelectionActions();
    raiseSelectedFrames();
    emit widgetSelectedSignal(widget);
}

void WidgetLayout::widgetUnselected(QuteWidget *widget)
{
    if (!m_keyboardNavigationInProgress)
        syncKeyboardPositionFromSelection();
    if (toggleLockedAct != nullptr)
        toggleLockedAct->setEnabled(m_editMode && !getSelectedWidgets().isEmpty());
    updateEditSelectionActions();
    raiseSelectedFrames();
    emit widgetUnselectedSignal(widget);
}
