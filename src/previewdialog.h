#pragma once

#include <QDialog>
#include <QImage>
#include <QTimer>
#include <QVector>

class QLabel;
class QToolButton;
class ImageCanvas;

// Full sprite preview window ("Sprite Preview") with Play / Pause controls.
class PreviewDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PreviewDialog(QWidget *parent, const QVector<QImage> &frames, int startIndex = 0);
    ~PreviewDialog() override;

    void setFrames(const QVector<QImage> &frames, int startIndex = 0);

private slots:
    void onTimer();
    void onPlay();
    void onPause();

private:
    void updateLabel();

    ImageCanvas *m_canvas = nullptr;
    QTimer m_timer;
    QVector<QImage> m_frames;
    int m_index = 0;
    bool m_playing = true;
    QLabel *m_label = nullptr;
    QToolButton *m_btnPlay = nullptr;
    QToolButton *m_btnPause = nullptr;
};
