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

#include "opcodesignaturesdialog.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QVector>

#include <csound.h>
#include <csound_misc.h>

using namespace Qt::StringLiterals;

namespace {

// Csound marks internal/legacy opcode entries with _QQ (interlocks.h). The
// public opcodeListEntry only exposes the raw flags value; `csound -z1` skips
// both these and deprecated entries at verbosity level 1.
constexpr int32_t kCsoundQqFlag = 0x8000;

QString opcodeField(const char *value, const char *fallback)
{
    if (value == nullptr || *value == '\0')
        return QString::fromLatin1(fallback);
    return QString::fromUtf8(value);
}

// Reproduce the column layout of list_opcodes(level = 1): each line is
// "<name><padding><outtypes><padding><intypes>".
QString formatOpcodeSignature(const opcodeListEntry &entry)
{
    const QString name = QString::fromUtf8(entry.opname);
    const QString outTypes = opcodeField(entry.outypes, "(null)");
    const QString inTypes = opcodeField(entry.intypes, "(null)");

    int nameLength = name.size();
    int overflow = 0;
    if (nameLength > 11) {
        overflow = nameLength - 11;
        nameLength = 11;
    }

    QString line = name;
    line += QString(12 - nameLength, u' ');
    line += outTypes;
    const int outLength = qMin(outTypes.size() + overflow, 11);
    line += QString(12 - outLength, u' ');
    line += inTypes;
    return line;
}

struct SignatureCache
{
    bool valid = false;
    QStringList lines;
    QStringList opcodeNames;
    QHash<QString, QStringList> signaturesByOpcode;
    QString error;
};

SignatureCache &signatureCache()
{
    static SignatureCache cache;
    return cache;
}

void populateSignatureCache(SignatureCache &cache)
{
    cache.valid = true;
    cache.lines.clear();
    cache.opcodeNames.clear();
    cache.signaturesByOpcode.clear();
    cache.error.clear();

    CSOUND *csound = csoundCreate(nullptr, nullptr);
    if (csound == nullptr) {
        cache.error = QCoreApplication::translate(
                    "OpcodeSignaturesDialog",
                    "Could not create a Csound instance.");
        return;
    }

    // Keep plugin/module loading messages out of the application console.
    csoundCreateMessageBuffer(csound, 0);

    // Loading the default modules and requested plugins is done by compiling
    // an empty orchestra. This mirrors what `csound -z1` makes available
    // before listing the opcodes.
    const int32_t compileResult = csoundCompileOrc(csound, "", 0);
    if (compileResult != CSOUND_SUCCESS) {
        cache.error = QCoreApplication::translate(
                    "OpcodeSignaturesDialog",
                    "Could not initialize Csound modules while querying "
                    "opcode signatures.");
    } else {
        opcodeListEntry *entries = nullptr;
        const int32_t count = csoundNewOpcodeList(csound, &entries);
        if (count > 0 && entries != nullptr) {
            cache.lines.reserve(count);
            for (int32_t i = 0; i < count; ++i) {
                const opcodeListEntry &entry = entries[i];
                if (entry.opname == nullptr || entry.opname[0] == '\0')
                    continue;
                if (entry.deprecated != 0
                        || (entry.flags & kCsoundQqFlag) != 0) {
                    continue;
                }
                const QString line = formatOpcodeSignature(entry);
                cache.lines.append(line);
                const QString name = QString::fromUtf8(entry.opname);
                if (!cache.signaturesByOpcode.contains(name))
                    cache.opcodeNames.append(name);
                cache.signaturesByOpcode[name].append(line);
            }
        } else {
            cache.error = QCoreApplication::translate(
                        "OpcodeSignaturesDialog",
                        "Could not retrieve the opcode list from Csound.");
        }
        if (entries != nullptr)
            csoundDisposeOpcodeList(csound, entries);
    }

    csoundDestroyMessageBuffer(csound);
    csoundDestroy(csound);
}

} // namespace

OpcodeSignaturesDialog::OpcodeSignaturesDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Opcode Signatures"));
    resize(640, 480);

    auto *layout = new QVBoxLayout(this);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("Filter opcodes..."));
    m_filterEdit->setClearButtonEnabled(true);
    m_filterEdit->setAccessibleName(tr("Opcode filter"));
    m_filterEdit->installEventFilter(this);
    layout->addWidget(m_filterEdit);

    m_list = new QListWidget(this);
    m_list->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setUniformItemSizes(true);
    m_list->setAccessibleName(tr("Opcode signatures"));
    m_list->installEventFilter(this);
    layout->addWidget(m_list, 1);

    auto *bottomLayout = new QHBoxLayout;
    m_countLabel = new QLabel(this);
    bottomLayout->addWidget(m_countLabel);
    bottomLayout->addStretch();
    layout->addLayout(bottomLayout);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttonBox);

    QString error;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QStringList signatures = querySignatures(&error);
    QApplication::restoreOverrideCursor();

    if (signatures.isEmpty() && !error.isEmpty()) {
        QMessageBox::warning(this, tr("Opcode Signatures"), error);
        m_countLabel->setText(error);
    } else {
        const QHash<QString, QStringList> &signaturesByOpcode =
                OpcodeSignaturesDialog::signaturesByOpcode();
        for (const QString &name : OpcodeSignaturesDialog::opcodeNames()) {
            const QStringList lines = signaturesByOpcode.value(name);
            for (const QString &line : lines) {
                auto *item = new QListWidgetItem(line, m_list);
                item->setData(Qt::UserRole, name);
            }
        }
        m_countLabel->setText(tr("%n opcode(s)", nullptr, signatures.size()));
        if (m_list->count() > 0)
            m_list->setCurrentRow(0);
    }

    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &OpcodeSignaturesDialog::filterSignatures);
    connect(m_list, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
        if (item != nullptr)
            m_list->setCurrentItem(item);
        acceptCurrent();
    });
    m_filterEdit->setFocus();
}

QStringList OpcodeSignaturesDialog::querySignatures(QString *error)
{
    SignatureCache &cache = signatureCache();
    if (!cache.valid)
        populateSignatureCache(cache);
    if (error != nullptr)
        *error = cache.error;
    return cache.lines;
}

const QHash<QString, QStringList> &OpcodeSignaturesDialog::signaturesByOpcode()
{
    SignatureCache &cache = signatureCache();
    if (!cache.valid)
        populateSignatureCache(cache);
    return cache.signaturesByOpcode;
}

const QStringList &OpcodeSignaturesDialog::opcodeNames()
{
    SignatureCache &cache = signatureCache();
    if (!cache.valid)
        populateSignatureCache(cache);
    return cache.opcodeNames;
}

void OpcodeSignaturesDialog::invalidateCache()
{
    signatureCache() = SignatureCache();
}

void OpcodeSignaturesDialog::filterSignatures(const QString &text)
{
    const QString needle = text.trimmed();
    int visible = 0;
    int firstVisible = -1;
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *item = m_list->item(i);
        const bool match = needle.isEmpty()
                || item->text().contains(needle, Qt::CaseInsensitive);
        item->setHidden(!match);
        if (match) {
            ++visible;
            if (firstVisible < 0)
                firstVisible = i;
        }
    }
    if (needle.isEmpty()) {
        m_countLabel->setText(tr("%n opcode(s)", nullptr, m_list->count()));
    } else {
        m_countLabel->setText(tr("%1 of %2 opcodes").arg(visible)
                              .arg(m_list->count()));
    }
    if (firstVisible >= 0) {
        QListWidgetItem *current = m_list->currentItem();
        if (current == nullptr || current->isHidden())
            m_list->setCurrentRow(firstVisible);
    }
    m_list->scrollToTop();
}

void OpcodeSignaturesDialog::moveSelection(int delta)
{
    QVector<int> rows;
    rows.reserve(m_list->count());
    for (int i = 0; i < m_list->count(); ++i) {
        if (!m_list->item(i)->isHidden())
            rows.append(i);
    }
    if (rows.isEmpty())
        return;
    int current = rows.indexOf(m_list->currentRow());
    if (current < 0)
        current = 0;
    else
        current = qBound(0, current + delta, int(rows.size()) - 1);
    const int row = rows.at(current);
    m_list->setCurrentRow(row);
    m_list->scrollToItem(m_list->item(row));
}

void OpcodeSignaturesDialog::pageSelection(int delta)
{
    if (m_list->count() == 0)
        return;
    int rowHeight = m_list->sizeHintForRow(0);
    if (rowHeight <= 0)
        rowHeight = m_list->fontMetrics().height();
    const int page = qMax(1, m_list->viewport()->height() / rowHeight);
    moveSelection(delta * page);
}

void OpcodeSignaturesDialog::acceptCurrent()
{
    QListWidgetItem *item = m_list->currentItem();
    if (item == nullptr || item->isHidden())
        return;
    const QString opcode = item->data(Qt::UserRole).toString();
    if (opcode.isEmpty())
        return;
    m_chosenOpcode = opcode;
    accept();
}

bool OpcodeSignaturesDialog::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == m_filterEdit || watched == m_list)
            && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        switch (keyEvent->key()) {
        case Qt::Key_Up:
            moveSelection(-1);
            return true;
        case Qt::Key_Down:
            moveSelection(1);
            return true;
        case Qt::Key_PageUp:
            pageSelection(-1);
            return true;
        case Qt::Key_PageDown:
            pageSelection(1);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            acceptCurrent();
            return true;
        default:
            break;
        }
    }
    return QDialog::eventFilter(watched, event);
}
