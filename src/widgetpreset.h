/*
	Copyright (C) 2009 Andres Cabrera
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

#ifndef WIDGETPRESET_H
#define WIDGETPRESET_H

#include <QtCore>

class PresetData
{
public:
	QString id;
	int mode; // 1=1 value 2=value2 4=stringValue  OR combination of these
	float value;
	float value2;
	QString stringValue;
};

class WidgetPreset
{
public:
	WidgetPreset();

	QString getXmlText() const;
	QString getName() const;
	int getId() const;
	int getSortOrder() const;
	QString getDescription() const;
	QString getShortcut() const;
	QDateTime getCreated() const;
	QDateTime getLastRecalled() const;
	QStringList getWidgetIds() const;
	bool isReadonly() const;
	//    int getMode(QString id);
	//    double getValue(QString id);
	//    double getValue2(QString id);
	//    QString getStringValue(QString id);
	int getMode(int index) const;
	double getValue(int index) const;
	double getValue2(int index) const;
	QString getStringValue(int index) const;

	void setName(QString name);
	void setId(int id);
	void setSortOrder(int sortOrder);
	void setDescription(QString description);
	void setShortcut(const QString &shortcut);
	void setCreated(const QDateTime &created);
	void setLastRecalled(const QDateTime &lastRecalled);
	void setReadonly(bool readonly);
	void addValue(QString id, double value);
	void addValue2(QString id, double value);
	void addStringValue(QString id, QString value);

	int idIndex(QString id) const;  // index of id data -1 if not exists

	void clear();
	//    void purge();

private:
	QString m_name;
	int m_id = 0;
	int m_sortOrder = 0;
	QString m_description;
	QString m_shortcut;
	QDateTime m_created;
	QDateTime m_lastRecalled;
	QVector<PresetData> m_data;
	bool m_readonly = false;
};

#endif // WIDGETPRESET_H
