#include "aboutdialog.h"
#include "i18n.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(T("About GoldSrcSpr"));
    resize(460, 300);
    setMinimumWidth(440);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 14);
    root->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("GoldSrcSpr"), this);
    QFont tf = title->font();
    tf.setPointSize(tf.pointSize() + 9);
    tf.setBold(true);
    title->setFont(tf);
    root->addWidget(title);

    auto *version = new QLabel(QStringLiteral("Version 1.0"), this);
    QFont vf = version->font();
    vf.setBold(true);
    version->setFont(vf);
    root->addWidget(version);

    auto *subtitle = new QLabel(T("Reverse-engineered reimplementation of SprExplorer.exe"), this);
    QFont sf = subtitle->font();
    sf.setPointSize(sf.pointSize() + 1);
    sf.setBold(true);
    subtitle->setFont(sf);
    root->addWidget(subtitle);

    root->addSpacing(8);

    auto *desc = new QLabel(T("This program was rebuilt from scratch by reverse engineering the original SprExplorer.exe and reimplementing its Half-Life sprite, PAK, QC and export features with Qt 6, MinGW and CMake."),
                            this);
    desc->setWordWrap(true);
    root->addWidget(desc);

    root->addSpacing(8);

    auto *authors = new QLabel(T("Authors: BigChungusqi, deepseek"), this);
    QFont af = authors->font();
    af.setBold(true);
    authors->setFont(af);
    root->addWidget(authors);

    root->addWidget(new QLabel(T("Technologies: Qt 6 Widgets, MinGW-w64, CMake"), this));
    root->addWidget(new QLabel(T("Multi-language UI with built-in language maker"), this));

    root->addStretch(1);

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch(1);
    auto *btn = new QPushButton(T("&OK"), this);
    btn->setAutoDefault(true);
    btnRow->addWidget(btn);
    root->addLayout(btnRow);
    connect(btn, &QPushButton::clicked, this, &QDialog::accept);
}
