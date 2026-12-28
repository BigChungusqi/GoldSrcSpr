#include "progressform.h"
#include "i18n.h"

#include <QApplication>
#include <QCloseEvent>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
ProgressForm *s_instance = nullptr;
} // namespace

ProgressForm::ProgressForm(QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::WindowTitleHint | Qt::CustomizeWindowHint | Qt::WindowCloseButtonHint)
{
    setWindowTitle(T("Progress"));
    setFixedSize(379, 120);
    setModal(false);

    // Exact TPROGRESSFORM.dfm layout.
    m_group = new QGroupBox(this);
    m_group->setGeometry(8, 8, 361, 81);
    m_info = new QLineEdit(m_group);
    m_info->setGeometry(16, 24, 329, 21);
    m_info->setReadOnly(true);
    m_info->setFocusPolicy(Qt::NoFocus);
    QPalette roPal = m_info->palette();
    roPal.setColor(QPalette::Base, QColor(0xF0, 0xF0, 0xF0));
    m_info->setPalette(roPal);
    m_bar = new QProgressBar(m_group);
    m_bar->setGeometry(16, 49, 329, 19);
    m_bar->setRange(0, 100);
    m_bar->setValue(0);

    m_cancel = new QPushButton(this);
    m_cancel->setGeometry(144, 94, 93, 23);
    m_cancel->setFlat(true);
    m_cancel->setAutoDefault(false);
    connect(m_cancel, &QPushButton::clicked, this, &ProgressForm::onCancel);
    connect(&I18n::instance(), &I18n::languageChanged, this, &ProgressForm::retranslateUi);
    retranslateUi();
}

ProgressForm *ProgressForm::instance()
{
    if (!s_instance)
        s_instance = new ProgressForm();
    return s_instance;
}

void ProgressForm::resetInstance()
{
    if (s_instance) {
        ProgressForm *old = s_instance;
        s_instance = nullptr;
        old->close();
        old->deleteLater();
    }
}

void ProgressForm::retranslateUi()
{
    setWindowTitle(T("Progress"));
    if (m_group)
        m_group->setTitle(T("&Progress"));
    if (m_cancel)
        m_cancel->setText(T("&Cancel"));
}

void ProgressForm::onCancel()
{
    if (m_canceled)
        return;
    m_canceled = true;
    emit canceled();
}

void ProgressForm::cancel()
{
    onCancel();
}

void ProgressForm::closeEvent(QCloseEvent *event)
{
    // Closing the dialog while active means cancellation (btnCancelClick sets -1).
    if (isVisible() && !m_canceled) {
        m_canceled = true;
        emit canceled();
    }
    QDialog::closeEvent(event);
}

void ProgressForm::start(int maximum, const QString &text)
{
    m_canceled = false;
    m_bar->setRange(0, qMax(0, maximum));
    m_bar->setValue(0);
    m_info->setText(text);
    show();
    raise();
    QApplication::processEvents();
}

void ProgressForm::setText(const QString &text)
{
    m_info->setText(text);
    m_bar->setValue(qMin(m_bar->maximum(), m_bar->value() + 1));
    emit advanced(m_bar->value());
    // Application.ProcessMessages: keep the Cancel button responsive.
    QApplication::processEvents();
}

void ProgressForm::finish()
{
    m_canceled = false;
    m_bar->setRange(0, 100);
    m_bar->setValue(0);
    m_info->clear();
    hide();
    QApplication::processEvents();
}

int ProgressForm::progress() const
{
    return m_bar->value();
}

int ProgressForm::maximum() const
{
    return m_bar->maximum();
}

QString ProgressForm::infoText() const
{
    return m_info->text();
}
