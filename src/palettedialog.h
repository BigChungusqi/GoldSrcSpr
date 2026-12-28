#pragma once

#include <QDialog>
#include "sprformat.h"

// "Palette viewer" dialog: 256 palette entries, hex/RGB readout and
// RAW (.pal) / JASC-PAL export.
class PaletteDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PaletteDialog(QWidget *parent, const SprFile &spr);

private slots:
    void onCurrentRowChanged(int row);
    void onExportRaw();
    void onExportJasc();

private:
    SprFile m_spr;
    class QListWidget *m_list = nullptr;
    class QLineEdit *m_edHex = nullptr;
    class QLineEdit *m_edRgb = nullptr;
    class QLabel *m_swatch = nullptr;
};
