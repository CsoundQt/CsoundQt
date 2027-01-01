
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


#include <QtConcurrent/QtConcurrent>
#include <QThread>

#ifdef Q_OS_WIN
#include <ole2.h> // for OleInitialize() FLTK bug workaround
#endif

#include <csound_type_system.h>

#include <algorithm>
#include <cstring>

#include "csoundengine.h"
#include "csoundhelper.h"
#include "widgetlayout.h"
#include "console.h"
#include "midihandler.h"
#include <QRegularExpression>


static const QStringList mouseChannelNames = {
    "_MouseX", "_MouseY", "_MouseRelX", "_MouseRelY",
    "_MouseBut1", "_MouseBut2"
};

static const QSet<QString> reservedChannels = {
    "_Play", "_Stop", "_Pause", "_Render", "_Locate",
    "_PresetManager", "_PresetIndex", "_PresetName",
    "_MouseX", "_MouseY", "_MouseRelX", "_MouseRelY",
    "_MouseBut1", "_MouseBut2"
};

CsoundEngine::CsoundEngine(ConfigLists *configlists) :
    m_options(configlists)
{
    QMutexLocker locker(&m_playMutex);
    ud = new CsoundUserData();
    ud->csEngine = this;
    ud->csound = nullptr;
    ud->perfThread = nullptr;
    ud->mouseValues.resize(6); // For _MouseX _MouseY _MouseRelX _MouseRelY _MouseBut1 and _MouseBut2 channels
    ud->sampleRate = 0;
    ud->numChnls = 0;
    ud->outputBufferSize = 0;
    ud->a4 = 0.0;
    ud->wl = nullptr;
    ud->midiBuffer = nullptr;
    ud->virtualMidiBuffer = nullptr;
    ud->playMutex = &m_playMutex;
    m_consoleBufferSize = 0;
    m_recording = false;
#ifndef CSQT_DESTROY_CSOUND
    ud->csound=csoundCreate( (void *) ud, nullptr);
    ud->midiBuffer = csoundCreateCircularBuffer(ud->csound, 1024, sizeof(unsigned char));
    Q_ASSERT(ud->midiBuffer);
#endif
    eventQueue.resize(CSQT_MAX_EVENTS);
    eventTimeStamps.resize(CSQT_MAX_EVENTS);
    eventQueueSize = 0;
    m_refreshTime = CSQT_QUEUETIMER_DEFAULT_TIME;  // TODO Eventually allow this to be changed
    ud->msgRefreshTime = m_refreshTime*1000;
    ud->runDispatcher = true;
    m_msgUpdateThread = QtConcurrent::run(messageListDispatcher, (void *) ud);
#ifdef CSQT_DEBUGGER
    m_debugging = false;
#endif
}

CsoundEngine::~CsoundEngine()
{
    disconnect(SIGNAL(passMessages(QString)),0,0);
    blockSignals(true); // QObject disconnects the rest on destruction
    ud->runDispatcher = false;
    m_msgUpdateThread.waitForFinished(); // Join the message thread
    stop();
    qDeleteAll(m_audioMonitors);
    m_audioMonitors.clear();
#ifndef CSQT_DESTROY_CSOUND
    csoundDestroy(ud->csound);
#endif
    delete ud;
}


void CsoundEngine::outputValueCallback (CSOUND *csound,
                                        const char *channelName,
                                        void *channelValuePtr,
                                        const void *channelType)
{
    // Called by csound when the 'outvalue' opcode is used, on the performance thread.
    // Keep this minimal: no QString, no logging, no widget access. Just copy the
    // raw name and value into the widget layout's lock free queue; the GUI thread
    // applies it at the next update (WidgetLayout::processCsoundUpdates()).
    CsoundUserData *ud = (CsoundUserData *) csoundGetHostData(csound);
    const char vartype = ((CS_TYPE *) channelType)->varTypeName[0];
    if (vartype == 'S' || vartype == 's') {
        ud->wl->enqueueOutputString(channelName, (const char *) channelValuePtr);
    }
    else if (vartype == 'k' || vartype == 'K') {
        ud->wl->enqueueOutputValue(channelName, *((cs_float *) channelValuePtr));
    }
}

void CsoundEngine::inputValueCallback (CSOUND *csound,
                                       const char *channelName,
                                       void *channelValuePtr,
                                       const void *channelType)
{
    // Called by the csound running engine when 'invalue' opcode is used
    // To pass data from CsoundQt to Csound

    CS_TYPE const *csChannelType = (CS_TYPE *) channelType;
    CsoundUserData *ud = (CsoundUserData *) csoundGetHostData(csound);
    char vartype = csChannelType->varTypeName[0];
    
    // QString channelTypeName = QString(csChannelType->varTypeName).toLower();
    if(vartype == 'S') {
        char *string = (char *) channelValuePtr;
        QString newValue = ud->wl->getStringForChannel(channelName);
        int maxlen = csoundGetChannelDatasize(csound, channelName);
        if (newValue.size() > 0) {
            strncpy(string, newValue.toLocal8Bit(), maxlen - 1);
            string[newValue.size()] = '\0';
        } else {
            string[0] = '\0';
        }
    }
    else if ( vartype == 'k' || vartype == 'K') {  // Not a string channel
        //FIXME check if mouse tracking is active, and move this from here
        cs_float *value = (cs_float *) channelValuePtr;
        bool handled = false;
        if (!strncmp(channelName, "_Mouse", 6)) {
            const char *suffix = &channelName[6];
            handled = true;
            if (!strcmp(suffix, "X"))
                *value = (cs_float) ud->mouseValues[0];
            else if (!strcmp(suffix, "Y"))
                *value = (cs_float) ud->mouseValues[1];
            else if (!strcmp(suffix, "RelX"))
                *value = (cs_float) ud->mouseValues[2];
            else if (!strcmp(suffix, "RelY"))
                *value = (cs_float) ud->mouseValues[3];
            else if (!strcmp(suffix, "But1"))
                *value = (cs_float) ud->mouseValues[4];
            else if (!strcmp(suffix, "But2"))
                *value = (cs_float) ud->mouseValues[5];
            else
                handled = false;
        }
        if (!handled) {
            // QString name(channelName);
            *value = (cs_float) ud->wl->getValueForChannel(channelName);
        }
    } else {
        QDEBUG << "Unsupported type";
    }
}

int CsoundEngine::midiInOpenCb(CSOUND *csound, void **ud, const char *devName)
{
    CsoundUserData *userData = (CsoundUserData *) csoundGetHostData(csound);
    Q_UNUSED(devName);
    Q_ASSERT(userData->midiBuffer);
    if (userData) {
        *ud = userData;
    } else {
        qDebug()  << "Error! userData not set for midiInOpenCb";
        return CSOUND_ERROR;
    }
    return CSOUND_SUCCESS;
}

int CsoundEngine::midiReadCb(CSOUND *csound, void *ud_, unsigned char *buf, int nBytes)
{
    CsoundUserData *ud = (CsoundUserData *) ud_;
    Q_UNUSED(csound);
    int count, countVirtual;
    count = csoundReadCircularBuffer(ud->csound, ud->midiBuffer, buf, nBytes);
    countVirtual = csoundReadCircularBuffer(ud->csound, ud->virtualMidiBuffer, buf + count, nBytes - count);
    return count + countVirtual;
}

int CsoundEngine::midiInCloseCb(CSOUND *csound, void *ud)
{
    Q_UNUSED(csound);
    Q_UNUSED(ud);
    return CSOUND_SUCCESS;
}

int CsoundEngine::midiOutOpenCb(CSOUND *csound, void **ud, const char *devName)
{
    CsoundUserData *userData = (CsoundUserData *) csoundGetHostData(csound);
    Q_UNUSED(devName);
    Q_ASSERT(userData->midiBuffer);
    if (userData) {
        *ud = userData;
    } else {
        QDEBUG  << "Error! userData not set for midiInOpenCb";
        return CSOUND_ERROR;
    }
    return CSOUND_SUCCESS;

}

int CsoundEngine::midiWriteCb(CSOUND *csound, void *ud_, const unsigned char *buf, int nBytes)
{
    CsoundUserData *userData = (CsoundUserData *) ud_;
    std::vector<unsigned char> message;
    Q_UNUSED(csound);
    message.push_back(*buf++);
    nBytes--;
    while (nBytes--) {
        if (*buf & 0x80) {
            userData->midiHandler->sendMidiOut(&message);
            message.clear();
        }
        message.push_back(*buf++);
    }
    if (message.size() > 0) {
        userData->midiHandler->sendMidiOut(&message);
    }
    return 0;
}

int CsoundEngine::midiOutCloseCb(CSOUND *csound, void *ud)
{
    (void) csound;
    (void) ud;
    return 0;
}

const char *CsoundEngine::midiErrorStringCb(int)
{

    return nullptr;
}

void CsoundEngine::queueMidiIn(std::vector< unsigned char > *message)
{
    if (ud->midiBuffer) {
        csoundWriteCircularBuffer(ud->csound, ud->midiBuffer, message->data(), message->size()* sizeof(unsigned char));
    }
}

void CsoundEngine::queueVirtualMidiIn(std::vector< unsigned char > &message)
{
    if (ud->virtualMidiBuffer) {
        csoundWriteCircularBuffer(ud->csound, ud->virtualMidiBuffer, message.data(), message.size()* sizeof(unsigned char));
    }
}

void CsoundEngine::sendMidiOut(QVector<unsigned char> &message)
{
    (void) message;
}


int CsoundEngine::keyEventCallback(void *userData,
                                   void *p,
                                   unsigned int type)
{
    if (type != CSOUND_CALLBACK_KBD_EVENT && type != CSOUND_CALLBACK_KBD_TEXT) {
        return 1;
    }
    CsoundUserData *ud = (CsoundUserData *) userData;
    //  WidgetLayout *wl = (WidgetLayout *) ud->wl;
    int *value = (int *) p;
	int key = ud->csEngine->popKeyPressEvent();
	if (key >= 0) {
		*value = key;
		qDebug()  << "Pressed: " << key;
    }
    else if (type & CSOUND_CALLBACK_KBD_EVENT) {
        key = ud->csEngine->popKeyReleaseEvent();
        if (key >= 0) {
            *value = key | 0x10000;
			qDebug()  << "Released: " << key;
        }
    }
    return 0;
}

void CsoundEngine::csThread(void *data)
{
    // This is called at each cycle
    CsoundUserData* udata = (CsoundUserData*)data;
    if (udata->measurePeak) {
        // Same samples that reach the output file, before the container's
        // sample format; 0dBFS scaling is undone so 1.0 is full scale.
        cs_float const *spout = csoundGetSpout(udata->csound);
        const double scale = udata->zerodBFS > 0.0
                ? 1.0 / double(udata->zerodBFS) : 1.0;
        const long count = udata->outputBufferSize * udata->numChnls;
        double peak = udata->peak;
        for (long i = 0; i < count; ++i) {
            const double value = qAbs(double(spout[i]) * scale);
            if (value > peak)
                peak = value;
        }
        udata->peak = peak;
    }
    cs_float const *outputBuffer = csoundGetSpout(udata->csound);
    // outputBufferSize == ksmps
    long numSamples = udata->outputBufferSize * udata->numChnls;
    udata->audioOutputBuffer.putManyScaled(outputBuffer, numSamples,
                                           1.0/udata->zerodBFS);
    // Copy named audio channels monitored by scope widgets.
    udata->csEngine->fillAudioChannelMonitors(udata);

    for (int i = 0; i < udata->mouseChannelCount; ++i) {
        MouseChngetBinding &binding = udata->mouseChannelBindings[i];
        const cs_float value = (cs_float) udata->mouseValues[binding.mouseIndex];
        if (value != binding.lastValue) {
            *binding.ptr = value;
            binding.lastValue = value;
        }
    }

    if (udata->enableWidgets) {
        writeWidgetValues(udata);
        readWidgetValues(udata);
    }
    
    udata->csEngine->processEventQueue();
}

void CsoundEngine::readWidgetValues(CsoundUserData *ud)
{
    // This is called every cycle, sends values from csoundqt to csound
    cs_float* pvalue;

    if (!ud->wl->newValues.isEmpty() && ud->wl->valueMutex.tryLock(1)) {
        QHash<QString, double>::const_iterator i;
        QHash<QString, double>::const_iterator end = ud->wl->newValues.constEnd();
        for (i = ud->wl->newValues.constBegin(); i != end; ++i) {
            auto ptr = ud->channelPointers.find(i.key());
            if(ptr != ud->channelPointers.end()) {
                pvalue = ptr.value();
                *pvalue = i.value();
            } else {
                if (csoundGetChannelPtr(ud->csound, (void **)&pvalue, i.key().toLocal8Bit().constData(),
                                      CSOUND_INPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0) {
                    *pvalue = (cs_float) i.value();
                    ud->channelPointers.insert(i.key(), pvalue);
                }
            
            }
        }
        ud->wl->newValues.clear();
        ud->wl->valueMutex.unlock();
    }
    if (!ud->wl->newStringValues.isEmpty() && ud->wl->stringValueMutex.tryLock(1)) {
        QHash<QString, QString>::const_iterator i;
        QHash<QString, QString>::const_iterator end = ud->wl->newStringValues.constEnd();
        for (i = ud->wl->newStringValues.constBegin(); i != end; ++i) {
            csoundSetStringChannel(ud->csound, i.key().toLocal8Bit().data(),
                                   i.value().toLocal8Bit().data());
        }
        ud->wl->newStringValues.clear();
        ud->wl->stringValueMutex.unlock();
    }
}

void CsoundEngine::writeWidgetValues(CsoundUserData *ud)
{
    // This is called at every cycle during performance on the Csound
    // performance thread. Numeric widget values are only enqueued here; the
    // GUI thread drains the queue and applies them in one batch. Never call
    // into the widgets (or take their mutex) from this thread: the GUI holds
    // that mutex while refreshing, so a loop of chnset calls would otherwise
    // be split across several GUI frames.
    // NB: during a performance there are no changes in the widgetlayout (wl)
    // and also no changes in outputChannelNames or displayChannelNames, etc.
    cs_float* pvalue;
    // QSet<QString>seenChannels;
    for(int i = 0; i < ud->outputChannelNames.size(); i++) {
        const QString &name= ud->outputChannelNames[i];
        if(name == "")
            continue;
        auto ptr = ud->channelPointers.constFind(name);
        if(ptr != ud->channelPointers.end()) {
            pvalue = ptr.value();
            cs_float value = *pvalue;
            if(ud->previousOutputValues[i] != value) {
                // Do not touch widgets or widgetsMutex from the performance
                // thread. The GUI thread applies all changed values in one
                // batch before refreshing the widgets, so a loop of chnset
                // calls in one control cycle becomes one visible update.
                if (ud->wl->enqueueOutputValue(name.toLocal8Bit().constData(),
                                               value, false)) {
                    ud->previousOutputValues[i] = value;
                }
            }
        } else if(csoundGetChannelPtr(ud->csound, (void**)&pvalue, name.toLocal8Bit().constData(),
                                   CSOUND_OUTPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0) {
            const cs_float value = *pvalue;
            if (ud->previousOutputValues[i] != value
                    && ud->wl->enqueueOutputValue(name.toLocal8Bit().constData(),
                                                  value, false)) {
                ud->previousOutputValues[i] = value;
            }
            ud->channelPointers.insert(name, pvalue);
        }
        // seenChannels.insert(name);
    }
    
    // for (int i = 0; i < ud->outputChannelNames.size(); i++) {
    //     const QString &name = ud->outputChannelNames[i];
    //     if (name != "" && !seenChannels.contains(name)
    //             && csoundGetChannelPtr(ud->csound, (void **) &pvalue,
    //                                    name.toLocal8Bit().constData(),
    //                                    CSOUND_OUTPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0) {
    //         if(ud->previousOutputValues[i] != *pvalue) {
    //             ud->wl->setValue(name,*pvalue);
    //             ud->previousOutputValues[i] = *pvalue;
    //         }
    //         seenChannels.insert(name);
    //     }
    // }
    // BSBDisplay channels: type is determined at runtime by the first chnset/outvalue.
    // Use csoundGetChannelVarTypeName to peek without creating the channel.
    char chanString[4096];      
    for (const QString &name : ud->displayChannelNames) {
        const char *cname = name.toLocal8Bit().constData();
        const char *typeName = csoundGetChannelVarTypeName(ud->csound, cname);
        if (!typeName)
            continue;  // channel not yet created by Csound
        // if ((typeName[0] == 'k' || typeName[0] == 'K') && !seenChannels.contains(name)) {
        if ((typeName[0] == 'k' || typeName[0] == 'K') && !ud->outputChannelNamesSet.contains(name)) {
            if (csoundGetChannelPtr(ud->csound, (void **) &pvalue, cname,
                                    CSOUND_OUTPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0) {
                // Only set the value for unidirectional widgets
                ud->wl->setDisplayValue(name, (double)*pvalue);
            }
        }
        else if (typeName[0] == 'S') {
            csoundGetStringChannel(ud->csound, cname, chanString);
            setStringValueIfNecessary(ud, name, QLatin1String(chanString));
            // if(oldvalue != QLatin1StringView(chanString))
            //     ud->wl->setValue(name, QString(chanString));
        }
    }
    for (int i = 0; i < ud->outputStringChannelNames.size(); i++) {
        auto &name = ud->outputStringChannelNames[i];
        const char *cname = name.toLocal8Bit().constData();
        if (name != "" && csoundGetChannelPtr(ud->csound, (void **) &pvalue, cname, CSOUND_OUTPUT_CHANNEL | CSOUND_STRING_CHANNEL) == 0) {
            csoundGetStringChannel(ud->csound, cname, chanString);
            setStringValueIfNecessary(ud, name, QLatin1StringView(chanString));
        }
    }       
}

void CsoundEngine::setStringValueIfNecessary(CsoundUserData *ud, const QString &channel, QLatin1StringView s) {
    auto oldvalueit = ud->stringChannelValues.constFind(channel);
    if(oldvalueit == ud->stringChannelValues.end() || oldvalueit.value() != s) {
        auto qs = s.toString();
        ud->wl->setValue(channel, qs);
        ud->stringChannelValues[channel] = qs;
    }
}
    

void CsoundEngine::setWidgetLayout(WidgetLayout *wl)
{
    ud->wl = wl;
    // Key presses on widget layout and console are passed to the engine
	connect(wl, SIGNAL(keyPressed(int)),
			this, SLOT(keyPressForCsound(int)));
	connect(wl, SIGNAL(keyReleased(int)),
			this, SLOT(keyReleaseForCsound(int)));

    // Hand the narrow CsoundRuntime interface to widgets that observe Csound
    connect(wl, SIGNAL(requestCsoundRuntime(QuteWidget*)),
            this, SLOT(assignCsoundRuntime(QuteWidget*)));
    connect(this, SIGNAL(passMessages(QString)), wl, SLOT(appendMessage(QString)), Qt::UniqueConnection);
    // User facing messages generated by widgets (e.g. unknown property) are
    // delivered to the registered consoles with their explicit role (colour).
    connect(wl, &WidgetLayout::logMessage, this, &CsoundEngine::logWidgetMessage);
}

void CsoundEngine::setMidiHandler(MidiHandler *mh)
{
    ud->midiHandler = mh;
}

void CsoundEngine::enableWidgets(bool enable)
{
    ud->enableWidgets = enable;
}

void CsoundEngine::registerConsole(ConsoleWidget *c)
{
    consoles.append(c);
    connect(this,SIGNAL(passMessages(QString)), c, SLOT(appendMessage(QString)), Qt::UniqueConnection);
}

QList<QPair<int, QString> > CsoundEngine::getErrorLines()
{
    QList<QPair<int, QString> > list;
    if (consoles.size() > 0) {
        QList<int> lines = consoles[0]->errorLines;
        QStringList texts = consoles[0]->errorTexts;
        for (int i = 0; i < lines.size(); i++) {
            list.append(QPair<int, QString>(lines[i], texts[i]));
        }
    }
    return list;
}

void CsoundEngine::setConsoleBufferSize(int size)
{
    m_consoleBufferSize = size;
}

QList <int> CsoundEngine::getAnsiKeySequence(int key)  // convert sepcial keys (Qt::Key) like Esc, arrows, F1 etc to ANSI escape key sequence for Csound
{
    QList <int> keyArray;
	if (key < 0xff) {
		keyArray << key;
	} else switch (key) {
		case Qt::Key_Escape: keyArray << 27; break;
		case Qt::Key_Tab: keyArray << 9; break;
		case Qt::Key_Backspace: keyArray << 127; break;
		case Qt::Key_Up: keyArray << 27 << 91 << 65; break;
		case Qt::Key_Down: keyArray << 27 << 91 << 66; break;
		case Qt::Key_Right: keyArray << 27 << 91 << 67; break;
		case Qt::Key_Left: keyArray << 27 << 91 << 68; break;
		case Qt::Key_Home: keyArray << 27 << 91 << 72; break;
		case Qt::Key_End: keyArray << 27 << 91 << 70; break;
		case Qt::Key_PageUp: keyArray << 27 << 53 << 126; break;
		case Qt::Key_PageDown: keyArray << 27 << 52 << 126; break;
		case Qt::Key_F1: keyArray << 27 << 91 << 80; break;
		case Qt::Key_F2: keyArray << 27 << 79 << 81; break;
		case Qt::Key_F3: keyArray << 27 << 79 << 82; break;
		case Qt::Key_F4: keyArray << 27 << 79 << 83; break;
		case Qt::Key_F5: keyArray << 27 << 91 << 49 << 53 << 126; break;
		case Qt::Key_F6: keyArray << 27 << 91 << 49 << 55 << 126; break;
		case Qt::Key_F7: keyArray << 27 << 91 << 49 << 56 << 126; break;
		case Qt::Key_F8: keyArray << 27 << 91 << 49 << 57 << 126; break;
		case Qt::Key_F9: keyArray << 27 << 91 << 50 << 48 << 126; break;
		case Qt::Key_F10: keyArray << 27 << 91 << 50 << 49 << 126; break;
		case Qt::Key_F11: keyArray << 27 << 91 << 50 << 51 << 126; break;
		case Qt::Key_F12: keyArray << 27 << 91 << 50 << 52 << 126; break;
		case Qt::Key_Insert: keyArray << 27 << 91 << 50 << 126; break;
		case Qt::Key_Delete: keyArray << 27 << 91 << 51 << 126; break;

        default: ; //qDebug()<<"Key " << key << " ignored."; //keyArray << key;
	}
	return keyArray;
}

void CsoundEngine::keyPressForCsound(int key)
{
    keyMutex.lock();
	keyPressBuffer << getAnsiKeySequence(key);
	keyMutex.unlock();
}

void CsoundEngine::keyReleaseForCsound(int key) // NB! I did not change this to int since seems Csound actually does not use it?
{
    keyMutex.lock();
    keyReleaseBuffer << key;
    keyMutex.unlock();
}

void CsoundEngine::assignCsoundRuntime(QuteWidget *widget) {
    widget->setCsoundRuntime(this);
}

int CsoundEngine::sampleRate() const
{
    return ud ? ud->sampleRate : 0;
}

int CsoundEngine::ksmps() const
{
    return ud ? int(ud->outputBufferSize) : 0;
}

double CsoundEngine::tuningA4() const
{
    return ud ? ud->a4 : 0.0;
}

int CsoundEngine::outputChannelCount() const
{
    return ud ? ud->numChnls : 0;
}

RingBuffer *CsoundEngine::outputAudioBuffer()
{
    return &ud->audioOutputBuffer;
}

namespace {

// Copy a Csound f-table into `out`. Used while holding csoundMutex (or inside
// a before-cleanup callback, when the performance thread has stopped).
bool copyTableSnapshot(CSOUND *cs, int tableNum, QVector<cs_float> &out,
                       quintptr *identity)
{
    if (cs == nullptr || tableNum <= 0)
        return false;
    const int len = csoundTableLength(cs, tableNum);
    if (len <= 0)
        return false;
    cs_float *data = nullptr;
    if (csoundGetTable(cs, &data, tableNum) <= 0 || data == nullptr)
        return false;
    out.resize(len);
    memcpy(out.data(), data, size_t(len) * sizeof(cs_float));
    if (identity != nullptr)
        *identity = reinterpret_cast<quintptr>(data);
    return true;
}

// Adapter passed to before-cleanup callbacks: table reads only, no locks.
class EngineStoppedView : public StoppedCsoundView
{
public:
    explicit EngineStoppedView(CSOUND *cs) : m_cs(cs) {}
    bool getTableSnapshot(int tableNum, QVector<cs_float> &out) const override
    {
        return copyTableSnapshot(m_cs, tableNum, out, nullptr);
    }
private:
    CSOUND *m_cs;
};

} // namespace

bool CsoundEngine::getTableSnapshot(int tableNum, QVector<cs_float> &out,
                                    quintptr *identity)
{
    QMutexLocker locker(&csoundMutex);
    return copyTableSnapshot(ud->csound, tableNum, out, identity);
}

bool CsoundEngine::getPvsSnapshot(const QString &channelName, PvsSnapshot &out)
{
    const QByteArray channel = channelName.trimmed().toUtf8();
    if (channel.isEmpty())
        return false;
    QMutexLocker locker(&csoundMutex);
    CSOUND *cs = ud->csound;
    if (cs == nullptr)
        return false;
    void *rawChannel = nullptr;
    if (csoundGetChannelPtr(cs, &rawChannel, channel.constData(),
                            CSOUND_PVS_CHANNEL | CSOUND_OUTPUT_CHANNEL)
                != CSOUND_SUCCESS
            || rawChannel == nullptr)
        return false;
    auto *pvs = reinterpret_cast<PVSDAT *>(rawChannel);

    // Read the frame metadata under the channel lock, size the buffer outside
    // it, then copy the frame under the lock so no allocation happens while
    // Csound's channel spinlock is held.
    csoundLockChannel(cs, channel.constData());
    const int32_t format = csoundPvsDataFormat(pvs);
    const int32_t fftSize = csoundPvsDataFFTSize(pvs);
    const uint32_t frameCount = csoundPvsDataFramecount(pvs);
    const bool supportedFormat = format == PVS_AMP_FREQ
            || format == PVS_AMP_PHASE;
    const bool ready = supportedFormat && fftSize >= 2
            && fftSize <= (1 << 20)
            && csoundGetPvsData(pvs) != nullptr;
    csoundUnlockChannel(cs, channel.constData());
    if (!ready)
        return false;

    const int frameValues = fftSize + 2;
    if (out.data.size() != frameValues)
        out.data.resize(frameValues);
    bool copied = false;
    csoundLockChannel(cs, channel.constData());
    const auto *frame = csoundGetPvsData(pvs);
    const bool stillMatches = frame != nullptr
            && csoundPvsDataFFTSize(pvs) == fftSize
            && csoundPvsDataFormat(pvs) == format;
    if (stillMatches) {
        for (int i = 0; i < frameValues; ++i)
            out.data[i] = static_cast<float>(frame[i]);
        copied = true;
    }
    csoundUnlockChannel(cs, channel.constData());
    if (!copied)
        return false;

    out.format = format;
    out.fftSize = fftSize;
    out.frameCount = frameCount;
    return true;
}

bool CsoundEngine::setControlChannelValue(const QString &channelName,
                                          double value)
{
    const QByteArray channel = channelName.trimmed().toUtf8();
    if (channel.isEmpty())
        return false;
    QMutexLocker locker(&csoundMutex);
    CSOUND *cs = ud->csound;
    if (cs == nullptr)
        return false;
    cs_float *ptr = nullptr;
    if (csoundGetChannelPtr(cs, reinterpret_cast<void **>(&ptr),
                            channel.constData(),
                            CSOUND_INPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0
            && ptr != nullptr) {
        *ptr = cs_float(value);
        return true;
    }
    return false;
}

bool CsoundEngine::evalCode(const QByteArray &code, EvalCallback callback,
                            void *userdata)
{
    if (!m_playMutex.tryLock(1))
        return false;
    bool issued = false;
    if (ud->perfThread != nullptr && ud->perfThread->GetStatus() == 0) {
        ud->perfThread->EvalCode(code.constData(), callback, userdata);
        issued = true;
    }
    m_playMutex.unlock();
    return issued;
}

AudioChannelMonitor *CsoundEngine::acquireAudioMonitor(const QString &name)
{
    QMutexLocker locker(&m_audioMonitorsMutex);
    auto it = m_audioMonitors.find(name);
    if (it == m_audioMonitors.end()) {
        auto *monitor = new AudioChannelMonitor;
        monitor->nameUtf8 = name.toUtf8();
        it = m_audioMonitors.insert(name, monitor);
    }
    (*it)->refCount++;
    return *it;
}

void CsoundEngine::releaseAudioMonitor(AudioChannelMonitor *monitor)
{
    if (monitor == nullptr) {
        return;
    }
    QMutexLocker locker(&m_audioMonitorsMutex);
    if (monitor->refCount > 0) {
        monitor->refCount--;
    }
}

void CsoundEngine::resetAudioMonitors()
{
    QMutexLocker locker(&m_audioMonitorsMutex);
    const auto &monitors = m_audioMonitors;
    for (AudioChannelMonitor *monitor : monitors) {
        monitor->buffer.allZero();
    }
}

void CsoundEngine::fillAudioChannelMonitors(CsoundUserData *ud)
{
    // Runs on the performance thread once per k-cycle. Must stay allocation-free
    // and non-blocking: if the GUI thread holds the lock, skip this cycle.
    if (!m_audioMonitorsMutex.tryLock(1)) {
        return;
    }
    const int ksmps = static_cast<int>(ud->outputBufferSize);
    if (m_audioMonitorScratch.size() < ksmps) {
        m_audioMonitorScratch.resize(ksmps);
    }
    const auto &monitors = m_audioMonitors;
    for (AudioChannelMonitor *monitor : monitors) {
        if (monitor->refCount <= 0) {
            continue;
        }
        if (monitor->buffer.availableWriteSpace() < ksmps) {
            continue;
        }
        // Clearing the scratch buffer first means a missing or non-audio
        // channel yields silence instead of stale data.
        std::fill_n(m_audioMonitorScratch.begin(), ksmps, cs_float(0));
        // A monitored channel may currently be a PVS (or other non-audio)
        // channel, e.g. after switching a Spectrograph from PVS to Audio
        // source. Only pass real audio channels to csoundGetAudioChannel();
        // non-audio channels remain silent instead of being read as audio.
        const char *varType = csoundGetChannelVarTypeName(
                    ud->csound, monitor->nameUtf8.constData());
        if (varType != nullptr && strcmp(varType, "a") == 0) {
            csoundGetAudioChannel(ud->csound, monitor->nameUtf8.constData(),
                                  m_audioMonitorScratch.data());
        }
        monitor->buffer.putManyScaled(m_audioMonitorScratch.constData(), ksmps,
                                      1.0 / ud->zerodBFS);
    }
    m_audioMonitorsMutex.unlock();
}

void CsoundEngine::configureMouseChnget(const QString &source)
{
    m_mouseChngetChannels.clear();
    if (ud == nullptr || ud->wl == nullptr)
        return;
    switch (ud->wl->mouseChngetSupport()) {
    case MouseChngetSupport::Disabled:
        return;
    case MouseChngetSupport::Always:
        for (const QString &name : mouseChannelNames)
            m_mouseChngetChannels.insert(name);
        return;
    case MouseChngetSupport::DetectAtStart:
        break;
    }
    static const QRegularExpression chngetMouseRegex(
                QStringLiteral(R"((?i:\bchnget)\s*(?::[A-Za-z0-9_]+)?\s*\(?\s*["'](_Mouse(?:X|Y|RelX|RelY|But1|But2))["'])"));
    auto it = chngetMouseRegex.globalMatch(source);
    while (it.hasNext()) {
        const QString name = it.next().captured(1);
        if (mouseChannelNames.contains(name))
            m_mouseChngetChannels.insert(name);
    }
}

void CsoundEngine::evaluate(QString code)
{
    CSOUND *csound = getCsound();
    if (csound) {
        csoundCompileOrc(csound, code.toLatin1(), 0); // or should the last parameter be 1 fo async?
        queueMessage(tr("Csound code evaluated.\n"));
    } else {
        queueMessage(tr("Csound is not running. Code not evaluated."));
    }
}

void CsoundEngine::addBeforeCleanupCallback(
        void *key, std::function<void(const StoppedCsoundView &)> callback)
{
    QWriteLocker locker(&m_beforeCleanupLock);
    m_beforeCleanupCallbacks.insert(key, std::move(callback));
}

void CsoundEngine::removeBeforeCleanupCallback(void *key)
{
    QWriteLocker locker(&m_beforeCleanupLock);
    m_beforeCleanupCallbacks.remove(key);
}

void CsoundEngine::runBeforeCleanupCallbacks()
{
    if (ud == nullptr || ud->csound == nullptr) {
        return;
    }
    // Hold the read lock for the whole run so a widget cannot be destroyed
    // while its callback is copying data out of the Csound instance.
    QReadLocker locker(&m_beforeCleanupLock);
    EngineStoppedView view(ud->csound);
    for (const auto &callback : m_beforeCleanupCallbacks) {
        if (callback) {
            callback(view);
        }
    }
}


int CsoundEngine::popKeyPressEvent()
{
    int value = -1;
	if (keyMutex.tryLock()) {
        if (!keyPressBuffer.isEmpty()) {
			value = keyPressBuffer.takeFirst();
		}

        keyMutex.unlock();
    }
	return value;
}

int CsoundEngine::popKeyReleaseEvent()
{
    int value = -1;
    if (keyMutex.tryLock()) {
        if (!keyReleaseBuffer.isEmpty()) {
			value = keyReleaseBuffer.takeFirst();
        }
        keyMutex.unlock();
    }
    return value;
}

void CsoundEngine::processEventQueue()
{
    // This function should only be called when Csound is running
    eventMutex.lock();
    while (eventQueueSize > 0) {
        eventQueueSize--;
        m_playMutex.lock();        
        if (ud->perfThread) {
            ud->perfThread->InputMessage(eventQueue[eventQueueSize].toLatin1());
        }
        else {
            QDEBUG << "WARNING: ud->perfThread is NULL";
        }       
        m_playMutex.unlock();
    }
    eventMutex.unlock();
}

int CsoundEngine::play(CsoundOptions *options)
{
    QMutexLocker locker(&m_playMutex);
    if (ud->perfThread && (ud->perfThread->GetStatus() == 0)) {
        // GetStatus == 0 means playing
        QDEBUG << "Already playing";
		return 0;
    }
    if (options) {
        m_options = *options;
    }
    // Peak metering is per performance: reset before it starts so a failed
    // start cannot report the peak of an earlier run.
    ud->measurePeak = options != nullptr && options->renderMeasurePeak;
    ud->peak = 0.0;
    locker.unlock();
    if(options->checkSyntaxOnly) {
        return checkSyntax();
    }
    return runCsound();
}

double CsoundEngine::peakLevel() const
{
    return ud->peak;
}

void CsoundEngine::stop()
{
    stopRecording();
    stopCsound();
}

void CsoundEngine::pause()
{
    QMutexLocker locker(&m_playMutex);
    if (ud->perfThread && (ud->perfThread->GetStatus() == 0))  {		
		ud->perfThread->TogglePause();
		m_paused = !m_paused;
		qDebug() << "Paused: " << m_paused;
    }
}

int CsoundEngine::startRecording(int sampleformat, QString fileName)
{
    qDebug("start recording (%i-bit samples): %s",
           (sampleformat + 2) * 8,
           fileName.toLocal8Bit().constData());
	m_paused = false;
    // clip instead of wrap when converting floats to ints
#ifdef PERFTHREAD_RECORD
    // perfthread record API is only available with csound >= 6.04
    if (ud->perfThread) {
        ud->lastRecordingOutfile = fileName;
        m_recording = true;
        ud->perfThread->Record(fileName.toLocal8Bit().constData(),
                               (sampleformat + 2) * 8);
    }
#endif
    return 0;
}

void CsoundEngine::stopRecording()
{
    m_recording = false;
	m_paused = false;

#ifdef	PERFTHREAD_RECORD
    if (ud->perfThread) {
        ud->perfThread->StopRecord();            
    }
    //qDebug("Recording stopped.");
#endif
}

void CsoundEngine::queueEvent(QString eventLine, int delay)
{
    // TODO: implement delayed events
    (void) delay;
    //   qDebug("CsoundEngine::queueEvent %s", eventLine.toStdString().c_str());
    if (!isRunning()) {
        QMutexLocker lock(&m_messageMutex);
        messageQueue << tr("Csound is not running! Event ignored.\n");
        return;
    }
    if (eventQueueSize < CSQT_MAX_EVENTS) {
        eventMutex.lock();
        eventQueue[eventQueueSize] = eventLine;
        eventQueueSize++;
        eventMutex.unlock();
    }
    else {
        qDebug("Warning: event queue full, event not processed");
    }
}

int CsoundEngine::checkSyntax() {
    QMutexLocker locker(&m_playMutex);

    CsoundOptions options(m_options);
    options.checkSyntaxOnly = true;

    eventQueueSize = 0;
    ud->msgRefreshTime = m_refreshTime*1000;
    for (int i = 0; i < consoles.size(); i++) {
        consoles[i]->reset();
    }

    // Build the argument list generateCmdLine() would pass to csoundCompile(),
    // but run the compilation in a separate process so a crash in Csound or a
    // plugin cannot bring down the GUI.
    QStringList csoundArgs;
    const QStringList flags = options.generateCmdLineFlagsList();
    for (const QString &flag : flags) {
        const QString simplified = flag.simplified();
        if (!simplified.isEmpty())
            csoundArgs << simplified;
    }
    if (!options.fileName1.isEmpty())
        csoundArgs << options.fileName1;
    if (!options.fileName2.isEmpty())
        csoundArgs << options.fileName2;

    CsoundCompileCheckResult result;
    if (options.fileName1.isEmpty()) {
        result.helperError = tr("The document has no file to check.");
    } else {
        qDebug() << "Checking syntax in helper process:" << csoundArgs;
        result = runCsoundCompileCheck(csoundArgs,
                                       buildCsoundHelperEnvironment());
    }

    QStringList messages = result.messages;
    if (!result.helperOk) {
        const QString reason = result.helperError.isEmpty()
                ? tr("unknown error") : result.helperError;
        messages.append(tr("Csound syntax check could not run in a separate process: %1\n")
                        .arg(reason));
        qWarning() << "Csound syntax check helper failed:" << reason;
    }

    // Replay the messages through the same console path the in-process check
    // used, so error-line extraction and the clickable error list keep working.
    {
        QMutexLocker msgLocker(&m_messageMutex);
        for (const QString &message : messages)
            messageQueue << message;
    }
    flushQueues(nullptr);

    ud->result = result.helperOk ? result.compileResult : CSOUND_ERROR;
    int out;
    if (!result.helperOk || !result.compileOk) {
        qDebug() << "Csound syntax check failed!" << ud->result;
        locker.unlock(); // otherwise csoundStop will freeze
        stop();
        emit errorLines(getErrorLines());
        out = -3;  // compilation error
    } else {
        QDEBUG << "Syntax check passed";
        out = 0;   // OK
    }
    return out;
}

int CsoundEngine::currentSampleRate() const
{
    return ud ? ud->sampleRate : 0;
}

int CsoundEngine::currentKsmps() const
{
    return ud ? int(ud->outputBufferSize) : 0;
}

int CsoundEngine::currentChannels(bool input) const
{
    if (!ud || !ud->perfThread || !ud->csound)
        return 0;
    return int(csoundGetChannels(ud->csound, input ? 1 : 0));
}


int CsoundEngine::runCsound()
{
    QMutexLocker locker(&m_playMutex);
#ifdef MACOSX_PRE_SNOW
    // Remember menu bar to set it after FLTK grabs it
    menuBarHandle = GetMenuBar();
#endif
#ifdef Q_OS_WIN
	// Call OleInitialize twice to keep the FLTK opcodes from reducing the COM
	// reference count to zero.
    // OleInitialize(NULL); // Do not initialize here but in CsoundQt onbject
    // OleInitialize(NULL);
#endif
    eventQueueSize = 0;
    // Flush events gathered while idle.
    ud->audioOutputBuffer.allZero();
    ud->msgRefreshTime = m_refreshTime*1000;
    ud->mouseChannelCount = 0;
    for (int i = 0; i < consoles.size(); i++) {
        consoles[i]->reset();
    }
#ifdef CSQT_DESTROY_CSOUND
    ud->csound=csoundCreate((void *) ud, nullptr);
    ud->midiBuffer = csoundCreateCircularBuffer(ud->csound, 1024, sizeof(unsigned char));
    Q_ASSERT(ud->midiBuffer);
    ud->virtualMidiBuffer = csoundCreateCircularBuffer(ud->csound, 1024, sizeof(unsigned char));
    Q_ASSERT(ud->virtualMidiBuffer);
    csoundFlushCircularBuffer(ud->csound, ud->midiBuffer);
#endif
#ifdef CSQT_DEBUGGER
    if(m_debugging) {
        csoundDebuggerInit(ud->csound);
        foreach(QVariantList bp, m_startBreakpoints) {
            Q_ASSERT(bp.size() > 1);
            if (bp[0].toString() == "instr") {
                Q_ASSERT(bp.size() == 3);
                csoundSetInstrumentBreakpoint(ud->csound, bp[1].toDouble(), bp[2].toInt());
            } else if (bp[0].toString() == "line") {
                Q_ASSERT(bp.size() == 4);
                csoundSetBreakpoint(ud->csound, bp[2].toInt(), bp[1].toInt(), bp[3].toInt());
            } else {
                qDebug()  << "Wrong breakpoint format";
            }
        }
        csoundSetBreakpointCallback(ud->csound, &CsoundEngine::breakpointCallback, (void *) this);
    }
#endif
    if(!m_options.useCsoundMidi) {
        csoundSetHostMIDIIO(ud->csound);
        csoundSetExternalMidiInOpenCallback(ud->csound, &midiInOpenCb);
        csoundSetExternalMidiReadCallback(ud->csound, &midiReadCb);
        csoundSetExternalMidiInCloseCallback(ud->csound, &midiInCloseCb);
        csoundSetExternalMidiOutOpenCallback(ud->csound, &midiOutOpenCb);
        csoundSetExternalMidiWriteCallback(ud->csound, &midiWriteCb);
        csoundSetExternalMidiOutCloseCallback(ud->csound, &midiOutCloseCb);
        csoundSetExternalMidiErrorStringCallback(ud->csound, &midiErrorStringCb);
    }
    csoundCreateMessageBuffer(ud->csound, 0);

    csoundRegisterKeyboardCallback(ud->csound,
                                   &CsoundEngine::keyEventCallback,
                                   (void *) ud, CSOUND_CALLBACK_KBD_EVENT | CSOUND_CALLBACK_KBD_TEXT);
    // necessary to put something into the buffer, otherwise sensekey complains when
    // not started from terminal
    csoundKeyPress(getCsound(),'\0');

#ifdef CSQT_RTMIDI
    if (!m_options.useCsoundMidi) {
        csoundSetOption(ud->csound, const_cast<char *>("-+rtmidi=hostbased"));
        csoundSetOption(ud->csound, const_cast<char *>("-M0"));
        csoundSetOption(ud->csound, const_cast<char *>("-Q0"));
    }
#endif
    if (!m_options.fileName1.endsWith(".html", Qt::CaseInsensitive)) {
        char const **argv;// since there was change in Csound API
        argv = (const char **) calloc(33, sizeof(char*));

        int argc = m_options.generateCmdLine((char **)argv);

        qDebug() << "------------ Compiling csd...";
        ud->result=csoundCompile(ud->csound,argc,argv);
        for (int i = 0; i < argc; i++) {
            qDebug()  << argv[i];
            free((char *) argv[i]);
        }
        free(argv);

        if (ud->result != CSOUND_SUCCESS )  {
            qDebug()  << "Csound compile failed! "  << ud->result;
            flushQueues();
            locker.unlock(); // otherwise csoundStop will freeze
            stop();
            emit (errorLines(getErrorLines()));
            return -3;
        }

        int startResult = csoundStart(ud->csound); // must be after compilation check, otherwise unneeded messages are printed to console
        if (startResult != CSOUND_SUCCESS) {
            //just for testing to see, if it ever comes out
            // if it happens that compile succeeds and start fails, need also flushQueues and stop here.
            // but this is quite unlikely
            QDEBUG << "csoundStart() failed";
            return -3;
        }
    }

    ud->zerodBFS = csoundGet0dBFS(ud->csound);
    ud->sampleRate = csoundGetSr(ud->csound);
    ud->numChnls = csoundGetChannels(ud->csound, 0);
    ud->outputBufferSize = csoundGetKsmps(ud->csound);
    ud->a4 = csoundGetA4(ud->csound);
    // Preallocate the scratch used to copy monitored audio channels so the
    // performance thread never allocates, and clear any stale monitor data.
    m_audioMonitorScratch.resize(static_cast<int>(ud->outputBufferSize));
    resetAudioMonitors();
    if (ud->enableWidgets) {
        setupChannels();
        setupCallbacks();
    }
    // Do not run the performance thread if the piece is an HTML file,
    // the HTML code must do that.
    if (!m_options.fileName1.endsWith(".html", Qt::CaseInsensitive)) {
        ud->perfThread = new CsoundPerformanceThread(ud->csound);
        ud->perfThread->SetProcessCallback(CsoundEngine::csThread, (void*)ud);
        ud->perfThread->Play();
		m_paused = false;
    }
    ud->audioOutputBuffer.resize(ud->numChnls * 2048);
    return 0;
}

void CsoundEngine::stopCsound()
{
    QMutexLocker locker(&m_playMutex);
    if(!ud->perfThread)
        return;

    CsoundPerformanceThread *pt = ud->perfThread;

    pt->Stop();
	m_paused = false;

    unsigned int waitTime = 100;

    for(int msecs = 2000; msecs > 0; msecs -= waitTime) {
        int status = pt->GetStatus();
        if(status > 0) {
            QDEBUG << "Csound stopped OK";
            break;
        }
        if(status < 0) {
            QDEBUG << "Error when stopping csound";
            break;
        }
        if(status == 0) {
            // QDEBUG << "Csound still playing, trying again in " << waitTime << "msecs";
            QThread::msleep(waitTime);
            // pt->Stop();
        }
    }



    if(pt->GetStatus() <= 0) {
        QDEBUG << "Csound's performance thread failed to stop, stopping csound";
        locker.unlock();
        csoundMutex.lock();
        pt->SetProcessCallback(nullptr, nullptr);
        QThread::msleep(200);
        // QDEBUG << "Destroying csound...";
        // delete pt;
        runBeforeCleanupCallbacks();
        csoundDestroy(ud->csound);
        ud->csound = nullptr;
        // QDEBUG << "Destroyed ok";
        ud->perfThread = nullptr;
        csoundMutex.unlock();
        emit stopSignal();
        QDEBUG << "Stopped OK...";
        return;
    }

    pt->Join();
    ud->perfThread = NULL;
    delete pt;
    runBeforeCleanupCallbacks();
    this->cleanupCsound();


#ifdef CSQT_DEBUGGER
    stopDebug();
#endif

#ifdef MACOSX_PRE_SNOW
    // Put menu bar back
    SetMenuBar(menuBarHandle);
#endif

    locker.unlock();
    emit stopSignal();

}

void CsoundEngine::cleanupCsound()
{
    if(ud->csound == nullptr) {
        QDEBUG << "csound is null";
        return;
    }
    QMutexLocker locker(&csoundMutex);
    csoundRemoveKeyboardCallback(ud->csound, &CsoundEngine::keyEventCallback);
#ifdef CSQT_DEBUGGER
    if(m_debugging) {
        csoundDebuggerClean(ud->csound);
    }
#endif

    //csoundCleanup(ud->csound);
    csoundReset(ud->csound); // CS7  replacement  csoundCleanup? maybe not needed.
    flushQueues();
    csoundDestroyMessageBuffer(ud->csound);

#ifdef CSQT_DESTROY_CSOUND
    ud->midiBuffer = nullptr;
    ud->virtualMidiBuffer = nullptr;
    csoundDestroy(ud->csound);
    ud->csound = nullptr;
#else
    csoundReset(ud->csound);
#endif
}



void CsoundEngine::setupCallbacks()
{
    csoundSetInputChannelCallback(ud->csound, &CsoundEngine::inputValueCallback);
    csoundSetOutputChannelCallback(ud->csound, &CsoundEngine::outputValueCallback);
    
}

void CsoundEngine::setupChannels()
{
    ud->inputChannelNames.clear();
    ud->outputChannelNames.clear();
    ud->outputStringChannelNames.clear();
    ud->displayChannelNames.clear();
    ud->previousOutputValues.clear();
    ud->stringChannelValues.clear();
    ud->wl->channelNameToWidgets.clear();
    ud->channelPointers.clear();
    ud->outputChannelNamesSet.clear();
    ud->mouseChannelCount = 0;
    
    QSet<QString>seenChannelNames;
    
    // Create bidirectional Csound channels for every widget directly from the
    // widget list.  This removes the requirement for chn_k / chn_S declarations
    // in the orchestra header while still supporting them when present.
    //
    // Channels are written synchronously here (before the performance thread
    // starts) so that previousOutputValues is seeded to the same value.
    // writeWidgetValues() therefore detects no change on the very first ksmps
    // and widgets never jump to 0 on startup.
    //
    // Csound -> widget direction (chnset) also works automatically because all
    // widget channels are added to outputChannelNames.

    cs_float *pvalue;
    QVector<QuteWidget *> widgets = ud->wl->getWidgets();
    foreach (QuteWidget *w, widgets) {
        QuteWidgetType wtype = w->getWidgetTypeID();
        const QString type    = w->getWidgetType();
        const QString channel = w->getChannelName();
        const QString channel2 = w->getChannel2Name();
        
        if(channel.startsWith("_Browse") || channel.startsWith("_MBrowse")
                || channel.startsWith("_SaveBrowse")) {
            // Force creation of channels for browse widgets if they do not exist
            if(csoundGetChannelVarType(ud->csound, channel.toLocal8Bit().constData()) == NULL) {
                csoundGetChannelPtr(ud->csound, (void **) &pvalue, w->getChannelName().toLocal8Bit(),
                                    CSOUND_INPUT_CHANNEL | CSOUND_OUTPUT_CHANNEL | CSOUND_STRING_CHANNEL);
                ud->wl->newStringValues.insert(w->getChannelName(), w->getStringValue());
            }
            continue;
        }

        if ((channel.size() > 0 && channel[0] == '_' && reservedChannels.contains(channel))
                || wtype == QuteWidgetType::LABEL
                || wtype == QuteWidgetType::IMAGE
                || wtype == QuteWidgetType::TEXTBROWSER
                || wtype == QuteWidgetType::SCOPE)
            continue;
            
        if(channel != "") {
            if (ud->wl->channelNameToWidgets.contains(channel)) {
                ud->wl->channelNameToWidgets[channel].append(w);
            } 
            else {
                ud->wl->channelNameToWidgets.insert(channel, {w});
            }    
        }        
        
        if(channel2 != "") {
            if (ud->wl->channelNameToWidgets.contains(channel2)) {
                ud->wl->channelNameToWidgets[channel2].append(w);
            }
            else {
                ud->wl->channelNameToWidgets.insert(channel2, {w});
            }        
        }

        if (wtype == QuteWidgetType::SPECTROGRAM
                || wtype == QuteWidgetType::SPECTROGRAPH) {
            // These channels are always audio channels owned by the orchestra
            // (chnset asig, "name"). Do not pre-create a control channel: it
            // would make the later chnset.a call fail with "channel already
            // exists with incompatible type". The widget's other properties
            // are still reachable via "<channel>/<property>".
            continue;
        }
        
        if (wtype == QuteWidgetType::DISPLAY || wtype == QuteWidgetType::TABLEDISPLAY
                || wtype == QuteWidgetType::VUMETER) {
            // display widgets accept both numeric and string chnset/outvalue.
            // Don't pre-create any channel — the type is determined by the
            // first chnset/outvalue call in the orchestra, and creating the
            // wrong type here would cause an "incompatible type" error.
            ud->displayChannelNames << channel;
            // A VU meter's optional second channel is a cursor in the same dB
            // space; poll it the same way.
            if (wtype == QuteWidgetType::VUMETER && !channel2.isEmpty()) {
                ud->displayChannelNames << channel2;
            }
        }
        else if (wtype == QuteWidgetType::LINEEDIT) {
            // String channel: create + initialise with widget's current value.
            csoundSetStringChannel(ud->csound,
                                   channel.toLocal8Bit().constData(),
                                   w->getStringValue().toLocal8Bit().data());
            ud->outputStringChannelNames << channel;
            ud->stringChannelValues[channel] = w->getStringValue();
            // ud->previousStringOutputValues << w->getStringValue();
        } else {
            // Numeric channel: create bidirectional, write widget value directly
            // into the channel memory pointer so no staging queue is needed.
            int chantype = csoundGetChannelPtr(ud->csound, (void **) &pvalue, channel.toLocal8Bit().constData(), 0);
            bool channelExists = chantype >= 0;
            if(channelExists) {
                // get the type of the channel
                if(chantype & CSOUND_INPUT_CHANNEL) {
                    // get actual pointer
                    csoundGetChannelPtr(ud->csound, (void **) &pvalue,
                                    channel.toLocal8Bit().constData(),
                                    CSOUND_INPUT_CHANNEL | CSOUND_OUTPUT_CHANNEL
                                    | CSOUND_CONTROL_CHANNEL);
                    if(pvalue != NULL)
                        *pvalue = (cs_float) w->getValue();
                }   
            } else {
                int res = csoundGetChannelPtr(ud->csound, (void **) &pvalue,
                                    channel.toLocal8Bit().constData(),
                                    CSOUND_INPUT_CHANNEL | CSOUND_OUTPUT_CHANNEL
                                    | CSOUND_CONTROL_CHANNEL);
                if(res >= 0) {
                    *pvalue = (cs_float) w->getValue();
                }
            }
            if(!seenChannelNames.contains(channel)) {
                ud->outputChannelNames << channel;
                ud->previousOutputValues << (cs_float) w->getValue();
            }   
            
            if (wtype == QuteWidgetType::CONTROLLER || wtype == QuteWidgetType::WAVEFORM) {
                const QString channel2 = w->getChannel2Name();
                if (!channel2.isEmpty()) {
                    if (csoundGetChannelPtr(ud->csound, (void **) &pvalue,
                                            channel2.toLocal8Bit().constData(),
                                            CSOUND_INPUT_CHANNEL | CSOUND_OUTPUT_CHANNEL
                                            | CSOUND_CONTROL_CHANNEL) == 0) {
                        *pvalue = (cs_float) w->getValue2();
                    }
                    if(!seenChannelNames.contains(channel2)) {
                        ud->outputChannelNames << channel2;
                        ud->previousOutputValues << (cs_float) w->getValue2();
                    }
                }
            }
        }
    }
    ud->outputChannelNamesSet = seenChannelNames;

    // Create real control channels only for the _Mouse* channels that this
    // performance needs for chnget. The callback path for invalue stays
    // independent of this list.
    for (int i = 0; i < mouseChannelNames.size(); ++i) {
        const QString &name = mouseChannelNames.at(i);
        if (!m_mouseChngetChannels.contains(name))
            continue;
        cs_float *ptr = nullptr;
        const QByteArray cname = name.toLatin1();
        int res = csoundGetChannelPtr(ud->csound, (void **)&ptr,
                                      cname.constData(),
                                      CSOUND_INPUT_CHANNEL | CSOUND_OUTPUT_CHANNEL
                                      | CSOUND_CONTROL_CHANNEL);
        if (res < 0 || ptr == nullptr) {
            res = csoundGetChannelPtr(ud->csound, (void **)&ptr,
                                      cname.constData(),
                                      CSOUND_OUTPUT_CHANNEL | CSOUND_CONTROL_CHANNEL);
        }
        if (res < 0 || ptr == nullptr)
            continue;
        const cs_float value = (cs_float) ud->mouseValues[i];
        *ptr = value;
        MouseChngetBinding &binding =
                ud->mouseChannelBindings[ud->mouseChannelCount++];
        binding.mouseIndex = i;
        binding.ptr = ptr;
        binding.lastValue = value;
    }

    // Publish the freshly built channel map for the realtime input callbacks.
    // This runs before the performance thread is started.
    ud->wl->publishChannelSnapshot();
}

void CsoundEngine::messageListDispatcher(void *data)
{
    CsoundUserData *ud_local = (CsoundUserData *) data;
    CsoundEngine *engine = ud_local->csEngine;
    while (ud_local->runDispatcher) {
        bool scoreEnded = false;
        {
            QMutexLocker playLocker(ud_local->playMutex);
            if (ud_local->perfThread && (ud_local->perfThread->GetStatus() != 0))
                scoreEnded = true; // In case score has ended
        }
        if (scoreEnded)
            engine->stop();

        if (ud_local->wl)
            ud_local->wl->getMouseValues(&ud_local->mouseValues);

        // The Csound pointer can be replaced or destroyed by play/stop. Keep
        // the same lock used for destruction while reading its message buffer.
        QStringList newMessages;
        {
            QMutexLocker csoundLocker(&engine->csoundMutex);
            CSOUND *csound = ud_local->csound;
            if (csound != nullptr) {
                const int count = csoundGetMessageCnt(csound);
                newMessages.reserve(count);
                for (int i = 0; i < count; i++) {
                    newMessages << QString::fromUtf8(csoundGetFirstMessage(csound));
                    csoundPopFirstMessage(csound);
                }
            }
        }
        if (!newMessages.isEmpty()) {
            QMutexLocker messageLocker(&engine->m_messageMutex);
            engine->messageQueue += newMessages;
        }

        // Take the messages to deliver under the lock, then release it before
        // emitting and sleeping. Holding m_messageMutex across the signals or
        // the refresh sleep starves the GUI thread: widget buttons enqueue
        // events from the GUI thread, and with several engines running their
        // dispatchers keep re-acquiring the lock with almost no gap.
        QStringList pending;
        int counter = 0;
        {
            QMutexLocker messageLocker(&engine->m_messageMutex);
            while ((engine->m_consoleBufferSize <= 0 ||
                    counter++ < engine->m_consoleBufferSize)) {
                if (engine->messageQueue.isEmpty())
                    break;
                pending << engine->messageQueue.takeFirst();
            }
            if (!engine->messageQueue.isEmpty()
                    && engine->m_consoleBufferSize > 0
                    && counter >= engine->m_consoleBufferSize) {
                engine->messageQueue.clear();
                engine->messageQueue << "\nCsoundQt: Message buffer overflow. Messages discarded!\n";
            }
        }
        // Must use signals to make things thread safe
        for (const QString &msg : pending)
            emit engine->passMessages(msg);
        QThread::usleep(ud_local->msgRefreshTime);
    }
}

void CsoundEngine::flushQueues()
{
    flushQueues(ud->csound);
}

void CsoundEngine::flushQueues(CSOUND *csound)
{
    m_messageMutex.lock();
    if (csound != nullptr) {
        int count = csoundGetMessageCnt(csound);
        for (int i = 0; i < count; i++) {
            messageQueue << csoundGetFirstMessage(csound);
            csoundPopFirstMessage(csound);
        }
    }

    while (!messageQueue.isEmpty()) {
        emit passMessages(messageQueue.takeFirst());
    }
    m_messageMutex.unlock();
}

void CsoundEngine::queueMessage(QString message)
{
    m_messageMutex.lock();
    messageQueue << message;
    m_messageMutex.unlock();
}

void CsoundEngine::logWidgetMessage(QString message, int role)
{
    // Widget messages (e.g. unknown property) originate on the GUI thread, so
    // they can be delivered straight to the registered consoles. This keeps the
    // explicit role (colour) which the Csound message queue does not carry.
    for (int i = 0; i < consoles.size(); i++) {
        consoles[i]->appendMessage(message, role);
    }
    if (ud->wl) {
        ud->wl->appendMessage(message, role);
    }
}

bool CsoundEngine::isRunning()
{
    if(!m_playMutex.tryLock(1)) {
        qDebug() << "Could not acquire lock";
        return false;
    }
    auto out = (ud->perfThread && (ud->perfThread->GetStatus() == 0));
    m_playMutex.unlock();
    return out;
}

bool CsoundEngine::isRecording()
{
    return m_recording;
}

double CsoundEngine::scoreTime()
{
    if (!isRunning()) {
        return 0.0;
    }
    CSOUND *cs = getCsound();
    return cs != nullptr ? csoundGetScoreTime(cs) : 0.0;
}

CSOUND *CsoundEngine::getCsound()
{
    return ud->csound;
}


#ifdef CSQT_DEBUGGER

void CsoundEngine::breakpointCallback(CSOUND *csound, debug_bkpt_info_t *bkpt_info, void *udata)
{
    debug_instr_t *debug_instr = bkpt_info->breakpointInstr;
    CsoundEngine *cs = (CsoundEngine *) udata;
    // Copy variable list
    debug_variable_t* vp = bkpt_info->instrVarList;
    cs->variableMutex.lock();
    cs->m_varList.clear();
    while (vp) {
        if (vp->name[0] != '#') {
            QVariantList varDetails;
            varDetails << vp->name;
            if (strcmp(vp->typeName, "i") == 0
                    || strcmp(vp->typeName, "k") == 0
                    || strcmp(vp->typeName, "r") == 0) {
                varDetails << *((cs_float *) vp->data);
            } else if(strcmp(vp->typeName, "S") == 0) {
                varDetails << (char *) vp->data;
            } else if (strcmp(vp->typeName, "a") == 0) {
                cs_float *data = (cs_float *) vp->data;
                varDetails << *data << *(data + 1)
                           << *(data + 2)<< *(data + 3);
            } else {
                varDetails << QVariant();
            }
            varDetails << vp->typeName;
            cs->m_varList << varDetails;
        }
        vp = vp->next;
    }
    cs->variableMutex.unlock();
    if (bkpt_info->currentOpcode) {
        cs->m_currentLine.store(bkpt_info->currentOpcode->line);
    } else {
        cs->m_currentLine.store(debug_instr->line);
    }

    debug_instr_t *debug_instr_list = bkpt_info->instrListHead;
    //Copy active instrument list
    cs->instrumentMutex.lock();
    cs->m_instrumentList.clear();
    while (debug_instr_list) {
        QVariantList instance;
        instance << debug_instr_list->p1;
        instance << QString("%1 %2").arg(debug_instr_list->p2).arg(debug_instr_list->p3);
        instance << (qulonglong)debug_instr_list->kcounter;
        cs->m_instrumentList << instance;
        debug_instr_list = debug_instr_list->next;
    }
    cs->instrumentMutex.unlock();

    emit cs->breakpointReached();
}

void CsoundEngine::setDebug()
{
    if (isRunning()) {
        ud->perfThread->Pause();
        csoundDebuggerInit(ud->csound);
        csoundSetBreakpointCallback(ud->csound, &CsoundEngine::breakpointCallback, (void *) this);
        //        ud->perfThread->Play();
    }
    m_debugging = true;
}

void CsoundEngine::pauseDebug()
{
    if (isRunning() && m_debugging) {
        csoundDebugStop(ud->csound);
    }
}

void CsoundEngine::continueDebug()
{
    if (isRunning() && m_debugging) {
        qDebug() ;
        csoundDebugContinue(ud->csound);
    }
}

void CsoundEngine::stopDebug()
{
    if (isRunning() && m_debugging) {
        stop();
    }
    m_debugging = false;
}

void CsoundEngine::addInstrumentBreakpoint(double instr, int skip)
{
    if (isRunning() && m_debugging) {
        csoundSetInstrumentBreakpoint(ud->csound, instr, skip);
    }
}

void CsoundEngine::removeInstrumentBreakpoint(double instr)
{
    if (isRunning() && m_debugging) {
        csoundRemoveInstrumentBreakpoint(ud->csound, instr);
    }
}

void CsoundEngine::addBreakpoint(int line, int instr, int skip)
{
    if (isRunning() && m_debugging) {
        csoundSetBreakpoint(ud->csound, line, instr, skip);
    }
}

void CsoundEngine::removeBreakpoint(int line, int instr)
{
    if (isRunning() && m_debugging) {
        csoundRemoveBreakpoint(ud->csound, line, instr);
    }
}

void CsoundEngine::setStartingBreakpoints(QVector<QVariantList> bps)
{
    m_startBreakpoints = bps;
}

QVector<QVariantList> CsoundEngine::getVaribleList()
{
    QVector<QVariantList> outList;
    variableMutex.lock();
    outList = m_varList;
    variableMutex.unlock();
    return outList;
}

QVector<QVariantList> CsoundEngine::getInstrumentList()
{
    QVector<QVariantList> outList;
    instrumentMutex.lock();
    outList = m_instrumentList;
    instrumentMutex.unlock();
    return outList;
}

int CsoundEngine::getCurrentLine()
{
    return m_currentLine.load();
}

#endif

CsoundUserData *CsoundEngine::getUserData()
{
    return ud;
}

void CsoundEngine::clearConsoles(void) {
    for (int i = 1, n = consoles.size(); i < n; ++i) {
        consoles[i]->reset();
    }
}
