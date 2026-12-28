#include "exportbmpdialog.h"
#include "i18n.h"
#include "sprformat.h"
#include "exporters.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

ExportBmpDialog::ExportBmpDialog(QWidget *parent, const SprFile &spr, const QVector<int> &frames)
    : QDialog(parent)
    , m_spr(spr)
    , m_frames(frames)
{
    setWindowTitle(T("Export multiple BMP's..."));
    resize(390, 200);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 10, 12, 10);
    root->setSpacing(8);
    root->addWidget(new QLabel(T("Export parameters:"), this));

    auto *grid = new QGridLayout();
    auto *lblPath = new QPushButton(T("Target directory"), this);
    lblPath->setFlat(true);
    m_editPath = new QLineEdit(this);
    m_editPath->setText(QDir::toNativeSeparators(QDir::currentPath()));
    auto *btnBrowse = new QPushButton(T("..."), this);
    btnBrowse->setFixedWidth(28);

    auto *lblName = new QPushButton(T("Image's name"), this);
    lblName->setFlat(true);
    m_editFname = new QLineEdit(this);
    m_editFname->setText(T("sprite_frame_%d.bmp"));
    auto *btnSave = new QPushButton(T("..."), this);
    btnSave->setFixedWidth(28);

    grid->addWidget(lblPath, 1, 0);
    grid->addWidget(m_editPath, 1, 1);
    grid->addWidget(btnBrowse, 1, 2);
    grid->addWidget(lblName, 2, 0);
    grid->addWidget(m_editFname, 2, 1);
    grid->addWidget(btnSave, 2, 2);
    root->addLayout(grid);

    auto *tip = new QLabel(T("File name template must contain %d placeholder; it is replaced by the frame index.\nFrames selected: %1").arg(m_frames.size()), this);
    tip->setWordWrap(true);
    root->addWidget(tip);
    root->addStretch(1);

    auto *row = new QHBoxLayout();
    auto *btnExport = new QPushButton(T("&Export"), this);
    auto *btnCancel = new QPushButton(T("&Cancel"), this);
    row->addWidget(btnExport);
    row->addWidget(btnCancel);
    row->addStretch(1);
    root->addLayout(row);

    connect(btnBrowse, &QPushButton::clicked, this, &ExportBmpDialog::onBrowseDir);
    connect(btnSave, &QPushButton::clicked, this, &ExportBmpDialog::onBrowsePattern);
    connect(btnExport, &QPushButton::clicked, this, &ExportBmpDialog::onExport);
    connect(btnCancel, &QPushButton::clicked, this, &ExportBmpDialog::onCancel);
}

void ExportBmpDialog::onBrowseDir()
{
    const QString dir = QFileDialog::getExistingDirectory(this, T("Target directory"), m_editPath->text());
    if (!dir.isEmpty())
        m_editPath->setText(QDir::toNativeSeparators(dir));
}

void ExportBmpDialog::onBrowsePattern()
{
    QString start = QDir(m_editPath->text()).filePath(m_editFname->text());
    const QString path = QFileDialog::getSaveFileName(this, T("Image's name"), start,
                                                      QStringLiteral("Bitmap images (*.bmp)|*.bmp"));
    if (path.isEmpty())
        return;
    const QFileInfo fi(path);
    if (!fi.absolutePath().isEmpty())
        m_editPath->setText(QDir::toNativeSeparators(fi.absolutePath()));
    m_editFname->setText(fi.fileName());
}

void ExportBmpDialog::onExport()
{
    const QString tmpl = m_editFname->text();
    const QRegularExpression re(QStringLiteral("%(0?\\d*)[di]"));
    if (!re.match(tmpl).hasMatch()) {
        QMessageBox::critical(this, T("Error!"),
                              T("You must specify \"%d\" in file name!"));
        return;
    }
    const QDir dir(m_editPath->text());
    if (m_editPath->text().trimmed().isEmpty() || !dir.exists()) {
        QMessageBox::warning(this, T("Error!"), T("Target directory does not exist!"));
        return;
    }
    int ok = 0;
    QString lastErr;
    for (int idx : m_frames) {
        const QString name = formatFrameTemplate(tmpl, idx);
        const QString path = dir.filePath(name);
        QString err;
        if (writeBmp24File(path, m_spr, idx, &err))
            ++ok;
        else
            lastErr = err;
    }
    if (!lastErr.isEmpty())
        QMessageBox::warning(this, T("Error!"), lastErr);
    else
        QMessageBox::information(this, T("Export"), T("Exported %1 file(s).").arg(ok));
    accept();
}

void ExportBmpDialog::onCancel()
{
    reject();
}
