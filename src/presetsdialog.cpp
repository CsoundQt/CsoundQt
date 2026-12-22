/*
    Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it
    and/or modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    CsoundQt is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.
*/

#include "presetsdialog.h"

#include "widgetlayout.h"
#include "qutewidget.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

using namespace Qt::StringLiterals;

static QIcon plusIcon(const QWidget *widget)
{
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(widget->palette().color(QPalette::ButtonText), 2));
    painter.drawLine(8, 3, 8, 13);
    painter.drawLine(3, 8, 13, 8);
    return QIcon(pixmap);
}

class PresetTableWidget : public QTableWidget
{
public:
    explicit PresetTableWidget(QWidget *parent = nullptr)
        : QTableWidget(parent)
    {
    }

    std::function<void(const QList<int> &, int)> rowDropped;

    void setReorderEnabled(bool enabled)
    {
        m_reorderEnabled = enabled;
        setDragEnabled(enabled);
        if (!enabled) {
            m_dragRows.clear();
            m_dropInsertRow = -1;
            viewport()->update();
        }
    }

protected:
    void startDrag(Qt::DropActions supportedActions) override
    {
        if (!m_reorderEnabled)
            return;
        QList<int> rows;
        const QModelIndexList selected = selectionModel()->selectedRows();
        for (const QModelIndex &index : selected)
            rows.append(index.row());
        if (rows.isEmpty() && currentRow() >= 0)
            rows.append(currentRow());
        if (rows.isEmpty())
            return;
        std::sort(rows.begin(), rows.end());
        rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
        m_dragRows = rows;
        QTableWidget::startDrag(supportedActions);
        m_dragRows.clear();
        m_dropInsertRow = -1;
        viewport()->update();
    }

    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (m_reorderEnabled && !m_dragRows.isEmpty()) {
            event->acceptProposedAction();
            return;
        }
        QTableWidget::dragEnterEvent(event);
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (m_reorderEnabled && !m_dragRows.isEmpty()) {
            m_dropInsertRow = insertionRowAt(event->position().toPoint());
            viewport()->update();
            event->acceptProposedAction();
            return;
        }
        QTableWidget::dragMoveEvent(event);
    }

    void dragLeaveEvent(QDragLeaveEvent *event) override
    {
        m_dropInsertRow = -1;
        viewport()->update();
        QTableWidget::dragLeaveEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        if (m_reorderEnabled && !m_dragRows.isEmpty()) {
            const QList<int> rows = m_dragRows;
            const int insertion = insertionRowAt(event->position().toPoint());
            m_dragRows.clear();
            m_dropInsertRow = -1;
            viewport()->update();
            event->acceptProposedAction();
            if (rowDropped)
                rowDropped(rows, insertion);
            return;
        }
        QTableWidget::dropEvent(event);
    }

    void paintEvent(QPaintEvent *event) override
    {
        QTableWidget::paintEvent(event);
        if (m_dropInsertRow < 0 || rowCount() == 0)
            return;
        int y = 0;
        if (m_dropInsertRow >= rowCount())
            y = rowViewportPosition(rowCount() - 1) + rowHeight(rowCount() - 1);
        else
            y = rowViewportPosition(m_dropInsertRow);
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.setPen(QPen(palette().color(QPalette::Highlight), 2));
        painter.drawLine(0, y, viewport()->width(), y);
    }

private:
    int insertionRowAt(const QPoint &pos) const
    {
        const int row = rowAt(pos.y());
        if (row < 0)
            return pos.y() < 0 ? 0 : rowCount();
        const QRect rect = visualItemRect(item(row, 0));
        return pos.y() < rect.center().y() ? row : row + 1;
    }

    bool m_reorderEnabled = true;
    QList<int> m_dragRows;
    int m_dropInsertRow = -1;
};

class PresetShortcutEdit : public QLineEdit
{
public:
    explicit PresetShortcutEdit(QWidget *parent = nullptr)
        : QLineEdit(parent)
    {
        setPlaceholderText(tr("Press a key..."));
    }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Backspace
                || event->key() == Qt::Key_Delete) {
            clear();
            event->accept();
            return;
        }
        const QString text = QuteWidget::normalizeWidgetShortcut(
                    QKeySequence(event->keyCombination())
                    .toString(QKeySequence::PortableText));
        if (!text.isEmpty()) {
            setText(text);
            event->accept();
            return;
        }
        QLineEdit::keyPressEvent(event);
    }
};

class PresetShortcutDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override
    {
        return new PresetShortcutEdit(parent);
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        static_cast<QLineEdit *>(editor)->setText(
                    index.data(Qt::EditRole).toString());
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        model->setData(index, static_cast<QLineEdit *>(editor)->text(),
                       Qt::EditRole);
    }
};

enum PresetColumn {
    IndexColumn = 0,
    NameColumn = 1,
    ShortcutColumn = 2,
    DescriptionColumn = 3,
    AttributesColumn = 4
};

static QString undoModifierText()
{
#ifdef Q_OS_MACOS
    return u"CMD"_s;
#else
    return u"CTRL"_s;
#endif
}

PresetNameDialog::PresetNameDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("New Preset"));
    resize(500, 170);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_nameEdit = new QLineEdit(this);
    m_descriptionEdit = new QLineEdit(this);
    m_nameEdit->setFixedWidth(120);
    m_descriptionEdit->setMinimumWidth(300);
    m_nameEdit->setPlaceholderText(tr("Required"));
    m_descriptionEdit->setPlaceholderText(tr("Optional"));
    form->addRow(tr("Name:"), m_nameEdit);
    form->addRow(tr("Description:"), m_descriptionEdit);
    m_startupCheckBox = new QCheckBox(tr("Startup"), this);
    m_startupCheckBox->setToolTip(
                tr("Set this as the startup preset, it will be set active the "
                   "next time the file is loaded"));
    form->addRow(QString(), m_startupCheckBox);
    layout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setTextFormat(Qt::PlainText);
    m_errorLabel->setStyleSheet(u"color: #c0392b;"_s);
    m_errorLabel->setWordWrap(true);
    layout->addWidget(m_errorLabel);

    auto *buttons = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_okButton = buttons->button(QDialogButtonBox::Ok);
    layout->addWidget(buttons);

    connect(m_nameEdit, &QLineEdit::textChanged,
            this, &PresetNameDialog::validate);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    m_nameEdit->setFocus();
    validate();
}

void PresetNameDialog::setExistingNames(const QStringList &names)
{
    m_existingNames.clear();
    for (const QString &name : names)
        m_existingNames.insert(name.trimmed().toLower());
    validate();
}

QString PresetNameDialog::presetName() const
{
    return m_nameEdit->text().trimmed();
}

QString PresetNameDialog::description() const
{
    return m_descriptionEdit->text().trimmed();
}

bool PresetNameDialog::startup() const
{
    return m_startupCheckBox != nullptr && m_startupCheckBox->isChecked();
}

void PresetNameDialog::validate()
{
    const QString name = presetName();
    QString error;
    if (name.isEmpty()) {
        error = tr("A name is required.");
    } else if (m_existingNames.contains(name.toLower())) {
        error = tr("A preset named \"%1\" already exists.").arg(name);
    }
    m_errorLabel->setText(error);
    m_okButton->setEnabled(error.isEmpty());
}

PresetsDialog::PresetsDialog(WidgetLayout *layout, QWidget *parent)
    : QDialog(parent), m_layout(layout)
{
    setWindowTitle(tr("Presets"));
    resize(780, 460);

    auto *layoutV = new QVBoxLayout(this);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("Filter presets by name"));
    m_filterEdit->setClearButtonEnabled(true);
    layoutV->addWidget(m_filterEdit);

    auto *presetTable = new PresetTableWidget(this);
    m_table = presetTable;
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels(
                {tr("Index"), tr("Name"), tr("Shortcut"),
                 tr("Description"), tr("Attributes")});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionsClickable(false);
    m_table->horizontalHeader()->setSortIndicatorShown(false);
    m_table->horizontalHeader()->setSectionResizeMode(
                IndexColumn, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(
                NameColumn, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(
                ShortcutColumn, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(
                DescriptionColumn, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(
                AttributesColumn, QHeaderView::ResizeToContents);
    // Let the Description column absorb the remaining width so the table
    // always reaches the right edge of the dialog.
    m_table->setColumnWidth(NameColumn, 210);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->setDragDropMode(QAbstractItemView::DragDrop);
    m_table->setDragEnabled(true);
    m_table->setAcceptDrops(true);
    m_table->setDefaultDropAction(Qt::MoveAction);
    m_table->setDropIndicatorShown(false);
    m_table->setItemDelegateForColumn(
                ShortcutColumn, new PresetShortcutDelegate(m_table));
    m_table->setToolTip(tr("Double-click a preset to apply it.\n"
                            "Click again on a selected name, shortcut or "
                            "description to edit it, or press F2.\n"
                            "Drag a row to change the preset order."));
    presetTable->rowDropped = [this](const QList<int> &fromRows, int insertionRow) {
        movePresetRows(fromRows, insertionRow);
    };
    layoutV->addWidget(m_table, 1);

    auto *footer = new QHBoxLayout;
    m_helpStack = new QStackedWidget(this);
    m_helpPlainLabel = new QLabel(m_helpStack);
    m_helpPlainLabel->setTextFormat(Qt::PlainText);
    m_helpPlainLabel->setWordWrap(true);
    m_helpKeyWidget = new QWidget(m_helpStack);
    auto *keyLayout = new QHBoxLayout(m_helpKeyWidget);
    keyLayout->setContentsMargins(0, 0, 0, 0);
    keyLayout->setSpacing(4);

    const QString keyStyle =
            u"QLabel { border: 2px solid %1; border-radius: 5px; "
            u"padding: 2px 2px; background-color: %2; color: %3; "
            u"font-family: monospace; }"_s
            .arg(palette().color(QPalette::Mid).name(),
                 palette().color(QPalette::Button).name(),
                 palette().color(QPalette::ButtonText).name());
    auto *enterKey = new QLabel(tr("Enter"), m_helpKeyWidget);
    enterKey->setStyleSheet(keyStyle);
    enterKey->setAlignment(Qt::AlignCenter);
    enterKey->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    auto *delKey = new QLabel(tr("Del"), m_helpKeyWidget);
    delKey->setStyleSheet(keyStyle);
    delKey->setAlignment(Qt::AlignCenter);
    delKey->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    keyLayout->addWidget(enterKey);
    keyLayout->addWidget(new QLabel(tr("-> Recall preset"), m_helpKeyWidget));
    keyLayout->addWidget(new QLabel(tr("|"), m_helpKeyWidget));
    keyLayout->addWidget(delKey);
    keyLayout->addWidget(new QLabel(tr("-> Delete preset"), m_helpKeyWidget));
    keyLayout->addStretch(1);

    m_helpUndoWidget = new QWidget(m_helpStack);
    auto *undoLayout = new QHBoxLayout(m_helpUndoWidget);
    undoLayout->setContentsMargins(0, 0, 0, 0);
    undoLayout->setSpacing(4);
    auto *undoKey = new QLabel(undoModifierText() + u"+Z"_s,
                               m_helpUndoWidget);
    undoKey->setStyleSheet(keyStyle);
    undoKey->setAlignment(Qt::AlignCenter);
    undoKey->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    undoLayout->addWidget(new QLabel(tr("Press"), m_helpUndoWidget));
    undoLayout->addWidget(undoKey);
    undoLayout->addWidget(new QLabel(tr("to Undo"), m_helpUndoWidget));
    undoLayout->addStretch(1);

    m_helpStack->addWidget(m_helpPlainLabel);
    m_helpStack->addWidget(m_helpKeyWidget);
    m_helpStack->addWidget(m_helpUndoWidget);
    footer->addWidget(m_helpStack, 1);
    m_addButton = new QPushButton(this);
    QIcon addIcon = QIcon::fromTheme(u"list-add"_s);
    if (addIcon.isNull())
        addIcon = QIcon::fromTheme(u"document-new"_s);
    if (addIcon.isNull())
        addIcon = plusIcon(this);
    m_addButton->setIcon(addIcon);
    m_addButton->setAccessibleName(tr("Add preset"));
    m_addButton->setToolTip(tr("Add a preset from the current widget values"));
    m_addButton->setFixedSize(30, 30);
    footer->addWidget(m_addButton, 0, Qt::AlignRight);
    layoutV->addLayout(footer);

    auto *buttons = new QHBoxLayout;
    m_updateButton = new QPushButton(tr("Update"), this);
    m_updateButton->setToolTip(
                tr("Store the current widget values under the selected preset"));
    m_revertButton = new QPushButton(tr("Revert"), this);
    m_revertButton->setToolTip(tr("Revert any changes to the presets"));
    m_revertButton->setEnabled(false);
    m_cancelButton = new QPushButton(tr("Close"), this);
    buttons->addWidget(m_updateButton);
    buttons->addStretch();
    buttons->addWidget(m_revertButton);
    buttons->addWidget(m_cancelButton);
    layoutV->addLayout(buttons);

    m_editTimer = new QTimer(this);
    m_editTimer->setSingleShot(true);
    connect(m_editTimer, &QTimer::timeout, this, [this]() {
        const int row = m_pendingEditRow;
        const int column = m_pendingEditColumn;
        m_pendingEditRow = -1;
        m_pendingEditColumn = -1;
        if (row >= 0 && row == m_table->currentRow())
            editCell(row, column);
    });

    auto *deleteShortcut = new QShortcut(QKeySequence::Delete, m_table);
    deleteShortcut->setContext(Qt::WidgetShortcut);
    connect(deleteShortcut, &QShortcut::activated,
            this, &PresetsDialog::deleteSelectedPreset);
    auto *cutShortcut = new QShortcut(QKeySequence::Cut, m_table);
    cutShortcut->setContext(Qt::WidgetShortcut);
    connect(cutShortcut, &QShortcut::activated,
            this, &PresetsDialog::cutSelectedPresets);
    auto *copyShortcut = new QShortcut(QKeySequence::Copy, m_table);
    copyShortcut->setContext(Qt::WidgetShortcut);
    connect(copyShortcut, &QShortcut::activated,
            this, &PresetsDialog::copySelectedPresets);
    auto *pasteShortcut = new QShortcut(QKeySequence::Paste, m_table);
    pasteShortcut->setContext(Qt::WidgetShortcut);
    connect(pasteShortcut, &QShortcut::activated,
            this, &PresetsDialog::pastePresets);
    auto *undoShortcut = new QShortcut(QKeySequence::Undo, m_table);
    undoShortcut->setContext(Qt::WidgetShortcut);
    connect(undoShortcut, &QShortcut::activated,
            this, &PresetsDialog::undoDelete);
    auto *returnShortcut = new QShortcut(QKeySequence(Qt::Key_Return), m_table);
    returnShortcut->setContext(Qt::WidgetShortcut);
    connect(returnShortcut, &QShortcut::activated, this, [this]() {
        const int id = selectedPresetId();
        if (id != -1)
            recallPreset(id);
    });
    auto *enterShortcut = new QShortcut(QKeySequence(Qt::Key_Enter), m_table);
    enterShortcut->setContext(Qt::WidgetShortcut);
    connect(enterShortcut, &QShortcut::activated, this, [this]() {
        const int id = selectedPresetId();
        if (id != -1)
            recallPreset(id);
    });
    auto *f2Shortcut = new QShortcut(QKeySequence(Qt::Key_F2), m_table);
    f2Shortcut->setContext(Qt::WidgetShortcut);
    connect(f2Shortcut, &QShortcut::activated, this, [this]() {
        const int row = m_table->currentRow();
        if (row < 0)
            return;
        int column = m_table->currentColumn();
        if (column < 0 || column == IndexColumn || column > DescriptionColumn)
            column = NameColumn;
        m_editTimer->stop();
        editCell(row, column);
    });

    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &PresetsDialog::rebuildTable);
    connect(m_table, &QTableWidget::itemChanged,
            this, &PresetsDialog::itemEdited);
    connect(m_table, &QTableWidget::cellClicked, this,
            [this](int row, int column) {
        m_editTimer->stop();
        m_pendingEditRow = -1;
        m_pendingEditColumn = -1;
        if (m_suppressNextClick) {
            m_suppressNextClick = false;
            return;
        }
        if (!m_pressOnSelectedRow || row != m_pressRow)
            return;
        if (column < 0 || column == IndexColumn || column > DescriptionColumn)
            return;
        m_pendingEditRow = row;
        m_pendingEditColumn = column;
        m_editTimer->start(QApplication::doubleClickInterval());
    });
    connect(m_table, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) {
        m_editTimer->stop();
        m_pendingEditRow = -1;
        m_pendingEditColumn = -1;
        const QTableWidgetItem *item = m_table->item(row, NameColumn);
        if (item != nullptr)
            recallPreset(item->data(Qt::UserRole).toInt());
    });
    connect(m_table, &QWidget::customContextMenuRequested,
            this, [this](const QPoint &pos) {
        m_editTimer->stop();
        m_pendingEditRow = -1;
        m_pendingEditColumn = -1;
        const QModelIndex index = m_table->indexAt(pos);
        if (!index.isValid())
            return;
        const int row = index.row();
        if (m_table->currentRow() != row) {
            if (m_table->selectionModel()->isRowSelected(row, QModelIndex()))
                m_table->selectionModel()->setCurrentIndex(
                            m_table->model()->index(row, index.column()),
                            QItemSelectionModel::NoUpdate);
            else
                m_table->setCurrentCell(row, index.column());
        }
        int column = qBound(0, index.column(), int(DescriptionColumn));
        if (column == IndexColumn)
            column = NameColumn;
        const QTableWidgetItem *nameItem = m_table->item(row, NameColumn);
        const int presetId = nameItem != nullptr
                ? nameItem->data(Qt::UserRole).toInt() : -1;
        QMenu menu(this);
        QAction *cutAct = menu.addAction(tr("Cut"));
        cutAct->setShortcut(QKeySequence::Cut);
        cutAct->setEnabled(selectedPresetId() != -1);
        connect(cutAct, &QAction::triggered,
                this, &PresetsDialog::cutSelectedPresets);
        QAction *copyAct = menu.addAction(tr("Copy"));
        copyAct->setShortcut(QKeySequence::Copy);
        copyAct->setEnabled(selectedPresetId() != -1);
        connect(copyAct, &QAction::triggered,
                this, &PresetsDialog::copySelectedPresets);
        QAction *pasteAct = menu.addAction(tr("Paste"));
        pasteAct->setShortcut(QKeySequence::Paste);
        pasteAct->setEnabled(!m_clipboardPresets.isEmpty());
        connect(pasteAct, &QAction::triggered,
                this, &PresetsDialog::pastePresets);
        menu.addSeparator();
        QAction *edit = menu.addAction(tr("Edit"));
        connect(edit, &QAction::triggered, this,
                [this, row, column]() { editCell(row, column); });
        if (presetId != -1) {
            if (!m_layout->presetReadonlyEnforced()) {
                QAction *toggleReadonly = menu.addAction(tr("Toggle readonly"));
                connect(toggleReadonly, &QAction::triggered, this,
                        [this, presetId]() {
                    m_layout->togglePresetReadonly(presetId);
                });
            }
            if (m_layout->startupPresetId() == presetId) {
                QAction *clearStartup = menu.addAction(
                            tr("Clear Startup Preset"));
                connect(clearStartup, &QAction::triggered, this, [this]() {
                    m_layout->clearStartupPreset();
                });
            } else {
                QAction *setStartup = menu.addAction(
                            tr("Set as Startup Preset"));
                connect(setStartup, &QAction::triggered, this,
                        [this, presetId]() {
                    m_layout->setStartupPreset(presetId);
                });
            }
        }
        menu.exec(m_table->viewport()->mapToGlobal(pos));
    });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        if (m_rebuilding)
            return;
        m_editTimer->stop();
        m_pendingEditRow = -1;
        m_pendingEditColumn = -1;
        m_showUndoHint = false;
        updateButtons();
        updateHelpText();
    });
    connect(m_updateButton, &QPushButton::clicked,
            this, &PresetsDialog::updateSelectedPreset);
    connect(m_addButton, &QPushButton::clicked,
            this, &PresetsDialog::addPreset);
    connect(m_revertButton, &QPushButton::clicked,
            this, &PresetsDialog::revertPresets);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    m_snapshot = m_layout->explicitPresets();
    m_snapshotStartupId = m_layout->startupPresetId();

    connect(m_layout, &WidgetLayout::presetsChanged, this, [this]() {
        if (m_restoringSnapshot)
            return;
        m_dirty = true;
        if (!m_ignorePresetsChanged)
            rebuildTable();
        else
            updateButtons();
    });
    connect(m_layout, &WidgetLayout::currentPresetChanged, this,
            [this](int) {
        if (!m_rebuilding)
            rebuildTable();
    });

    m_table->viewport()->installEventFilter(this);

    rebuildTable();
    const int current = m_layout->currentPresetId();
    if (current != -1)
        selectPresetId(current);
}

bool PresetsDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_table->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_suppressNextClick = false;
                const QModelIndex index =
                        m_table->indexAt(mouseEvent->position().toPoint());
                m_pressRow = index.row();
                m_pressOnSelectedRow = index.isValid()
                        && m_table->currentRow() == index.row()
                        && m_table->selectionModel()->isRowSelected(
                            index.row(), QModelIndex());
            }
        } else if (event->type() == QEvent::MouseButtonDblClick) {
            m_suppressNextClick = true;
            m_editTimer->stop();
            m_pendingEditRow = -1;
            m_pendingEditColumn = -1;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void PresetsDialog::rebuildTable()
{
    m_editTimer->stop();
    m_pendingEditRow = -1;
    m_pendingEditColumn = -1;

    const int selected = selectedPresetId();
    m_rebuilding = true;
    QSignalBlocker blocker(m_table);
    m_table->setRowCount(0);

    const QVector<WidgetPreset> presets = m_layout->explicitPresets();
    const QString filter = m_filterEdit->text().trimmed();
    if (auto *presetTable = static_cast<PresetTableWidget *>(m_table))
        presetTable->setReorderEnabled(filter.isEmpty());

    int row = 0;
    int explicitIndex = 0;
    for (const WidgetPreset &preset : presets) {
        const int presetIndex = explicitIndex++;
        if (!filter.isEmpty()
                && !preset.getName().contains(filter, Qt::CaseInsensitive)) {
            continue;
        }
        m_table->insertRow(row);

        const bool startup = preset.getId()
                == m_layout->startupPresetId();
        const bool readonlyLocked =
                m_layout->presetReadonlyEnforced() && preset.isReadonly();
        const bool locked = readonlyLocked;
        auto *indexItem = new QTableWidgetItem(QString::number(presetIndex));
        indexItem->setToolTip(
                    tr("0-based position in the preset order"));
        auto *nameItem = new QTableWidgetItem(preset.getName());
        nameItem->setData(Qt::UserRole + 2, preset.getName());
        auto *shortcutItem = new QTableWidgetItem(preset.getShortcut());
        shortcutItem->setToolTip(
                    tr("Keyboard shortcut active while the document is playing"));
        auto *descriptionItem = new QTableWidgetItem(preset.getDescription());
        QStringList attributes;
        if (startup)
            attributes << tr("Startup");
        if (preset.isReadonly())
            attributes << tr("Readonly");
        auto *attributesItem = new QTableWidgetItem(attributes.join(", "));

        const Qt::ItemFlags editable = Qt::ItemIsSelectable
                | Qt::ItemIsEnabled | Qt::ItemIsEditable
                | Qt::ItemIsDragEnabled;
        const Qt::ItemFlags readOnly = Qt::ItemIsSelectable | Qt::ItemIsEnabled
                | Qt::ItemIsDragEnabled;
        const Qt::ItemFlags flags = locked ? readOnly : editable;
        indexItem->setFlags(readOnly);
        nameItem->setFlags(flags);
        shortcutItem->setFlags(flags);
        descriptionItem->setFlags(flags);
        attributesItem->setFlags(readOnly);
        for (QTableWidgetItem *item : {indexItem, nameItem, shortcutItem,
                                       descriptionItem, attributesItem}) {
            item->setData(Qt::UserRole, preset.getId());
            if (readonlyLocked) {
                item->setToolTip(
                            tr("This preset is read-only in Widget-Only mode."));
            }
        }
        QFont nameFont = nameItem->font();
        // The currently active preset (last recalled or loaded at startup) is
        // shown in bold.
        if (preset.getId() == m_layout->currentPresetId())
            nameFont.setBold(true);
        nameItem->setFont(nameFont);

        m_table->setItem(row, IndexColumn, indexItem);
        m_table->setItem(row, NameColumn, nameItem);
        m_table->setItem(row, ShortcutColumn, shortcutItem);
        m_table->setItem(row, DescriptionColumn, descriptionItem);
        m_table->setItem(row, AttributesColumn, attributesItem);
        ++row;
    }

    m_rebuilding = false;
    blocker.unblock();
    if (selected != -1)
        selectPresetId(selected);
    updateButtons();
    updateHelpText();
}

int PresetsDialog::selectedPresetId() const
{
    int row = m_table->currentRow();
    if (row < 0 || !m_table->selectionModel()->isRowSelected(row, QModelIndex())) {
        const QList<int> rows = selectedRowList();
        row = rows.isEmpty() ? -1 : rows.first();
    }
    if (row < 0)
        return -1;
    const QTableWidgetItem *item = m_table->item(row, NameColumn);
    return item != nullptr ? item->data(Qt::UserRole).toInt() : -1;
}

void PresetsDialog::selectPresetId(int id)
{
    selectPresetIds({id});
}

void PresetsDialog::selectPresetIds(const QList<int> &ids)
{
    QSet<int> wanted;
    for (int id : ids)
        wanted.insert(id);
    m_table->selectionModel()->clearSelection();
    int firstRow = -1;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        const QTableWidgetItem *item = m_table->item(row, NameColumn);
        if (item == nullptr || !wanted.contains(item->data(Qt::UserRole).toInt()))
            continue;
        if (firstRow < 0)
            firstRow = row;
        m_table->selectionModel()->select(
                    m_table->model()->index(row, IndexColumn),
                    QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
    if (firstRow >= 0) {
        const QModelIndex current =
                m_table->model()->index(firstRow, NameColumn);
        m_table->selectionModel()->setCurrentIndex(
                    current, QItemSelectionModel::NoUpdate);
        m_table->scrollToItem(m_table->item(firstRow, NameColumn));
    }
}

QList<int> PresetsDialog::selectedRowList() const
{
    if (m_table->selectionModel() == nullptr)
        return {};
    QList<int> rows;
    const QModelIndexList selected =
            m_table->selectionModel()->selectedRows();
    for (const QModelIndex &index : selected)
        rows.append(index.row());
    if (rows.isEmpty() && m_table->currentRow() >= 0)
        rows.append(m_table->currentRow());
    std::sort(rows.begin(), rows.end());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    return rows;
}

void PresetsDialog::movePresetRows(const QList<int> &fromRows,
                                   int insertionRow)
{
    if (fromRows.isEmpty())
        return;
    QList<int> ids;
    for (int row : fromRows) {
        if (row < 0 || row >= m_table->rowCount())
            return;
        const QTableWidgetItem *item = m_table->item(row, NameColumn);
        if (item == nullptr)
            return;
        const int id = item->data(Qt::UserRole).toInt();
        if (id < 0)
            return;
        if (m_layout->presetReadonlyEnforced()
                && m_layout->isPresetReadonly(id)) {
            setHelpMessage(tr("Read-only presets cannot be reordered in Widget-Only mode."));
            return;
        }
        ids.append(id);
    }
    int targetIndex = insertionRow;
    for (int row : fromRows) {
        if (row < insertionRow)
            --targetIndex;
    }
    if (ids.isEmpty())
        return;

    // Defer the layout change until the drop event has returned.
    QTimer::singleShot(0, this, [this, ids, targetIndex]() {
        m_ignorePresetsChanged = true;
        const bool moved = m_layout->movePresets(ids, targetIndex);
        m_ignorePresetsChanged = false;
        if (!moved) {
            updateButtons();
            return;
        }
        rebuildTable();
        selectPresetIds(ids);
        m_table->setFocus(Qt::OtherFocusReason);
        updateHelpText();
    });
}

void PresetsDialog::cutSelectedPresets()
{
    const QList<int> rows = selectedRowList();
    if (rows.isEmpty())
        return;
    const QVector<WidgetPreset> presets = m_layout->getPresets();
    QList<int> ids;
    QVector<WidgetPreset> clipboard;
    for (int row : rows) {
        const QTableWidgetItem *item = m_table->item(row, NameColumn);
        if (item == nullptr)
            continue;
        const int id = item->data(Qt::UserRole).toInt();
        if (id < 0)
            continue;
        if (m_layout->presetReadonlyEnforced()
                && m_layout->isPresetReadonly(id)) {
            setHelpMessage(tr("Read-only presets cannot be cut in Widget-Only mode."));
            return;
        }
        for (const WidgetPreset &preset : presets) {
            if (preset.getId() == id) {
                clipboard.append(preset);
                ids.append(id);
                break;
            }
        }
    }
    if (clipboard.isEmpty())
        return;

    m_clipboardPresets = clipboard;
    m_clipboardCut = true;
    m_showUndoHint = false;
    m_editTimer->stop();
    m_pendingEditRow = -1;
    m_pendingEditColumn = -1;
    m_ignorePresetsChanged = true;
    for (int id : ids)
        m_layout->removePreset(id);
    m_ignorePresetsChanged = false;
    rebuildTable();
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::copySelectedPresets()
{
    const QList<int> rows = selectedRowList();
    if (rows.isEmpty())
        return;
    const QVector<WidgetPreset> presets = m_layout->getPresets();
    QVector<WidgetPreset> clipboard;
    for (int row : rows) {
        const QTableWidgetItem *item = m_table->item(row, NameColumn);
        if (item == nullptr)
            continue;
        const int id = item->data(Qt::UserRole).toInt();
        for (const WidgetPreset &preset : presets) {
            if (preset.getId() == id) {
                clipboard.append(preset);
                break;
            }
        }
    }
    if (clipboard.isEmpty())
        return;
    m_clipboardPresets = clipboard;
    m_clipboardCut = false;
    m_showUndoHint = false;
    updateHelpText();
}

void PresetsDialog::pastePresets()
{
    if (m_clipboardPresets.isEmpty())
        return;

    const QVector<WidgetPreset> visible = m_layout->explicitPresets();
    int insertAt = visible.size();
    const int currentId = selectedPresetId();
    if (currentId != -1) {
        for (int i = 0; i < visible.size(); ++i) {
            if (visible.at(i).getId() == currentId) {
                insertAt = i + 1;
                break;
            }
        }
    }

    m_ignorePresetsChanged = true;
    const QList<int> inserted = m_layout->insertPresets(insertAt, m_clipboardPresets);
    m_ignorePresetsChanged = false;
    if (inserted.isEmpty())
        return;
    if (m_clipboardCut) {
        m_clipboardPresets.clear();
        m_clipboardCut = false;
    }
    m_showUndoHint = false;
    m_editTimer->stop();
    m_pendingEditRow = -1;
    m_pendingEditColumn = -1;
    rebuildTable();
    selectPresetIds(inserted);
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::updateButtons()
{
    const int id = selectedPresetId();
    const bool readonlyLocked = id != -1
            && m_layout->presetReadonlyEnforced()
            && m_layout->isPresetReadonly(id);
    m_updateButton->setEnabled(id != -1 && !readonlyLocked);
    if (m_revertButton != nullptr)
        m_revertButton->setEnabled(m_dirty);
}

void PresetsDialog::updateHelpText()
{
    if (m_showUndoHint) {
        m_helpStack->setCurrentWidget(m_helpUndoWidget);
        return;
    }
    if (selectedPresetId() != -1) {
        m_helpStack->setCurrentWidget(m_helpKeyWidget);
        return;
    }
    setHelpMessage(tr("Double-click a preset to apply"));
}

void PresetsDialog::setHelpMessage(const QString &message)
{
    m_helpPlainLabel->setText(message);
    m_helpStack->setCurrentWidget(m_helpPlainLabel);
}

void PresetsDialog::editCell(int row, int column)
{
    if (row < 0 || row >= m_table->rowCount())
        return;
    if (column < 0 || column == IndexColumn || column > DescriptionColumn)
        return;
    QTableWidgetItem *item = m_table->item(row, column);
    if (item == nullptr || !(item->flags() & Qt::ItemIsEditable))
        return;
    m_table->setFocus(Qt::OtherFocusReason);
    m_table->setCurrentCell(row, column);
    m_table->editItem(item);
}

void PresetsDialog::addPreset()
{
    QStringList names;
    for (const WidgetPreset &preset : m_layout->getPresets())
        names << preset.getName();

    PresetNameDialog dialog(this);
    dialog.setExistingNames(names);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const int id = m_layout->addPreset(dialog.presetName(),
                                       dialog.description());
    if (id < 0)
        return;
    if (dialog.startup())
        m_layout->setStartupPreset(id);
    m_showUndoHint = false;
    rebuildTable();
    selectPresetId(id);
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::updateSelectedPreset()
{
    const int id = selectedPresetId();
    if (id == -1)
        return;
    m_showUndoHint = false;
    if (m_layout->updatePreset(id)) {
        rebuildTable();
        selectPresetId(id);
        m_table->setFocus(Qt::OtherFocusReason);
        updateHelpText();
    }
}

void PresetsDialog::recallPreset(int id)
{
    if (!m_layout->presetExists(id))
        return;
    m_editTimer->stop();
    m_pendingEditRow = -1;
    m_pendingEditColumn = -1;
    m_showUndoHint = false;
    selectPresetId(id);
    m_layout->loadPreset(id);
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::deleteSelectedPreset()
{
    const int id = selectedPresetId();
    if (id == -1)
        return;
    if (m_layout->presetReadonlyEnforced()
            && m_layout->isPresetReadonly(id)) {
        setHelpMessage(tr("Read-only presets cannot be deleted in Widget-Only mode."));
        return;
    }

    const QVector<WidgetPreset> presets = m_layout->getPresets();
    int position = -1;
    WidgetPreset preset;
    for (int i = 0; i < presets.size(); ++i) {
        if (presets[i].getId() == id) {
            position = i;
            preset = presets[i];
            break;
        }
    }
    if (position < 0)
        return;

    const bool wasStartup = m_layout->startupPresetId() == id;
    const int removedPosition = m_layout->removePreset(id);
    if (removedPosition < 0)
        return;

    DeletedPreset deleted;
    deleted.preset = preset;
    deleted.position = removedPosition;
    deleted.wasStartup = wasStartup;
    m_deleted.append(deleted);

    rebuildTable();
    m_showUndoHint = true;
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::undoDelete()
{
    if (m_deleted.isEmpty())
        return;

    const DeletedPreset deleted = m_deleted.takeLast();
    const int id = m_layout->restorePreset(deleted.position, deleted.preset);
    if (id < 0)
        return;
    if (deleted.wasStartup)
        m_layout->setStartupPreset(id);

    m_showUndoHint = false;
    rebuildTable();
    selectPresetId(id);
    m_table->setFocus(Qt::OtherFocusReason);
    updateHelpText();
}

void PresetsDialog::revertPresets()
{
    if (!m_dirty)
        return;

    m_restoringSnapshot = true;
    m_layout->restorePresetsSnapshot(m_snapshot, m_snapshotStartupId);
    m_restoringSnapshot = false;

    m_dirty = false;
    m_deleted.clear();
    m_showUndoHint = false;
    rebuildTable();
    updateButtons();
    m_table->setFocus(Qt::OtherFocusReason);
}

void PresetsDialog::itemEdited(QTableWidgetItem *item)
{
    if (m_rebuilding || item == nullptr)
        return;

    const int id = item->data(Qt::UserRole).toInt();
    if (id < 0)
        return;

    if (item->column() == NameColumn) {
        const QString oldName = item->data(Qt::UserRole + 2).toString();
        const QString newName = item->text().trimmed();
        if (newName == oldName) {
            if (item->text() != oldName) {
                QSignalBlocker blocker(m_table);
                item->setText(oldName);
            }
            return;
        }

        m_ignorePresetsChanged = true;
        const bool accepted = m_layout->setPresetName(id, newName);
        m_ignorePresetsChanged = false;

        {
            QSignalBlocker blocker(m_table);
            item->setText(accepted ? newName : oldName);
        }
        if (accepted) {
            // Refresh once the editor has closed so the filter stays in sync.
            QTimer::singleShot(0, this, &PresetsDialog::rebuildTable);
        } else {
            setHelpMessage(newName.isEmpty()
                           ? tr("A name is required.")
                           : tr("A preset named \"%1\" already exists.")
                             .arg(newName));
        }
    } else if (item->column() == ShortcutColumn) {
        const QString oldShortcut = m_layout->getPresetShortcut(id);
        const QString raw = item->text().trimmed();
        const QString newShortcut = raw.isEmpty()
                ? QString() : QuteWidget::normalizeWidgetShortcut(raw);
        if (!raw.isEmpty() && newShortcut.isEmpty()) {
            QSignalBlocker blocker(m_table);
            item->setText(oldShortcut);
            setHelpMessage(tr("Shortcut must be a letter, number, function key "
                              "or Shift+letter."));
            return;
        }
        if (newShortcut == oldShortcut) {
            if (item->text() != oldShortcut) {
                QSignalBlocker blocker(m_table);
                item->setText(oldShortcut);
            }
            return;
        }
        m_ignorePresetsChanged = true;
        const bool accepted = m_layout->setPresetShortcut(id, newShortcut);
        m_ignorePresetsChanged = false;
        {
            QSignalBlocker blocker(m_table);
            item->setText(accepted ? newShortcut : oldShortcut);
        }
        if (!accepted)
            setHelpMessage(tr("This preset cannot be edited."));
    } else if (item->column() == DescriptionColumn) {
        const QString oldDescription = m_layout->getPresetDescription(id);
        const QString newDescription = item->text().trimmed();
        if (newDescription == oldDescription) {
            if (item->text() != newDescription) {
                QSignalBlocker blocker(m_table);
                item->setText(newDescription);
            }
            return;
        }

        m_ignorePresetsChanged = true;
        m_layout->setPresetDescription(id, newDescription);
        m_ignorePresetsChanged = false;

        QSignalBlocker blocker(m_table);
        item->setText(newDescription);
    }
}
