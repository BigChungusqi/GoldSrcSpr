#include "previewdialog.h"
#include "i18n.h"
#include "previewcanvas.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

PreviewDialog::PreviewDialog(QWidget *parent, const QVector<QImage> &frames, int startIndex)
    : QDialog(parent)
{
    setWindowTitle(T("Sprite Preview"));
    setModal(false);
    resize(564, 417);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_canvas = new ImageCanvas(this);
    m_canvas->setBackground(Qt::black);
    m_canvas->setFit(true);
    m_canvas->setImageProvider([this]() -> QImage {
        if (m_index >= 0 && m_index < m_frames.size())
            return m_frames.at(m_index);
        return QImage();
    });
    m_canvas->setMinimumHeight(360);
    root->addWidget(m_canvas);

    auto *panel = new QWidget(this);
    panel->setFixedHeight(30);
    auto *hl = new QHBoxLayout(panel);
    hl->setContentsMargins(4, 2, 4, 2);
    hl->setSpacing(4);

    m_btnPlay = new QToolButton(panel);
    m_btnPlay->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    m_btnPlay->setToolTip(T("Play sequence"));
    m_btnPlay->setFixedSize(23, 22);
    m_btnPause = new QToolButton(panel);
    m_btnPause->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
    m_btnPause->setToolTip(T("Pause sequence"));
    m_btnPause->setFixedSize(23, 22);

    m_label = new QLabel(panel);
    hl->addWidget(m_btnPlay);
    hl->addWidget(m_btnPause);
    hl->addSpacing(4);
    hl->addWidget(m_label, 1);
    root->addWidget(panel);

    connect(m_btnPlay, &QToolButton::clicked, this, &PreviewDialog::onPlay);
    connect(m_btnPause, &QToolButton::clicked, this, &PreviewDialog::onPause);
    connect(&m_timer, &QTimer::timeout, this, &PreviewDialog::onTimer);
    m_timer.setInterval(100);

    setFrames(frames, startIndex);
    m_timer.start();
}

PreviewDialog::~PreviewDialog()
{
    m_timer.stop();
}

void PreviewDialog::setFrames(const QVector<QImage> &frames, int startIndex)
{
    m_frames = frames;
    m_index = qBound(0, startIndex, qMax(0, frames.size() - 1));
    updateLabel();
    m_canvas->update();
}

void PreviewDialog::onTimer()
{
    if (!m_playing || m_frames.isEmpty())
        return;
    m_index = (m_index + 1) % m_frames.size();
    updateLabel();
    m_canvas->update();
}

void PreviewDialog::onPlay()
{
    if (m_frames.isEmpty())
        return;
    m_playing = true;
    if (!m_timer.isActive())
        m_timer.start();
    updateLabel();
}

void PreviewDialog::onPause()
{
    m_playing = false;
    m_timer.stop();
    updateLabel();
}

void PreviewDialog::updateLabel()
{
    if (m_frames.isEmpty()) {
        m_label->setText(T("No frames"));
        return;
    }
    m_label->setText(T("%1 frame %2 of %3")
                         .arg(m_playing ? T("Playing") : T("Paused"))
                         .arg(m_index + 1)
                         .arg(m_frames.size()));
}
