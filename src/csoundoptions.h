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

#ifndef CSOUNDOPTIONS_H
#define CSOUNDOPTIONS_H

#include <QString>

class ConfigLists;

enum class ChannelsSetupMethod {
    Device = 0,   // take nchnls / nchnls_i from the selected devices
    Override = 1, // use the values in the spin boxes
    Orchestra = 2 // leave the orchestra's values untouched
};


class CsoundOptions
{
public:
	CsoundOptions(ConfigLists *configlists);

	QString generateCmdLineFlags();
	QStringList generateCmdLineFlagsList();
	int generateCmdLine(char **argv);

	// True if the csd explicitly sets 0dbfs to 32768, either in the orchestra
	// header or as "--0dbfs=32768" in <CsOptions>. Only that value is honoured;
	// every other document gets --0dbfs=1.
	static bool textSetsDbfs32768(const QString &basicText, const QString &optionsText);

	// True when realtime performance passes --sample-rate / --ksmps, overriding
	// the values in the orchestra header.
	bool overridesSampleRate() const;
	bool overridesKsmps() const;
	// True when realtime performance passes --nchnls / --nchnls_i, overriding
	// the channel counts in the orchestra header.
	bool overridesChannels() const;

	void setJackNameSize(int size);

	// Csound's rtjack module stores the JACK client name in a MAX_NAME_LEN + 1
	// byte buffer (MAX_NAME_LEN is 32) and its configuration parser rejects
	// values of 32 characters or more. 31 characters is therefore the longest
	// name that can be passed through -+jack_client.
	static constexpr int MaxJackNameLength = 31;

    // this is used to identify a document indenpendently of its filename (which might
    // be a temporary name)
    QString docName;
    // Directory of the .csd being performed, empty when the document has no
    // file of its own. Passed to Csound as CSQT_CSD_DIR so orchestra code can
    // resolve paths relative to the document (see csoundGetEnv()).
    QString documentDir;
	QString fileName1;
	QString fileName2;
	bool rt; //FIXME make sure this is set!

	int bufferSize;
	bool bufferSizeActive;
	int HwBufferSize;
	bool HwBufferSizeActive;
	// Per-run value set by the caller: the csd explicitly sets 0dbfs = 32768.
	// Not persisted.
	bool csdSetsDbfs32768;
	bool dither;
    bool messageVersion;
    bool messageInfo;
    bool messageEvents;
    bool messageBenchmarks;
    bool sampleAccurateFlag;
    bool realtimeFlag;
	bool newParser;
	bool multicore;
	int numThreads;
	QString additionalFlags;
	bool additionalFlagsActive;

	bool fileUseOptions;
	bool fileOverrideOptions;
	int fileFileType;
	QString fileSampleFormat;
	// Per-render values chosen in the Render dialog, set by
	// CsoundQt::render(). Not persisted. -1 / empty means "use the setting
	// above", so rendering from the command line is unaffected.
	QString renderOutputFilename;
	bool renderNoSound;               // Render with --nosound.
	int renderIgnoreCsOptions;        // -1: use fileOverrideOptions.
	int renderFileType;
	QString renderSampleFormat;
	int renderSampleRate;       // 0: keep the orchestra's sr.
	int renderKsmps;            // 0: do not pass --ksmps.
	int renderDisableDisplays;  // -1: use disableDisplaysOnRender.
	// Offline render: accumulate the peak of the output for the history.
	bool renderMeasurePeak;
	// Offline rendering only: pass --nodisplays to Csound. This controls
	// Csound's own display opcodes, independently of whether CsoundQt draws
	// its widgets during a render.
	bool disableDisplaysOnRender;

	int sampleFormat;

	bool rtOverrideOptions;
	QString rtAudioModule;
	QString rtInputDevice;
	QString rtOutputDevice;
	QString rtJackName;
	QString rtMidiModule;
	QString rtMidiInputDevice;
	QString rtMidiOutputDevice;
    bool checkSyntaxOnly;
    int samplerate;
    int ksmps;
    bool ksmpsUseOrchestra;
    ChannelsSetupMethod channelsSetupMethod;
    int deviceNumChannels;      // channels reported by the selected output device
    int deviceNumInputChannels; // channels reported by the selected input device
    int numChannels;
    int numInputChannels;

    bool useLimiter;
    double limitValue;

	bool useCsoundMidi;
	bool simultaneousRun; // Allow running various instances (tabs) simultaneously.

	QString csdocdir;
    QString opcode7dir64;
	bool opcode7dir64Active;
	QString sadir;
	bool sadirActive;
	QString ssdir;
	bool ssdirActive;
	QString incdir;
	bool incdirActive;

private:
	int m_jackNameSize;
	ConfigLists *m_configlists;
};

#endif // CSOUNDOPTIONS_H
