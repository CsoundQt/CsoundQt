
#include "renderdialog.h"
#include "ui_renderdialog.h"

#include "configlists.h"

#include <QComboBox>
#include <QDir>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QFileInfo>
#include <QIntValidator>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QFontMetrics>
#include <QSignalBlocker>
#include <QToolTip>

using namespace Qt::StringLiterals;

namespace {

// Sample rates offered in the dialog. 0 means "leave it to the orchestra".
const int renderSampleRates[] = {0, 44100, 48000, 88200, 96000};

// The render dialog lists the sample formats from the smallest to the largest,
// independently of the order of the settings lists.
const QStringList formatOrder = {u"short"_s, u"24bit"_s, u"long"_s,
                                 u"float"_s};

// A tooltip is shown on one line unless its text is rich text. Wrap long
// explanations at roughly maxWidth pixels and mark the line breaks, so they
// read as a paragraph instead of a very wide strip.
QString wrappedToolTip(const QString &text, int maxWidth = 400)
{
    const QFontMetrics metrics(QToolTip::font());
    QStringList lines;
    QString line;
    for (const QString &word : text.split(' '_L1, Qt::SkipEmptyParts)) {
        const QString candidate = line.isEmpty()
                ? word : line + ' '_L1 + word;
        if (!line.isEmpty()
                && metrics.horizontalAdvance(candidate) > maxWidth) {
            lines.append(line);
            line = word;
        }
        else {
            line = candidate;
        }
    }
    if (!line.isEmpty())
        lines.append(line);
    // Plain text with explicit newlines: a tooltip only word-wraps rich text,
    // so this keeps the lines exactly as measured (max width, no re-wrapping).
    return lines.join('\n'_L1);
}

} // namespace

RenderDialog::RenderDialog(ConfigLists *configLists, QWidget *parent)
    : QDialog(parent), ui(new Ui::RenderDialog), m_configLists(configLists)
{
    ui->setupUi(this);
    populateFileTypes();

    ui->sampleRateComboBox->clear();
    for (const int rate : renderSampleRates) {
        ui->sampleRateComboBox->addItem(
                    rate == 0 ? tr("Orchestra") : QString::number(rate), rate);
    }

    ui->ksmpsLineEdit->setValidator(new QIntValidator(1, 1000000, this));

    const QString scoreDurationTip = wrappedToolTip(
                tr("Duration of the score, in seconds. \"Undefined\" "
                   "when there is no score or when a note is held "
                   "(negative p3) without an end marker"));
    ui->scoreDurationTitle->setToolTip(scoreDurationTip);
    ui->scoreDurationValue->setToolTip(scoreDurationTip);
    ui->durationLineEdit->setToolTip(wrappedToolTip(
                tr("Optional end time in seconds. When set, the render job "
                   "stops at the given time.")));
    // Seconds are written with a dot, as in Csound scores, whatever the
    // system locale uses.
    auto *durationValidator = new QDoubleValidator(0.0, 1.0e9, 6, this);
    durationValidator->setLocale(QLocale::c());
    durationValidator->setNotation(QDoubleValidator::StandardNotation);
    ui->durationLineEdit->setValidator(durationValidator);

    m_startButton = ui->buttonBox->addButton(tr("Start"),
                                             QDialogButtonBox::AcceptRole);
    m_startButton->setDefault(true);
    m_startButton->setToolTip(tr("Render the document to the file"));
    if (QPushButton *cancelButton =
            ui->buttonBox->button(QDialogButtonBox::Cancel)) {
        cancelButton->setToolTip(tr("Close this dialog without rendering"));
    }

    connect(ui->browseButton, &QPushButton::clicked,
            this, &RenderDialog::browse);
    connect(ui->fileTypeComboBox, &QComboBox::currentIndexChanged,
            this, &RenderDialog::updateFileType);
    connect(ui->ksmpsCheckBox, &QCheckBox::toggled,
            this, &RenderDialog::updateKsmpsEnabled);
    connect(ui->disableSoundCheckBox, &QCheckBox::toggled,
            this, &RenderDialog::updateFileNameEnabled);
    connect(ui->fileNameLineEdit, &QLineEdit::textChanged,
            this, &RenderDialog::updateStartEnabled);
    connect(ui->ksmpsLineEdit, &QLineEdit::textChanged,
            this, &RenderDialog::updateStartEnabled);
    connect(ui->durationLineEdit, &QLineEdit::textChanged,
            this, &RenderDialog::updateStartEnabled);
    connect(ui->buttonBox, &QDialogButtonBox::accepted,
            this, &RenderDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected,
            this, &RenderDialog::reject);
}

RenderDialog::~RenderDialog()
{
    delete ui;
}

void RenderDialog::populateFileTypes()
{
    QSignalBlocker blocker(ui->fileTypeComboBox);
    ui->fileTypeComboBox->clear();
    for (const QString &name : m_configLists->renderFileTypeDisplayNames)
        ui->fileTypeComboBox->addItem(name);
}

void RenderDialog::setSettings(const Settings &settings)
{
    const QSignalBlocker blocker(ui->fileTypeComboBox);
    int fileType = settings.fileType;
    if (fileType < 0 || fileType >= ui->fileTypeComboBox->count())
        fileType = 0;
    ui->fileTypeComboBox->setCurrentIndex(fileType);
    populateSampleFormats(settings.sampleFormat.isEmpty()
                          ? u"float"_s : settings.sampleFormat);

    int rateIndex = ui->sampleRateComboBox->findData(settings.sampleRate);
    ui->sampleRateComboBox->setCurrentIndex(rateIndex < 0 ? 0 : rateIndex);
    ui->ksmpsCheckBox->setChecked(settings.ksmpsActive);
    ui->ksmpsLineEdit->setText(
                QString::number(settings.ksmps > 0 ? settings.ksmps : 64));
    ui->disableDisplaysCheckBox->setChecked(settings.disableDisplays);
    ui->ignoreCsOptionsCheckBox->setChecked(settings.ignoreCsOptions);
    ui->disableSoundCheckBox->setChecked(settings.noSound);
    // The duration is a per-render choice, not a remembered setting.
    ui->durationLineEdit->clear();
    updateKsmpsEnabled();
    updateFileNameEnabled();
}

void RenderDialog::setScoreDuration(bool defined, double seconds)
{
    ui->scoreDurationValue->setText(
                defined ? tr("%1 s").arg(seconds, 0, 'f', 2)
                        : tr("Undefined"));
}

double RenderDialog::duration() const
{
    bool ok = false;
    const double seconds = ui->durationLineEdit->text().trimmed().toDouble(&ok);
    return ok && seconds > 0.0 ? seconds : 0.0;
}

RenderDialog::Settings RenderDialog::settings() const
{
    Settings settings;
    settings.fileType = ui->fileTypeComboBox->currentIndex();
    settings.sampleFormat = ui->formatComboBox->currentData().toString();
    settings.sampleRate = ui->sampleRateComboBox->currentData().toInt();
    settings.ksmpsActive = ui->ksmpsCheckBox->isChecked();
    bool ok = false;
    const int ksmps = ui->ksmpsLineEdit->text().toInt(&ok);
    settings.ksmps = ok && ksmps > 0 ? ksmps : 0;
    settings.disableDisplays = ui->disableDisplaysCheckBox->isChecked();
    settings.ignoreCsOptions = ui->ignoreCsOptionsCheckBox->isChecked();
    settings.noSound = ui->disableSoundCheckBox->isChecked();
    settings.duration = duration();
    return settings;
}

void RenderDialog::setFileName(const QString &fileName)
{
    ui->fileNameLineEdit->setText(QDir::toNativeSeparators(fileName));
    // Preselect the name, without the directory and extension, so that typing
    // replaces it as it did in the save dialog this replaces.
    const int slash = qMax(fileName.lastIndexOf('/'_L1),
                           fileName.lastIndexOf('\\'_L1));
    const int dot = fileName.lastIndexOf('.'_L1);
    const int start = slash + 1;
    const int length = qMax(0, (dot > start ? dot : fileName.size()) - start);
    ui->fileNameLineEdit->setSelection(start, length);
}

QString RenderDialog::fileName() const
{
    return QDir::fromNativeSeparators(ui->fileNameLineEdit->text().trimmed());
}

void RenderDialog::setDocumentNoSound(bool noSound)
{
    m_documentHasNoSound = noSound;
    if (noSound)
        ui->disableSoundCheckBox->setChecked(true);
    updateFileNameEnabled();
}

bool RenderDialog::overridingDocumentNoSound() const
{
    return m_documentHasNoSound && !ui->disableSoundCheckBox->isChecked();
}

void RenderDialog::accept()
{
    if (ui->ksmpsCheckBox->isChecked()) {
        bool ok = false;
        const int ksmps = ui->ksmpsLineEdit->text().toInt(&ok);
        if (!ok || ksmps < 1) {
            ui->ksmpsLineEdit->setFocus();
            ui->ksmpsLineEdit->selectAll();
            return;
        }
    }
    if (!ui->durationLineEdit->text().trimmed().isEmpty()
            && duration() <= 0.0) {
        ui->durationLineEdit->setFocus();
        ui->durationLineEdit->selectAll();
        return;
    }
    QDialog::accept();
}

void RenderDialog::populateSampleFormats(const QString &preferredFlag)
{
    const QString previous = preferredFlag.isEmpty()
            ? ui->formatComboBox->currentData().toString() : preferredFlag;
    const QString fileType = m_configLists->renderFileTypeNames.value(
                ui->fileTypeComboBox->currentIndex());
    const QStringList allowed =
            m_configLists->sampleFormatFlagsForFileType(fileType);

    const QSignalBlocker blocker(ui->formatComboBox);
    ui->formatComboBox->clear();
    for (const QString &flag : formatOrder) {
        if (!allowed.contains(flag))
            continue;
        const int nameIndex = m_configLists->fileFormatFlags.indexOf(flag);
        const QString name = nameIndex >= 0
                ? m_configLists->fileFormatNames.value(nameIndex)
                : flag;
        ui->formatComboBox->addItem(name, flag);
    }
    int index = ui->formatComboBox->findData(previous);
    if (index < 0)
        index = 0;
    ui->formatComboBox->setCurrentIndex(index);
}

void RenderDialog::updateFileType(int fileType)
{
    populateSampleFormats(ui->formatComboBox->currentData().toString());
    retypeFileName(fileType);
}

void RenderDialog::retypeFileName(int fileType)
{
    QString text = ui->fileNameLineEdit->text().trimmed();
    if (text.isEmpty())
        return;
    const QStringList patterns = m_configLists->renderFileTypeExtensions;
    const QString newExtension = ConfigLists::firstExtensionForPatterns(
                patterns.value(fileType));
    if (newExtension.isEmpty())
        return;
    // Keep the rest of the name; replace an extension of a render file type,
    // add one when there is none. Repeated render extensions (from changing
    // the type several times) are all dropped.
    bool stripped = true;
    while (stripped) {
        stripped = false;
        for (const QString &pattern : patterns) {
            for (const QString &extension
                 : ConfigLists::extensionsForPatterns(pattern)) {
                if (text.endsWith(extension, Qt::CaseInsensitive)) {
                    text.chop(extension.size());
                    stripped = true;
                    break;
                }
            }
            if (stripped)
                break;
        }
    }
    ui->fileNameLineEdit->setText(
                QDir::toNativeSeparators(text + newExtension));
}

void RenderDialog::browse()
{
    const int fileType = ui->fileTypeComboBox->currentIndex();
    const QString patterns = m_configLists->renderFileTypeExtensions.value(fileType);
    const QString longName = m_configLists->renderFileTypeLongNames.value(fileType);
    const QString extension = ConfigLists::firstExtensionForPatterns(patterns);

    QString start = fileName();
    if (start.isEmpty())
        start = QDir::homePath();
    QFileDialog dialog(this, tr("Render to File"), start);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    // The overwrite question is asked once, when Start is pressed, so that a
    // typed name is treated the same as one chosen here.
    dialog.setOption(QFileDialog::DontConfirmOverwrite);
    dialog.selectNameFilter(QString("%1 Files (%2)").arg(longName, patterns));
    if (!extension.isEmpty())
        dialog.setDefaultSuffix(extension.mid(1));
    if (dialog.exec() != QDialog::Accepted)
        return;
    const QString selected = dialog.selectedFiles().value(0);
    if (selected.isEmpty())
        return;
    QString path = selected;
    if (!extension.isEmpty()
            && !path.endsWith(extension, Qt::CaseInsensitive)) {
        path += extension;
    }
    ui->fileNameLineEdit->setText(QDir::toNativeSeparators(path));
}

void RenderDialog::updateKsmpsEnabled()
{
    const bool active = ui->ksmpsCheckBox->isChecked();
    ui->ksmpsLineEdit->setEnabled(active);
    updateStartEnabled();
}

void RenderDialog::updateFileNameEnabled()
{
    const bool disabled = ui->disableSoundCheckBox->isChecked();
    ui->fileNameLineEdit->setDisabled(disabled);
    ui->browseButton->setDisabled(disabled);
    updateStartEnabled();
}

void RenderDialog::updateStartEnabled()
{
    bool valid = true;
    if (ui->ksmpsCheckBox->isChecked()) {
        bool ok = false;
        const int ksmps = ui->ksmpsLineEdit->text().toInt(&ok);
        valid = ok && ksmps > 0;
    }
    // The filename is optional: leaving it empty means --nosound.
    const QString durationText = ui->durationLineEdit->text().trimmed();
    const bool durationValid = durationText.isEmpty() || duration() > 0.0;
    if (m_startButton != nullptr)
        m_startButton->setEnabled(valid && durationValid);
}
