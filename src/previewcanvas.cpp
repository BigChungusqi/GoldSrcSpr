#include "previewcanvas.h"

#include <QPainter>

ImageCanvas::ImageCanvas(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setMinimumSize(16, 16);
}

void ImageCanvas::setImageProvider(std::function<QImage()> fn)
{
    m_provider = std::move(fn);
    update();
}

void ImageCanvas::setFit(bool fit)
{
    m_fit = fit;
    update();
}

void ImageCanvas::setBackground(const QColor &c)
{
    m_bg = c;
    update();
}

void ImageCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), m_bg);
    QImage img = m_provider ? m_provider() : QImage();
    if (img.isNull())
        return;

    if (m_fit) {
        const QSize target = img.size().scaled(size(), Qt::KeepAspectRatio);
        const QRect dst((width() - target.width()) / 2, (height() - target.height()) / 2,
                        target.width(), target.height());
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.drawImage(dst, img);
    } else {
        const QRect dst((width() - img.width()) / 2, (height() - img.height()) / 2,
                        img.width(), img.height());
        p.drawImage(dst, img);
    }
}
