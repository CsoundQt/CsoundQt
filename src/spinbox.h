/*
	Copyright (C) 2026 CsoundQt contributors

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

#ifndef SPINBOX_H
#define SPINBOX_H

#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QLocale>
#include <QSpinBox>

#include <cmath>

// Spin boxes use the C locale regardless of the application/system locale.
// Localisation can be added later deliberately; for now decimal separators
// must be consistent and parseable in all property dialogs.
inline void setSpinBoxLocale(QAbstractSpinBox *spinBox)
{
	if (spinBox != nullptr)
		spinBox->setLocale(QLocale::c());
}

class CSpinBox : public QSpinBox
{
public:
	explicit CSpinBox(QWidget *parent = nullptr) : QSpinBox(parent)
	{
		setSpinBoxLocale(this);
	}
};

// A double spin box that shows at most six significant digits and drops
// trailing fractional zeros. Large values therefore do not display a noisy
// fractional part (e.g. -9999999999 instead of -9999999999.0000).
class CompactDoubleSpinBox : public QDoubleSpinBox
{
public:
	explicit CompactDoubleSpinBox(QWidget *parent = nullptr)
		: QDoubleSpinBox(parent)
	{
		setSpinBoxLocale(this);
	}

protected:
	QString textFromValue(double value) const override
	{
		int displayDecimals = decimals();
		const double magnitude = std::abs(value);
		if (std::isfinite(magnitude) && magnitude >= 1.0) {
			const int integerDigits = int(std::floor(std::log10(magnitude))) + 1;
			displayDecimals = qMin(displayDecimals,
			                       qMax(0, 6 - integerDigits));
		}
		QString text = QLocale::c().toString(value, 'f', displayDecimals);
		if (text.contains(QLatin1Char('.'))) {
			while (text.endsWith(QLatin1Char('0')))
				text.chop(1);
			if (text.endsWith(QLatin1Char('.')))
				text.chop(1);
		}
		if (text == QLatin1String("-0"))
			text = QLatin1String("0");
		return text;
	}
};

#endif // SPINBOX_H
