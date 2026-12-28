#pragma once

#include <QColor>
#include <QImage>
#include <QWidget>
#include <functional>

// Simple paint widget which renders an image from a provider callback.
// "fit" scales the image to fit the widget keeping aspect ratio; otherwise it is
// drawn at actual size, centred.
class ImageCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit ImageCanvas(QWidget *parent = nullptr);

    void setImageProvider(std::function<QImage()> fn);
    void setFit(bool fit);
    void setBackground(const QColor &c);
    bool isFit() const { return m_fit; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::function<QImage()> m_provider;
    bool m_fit = true;
    QColor m_bg = QColor(0xc0, 0xc0, 0xc0);
};
