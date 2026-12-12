/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General Public
	License as published by the Free Software Foundation; either
	version 2.1 of the License, or (at your option) any later version.
*/

#ifndef QUTETABCONTAINER_H
#define QUTETABCONTAINER_H

#include "qutewidget.h"

#include <QColor>
#include <QFont>
#include <QHash>
#include <QRectF>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class SelectColorButton;
class TabContainerWidget;

// A flat tabbed panel. It does not own its members: widgets stay flat children
// of WidgetLayout and are assigned to the topmost container that contains them.
class QuteTabContainer : public QuteWidget
{
	Q_OBJECT
public:
	explicit QuteTabContainer(QWidget *parent);
	~QuteTabContainer() override;

	QString getWidgetXmlText() override;
	QString getWidgetType() override;
	QuteWidgetType getWidgetTypeID() override;
	void applyInternalProperties() override;
	bool applyProperty(const QString &name) override;
	void setValue(double value) override;
	QSize constrainedWidgetSize(int w, int h) const override;
	QSize minimumSizeHint() const override;
	QSize sizeHint() const override;
	bool editModeClick(const QPoint &pos) override;
	QHash<QString, QString> propertyDescriptions() const override;

	QStringList tabs() const { return m_tabs; }
	int currentTab() const { return m_tabs.isEmpty() ? 0 : qBound(0, int(m_value), m_tabs.size() - 1); }
	QHash<QString, int> assignments() const { return m_assignments; }
	void setAssignments(const QHash<QString, int> &assignments) { m_assignments = assignments; }
	void setAssignment(const QString &uuid, int tab);
	void removeAssignment(const QString &uuid);
	int assignment(const QString &uuid) const { return m_assignments.value(uuid, -1); }

	QVector<QRectF> tabRects() const;
	int tabAt(const QPoint &pos) const;
	QFont labelFont() const;

signals:
	void tabChanged(int index);

public slots:
	void selectTab(int index);

protected:
	void createPropertiesDialog() override;
	void applyProperties() override;

private:
	QSize minimumTabSize() const;
	void updateGeometryFromTabs();
	void updateAppearance();

	QStringList m_tabs;
	QHash<QString, int> m_assignments;
	TabContainerWidget *m_containerWidget = nullptr;

	QLineEdit *m_tabsEdit = nullptr;
	QComboBox *m_fontCombo = nullptr;
	QDoubleSpinBox *m_fontSizeSpin = nullptr;
	QDoubleSpinBox *m_tabHPaddingSpin = nullptr;
	QDoubleSpinBox *m_tabVPaddingSpin = nullptr;
	QDoubleSpinBox *m_tabBorderWidthSpin = nullptr;
	QDoubleSpinBox *m_borderWidthSpin = nullptr;
	QComboBox *m_styleCombo = nullptr;
	SelectColorButton *m_unselectedBgButton = nullptr;
	SelectColorButton *m_selectedBgButton = nullptr;
	SelectColorButton *m_unselectedTextButton = nullptr;
	SelectColorButton *m_selectedTextButton = nullptr;
	QCheckBox *m_selectedBoldCheck = nullptr;
	QCheckBox *m_unselectedBoldCheck = nullptr;
	SelectColorButton *m_backgroundButton = nullptr;
	SelectColorButton *m_borderColorButton = nullptr;
};

#endif // QUTETABCONTAINER_H
