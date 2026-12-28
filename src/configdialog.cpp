#include "configdialog.h"
#include "i18n.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStyle>
#include <QVBoxLayout>
#include <windows.h>
#include <shlobj.h>

namespace {
QString exePath()
{
    return QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
}
} // namespace

ConfigDialog::ConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(T("Configuration"));
    resize(370, 200);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 8, 10, 8);
    root->setSpacing(4);

    root->addWidget(new QLabel(T("Shell Extensions:"), this));
    auto *btnReg = new QPushButton(T("&Register .SPR files with GoldSrcSpr"), this);
    btnReg->setToolTip(T("Register .spr extension"));
    auto *btnUnreg = new QPushButton(T("&Unregister .SPR files from System"), this);
    btnUnreg->setToolTip(T("Unregister .spr extension"));
    root->addWidget(btnReg);
    root->addWidget(btnUnreg);
    root->addSpacing(6);
    root->addWidget(new QLabel(T("Options:"), this));
    auto *btnClear = new QPushButton(T("&Clear recent files list"), this);
    btnClear->setToolTip(T("Clears recently opened items list"));
    root->addWidget(btnClear);
    root->addStretch(1);

    auto *row = new QHBoxLayout();
    auto *btnOk = new QPushButton(T("&Ok"), this);
    auto *btnCancel = new QPushButton(T("&Cancel"), this);
    row->addWidget(btnOk);
    row->addWidget(btnCancel);
    row->addStretch(1);
    root->addLayout(row);

    connect(btnReg, &QPushButton::clicked, this, &ConfigDialog::onRegister);
    connect(btnUnreg, &QPushButton::clicked, this, &ConfigDialog::onUnregister);
    connect(btnClear, &QPushButton::clicked, this, &ConfigDialog::onClearRecent);
    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void ConfigDialog::registerSprAssociation()
{
    const QString exe = exePath();
    const QString progId = QStringLiteral("GoldSrcSpr.spr");

    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\.spr"), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), progId);
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\.spr\\_auto_file"), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), QStringLiteral("Half-Life sprite file."));
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\.spr\\_auto_file\\DefaultIcon"), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), T("\"%1\",0").arg(exe));
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\.spr\\_auto_file\\shell\\open\\command"), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), T("\"%1\" \"%2\"").arg(exe, QStringLiteral("%1")));
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\%1").arg(progId), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), QStringLiteral("Half-Life sprite file."));
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\%1\\DefaultIcon").arg(progId), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), T("\"%1\",0").arg(exe));
        s.sync();
    }
    {
        QSettings s(QStringLiteral("HKEY_CLASSES_ROOT\\%1\\shell\\open\\command").arg(progId), QSettings::NativeFormat);
        s.setValue(QStringLiteral("."), T("\"%1\" \"%2\"").arg(exe, QStringLiteral("%1")));
        s.sync();
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    MessageBeep(MB_OK);
}

void ConfigDialog::unregisterSprAssociation()
{
    {
        QSettings root(QStringLiteral("HKEY_CLASSES_ROOT"), QSettings::NativeFormat);
        root.remove(QStringLiteral(".spr"));
        root.remove(QStringLiteral("GoldSrcSpr.spr"));
        root.sync();
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    MessageBeep(MB_OK);
}

void ConfigDialog::onRegister()
{
    registerSprAssociation();
    QMessageBox::information(this, T("Shell Extensions"),
                             T(".spr files are now associated with GoldSrcSpr."));
}

void ConfigDialog::onUnregister()
{
    unregisterSprAssociation();
    QMessageBox::information(this, T("Shell Extensions"),
                             T(".spr association has been removed."));
}

void ConfigDialog::onClearRecent()
{
    emit clearRecentRequested();
    MessageBeep(MB_OK);
}
