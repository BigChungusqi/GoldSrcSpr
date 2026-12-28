#include "splashscreen.h"
#include "i18n.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QScreen>
#include <QTimer>

namespace {
SplashScreen *s_active = nullptr;
} // namespace

SplashScreen::SplashScreen(QWidget *parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
{
    setFixedSize(300, 200);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setWindowTitle(QStringLiteral("GoldSrcSpr"));
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &SplashScreen::closeActive);
    connect(&I18n::instance(), &I18n::languageChanged, this,
            [this]() { update(); });
}

SplashScreen::~SplashScreen()
{
    if (s_active == this)
        s_active = nullptr;
}

SplashScreen *SplashScreen::active()
{
    return s_active;
}

void SplashScreen::showSplash(const QRect &centerRect, int msec)
{
    closeActive();
    auto *s = new SplashScreen();
    s_active = s;
    s->placeCenteredIn(centerRect);
    s->show();
    s->raise();
    s->runFor(msec);
}

void SplashScreen::closeActive()
{
    SplashScreen *s = s_active;
    s_active = nullptr;
    if (s) {
        s->m_timer->stop();
        s->close();
        s->deleteLater();
    }
}

void SplashScreen::placeCenteredIn(const QRect &centerRect)
{
    const QRect target = centerRect.isValid() ? centerRect : QGuiApplication::primaryScreen()->availableGeometry();
    move(target.center() - rect().center());
}

void SplashScreen::runFor(int msec)
{
    if (msec > 0)
        m_timer->start(msec);
}

void SplashScreen::mousePressEvent(QMouseEvent *)
{
    closeActive();
}

void SplashScreen::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Deep-blue radial/linear backdrop inspired by the original splash layout,
    // with brand-new GoldSrcSpr 1.0 artwork (no original logos or links).
    QLinearGradient bg(0, 0, 300, 200);
    bg.setColorAt(0.0, QColor(0x0A, 0x18, 0x3C));
    bg.setColorAt(0.5, QColor(0x10, 0x2C, 0x62));
    bg.setColorAt(1.0, QColor(0x06, 0x12, 0x2C));
    p.fillRect(rect(), bg);

    QRadialGradient glow(160, 72, 150);
    glow.setColorAt(0.0, QColor(0x35, 0x7A, 0xD8, 110));
    glow.setColorAt(1.0, QColor(0x35, 0x7A, 0xD8, 0));
    p.fillRect(rect(), glow);

    // Faint technical grid.
    p.setPen(QColor(0x6F, 0xA8, 0xFF, 26));
    for (int x = 0; x <= 300; x += 20)
        p.drawLine(x, 0, x, 200);
    for (int y = 0; y <= 200; y += 20)
        p.drawLine(0, y, 300, y);

    // Inner border.
    p.setPen(QColor(0x7A, 0xB8, 0xFF, 120));
    p.drawRect(4, 4, 291, 191);
    p.setPen(QColor(0x35, 0x7A, 0xD8, 80));
    p.drawRect(7, 7, 285, 185);

    // Title with soft blue glow.
    QFont titleFont = QApplication::font();
    titleFont.setFamily(QStringLiteral("Arial Black"));
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    p.setFont(titleFont);
    for (int i = 4; i >= 1; --i) {
        p.setPen(QColor(0x22, 0x7B, 0xFF, 34));
        p.drawText(QRect(12, 24 - i, 276, 44), Qt::AlignCenter, QStringLiteral("GoldSrcSpr"));
    }
    p.setPen(QColor(0x9A, 0xD2, 0xFF));
    p.drawText(QRect(12, 24, 276, 44), Qt::AlignCenter, QStringLiteral("GoldSrcSpr"));

    QFont verFont = QApplication::font();
    verFont.setPointSize(10);
    verFont.setBold(true);
    p.setFont(verFont);
    p.setPen(QColor(0xD8, 0xEC, 0xFF));
    p.drawText(QRect(12, 69, 276, 20), Qt::AlignCenter, QStringLiteral("Version 1.0"));

    p.setPen(QColor(0x6F, 0xB6, 0xFF));
    p.drawLine(36, 96, 264, 96);

    QFont subFont = QApplication::font();
    subFont.setPointSize(8);
    p.setFont(subFont);
    p.setPen(QColor(0xC6, 0xDF, 0xFF));
    p.drawText(QRect(16, 104, 268, 34), Qt::AlignCenter | Qt::TextWordWrap,
               T("Reverse-engineered reimplementation of SprExplorer.exe"));

    QFont authorFont = QApplication::font();
    authorFont.setPointSize(8);
    authorFont.setBold(true);
    p.setFont(authorFont);
    p.setPen(QColor(0x8F, 0xC8, 0xFF));
    p.drawText(QRect(16, 146, 268, 18), Qt::AlignCenter,
               T("Authors: BigChungusqi, deepseek"));

    QFont smallFont = QApplication::font();
    smallFont.setPointSize(7);
    p.setFont(smallFont);
    p.setPen(QColor(0x7E, 0xA6, 0xD8));
    p.drawText(QRect(16, 168, 268, 16), Qt::AlignCenter,
               T("Technologies: Qt 6 Widgets, MinGW-w64, CMake"));
}
