#pragma once

#include <QDialog>
#include <QVector>

struct SprFile;
class QLineEdit;

// "Export multiple BMP's..." dialog (TBmpForm): target directory + name template
// containing a printf-style %d placeholder.
class ExportBmpDialog : public QDialog
{
    Q_OBJECT
public:
    ExportBmpDialog(QWidget *parent, const SprFile &spr, const QVector<int> &frames);

private slots:
    void onBrowseDir();
    void onBrowsePattern();
    void onExport();
    void onCancel();

private:
    const SprFile &m_spr;
    QVector<int> m_frames;
    QLineEdit *m_editPath = nullptr;
    QLineEdit *m_editFname = nullptr;
};
