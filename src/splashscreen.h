#pragma once

#include <QRect>
#include <QWidget>

class QTimer;

// Startup splash (TSplash from TSPLASH.dfm: 300x200, bsNone, fsStayOnTop,
// poMainFormCenter, ImageSplash 300x200, closed by TimerSplash after 1200 ms).
class SplashScreen : public QWidget
{
    Q_OBJECT
public:
    explicit SplashScreen(QWidget *parent = nullptr);
    ~SplashScreen() override;

    static SplashScreen *active();
    static void showSplash(const QRect &centerRect = QRect(), int msec = 1200);
    static void closeActive();

    void placeCenteredIn(const QRect &centerRect);
    void runFor(int msec);

protected:
    void paintEvent(class QPaintEvent *event) override;
    void mousePressEvent(class QMouseEvent *event) override;

private:
    QTimer *m_timer = nullptr;
};
