#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>

class QListWidget;
class QStackedWidget;
class QPushButton;
class QRadioButton;
class QComboBox;
class QSpinBox;
class QPlainTextEdit;
class QLabel;
class QProgressBar;

// "Create new sprite" wizard (TCompileForm):
// Welcome / Prepare / Kind / Status / Compile / Finished.
class CompileWizard : public QDialog
{
    Q_OBJECT
public:
    explicit CompileWizard(QWidget *parent = nullptr);

    // Loads bitmaps and properties from an existing .qc file and jumps to the
    // "Add Bitmaps" page (equivalent to choosing "Use existing .qc file").
    bool preloadQc(const QString &path, QString *err = nullptr);

private slots:
    void onNext();
    void onBack();
    void onAdd();
    void onRemove();
    void onUp();
    void onDown();
    void onSort();
    void onPreview();

private:
    void setStep(int step);
    void updateStatusPage();
    void runCompile(const QStringList &paths);
    bool parseQcFile(const QString &path, QString *err);

    QStackedWidget *m_stack = nullptr;
    QPushButton *m_btnBack = nullptr;
    QPushButton *m_btnNext = nullptr;
    QPushButton *m_btnCancel = nullptr;

    QRadioButton *m_riNew = nullptr;
    QRadioButton *m_riQc = nullptr;

    QListWidget *m_bitmaps = nullptr;

    QRadioButton *m_fmt[4] = {nullptr, nullptr, nullptr, nullptr};
    QComboBox *m_type = nullptr;
    QSpinBox *m_activeFrame = nullptr;

    QPlainTextEdit *m_statusText = nullptr;
    QProgressBar *m_progress = nullptr;
    QLabel *m_finishedLabel = nullptr;

    int m_step = 0;
    bool m_fromQc = false;
    QString m_qcPath;
    QString m_outputPath;
    float m_beamLength = 0.0f;
    int m_syncType = 0;
};
