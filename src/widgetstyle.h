/*
    Copyright (C) 2025 CsoundQt contributors

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it and/or modify
    it under the terms of the GNU Lesser General Public License as published
    by the Free Software Foundation; either version 2.1 of the License, or
    (at your option) any later version.

    CsoundQt is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public
    License along with CsoundQt; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
*/

#ifndef WIDGETSTYLE_H
#define WIDGETSTYLE_H

#include <QAbstractScrollArea>
#include <QApplication>
#include <QColor>
#include <QDebug>
#include <QEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QProxyStyle>
#include <QScrollArea>
#include <QScrollBar>
#include <QStringList>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionDockWidget>
#include <QTabBar>
using namespace Qt::StringLiterals;

// How much smaller dock-panel titles are drawn than the widget's normal font.
constexpr qreal DOCK_TITLE_FONT_DELTA = 0.9;

// Some desktop styles (e.g. Breeze) put themed icons on dialog buttons
// (Yes/No/Cancel/...). Those icons follow the desktop icon theme rather than
// the application palette, so they can end up dark-on-dark when CsoundQt uses
// a dark palette. Use text-only dialog buttons everywhere instead, matching the
// Fusion style behaviour. The proxy wraps whatever style is active, so it must
// be re-applied whenever the widget style changes.
class DialogButtonStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    bool usesFusionStyle() const
    {
        return baseStyle() != nullptr
                && baseStyle()->objectName().compare(
                    u"Fusion"_s, Qt::CaseInsensitive) == 0;
    }

    inline static int s_toolTipWakeUpDelay = 500;

    static void setToolTipWakeUpDelay(int milliseconds)
    {
        s_toolTipWakeUpDelay = qMax(0, milliseconds);
    }

    int styleHint(StyleHint hint, const QStyleOption *option = nullptr,
                  const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override
    {
        if (hint == SH_ToolTip_WakeUpDelay)
            return s_toolTipWakeUpDelay;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }

    void drawControl(ControlElement element, const QStyleOption *option,
                     QPainter *painter, const QWidget *widget = nullptr) const override
    {
        // Dock panel title bars are a little too prominent at the normal UI
        // font size; draw just the title with a slightly smaller font.
        if (element == CE_DockWidgetTitle && option != nullptr) {
            QStyleOptionDockWidget dockOption(
                        *static_cast<const QStyleOptionDockWidget *>(option));
            QFont font = widget != nullptr ? widget->font() : QApplication::font();
            if (font.pointSizeF() > 0.0) {
                font.setPointSizeF(qMax(1.0, font.pointSizeF() - DOCK_TITLE_FONT_DELTA));
            } else if (font.pixelSize() > 0) {
                font.setPixelSize(qMax(1, font.pixelSize() - qRound(DOCK_TITLE_FONT_DELTA)));
            }
            dockOption.fontMetrics = QFontMetrics(font);
            QProxyStyle::drawControl(element, &dockOption, painter, widget);
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (element == PE_IndicatorTabClose && option != nullptr
                && painter != nullptr && usesFusionStyle()) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const bool hovered = option->state & (State_MouseOver | State_Sunken);
            if (hovered) {
                QColor hover = option->palette.color(QPalette::Highlight);
                hover.setAlpha(option->state & State_Sunken ? 120 : 70);
                painter->setPen(Qt::NoPen);
                painter->setBrush(hover);
                const QRectF rect(option->rect);
                painter->drawRoundedRect(rect.adjusted(2.0, 2.0, -2.0, -2.0),
                                         3.0, 3.0);
            }
            const QColor color = hovered
                    ? option->palette.color(QPalette::Normal, QPalette::Text)
                    : option->palette.color(QPalette::Disabled, QPalette::Text);
            const int extent = qMax(6, qMin(12, qMin(option->rect.width(),
                                                      option->rect.height()) - 4));
            QRectF iconRect(0, 0, extent, extent);
            iconRect.moveCenter(QRectF(option->rect).center());
            const qreal scale = extent / 16.0;
            const qreal x1 = iconRect.left() + 4.0 * scale;
            const qreal x2 = iconRect.left() + 12.0 * scale;
            const qreal y1 = iconRect.top() + 4.0 * scale;
            const qreal y2 = iconRect.top() + 12.0 * scale;
            painter->setPen(QPen(color, 1.8 * scale, Qt::SolidLine,
                                 Qt::RoundCap, Qt::RoundJoin));
            painter->drawLine(QPointF(x1, y1), QPointF(x2, y2));
            painter->drawLine(QPointF(x2, y1), QPointF(x1, y2));
            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption *option,
                           const QSize &size, const QWidget *widget = nullptr) const override
    {
        QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
        if (type == CT_TabBarTab && option != nullptr && usesFusionStyle()) {
            const auto *tabBar = qobject_cast<const QTabBar *>(widget);
            if (tabBar != nullptr && tabBar->tabsClosable()
                    && tabBar->shape() != QTabBar::RoundedWest
                    && tabBar->shape() != QTabBar::RoundedEast) {
                // QTabBar sizes each tab to the close button height when one
                // is present. Keep the compact height of a tab without one.
                const int vspace = pixelMetric(PM_TabBarTabVSpace, option, widget);
                const int iconHeight = qMax(
                            pixelMetric(PM_TabBarIconSize, option, widget),
                            tabBar->iconSize().height());
                const int contentHeight = qMax(option->fontMetrics.height(),
                                               iconHeight);
                result.setHeight(qMin(result.height(),
                                      contentHeight + vspace));
            }
        }
        return result;
    }

    QIcon standardIcon(StandardPixmap standardIcon,
                       const QStyleOption *option = nullptr,
                       const QWidget *widget = nullptr) const override
    {
        switch (standardIcon) {
        case SP_DialogOkButton:
        case SP_DialogCancelButton:
        case SP_DialogCloseButton:
        case SP_DialogApplyButton:
        case SP_DialogResetButton:
        case SP_DialogHelpButton:
        case SP_DialogSaveButton:
        case SP_DialogSaveAllButton:
        case SP_DialogOpenButton:
        case SP_DialogYesButton:
        case SP_DialogYesToAllButton:
        case SP_DialogNoButton:
        case SP_DialogNoToAllButton:
        case SP_DialogAbortButton:
        case SP_DialogRetryButton:
        case SP_DialogIgnoreButton:
        case SP_DialogDiscardButton:
            return QIcon();
        default:
            return QProxyStyle::standardIcon(standardIcon, option, widget);
        }
    }
};

// The widget style CsoundQt uses when none has been chosen explicitly.
// On Linux that is Fusion, so the application looks the same on every
// distribution. On macOS and Windows it is empty, meaning Qt's own platform
// default (the native macOS style, windows11/windowsvista on Windows).
inline QString defaultWidgetStyleName()
{
#ifdef Q_OS_LINUX
    return u"Fusion"_s;
#else
    return QString();
#endif
}

// Name of the style CsoundQt installed last (see installWidgetStyle below).
// Qt replaces the application style with an internal QStyleSheetStyle as soon
// as any stylesheet is set - the code editor styles its scrollbars, and dialogs
// such as About have their own stylesheets - and that wrapper hides the real
// style from currentWidgetStyleName().
inline QString &installedWidgetStyleName()
{
    static QString name;
    return name;
}

// Whether the application uses the flat (thin, arrow-less) scrollbars. Set
// from the "Flat scrollbars" setting and only ever honoured for the Fusion
// style (see flatScrollBarsActive() below).
inline bool &flatScrollBarsEnabled()
{
    static bool enabled = true;
    return enabled;
}

// Flat scrollbar look used when the Fusion style is active and the "Flat
// scrollbars" setting is on: thin, arrow-less bars with a rounded handle. The
// track is filled with `background` (the surface behind the bars) so it blends
// into the surrounding area; clicking the track still pages.
inline QString flatScrollBarStyleSheet(const QColor &background)
{
    return uR"(
QScrollBar:vertical {
    width: 6px;
    background: %1;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: palette(mid);
    border-radius: 3px;
    min-height: 24px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
    background: none;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
}
QScrollBar:horizontal {
    height: 6px;
    background: %1;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: palette(mid);
    border-radius: 3px;
    min-width: 24px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0;
    background: none;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: none;
}
)"_s.arg(background.name());
}

// Name of the style currently in use. The application style is wrapped in
// DialogButtonStyle, whose own objectName is empty, so look at the base style
// it wraps.
inline QString currentWidgetStyleName()
{
    if (auto *proxy = qobject_cast<QProxyStyle *>(QApplication::style())) {
        if (proxy->baseStyle() != nullptr && !proxy->baseStyle()->objectName().isEmpty())
            return proxy->baseStyle()->objectName();
    }
    // A stylesheet is active: Qt hid the real style (see above), so fall back
    // to the name recorded when it was installed.
    if (!installedWidgetStyleName().isEmpty())
        return installedWidgetStyleName();
    if (QApplication::style() != nullptr)
        return QApplication::style()->objectName();
    return QString();
}

// The classic Qt "Windows" style is a legacy fallback that looks out of place
// on every platform - it is not the native Windows style, which is
// "windows11"/"windowsvista". Hide it from the chooser and never select it.
inline bool isHiddenWidgetStyle(const QString &name)
{
    return name.compare(u"Windows"_s, Qt::CaseInsensitive) == 0;
}

// Widget styles offered to the user: Qt's own keys in Qt's order, minus the
// hidden ones above.
inline QStringList availableWidgetStyleNames()
{
    QStringList keys = QStyleFactory::keys();
    keys.removeIf([](const QString &key) { return isHiddenWidgetStyle(key); });
    return keys;
}

// Resolve a configured style name to an available Qt style key. An empty
// config means "use the platform default". When the requested style is not
// available (e.g. its plugin was removed, or it is a hidden style) this falls
// back to the platform default, which itself may be empty (keep Qt's current
// style).
inline QString resolveWidgetStyleName(const QString &requested)
{
    const QString wanted = requested.isEmpty() ? defaultWidgetStyleName() : requested;
    if (!wanted.isEmpty()) {
        const QStringList keys = availableWidgetStyleNames();
        for (const QString &key : keys) {
            if (key.compare(wanted, Qt::CaseInsensitive) == 0)
                return key; // canonical key as Qt knows it
        }
        qWarning() << "Widget style not available:" << wanted
                   << "- using" << defaultWidgetStyleName();
    }
    return defaultWidgetStyleName();
}

// Create a style for a resolved name; returns nullptr when Qt's current style
// should be kept (empty name or style unavailable).
inline QStyle *createWidgetStyle(const QString &name)
{
    if (name.isEmpty())
        return nullptr;
    if (QStyle *style = QStyleFactory::create(name)) {
        style->setObjectName(name);
        return style;
    }
    return nullptr;
}

// Install an application style (nullptr keeps Qt's current style), wrapped in
// DialogButtonStyle so dialog buttons stay text-only. Also records which style
// is active, so widgets that adapt to the style (e.g. the editor scrollbars)
// can still tell which one it is once a stylesheet hides it (see above).
inline void installWidgetStyle(QStyle *style, const QString &name)
{
    if (style == nullptr)
        style = QApplication::style();
    if (style == nullptr)
        return;
    const QString installedName = name.isEmpty() ? style->objectName() : name;
    qApp->setStyle(new DialogButtonStyle(style));
    installedWidgetStyleName() = installedName.isEmpty()
            ? currentWidgetStyleName() : installedName;
}

// Whether the flat scrollbar look is active right now. It is a Fusion-only
// extra, controlled by the "Flat scrollbars" setting.
inline bool flatScrollBarsActive()
{
    return currentWidgetStyleName().compare(u"Fusion"_s, Qt::CaseInsensitive) == 0
            && flatScrollBarsEnabled();
}

// Background behind a scroll bar's track. A widget can override it with the
// "csqtFlatScrollBarBackground" property (e.g. the Text Browser widget, whose
// background can come from CSS rather than the palette). Otherwise use the
// scroll area viewport's background (Base for text/item views, Window for
// plain scroll areas).
inline QColor flatScrollBarBackground(const QScrollBar *bar)
{
    if (bar == nullptr)
        return QColor();
    const QVariant custom = bar->property("csqtFlatScrollBarBackground");
    if (custom.isValid()) {
        const QColor color = custom.value<QColor>();
        if (color.isValid())
            return color;
    }
    if (auto *area = qobject_cast<const QAbstractScrollArea *>(bar->parentWidget())) {
        if (QWidget *viewport = area->viewport()) {
            const QColor color = viewport->palette().color(viewport->backgroundRole());
            if (color.isValid())
                return color;
        }
    }
    const QColor color = bar->palette().color(bar->backgroundRole());
    if (color.isValid())
        return color;
    return bar->palette().color(QPalette::Window);
}

// Apply or remove the flat scrollbar look on a single scroll bar. Only Fusion
// gets it, and only when the "Flat scrollbars" option is on, so every other
// style keeps its native scrollbars.
inline void applyFlatScrollBarStyle(QScrollBar *bar)
{
    if (bar == nullptr)
        return;
    const bool active = flatScrollBarsActive();
    const bool owned = bar->property("csqtFlatScrollBarOwned").toBool();
    if (!active) {
        if (owned) {
            bar->setProperty("csqtFlatScrollBarOwned", false);
            if (!bar->styleSheet().isEmpty())
                bar->setStyleSheet(QString());
        }
        return;
    }
    if (!owned)
        bar->setProperty("csqtFlatScrollBarOwned", true);
    const QString sheet = flatScrollBarStyleSheet(flatScrollBarBackground(bar));
    if (bar->styleSheet() != sheet)
        bar->setStyleSheet(sheet);
}

// Apply or remove the flat scrollbar look on an abstract scroll area's bars.
inline void updateFlatScrollBarStyles(QAbstractScrollArea *area)
{
    if (area == nullptr)
        return;
    for (QScrollBar *bar : {area->verticalScrollBar(), area->horizontalScrollBar()})
        applyFlatScrollBarStyle(bar);
}

// Compatibility wrapper for callers that hold a QScrollArea pointer.
inline void updateFlatScrollBarStyle(QScrollArea *area)
{
    updateFlatScrollBarStyles(area);
}

// Update every existing scroll bar (used after a style or settings change).
inline void updateAllFlatScrollBarStyles()
{
    if (qApp == nullptr)
        return;
    const QWidgetList widgets = QApplication::allWidgets();
    for (QWidget *widget : widgets) {
        if (auto *bar = qobject_cast<QScrollBar *>(widget))
            applyFlatScrollBarStyle(bar);
    }
}

// Application-wide event filter that keeps the flat scrollbar look in sync
// for scroll bars created anywhere in the application (dialogs, consoles,
// lists, tables, combo popups, ...). Installed once from main().
class FlatScrollBarFilter : public QObject
{
public:
    explicit FlatScrollBarFilter(QObject *parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::Polish:
        case QEvent::PolishRequest:
        case QEvent::Show:
        case QEvent::StyleChange:
        case QEvent::PaletteChange:
        case QEvent::ParentChange:
        case QEvent::DynamicPropertyChange:
            break;
        default:
            return false;
        }
        if (auto *bar = qobject_cast<QScrollBar *>(watched)) {
            applyFlatScrollBarStyle(bar);
        } else if (auto *area = qobject_cast<QAbstractScrollArea *>(watched)) {
            updateFlatScrollBarStyles(area);
        }
        return false;
    }
};

inline void installFlatScrollBarFilter()
{
    if (qApp == nullptr)
        return;
    static FlatScrollBarFilter *filter = nullptr;
    if (filter == nullptr) {
        filter = new FlatScrollBarFilter(qApp);
        qApp->installEventFilter(filter);
    }
    updateAllFlatScrollBarStyles();
}

#endif // WIDGETSTYLE_H
