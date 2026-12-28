#pragma once

#include <QDialog>
#include <QString>

class QGroupBox;
class QLineEdit;
class QProgressBar;
class QPushButton;

// Global progress dialog (TProgressForm from TPROGRESSFORM.dfm):
// 379x120 bsDialog, GroupBox "&Progress" with edInfo + ProgressBar,
// and a flat "&Cancel" SpeedButton; driven by ProgressForm_Start /
// ProgressForm_SetText / ProgressForm_Finish.
class ProgressForm : public QDialog
{
    Q_OBJECT
public:
    static ProgressForm *instance();
    static void resetInstance();

    void start(int maximum, const QString &text);
    void setText(const QString &text);
    void finish();
    void cancel();

    bool isCanceled() const { return m_canceled; }
    int progress() const;
    int maximum() const;
    QString infoText() const;

signals:
    void canceled();
    void advanced(int value);

protected:
    void closeEvent(class QCloseEvent *event) override;

private:
    explicit ProgressForm(QWidget *parent = nullptr);
    void retranslateUi();
    void onCancel();

    QGroupBox *m_group = nullptr;
    QLineEdit *m_info = nullptr;
    QProgressBar *m_bar = nullptr;
    QPushButton *m_cancel = nullptr;
    bool m_canceled = false;
};
