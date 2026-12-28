#include "exporters.h"
#include "sprformat.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QtEndian>

namespace {

void put16(QByteArray &b, quint16 v)
{
    quint8 t[2];
    qToLittleEndian(v, t);
    b.append(reinterpret_cast<const char *>(t), 2);
}
void put32(QByteArray &b, quint32 v)
{
    quint8 t[4];
    qToLittleEndian(v, t);
    b.append(reinterpret_cast<const char *>(t), 4);
}

bool writeAll(const QString &path, const QByteArray &data, QString *err)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (err)
            *err = QStringLiteral("Cannot create file: %1").arg(path);
        return false;
    }
    if (f.write(data) != data.size()) {
        if (err)
            *err = QStringLiteral("Failed to write file: %1").arg(path);
        return false;
    }
    f.close();
    return true;
}

bool validFrame(const SprFile &spr, int index)
{
    return index >= 0 && index < spr.frames.size() && spr.frames.at(index).width > 0
           && spr.frames.at(index).height > 0;
}

} // namespace

QByteArray buildBmp24(const SprFile &spr, int frameIndex)
{
    QByteArray out;
    if (!validFrame(spr, frameIndex))
        return out;
    const SprFrame &f = spr.frames.at(frameIndex);
    const int w = f.width;
    const int h = f.height;
    const int stride = (w * 3 + 3) & ~3;
    const quint32 imageSize = quint32(stride) * quint32(h);
    const quint32 dataOffset = 14 + 40;
    const quint32 fileSize = dataOffset + imageSize;

    // BITMAPFILEHEADER
    out.append("BM", 2);
    put32(out, fileSize);
    put32(out, 0);
    put32(out, dataOffset);
    // BITMAPINFOHEADER
    put32(out, 40);
    put32(out, quint32(w));
    put32(out, quint32(h)); // positive => bottom-up rows
    put16(out, 1);
    put16(out, 24);
    put32(out, 0); // BI_RGB
    put32(out, imageSize);
    put32(out, 2835);
    put32(out, 2835);
    put32(out, 0);
    put32(out, 0);

    QByteArray row(stride, '\0');
    const int n = qMin(f.pixels.size(), w * h);
    for (int y = h - 1; y >= 0; --y) {
        char *p = row.data();
        for (int x = 0; x < w; ++x) {
            const int pos = y * w + x;
            const int idx = pos < n ? f.pixels.at(pos) : 0;
            const QColor c = spr.paletteColor(idx);
            p[0] = char(c.blue());
            p[1] = char(c.green());
            p[2] = char(c.red());
            p += 3;
        }
        out.append(row);
    }
    return out;
}

QByteArray buildTga24(const SprFile &spr, int frameIndex)
{
    QByteArray out;
    if (!validFrame(spr, frameIndex))
        return out;
    const SprFrame &f = spr.frames.at(frameIndex);
    const int w = f.width;
    const int h = f.height;

    // 18-byte TGA header: uncompressed true-color, 24 bpp, bottom-left origin.
    out.append(char(0)); // id length
    out.append(char(0)); // color map type
    out.append(char(2)); // image type: uncompressed true-color
    for (int i = 0; i < 5; ++i)
        out.append(char(0)); // color map specification
    put16(out, 0); // x origin
    put16(out, 0); // y origin
    put16(out, quint16(w));
    put16(out, quint16(h));
    out.append(char(24)); // pixel depth
    out.append(char(0));  // image descriptor: bottom-up, no alpha

    const int n = qMin(f.pixels.size(), w * h);
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            const int pos = y * w + x;
            const int idx = pos < n ? f.pixels.at(pos) : 0;
            const QColor c = spr.paletteColor(idx);
            out.append(char(c.blue()));
            out.append(char(c.green()));
            out.append(char(c.red()));
        }
    }
    return out;
}

bool writeBmp24File(const QString &path, const SprFile &spr, int frameIndex, QString *err)
{
    const QByteArray data = buildBmp24(spr, frameIndex);
    if (data.isEmpty()) {
        if (err)
            *err = QStringLiteral("Invalid frame index.");
        return false;
    }
    return writeAll(path, data, err);
}

bool writeTga24File(const QString &path, const SprFile &spr, int frameIndex, QString *err)
{
    const QByteArray data = buildTga24(spr, frameIndex);
    if (data.isEmpty()) {
        if (err)
            *err = QStringLiteral("Invalid frame index.");
        return false;
    }
    return writeAll(path, data, err);
}

bool exportQcFile(const QString &qcPath, const SprFile &spr, QString *err)
{
    QFileInfo info(qcPath);
    const QDir dir = info.absoluteDir();
    const QString baseName = info.completeBaseName();

    // Export every frame as <n>.bmp next to the .qc file.
    for (int i = 0; i < spr.frames.size(); ++i) {
        const QString bmpPath = dir.filePath(QStringLiteral("%1.bmp").arg(i));
        if (!writeBmp24File(bmpPath, spr, i, err))
            return false;
    }

    QString qc;
    qc += QStringLiteral("$spritename    %1\n").arg(baseName);
    qc += QStringLiteral("$type          %1\n").arg(spriteTypeName(spr.type));
    qc += QStringLiteral("$texture       %1\n").arg(texFormatDescribe(spr.texFormat));
    for (int i = 0; i < spr.frames.size(); ++i) {
        qc += QStringLiteral("$load\t\t%1.bmp\n").arg(i);
        qc += QStringLiteral("$frame\t\t%1   0   0   0\n").arg(i + 1);
    }
    return writeAll(qcPath, qc.toLocal8Bit(), err);
}

bool exportPaletteRaw(const QString &path, const SprFile &spr, QString *err)
{
    QByteArray data(768, '\0');
    const int n = qMin(768, spr.palette.size());
    if (n > 0)
        memcpy(data.data(), spr.palette.constData(), size_t(n));
    return writeAll(path, data, err);
}

bool exportPaletteJasc(const QString &path, const SprFile &spr, QString *err)
{
    QByteArray out;
    out += "JASC-PAL\n\r0100\n\r256\n\r";
    for (int i = 0; i < 256; ++i) {
        const QColor c = spr.paletteColor(i);
        out += QStringLiteral("%1 %2 %3\n\r").arg(c.red()).arg(c.green()).arg(c.blue()).toLatin1();
    }
    return writeAll(path, out, err);
}
