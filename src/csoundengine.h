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

#ifndef CSOUNDENGINE_H
#define CSOUNDENGINE_H

#include <QStringList>
#include <QTimer>
#include <QFuture>
#include <QAtomicInt>
#include <QReadWriteLock>
#include <QHash>
#include <QSet>
#include <QByteArray>
#include <functional>

#include <csound.hpp>
#include <csPerfThread.hpp>
#include <cwindow.h> // Necessary for WINDAT struct
#include <csound_circular_buffer.h> // necessary for csoundCreateCircularBuffer and similar
#include <csound_graph_display.h> // necessary for WINDAT declaration


#ifdef CSQT_DEBUGGER
#include "csdebug.h"
#endif

#include "types.h"
#include "csoundoptions.h"


class ConsoleWidget;
class QuteScope;
class QuteGraph;
class Curve;
class CsoundEngine;
class WidgetLayout;
class MidiHandler;
class QuteWidget;

// Csound 5.10 needs to be destroyed for opcodes like ficlose to flush the output
// This still necessary for 5.12 and Csound6

#define CSQT_DESTROY_CSOUND


// A named Csound audio channel (declared/set from the orchestra, e.g. with
// "chnset asignal, \"name\"") that is monitored by one or more widgets. The
// performance thread appends ksmps samples per cycle into the ring buffer;
// widgets read it on the GUI thread.
struct AudioChannelMonitor {
	QByteArray nameUtf8;   // cached UTF-8 channel name (no allocation in the audio thread)
	RingBuffer buffer;
	int refCount = 0;      // number of widgets currently monitoring the channel
};

struct MouseChngetBinding {
	int mouseIndex = -1;
	cs_float *ptr = nullptr;
	cs_float lastValue = 0.0f;
};

struct CsoundUserData {
	int result; //result of csoundCompile()
	CSOUND *csound; // instance of csound
	CsoundPerformanceThread *perfThread;
	CsoundEngine *csEngine; // Pass engine
	WidgetLayout *wl; // Pass widgets
	MidiHandler *midiHandler; // For MIDI out
	QMutex *playMutex; //perfThread access Mutex
	/* performance */
	bool runDispatcher;
	QVector<double> mouseValues;
	RingBuffer audioOutputBuffer;
	bool enableWidgets; // Whether widget values are processed in the callback
	// Offline render peak metering: the largest absolute output sample of this
	// performance, in full-scale units (1.0 = 0 dBFS). Enabled per run.
	bool measurePeak = false;
	double peak = 0.0;

	/* current configuration */
	// Store some values to avoid function calls
	cs_float zerodBFS; //0dBFS value
	int numChnls;
	int sampleRate;
	long outputBufferSize;
	int msgRefreshTime; // In micro seconds

	MouseChngetBinding mouseChannelBindings[6];
	int mouseChannelCount = 0;

	// Channels are only queried at the start of run, so only channels defined in instr 0 are available
	QList<QString> inputChannelNames;
	QList<QString> outputChannelNames;
	QList<QString> outputStringChannelNames;
	QList<QString> displayChannelNames;  // BSBDisplay: polled by type at runtime
	QList<QVariant> previousOutputValues;
	// QList<QVariant> stringChannelValues;
	QHash<QString, QString> stringChannelValues;
	QHash<QString, cs_float*> channelPointers;
    QString lastRecordingOutfile;
    QSet<QString> outputChannelNamesSet;
    
	void *midiBuffer; //Csound Circular Buffer
	void *virtualMidiBuffer; //Csound Circular Buffer

};


class CsoundEngine : public QObject
{
	Q_OBJECT
public:
	CsoundEngine(ConfigLists *configlists);
	~CsoundEngine();

	static void outputValueCallback (CSOUND *csound,
									 const char *channelName,
									 void *channelValuePtr,
									 const void *channelType);
	static void inputValueCallback (CSOUND *csound,
									const char *channelName,
									void *channelValuePtr,
									const void *channelType);

	static int midiInOpenCb(CSOUND *csound, void **ud, const char *devName);
	static int midiReadCb(CSOUND *csound, void *ud_, unsigned char *buf, int nBytes);
	static int midiInCloseCb(CSOUND *csound, void *ud);
	static int midiOutOpenCb(CSOUND *csound, void **ud, const char *devName);
	static int midiWriteCb(CSOUND *csound, void *ud_, const unsigned char *buf, int nBytes);
	static int midiOutCloseCb(CSOUND *csound, void *ud);
	static const char *midiErrorStringCb(int);
	void queueMidiIn(std::vector<unsigned char> *message);
	void queueVirtualMidiIn(std::vector<unsigned char> &message);
	void sendMidiOut(QVector<unsigned char> &message);

	static void makeGraphCallback(CSOUND *csound, WINDAT *windat, const char *name);
	static void drawGraphCallback(CSOUND *csound, WINDAT *windat);
	static void killGraphCallback(CSOUND *csound, WINDAT *windat);
	static int exitGraphCallback(CSOUND *csound);
	static int keyEventCallback(void *userData,
								void *p,
								unsigned int type);
	static void csThread(void *data);  //Thread function (called after each performance pass by the performance thread)

	static void readWidgetValues(CsoundUserData *ud);
	static void writeWidgetValues(CsoundUserData *ud);
	static void setStringValueIfNecessary(CsoundUserData *ud, const QString &channel, QLatin1StringView s);

	//    void setCsoundOptions(const CsoundOptions &options);
	// Options unsafe to change while running
	void setWidgetLayout(WidgetLayout *wl);
	void setMidiHandler(MidiHandler *mh);
	// Options safe to change while running
	void enableWidgets(bool enable);
	// Select which _Mouse* channels are exposed as Csound control channels
	// for chnget. Called once before each performance.
	void configureMouseChnget(const QString &source);

	void registerConsole(ConsoleWidget *c);  // Messages generated by Csound and CsoundQt are passed to the consoles registered here, and nowhere else
	// Highest absolute output sample of the last performance in full-scale
	// units (1.0 = 0 dBFS). 0 when peak metering was off or nothing played.
	double peakLevel() const;
	QList<QPair<int, QString> > getErrorLines();
	void setConsoleBufferSize(int size);
	int popKeyPressEvent();
	int popKeyReleaseEvent();

	void processEventQueue();
	void flushQueues();
	// Drain messages from a specific Csound instance (used by syntax checks).
	void flushQueues(CSOUND *csound);
	void queueMessage(QString message);

	bool isRunning();
	bool isRecording();
	bool isPaused() {return m_paused; }
	// Current score time in seconds (0 when not running). Used for the
	// offline-render progress display.
	double scoreTime();

	// To pass to parent document for widget and display access
	CSOUND * getCsound();
    CsoundUserData *getUserData();
    void clearConsoles(void);

	// Named audio channel monitoring (used by the scope widget). Acquire/release
	// are called from the GUI thread; the performance thread fills the buffers.
	// Monitor objects persist for the lifetime of the engine so widget-held
	// pointers never dangle.
	AudioChannelMonitor *acquireAudioMonitor(const QString &name);
	void releaseAudioMonitor(AudioChannelMonitor *monitor);
	void resetAudioMonitors();

#ifdef CSQT_DEBUGGER
	bool m_debugging;

	static void breakpointCallback(CSOUND *csound, debug_bkpt_info_t *bkpt_info, void *udata);
	void setDebug();
	void pauseDebug();
	void continueDebug();
	void stopDebug();
	void addInstrumentBreakpoint(double instr, int skip);
	void removeInstrumentBreakpoint(double instr);
	void addBreakpoint(int line, int instr, int skip);
	void removeBreakpoint(int line, int instr);
	void setStartingBreakpoints(QVector<QVariantList> bps);
	QVector<QVariantList> getVaribleList();
	QVector<QVariantList> getInstrumentList();
	int getCurrentLine();
	QVector<QVariantList> m_varList;
	QVector<QVariantList> m_instrumentList;
	QAtomicInt m_currentLine;
	QMutex variableMutex;
	QMutex instrumentMutex;
	QVector<QVariantList> m_startBreakpoints;
#endif

public slots:
	int play(CsoundOptions *options);
	void stop();
	void pause();
	int startRecording(int format, QString filename);
	void stopRecording();
	void queueEvent(QString eventLine, int delay = 0);
	void keyPressForCsound(int key);  // For key press events from consoles and widget panel
	void keyReleaseForCsound(int key);

	void registerScope(QuteScope *scope);
	//    void unregisterScope(QuteScope *scope);
	void registerGraph(QuteGraph *scope);
    void requestCsoundUserData(QuteWidget *widget);
	void logWidgetMessage(QString message, int role); // From widget layout, with an explicit console role

	void evaluate(QString code);

	// Register a callback invoked synchronously (possibly from a non-GUI thread)
	// after the performance thread has stopped but before the Csound instance is
	// reset/destroyed. Callers can use this to copy data (e.g. f-table contents)
	// out of a performance before it disappears.
	void addBeforeCleanupCallback(void *key, std::function<void(CSOUND *)> callback);
	void removeBeforeCleanupCallback(void *key);

public:
    QVector<ConsoleWidget *> consoles;  // Consoles registered for message printing
    int runCsound();
	void stopCsound();
	void cleanupCsound();
    int checkSyntax();
    // Values of the current performance (valid while the engine is running).
    int currentSampleRate() const;
    int currentKsmps() const;
    int currentChannels(bool input) const;

private:
	void runBeforeCleanupCallbacks();

	QReadWriteLock m_beforeCleanupLock;
	QHash<void *, std::function<void(CSOUND *)> > m_beforeCleanupCallbacks;

	void setupChannels();
	void setupCallbacks();
	void fillAudioChannelMonitors(CsoundUserData *ud);

	QHash<QString, AudioChannelMonitor *> m_audioMonitors;
	QMutex m_audioMonitorsMutex;
	QVector<cs_float> m_audioMonitorScratch;

	QList <int> getAnsiKeySequence(int key);

	QFuture<void> m_msgUpdateThread;
	static void messageListDispatcher(void *data); // Function run in updater thread

	CsoundUserData *ud;

	CsoundOptions m_options;
	QSet<QString> m_mouseChngetChannels;

	int m_consoleBufferSize;
	QMutex m_messageMutex; // Protection for message queue
	QStringList messageQueue;  // Messages from Csound execution
	QMutex keyMutex; // For keys pressed to pass to Csound from console and widget panel
	QList <int> keyPressBuffer; // protected by keyMutex
	QList <int> keyReleaseBuffer; // protected by keyMutex

	bool m_recording;
	bool m_paused;
    // To prevent from starting a Csound instance while another is starting or closing
    QMutex m_playMutex;
	QMutex eventMutex;
    QMutex csoundMutex;
	QVector<QString> eventQueue;
	int m_refreshTime; // time in milliseconds for widget value updates (both input and output)
	QVector<unsigned long> eventTimeStamps;
	int eventQueueSize;

private slots:

signals:
	void errorLines(QList<QPair<int, QString> >);
	void passMessages(QString msg);
	void stopSignal(); // Sent when performance has stopped internally to inform others.playFromParent()
	void breakpointReached();
};

#endif // CSOUNDENGINE_H
