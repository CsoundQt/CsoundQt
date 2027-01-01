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

#ifndef PYTHONRUNTIME_H
#define PYTHONRUNTIME_H

#include <QProcessEnvironment>
#include <QString>

// Shared uv / managed-Python infrastructure used by the plugin installer and
// by CsoundQt features that need to run helper scripts (e.g. the Graph widget
// migration).
class PythonRuntime
{
public:
	struct ProbeResult {
		bool ok = false;
		bool ctypesOk = false;
		QString version;
		QString ctypesError;
		QString output;
	};

	// Environment for uv and child Python processes. Uses CsoundQt's managed
	// plugin directories under the user data root.
	static QProcessEnvironment environment();
	static QString findUv();
	static QString uvInstallerUrl();
	static QString uvInstallerSuffix();
	static ProbeResult probePython(const QString &path);
	static QString pythonPathFromUvOutput(const QString &output);

	// Synchronously locate or prepare a usable Python interpreter. Prefers a
	// uv-managed Python installed into CsoundQt's plugin directory, installing
	// uv first if necessary. Falls back to a system Python 3.10+ when managed
	// setup fails. Returns the interpreter path or an empty string on error.
	static QString ensurePython(QString *error);

	// Run the embedded Graph-widget migration script on CSD text. Returns true
	// when the script ran successfully (even if it made no changes). The
	// migrated text is written to *migrated when non-null.
	static bool migrateGraphCsd(const QString &text, QString *migrated,
	                            QString *error);
};

#endif // PYTHONRUNTIME_H
