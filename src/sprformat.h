#pragma once

#include <QByteArray>
#include <QColor>
#include <QImage>
#include <QString>
#include <QVector>

// One sprite frame in the format written/read by Sprite Explorer 2.12:
// 16-byte descriptor (originX, originY, width, height) followed by
// width*height uncompressed palette indices.
struct SprFrame
{
    qint32 originX = 0;
    qint32 originY = 0;
    qint32 width = 0;
    qint32 height = 0;
    QVector<quint8> pixels;

    int pixelCount() const { return width * height; }
};

struct SprFile
{
    quint32 ident = 0x50534449u; // "IDSP" (little endian: I D S P)
    qint32 version = 2;
    qint32 type = 0;
    qint32 texFormat = 0;
    float radius = 0.0f;
    qint32 width = 0;
    qint32 height = 0;
    qint32 numFrames = 0;
    float beamLength = 0.0f;
    qint32 syncType = 0;

    quint16 paletteCount = 256;
    QVector<quint8> palette; // 3 * paletteCount bytes (768 for 256 colors)
    QVector<SprFrame> frames;

    bool isValid() const
    {
        return ident == 0x50534449u && version == 2 && !frames.isEmpty();
    }

    QColor paletteColor(int index) const;
    QRgb paletteRgb(int index) const;

    // Renders a frame as ARGB32 according to the sprite texture format:
    //   2 = indexalpha : alpha channel = palette index
    //   3 = alphatest  : palette index 255 is fully transparent
    //   0 / 1          : opaque
    QImage frameImage(int frameIndex, bool respectTransparency = true) const;

    static bool loadFile(const QString &path, SprFile *out, QString *err = nullptr);
    static bool loadData(const QByteArray &data, SprFile *out, QString *err = nullptr);
    bool saveFile(const QString &path, QString *err = nullptr) const;
    QByteArray toBytes() const;
};

QString spriteTypeName(int type);
QString spriteTypeDescribe(int type);
QString texFormatDescribe(int fmt);
int parseSpriteTypeName(const QString &text); // returns -1 if unknown
int parseTexFormatName(const QString &text);  // returns -1 if unknown

// Formatting helpers shared by several UI parts.
QString formatFrameTemplate(const QString &pattern, int frameIndex);
