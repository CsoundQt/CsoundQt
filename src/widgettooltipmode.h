/*
    Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it
    and/or modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.
*/

#ifndef WIDGETTOOLTIPMODE_H
#define WIDGETTOOLTIPMODE_H

// What a widget's tooltip contains. The values are persisted in the settings
// file, so append new modes rather than renumbering these.
enum class WidgetTooltipMode {
    Disabled = 0,   // no tooltips for widgets
    Description = 1,// only the widget's description (the default)
    Full = 2        // description, widget name, channel(s) and MIDI mapping
};

#endif // WIDGETTOOLTIPMODE_H
