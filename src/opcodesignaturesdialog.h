/*
    Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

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

#ifndef OPCODESIGNATURESDIALOG_H
#define OPCODESIGNATURESDIALOG_H

#include <QDialog>
#include <QHash>
#include <QStringList>

class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;

// Lists the opcode overload signatures known to libcsound (the same
// information as `csound -z1`) and filters them as the user types. The data
// comes from csoundNewOpcodeList(), so no csound executable is needed.
class OpcodeSignaturesDialog : public QDialog
{
    Q_OBJECT
public:
    explicit OpcodeSignaturesDialog(QWidget *parent = nullptr);

    // Returns the formatted opcode signature lines. On failure returns an
    // empty list and sets error (when non-null) to a user-facing message.
    // The result is cached for the session until invalidateCache().
    static QStringList querySignatures(QString *error = nullptr);
    // Formatted signature lines grouped by opcode name, from the same cached
    // query.
    static const QHash<QString, QStringList> &signaturesByOpcode();
    // Unique runtime opcode names, in the order returned by csoundNewOpcodeList().
    static const QStringList &opcodeNames();
    // Drop the cached signatures. Called by the plugin manager when plugins
    // are installed, removed or changed.
    static void invalidateCache();

    // Opcode name of the chosen signature line, valid after accept().
    QString chosenOpcode() const { return m_chosenOpcode; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void filterSignatures(const QString &text);

private:
    void moveSelection(int delta);
    void pageSelection(int delta);
    void acceptCurrent();

    QLineEdit *m_filterEdit = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_countLabel = nullptr;
    QString m_chosenOpcode;
};

#endif // OPCODESIGNATURESDIALOG_H
