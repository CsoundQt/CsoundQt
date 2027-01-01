/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General
	Public License as published by the Free Software Foundation; either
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

#ifndef CSOUNDRUNTIME_H
#define CSOUNDRUNTIME_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QVector>
#include <functional>

#include "types.h"

// A named Csound audio channel (declared/set from the orchestra, e.g. with
// "chnset asignal, \"name\"") that is monitored by one or more widgets. The
// performance thread appends ksmps samples per cycle into the ring buffer;
// widgets read it on the GUI thread.
struct AudioChannelMonitor {
	QByteArray nameUtf8;   // cached UTF-8 channel name (no allocation in the audio thread)
	RingBuffer buffer;
	int refCount = 0;      // number of widgets currently monitoring the channel
};

// A snapshot of one PVS (f-signal) analysis frame read under the channel lock.
struct PvsSnapshot {
	int format = -1;       // PVS_AMP_FREQ, PVS_AMP_PHASE, ...
	int fftSize = 0;
	quint32 frameCount = 0;
	// fftSize + 2 interleaved values: amplitude/frequency or amplitude/phase.
	QVector<float> data;
};

// Restricted view of a Csound instance whose performance thread has stopped but
// which has not been reset/destroyed yet. Passed to before-cleanup callbacks so
// widgets can copy data (e.g. f-tables) out of Csound without ever seeing the
// CSOUND pointer. Callbacks run while the instance is stopped and must not
// call back into CsoundRuntime methods that take the engine's Csound lock.
class StoppedCsoundView {
public:
	virtual ~StoppedCsoundView() = default;
	// Copy an f-table into `out`. Returns false when the table does not exist.
	virtual bool getTableSnapshot(int tableNum, QVector<cs_float> &out) const = 0;
};

// The narrow interface widgets use to observe a running Csound instance.
// It never exposes CSOUND*, the performance thread, or the engine's locks,
// which keeps widget code independent of the Csound C API and is the
// precondition for moving the Csound instance into its own process.
class CsoundRuntime : public QObject
{
	Q_OBJECT
public:
	explicit CsoundRuntime(QObject *parent = nullptr) : QObject(parent) {}
	~CsoundRuntime() override = default;

	// --- state -----------------------------------------------------------
	// True while a performance thread is actively running.
	virtual bool isRunning() = 0;
	// Cached per-run metadata (0 / false before the first run).
	virtual int sampleRate() const = 0;
	virtual int ksmps() const = 0;
	virtual double tuningA4() const = 0;
	virtual int outputChannelCount() const = 0;

	// --- audio monitoring ------------------------------------------------
	// Named channel monitor (ring buffer filled by the performance thread).
	virtual AudioChannelMonitor *acquireAudioMonitor(const QString &name) = 0;
	virtual void releaseAudioMonitor(AudioChannelMonitor *monitor) = 0;
	// Interleaved output ring buffer of the performance.
	virtual RingBuffer *outputAudioBuffer() = 0;

	// --- snapshots and writes (safe on the GUI thread) -------------------
	// Copy an f-table into `out`. `identity` (if non-null) receives an opaque
	// token that changes when the underlying table storage is replaced.
	virtual bool getTableSnapshot(int tableNum, QVector<cs_float> &out,
	                              quintptr *identity = nullptr) = 0;
	// Copy the current frame of a PVS (f-signal) channel into `out`.
	virtual bool getPvsSnapshot(const QString &channel, PvsSnapshot &out) = 0;
	// Set a k-rate control channel to `value`.
	virtual bool setControlChannelValue(const QString &channel, double value) = 0;
	// Run Csound code on the performance thread. The callback runs on the
	// performance thread and may only touch atomics or other thread-safe data.
	// Returns false when the performance is not running or the engine is busy.
	using EvalCallback = void (*)(cs_float result, void *userdata);
	virtual bool evalCode(const QByteArray &code, EvalCallback callback,
	                      void *userdata) = 0;

	// --- lifecycle -------------------------------------------------------
	// Invoked synchronously after the performance thread has stopped but
	// before the Csound instance is reset/destroyed.
	virtual void addBeforeCleanupCallback(
	        void *key, std::function<void(const StoppedCsoundView &)> callback) = 0;
	virtual void removeBeforeCleanupCallback(void *key) = 0;

signals:
	void stopSignal();
};

#endif // CSOUNDRUNTIME_H
