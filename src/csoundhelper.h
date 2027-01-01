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

#ifndef CSOUNDHELPER_H
#define CSOUNDHELPER_H

#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QVector>

// Result of a compile check executed in a separate csoundqt helper process.
struct CsoundCompileCheckResult {
	// True when the helper process started, finished without timing out or
	// crashing, and produced a valid result.
	bool helperOk = false;
	// True when Csound compiled the CSD without errors.
	bool compileOk = false;
	// csoundCompile() result code reported by the helper.
	int compileResult = 0;
	// Messages drained from the helper's Csound message buffer, in order.
	QStringList messages;
	// Human readable reason when helperOk is false (crash, timeout, ...).
	QString helperError;
};

// One Csound module (realtime audio or MIDI backend) reported by the helper.
struct CsoundModuleEntry {
	QString name;
	QString type; // "audio" or "midi"
};

// Result of a Csound module query run in a separate csoundqt helper process.
struct CsoundModulesResult {
	// True when the helper process started, finished without timing out or
	// crashing, and produced a valid result.
	bool helperOk = false;
	// Human readable reason when helperOk is false (crash, timeout, ...).
	QString helperError;
	QVector<CsoundModuleEntry> modules;
};

// Handles the hidden "--csound-helper" command line mode, which runs Csound
// queries and compile checks in a child process so a crash in Csound (or a
// plugin) cannot bring down the GUI. Must be called from main() before
// QApplication is constructed. Returns true when this process was a helper;
// *exitCode is the process exit status to use.
bool runCsoundHelperIfRequested(int argc, char *argv[], int *exitCode);

// Builds the environment for a helper process: the current environment plus
// the effective Csound global environment values (SADIR, SSDIR, INCDIR,
// OPCODE7DIR64) that CsoundQt applied with csoundSetGlobalEnv(). Those are not
// process environment variables, so a child would otherwise not see them.
QProcessEnvironment buildCsoundHelperEnvironment();

// Runs `csoundCompile` with `csoundArgs` (the flags and file names CsoundQt
// would pass to csoundCompile, without argv[0]) in a separate csoundqt
// process. The helper inherits the current working directory, matching the
// behaviour of the old in-process syntax check. Blocks until the helper
// finishes or `timeoutMs` expires.
CsoundCompileCheckResult runCsoundCompileCheck(
		const QStringList &csoundArgs,
		const QProcessEnvironment &environment,
		int timeoutMs = 30000);

// Queries the Csound module list (realtime audio and MIDI backends) in a
// separate csoundqt process. Loading the modules can load Csound plugins, so
// the query must not run in the GUI process.
CsoundModulesResult runCsoundModulesQuery(
		const QProcessEnvironment &environment,
		int timeoutMs = 30000);

#endif // CSOUNDHELPER_H
