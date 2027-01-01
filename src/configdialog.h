/*
	Copyright (C) 2008, 2009 Andres Cabrera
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

#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include "ui_configdialog.h"
#include "configlists.h"

class CsoundQt;
class Options;
class CsoundOptions;
class QAction;
class QPlainTextEdit;
class QTimer;
class QPushButton;
class KeyboardShortcutsWidget;
class LevelLedMeter;
class AudioInputTest;

// Editor for the template used when creating a new csd file. Kept as a
// separate dialog so that the Settings dialog does not need a Template tab.
class TemplateDialog : public QDialog
{
	Q_OBJECT
public:
	explicit TemplateDialog(const QString &text, QWidget *parent = nullptr);
	QString text() const;

private:
	QPlainTextEdit *m_edit = nullptr;
};

class ConfigDialog : public QDialog, public Ui::ConfigDialog
{
	Q_OBJECT
public:
	ConfigDialog(CsoundQt *parent, Options *options, ConfigLists *configlists,
				 const QVector<QAction *> &keyActions,
				 const QHash<QAction *, QKeySequence> &defaultShortcuts);

	~ConfigDialog();
	int currentTab();
	void setCurrentTab(int index);
	// Whether a shortcut was assigned while the dialog was open. Those changes
	// are immediate: they are kept whatever button closes the dialog.
	bool shortcutsModified() const;




public slots:
	void warnOpcodeDir(bool on);

protected:
	void showEvent(QShowEvent *event) override;
	void hideEvent(QHideEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	CsoundQt* m_parent;
	bool m_tabOrderApplied = false;
	bool m_inputTestEnabled = false;
	bool m_tabOrderUpdatePending = false;
	void scheduleReadingOrderTabOrder();
	void applyReadingOrderTabOrder();
	Options *m_options;
	ConfigLists *m_configlists;
	QString m_csdTemplate;
	KeyboardShortcutsWidget *m_shortcutsWidget = nullptr;
	QHash<QString, QList<AudioDeviceInfo>> m_audioDeviceCache;
	int m_overrideOutputChannels = 2;
	int m_overrideInputChannels = 2;
	QTimer *m_inputTestTimer = nullptr;
	QTimer *m_inputTestRestartTimer = nullptr;
	AudioInputTest *m_inputTest = nullptr;
	LevelLedMeter *m_inputMeter1 = nullptr;
	LevelLedMeter *m_inputMeter2 = nullptr;
	QPushButton *m_outputTestButton = nullptr;
	void browseFile(QString &destination);
	void browseSaveFile(QString &destination);
	void browseDir(QString &destination);
	void populateEditorThemes();
    int m_selectedOutputDeviceIndex;

private slots:
	virtual void accept();
	void apply(); // copy the widget values into m_options (OK and Apply)
	void duplicateEditorTheme();
	void openThemesFolder();
	void browseCsdocdir();
    void browseOpcode7dir64();
	void browseSadir();
	void browseSsdir();
	void browseIncdir();
	void browseExamplePath();
	void browseCsoundExecutable();
	void browseRenderFolder();
	void openDebugLog();
	void updateLogPathLabel();
	void browseTerminal();
	void browseBrowser();
	void browseWavePlayer();
	void selectAudioInput();
	void selectAudioOutput();
	// Cached per module and direction for the lifetime of this dialog.
	QList<AudioDeviceInfo> cachedAudioDeviceGroups(bool isOutput);
	void selectTextColor();
	void selectBgColor();
	void selectEditorBgColor();
	void selectWidgetFrameColorUnselected();
	void selectWidgetFrameColorSelected();
	void editTemplates();

	void on_internalMidiCheckBox_toggled(bool checked);
	void updateMidiControls(bool internalMidi);
	void updateAudioDeviceControls();
	void updateChannelControls();
	void resetChannelsMethodForBackend();
	void updateKsmpsControls();
	void selectDefaultAudioDeviceIfNeeded(bool isOutput);
	int selectedDeviceChannels(bool isOutput);
	void applyAudioOptions(CsoundOptions &options);
	void setupInputMeters();
	void scheduleInputTestRestart();
	void startInputTest();
	void stopInputTest();
	void updateInputMeters();
	void setOutputTestEnabled(bool enabled);
	void populateInternalMidiInterfaces();
	void populateCsoundMidiDevices();
	void updateMidiDeviceLists();
    void testAudioSetup();
    void recommendEnvironmentSettings();

    void onRtModuleComboBoxChanged(int index);
    void updateSamplerateComboBox();



signals:
	void disableInternalRtMidi();
	// Restore Defaults pressed in the Shortcuts tab; the application owns the
	// default assignments.
	void restoreDefaultShortcuts();
	//    void changeFont();

};

#endif
