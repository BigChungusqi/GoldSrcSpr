#include "palettedialog.h"
#include "i18n.h"
#include "sprformat.h"
#include "exporters.h"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QPixmap swatchPixmap(const QColor &c, int w = 112, int h = 14)
{
    QPixmap pm(w, h);
    pm.fill(c);
    QPainter p(&pm);
    p.setPen(QColor(0x80, 0x80, 0x80));
    p.drawRect(0, 0, w - 1, h - 1);
    return pm;
}
} // namespace

PaletteDialog::PaletteDialog(QWidget *parent, const SprFile &spr)
    : QDialog(parent)
    , m_spr(spr)
{
    setWindowTitle(T("Palette viewer"));
    resize(390, 250);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    auto *body = new QHBoxLayout();

    m_list = new QListWidget(this);
    m_list->setFixedWidth(225);
    for (int i = 0; i < 256; ++i) {
        const QColor c = m_spr.paletteColor(i);
        auto *item = new QListWidgetItem(QIcon(swatchPixmap(c)), QStringLiteral("%1  #%2%3%4")
                                                    .arg(i, 3, 10, QLatin1Char('0'))
                                                    .arg(c.red(), 2, 16, QLatin1Char('0'))
                                                    .arg(c.green(), 2, 16, QLatin1Char('0'))
                                                    .arg(c.blue(), 2, 16, QLatin1Char('0')));
        item->setSizeHint(QSize(200, 20));
        m_list->addItem(item);
    }
    body->addWidget(m_list);

    auto *right = new QVBoxLayout();
    auto *btnPal = new QPushButton(T("&Export to *.pal"), this);
    auto *btnJasc = new QPushButton(T("E&xport to JASC"), this);
    m_swatch = new QLabel(this);
    m_swatch->setFixedSize(121, 28);
    m_swatch->setAutoFillBackground(true);
    auto *lblHex = new QLabel(T("Hex:"), this);
    m_edHex = new QLineEdit(this);
    m_edHex->setReadOnly(true);
    auto *lblRgb = new QLabel(T("RGB:"), this);
    m_edRgb = new QLineEdit(this);
    m_edRgb->setReadOnly(true);
    right->addWidget(btnPal);
    right->addWidget(btnJasc);
    right->addWidget(m_swatch);
    right->addWidget(lblHex);
    right->addWidget(m_edHex);
    right->addWidget(lblRgb);
    right->addWidget(m_edRgb);
    right->addStretch(1);
    body->addLayout(right);
    root->addLayout(body);

    connect(m_list, &QListWidget::currentRowChanged, this, &PaletteDialog::onCurrentRowChanged);
    connect(btnPal, &QPushButton::clicked, this, &PaletteDialog::onExportRaw);
    connect(btnJasc, &QPushButton::clicked, this, &PaletteDialog::onExportJasc);

    m_list->setCurrentRow(0);
}

void PaletteDialog::onCurrentRowChanged(int row)
{
    if (row < 0 || row >= 256)
        return;
    const QColor c = m_spr.paletteColor(row);
    QPalette pal = m_swatch->palette();
    pal.setColor(QPalette::Window, c);
    m_swatch->setPalette(pal);
    m_edHex->setText(QStringLiteral("%1%2%3")
                         .arg(c.red(), 2, 16, QLatin1Char('0'))
                         .arg(c.green(), 2, 16, QLatin1Char('0'))
                         .arg(c.blue(), 2, 16, QLatin1Char('0'))
                         .toUpper());
    m_edRgb->setText(QStringLiteral("%1 %2 %3").arg(c.red()).arg(c.green()).arg(c.blue()));
}

void PaletteDialog::onExportRaw()
{
    const QString path = QFileDialog::getSaveFileName(this, T("Export palette"),
                                                      QString(), QStringLiteral("Palette files (*.pal)|*.pal"));
    if (path.isEmpty())
        return;
    QString err;
    if (!exportPaletteRaw(path, m_spr, &err))
        QMessageBox::critical(this, T("Error!"), err);
}

void PaletteDialog::onExportJasc()
{
    const QString path = QFileDialog::getSaveFileName(this, T("Export JASC palette"),
                                                      QString(), QStringLiteral("JASC palette (*.pal)|*.pal"));
    if (path.isEmpty())
        return;
    QString err;
    if (!exportPaletteJasc(path, m_spr, &err))
        QMessageBox::critical(this, T("Error!"), err);
}
