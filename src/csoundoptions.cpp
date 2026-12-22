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

#include "csoundoptions.h"
#include "configlists.h"
#include "csound.h"
#include "types.h"

#include <QDir> // for static QDir::separator()
#include <QDebug>
#include <QFileInfo>
#include <cstdlib> // for calloc
#include <QRegularExpression>
using namespace Qt::StringLiterals;



CsoundOptions::CsoundOptions(ConfigLists *configlists) :
	m_configlists(configlists)
{
	m_jackNameSize = MaxJackNameLength;

	rt = true;

    bufferSize = 1024;
	bufferSizeActive = false;
	HwBufferSize = 2048;
	HwBufferSizeActive = false;
	csdSetsDbfs32768 = false;
	dither = false;
	messageVersion = true;
	messageInfo = true;
	messageEvents = false;
	messageBenchmarks = true;
	newParser = false;
	multicore = false;
	numThreads = 1;
    realtimeFlag = false;
    sampleAccurateFlag = false;
	additionalFlags = "";
	additionalFlagsActive = false;

	fileUseOptions = true;
	fileOverrideOptions = false;
	fileFileType = 0;
	fileSampleFormat = "short";
	renderOutputFilename = "";
	renderNoSound = false;
	renderIgnoreCsOptions = -1;
	renderFileType = -1;
	renderSampleFormat = "";
	renderSampleRate = 0;
	renderKsmps = 0;
	renderDisableDisplays = -1;
	renderMeasurePeak = false;
	disableDisplaysOnRender = true;

	sampleFormat = 0;

	rtOverrideOptions = false;
	rtAudioModule = "";
	rtInputDevice = "adc";
	rtOutputDevice = "dac";
	rtJackName = "*";
	rtMidiModule = "";
	rtMidiInputDevice = "0";
	rtMidiOutputDevice = "0";
    samplerate = 0;
    ksmps = 64;
    ksmpsUseOrchestra = false;
    channelsSetupMethod = ChannelsSetupMethod::Device;
    deviceNumChannels = -1;
    deviceNumInputChannels = -1;
    numChannels = 2;
    numInputChannels = 2;

    useLimiter = false;
    limitValue = 1.0;

	useCsoundMidi = false;
	simultaneousRun = true; // Allow running various instances (tabs) simultaneously.
    checkSyntaxOnly = false;

	csdocdir = "";
    opcode7dir64 = "";
    opcode7dir64Active = false;
	sadir = "";
	sadirActive = false;
	ssdir = "";
	ssdirActive = false;
	incdir = "";
	incdirActive = false;
}

QString CsoundOptions::generateCmdLineFlags()
{
	return generateCmdLineFlagsList().join(" ");
}

QStringList CsoundOptions::generateCmdLineFlagsList()
{
    QStringList opts;
    static const QRegularExpression wihteSpaceRegex(uR"([\s])"_s);
	if (bufferSizeActive)
        opts << "-b" + QString::number(bufferSize);
	if (HwBufferSizeActive)
        opts << "-B" + QString::number(HwBufferSize);
    // Default to 0dbfs = 1. Only a csd that explicitly asks for 32768 is
    // honoured; all other documents get --0dbfs=1.
	if (!csdSetsDbfs32768)
        opts << "--0dbfs=1";
    // Tell the orchestra where the .csd lives. The value is per instance (unlike
    // csoundSetGlobalEnv), so simultaneous performances of documents in
    // different folders each see their own directory. Command-line options win
    // over the document's <CsOptions>, so this cannot be redirected from the
    // CSD itself.
    if (!documentDir.isEmpty())
        opts << "--env:CSQT_CSD_DIR=" + documentDir;
    int messageLevel = 0;
    if (messageBenchmarks)
        messageLevel += 128;
    if (messageEvents)
        messageLevel += 7;
    if (messageInfo)
        messageLevel += 8;
    opts << "-m" + QString::number(messageLevel);
    if (!messageVersion)
        opts << "--suppress-version";
	if (additionalFlagsActive && !additionalFlags.trimmed().isEmpty()) {
        QStringList addFlags = additionalFlags.split(wihteSpaceRegex,Qt::SkipEmptyParts);
		foreach (QString f, addFlags) {
            QDEBUG << "Additional Flags:" << additionalFlags;
            opts << f;
		}
	}
    if (dither)
        opts << " -Z";
    if (multicore)
        opts << "-j" + QString::number(numThreads);
    if (realtimeFlag)
        opts << "--realtime";
    if (sampleAccurateFlag)
        opts << "--sample-accurate";
    if (checkSyntaxOnly)
        opts << "--syntax-check-only";
    // test:
    QDEBUG << "rt: " << rt << " audioNames: " << m_configlists->rtAudioNames
           << " input, output " << rtInputDevice << rtOutputDevice;

    if (rt) {
		if (rtOverrideOptions)
            opts << "-+ignore_csopts=1";
		if (m_configlists->rtAudioNames.indexOf(rtAudioModule) >= 0
				&& rtAudioModule != "none") {
            opts << "-+rtaudio=" + rtAudioModule;
            QString inputDevice = rtInputDevice;
            QString outputDevice = rtOutputDevice;
            if (rtAudioModule == "jack") {
                inputDevice = m_configlists->resolveJackDevice(inputDevice, false);
                outputDevice = m_configlists->resolveJackDevice(outputDevice, true);
            }
			if (inputDevice != "") {
                opts << "-i" + inputDevice;
			}
            opts << "-o" + (outputDevice == "" ? "dac":outputDevice);
			if (rtJackName != "" && rtAudioModule == "jack") {
				QString jackName = rtJackName;
				if (jackName.contains("*")) {
                    // Use the document name without its extension. completeBaseName()
                    // keeps dots that belong to the name (e.g. "piece.v2.csd").
                    const QString base = QFileInfo(docName).completeBaseName();
                    jackName.replace("*", base);
                    jackName.replace(" ", "_");
				}
				if (jackName.size() > m_jackNameSize) {
					jackName = jackName.left(m_jackNameSize);
				}
                opts << "-+jack_client=" + jackName;
			}
		}
		if (useCsoundMidi &&
				m_configlists->rtMidiNames.indexOf(rtMidiModule) >= 0 &&
				rtMidiModule != "none") {
            opts << "-+rtmidi=" + rtMidiModule;
			if (rtMidiInputDevice != "")
                opts << "-M" + rtMidiInputDevice;
			if (rtMidiOutputDevice != "")
                opts << "-Q" + rtMidiOutputDevice;
		}
        // Fixed-rate backends (JACK, PipeWire, ...) derive the rate from their
        // server. Pass that rate explicitly so Csound does not fall back to the
        // orchestra's sr; ignore any stale value saved in the settings.
        int effectiveSamplerate = samplerate;
        if (m_configlists->isFixedSamplerateBackend(rtAudioModule)) {
            int backendRate = -1;
            if (ConfigLists::isPerDeviceSamplerateBackend(rtAudioModule)) {
                if (!rtOutputDevice.isEmpty()) {
                    backendRate = m_configlists->deviceSamplerate(
                                rtAudioModule, rtOutputDevice, true);
                }
            } else {
                backendRate = m_configlists->backendSamplerate(rtAudioModule);
            }
            if (backendRate > 0)
                effectiveSamplerate = backendRate;
        }
        if (effectiveSamplerate > 0) {
            opts << "--sample-rate=" + QString::number(effectiveSamplerate);
        }
        const bool fixedKsmps = ConfigLists::isFixedKsmpsModule(rtAudioModule);
        const bool selectableKsmps = ConfigLists::isSelectableKsmpsModule(rtAudioModule);
        if (fixedKsmps || (selectableKsmps && !ksmpsUseOrchestra))
            opts << ("--ksmps=" + QString::number(qMax(1, ksmps)));
        if (channelsSetupMethod == ChannelsSetupMethod::Device
                && rtAudioModule != "null"_L1) {
            if (deviceNumChannels > 0)
                opts << ("--nchnls=" + QString::number(deviceNumChannels));
            if (deviceNumInputChannels >= 0) {
                QDEBUG << "nchnls_i (device)" << deviceNumInputChannels;
                opts << ("--nchnls_i=" + QString::number(deviceNumInputChannels));
            }
        } else if (channelsSetupMethod == ChannelsSetupMethod::Override) {
            if(numChannels <= 0) {
                qDebug("Setting nchnls, but numChannels is invalid: %d", numChannels);
            } else
                opts << ("--nchnls=" + QString::number(numChannels));
            if(numInputChannels < 0) {
                qDebug("Setting nchnls_i, but numInputChannels is invalid: %d", numInputChannels);
            } else {
                QDEBUG << "nchnls_i" << numInputChannels;
                opts << ("--nchnls_i=" + QString::number(numInputChannels));
            }
        }
        if (useLimiter) {
            opts << "--limiter="+QString::number(limitValue);
        }

        // add --print_version by default if Csound 6.17 or later.
        // But --print_version does not exist in csound 7
        int version = csoundGetVersion();
        if (version >= 6170 && version < 7000) {
            opts << "--print_version";
        }
    } else {
        const bool disableDisplays = renderDisableDisplays >= 0
                ? renderDisableDisplays != 0 : disableDisplaysOnRender;
        if (!rt && disableDisplays)
            opts << "--nodisplays";
        const bool ignoreCsOptions = renderIgnoreCsOptions >= 0
                ? renderIgnoreCsOptions != 0 : fileOverrideOptions;
        if (!rt && ignoreCsOptions)
            opts << "-+ignore_csopts=1";
        // The render dialog's choices win over the settings; -1/empty means
        // the render did not come from the dialog (command-line rendering).
        const int fileType = renderFileType >= 0 ? renderFileType : fileFileType;
        const QString fileTypeName = m_configlists->renderFileTypeNames.value(
                    fileType, u"wav"_s);
        const QString sampleFormat = renderSampleFormat.isEmpty()
                ? (fileSampleFormat.isEmpty() ? u"short"_s : fileSampleFormat)
                : renderSampleFormat;
        opts << "--format=" + fileTypeName + ":" + sampleFormat;
        // 0 keeps the orchestra's sr / Csound's ksmps default.
        if (renderSampleRate > 0)
            opts << "--sample-rate=" + QString::number(renderSampleRate);
        if (renderKsmps > 0)
            opts << "--ksmps=" + QString::number(renderKsmps);
		if (!renderOutputFilename.isEmpty())
            opts << "-o" + renderOutputFilename;
        if (!rt && renderNoSound)
            opts << "--nosound";
	}
	qDebug() << ">>>>> Csound options: " << opts;
    return opts;
}

bool CsoundOptions::textSetsDbfs32768(const QString &basicText, const QString &optionsText)
{
    // Orchestra header assignment, e.g. "0dbfs=32768" or "0dbfs = 32768".
    static const QRegularExpression headerRx(
                uR"(^\s*0dbfs\s*=\s*32768\b)"_s,
                QRegularExpression::MultilineOption);
    if (headerRx.match(basicText).hasMatch())
        return true;
    // "--0dbfs=32768" in the <CsOptions> tag. Ignore commented-out lines.
    static const QRegularExpression flagRx(
                uR"(--0dbfs\s*=\s*32768\b)"_s);
    for (const QString &line : optionsText.split('\n')) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(';'))
            continue;
        if (flagRx.match(line).hasMatch())
            return true;
    }
    return false;
}

bool CsoundOptions::overridesSampleRate() const
{
    if (samplerate > 0)
        return true;
    if (m_configlists != nullptr
            && m_configlists->isFixedSamplerateBackend(rtAudioModule)) {
        if (ConfigLists::isPerDeviceSamplerateBackend(rtAudioModule)) {
            if (!rtOutputDevice.isEmpty())
                return m_configlists->deviceSamplerate(
                            rtAudioModule, rtOutputDevice, true) > 0;
        } else {
            return m_configlists->backendSamplerate(rtAudioModule) > 0;
        }
    }
    return false;
}

bool CsoundOptions::overridesKsmps() const
{
    if (m_configlists == nullptr)
        return false;
    return ConfigLists::isFixedKsmpsModule(rtAudioModule)
            || (ConfigLists::isSelectableKsmpsModule(rtAudioModule)
                && !ksmpsUseOrchestra);
}

bool CsoundOptions::overridesChannels() const
{
    // Mirrors generateCmdLineFlagsList(): "Device" only passes the channel
    // flags when there is a real audio backend, while "Override" always does.
    if (channelsSetupMethod == ChannelsSetupMethod::Override)
        return true;
    return channelsSetupMethod == ChannelsSetupMethod::Device
            && rtAudioModule != "null"_L1;
}

int CsoundOptions::generateCmdLine(char **argv)
{
	int index = 0;
	argv[index] = (char *) calloc(7, sizeof(char));
	strcpy((char *)argv[index++], "csound");
	QStringList indFlags = generateCmdLineFlagsList();
	foreach (QString flag, indFlags) {
		flag = flag.simplified();
		argv[index] = (char *) calloc(flag.size()+1, sizeof(char));
		strcpy(argv[index], flag.toLocal8Bit());
		index++;
	}
	argv[index] = (char *) calloc(fileName1.size()+1, sizeof(char));
	strcpy(argv[index++],fileName1.toLocal8Bit());
	if (fileName2 != "") {
		argv[index] = (char *) calloc(fileName2.size()+1, sizeof(char));
		strcpy(argv[index++],fileName2.toLocal8Bit());
	}
	return index;
}

void CsoundOptions::setJackNameSize(int size)
{
	m_jackNameSize = qBound(1, size, MaxJackNameLength);
}
