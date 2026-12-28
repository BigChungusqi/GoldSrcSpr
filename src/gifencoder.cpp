#include "gifencoder.h"
#include "sprformat.h"

#include <QByteArray>
#include <QFile>
#include <QHash>
#include <QSet>

namespace {

class BitWriter
{
public:
    QByteArray bytes;
    quint32 bitBuf = 0;
    int bitCount = 0;

    void write(int code, int bits)
    {
        bitBuf |= (quint32(code) << bitCount);
        bitCount += bits;
        while (bitCount >= 8) {
            bytes.append(char(bitBuf & 0xff));
            bitBuf >>= 8;
            bitCount -= 8;
        }
    }
    void flush()
    {
        if (bitCount > 0) {
            bytes.append(char(bitBuf & 0xff));
            bitBuf = 0;
            bitCount = 0;
        }
    }
};

QByteArray lzwEncode(const QVector<quint8> &pixels)
{
    constexpr int minCodeSize = 8;
    constexpr int clearCode = 1 << minCodeSize; // 256
    constexpr int eoiCode = clearCode + 1;      // 257

    BitWriter bw;
    QHash<quint32, int> dict;
    dict.reserve(4096);

    int nextCode = eoiCode + 1;
    int codeSize = minCodeSize + 1;
    bw.write(clearCode, codeSize);

    if (pixels.isEmpty()) {
        bw.write(eoiCode, codeSize);
        bw.flush();
        return bw.bytes;
    }

    int prefix = pixels.at(0);
    for (int i = 1; i < pixels.size(); ++i) {
        const int k = pixels.at(i);
        const quint32 key = (quint32(prefix) << 8) | quint32(k);
        auto it = dict.find(key);
        if (it != dict.end()) {
            prefix = it.value();
            continue;
        }
        bw.write(prefix, codeSize);
        if (nextCode < 4096) {
            dict.insert(key, nextCode);
            ++nextCode;
            if (nextCode == (1 << codeSize) && codeSize < 12)
                ++codeSize;
        } else {
            bw.write(clearCode, codeSize);
            dict.clear();
            nextCode = eoiCode + 1;
            codeSize = minCodeSize + 1;
        }
        prefix = k;
    }
    bw.write(prefix, codeSize);
    bw.write(eoiCode, codeSize);
    bw.flush();
    return bw.bytes;
}

void appendSubBlocks(QByteArray &out, const QByteArray &data)
{
    int pos = 0;
    while (pos < data.size()) {
        const int n = qMin(255, data.size() - pos);
        out.append(char(n));
        out.append(data.constData() + pos, n);
        pos += n;
    }
    out.append('\0');
}

void putLe16(QByteArray &out, quint16 v)
{
    out.append(char(v & 0xff));
    out.append(char((v >> 8) & 0xff));
}

} // namespace

bool writeGifFile(const QString &path, const SprFile &spr, const QVector<int> &frameIndices,
                  bool animated, QString *err)
{
    if (frameIndices.isEmpty()) {
        if (err)
            *err = QStringLiteral("No frames selected.");
        return false;
    }

    // Color table (256 entries, zero padded).
    QByteArray table(768, '\0');
    const int copyBytes = qMin(768, spr.palette.size());
    if (copyBytes > 0)
        memcpy(table.data(), spr.palette.constData(), size_t(copyBytes));

    int transparentIndex = -1;
    if (spr.texFormat == 3)
        transparentIndex = 255;
    else if (spr.texFormat == 2)
        transparentIndex = 0;

    QByteArray out;
    out.append("GIF89a");

    int logicalW = 0, logicalH = 0;
    if (frameIndices.first() >= 0 && frameIndices.first() < spr.frames.size()) {
        logicalW = spr.frames.at(frameIndices.first()).width;
        logicalH = spr.frames.at(frameIndices.first()).height;
    }
    if (logicalW <= 0)
        logicalW = qMax(1, int(spr.width));
    if (logicalH <= 0)
        logicalH = qMax(1, int(spr.height));

    putLe16(out, quint16(logicalW));
    putLe16(out, quint16(logicalH));
    out.append(char(0xF7)); // global color table, 8-bit resolution, 256 entries
    out.append(char(0));    // background color index
    out.append(char(0));    // pixel aspect ratio
    out.append(table);

    if (animated && frameIndices.size() > 1) {
        // NETSCAPE2.0 looping extension (loop forever)
        out.append("\x21\xFF\x0B", 3);
        out.append("NETSCAPE2.0", 11);
        out.append("\x03\x01", 2);
        putLe16(out, 0);
        out.append('\0');
    }

    for (int fi : frameIndices) {
        if (fi < 0 || fi >= spr.frames.size())
            continue;
        const SprFrame &f = spr.frames.at(fi);
        const int w = f.width;
        const int h = f.height;
        if (w <= 0 || h <= 0)
            continue;

        // Graphic Control Extension: disposal = restore to background, delay = 10 (100 ms)
        const int delay = 10;
        out.append('\x21');
        out.append('\xF9');
        out.append('\x04');
        unsigned char packed = static_cast<unsigned char>(2 << 2);
        if (transparentIndex >= 0)
            packed |= 0x01;
        out.append(char(packed));
        putLe16(out, quint16(delay));
        out.append(char(transparentIndex >= 0 ? transparentIndex : 0));
        out.append('\0');

        // Image descriptor
        out.append('\x2C');
        putLe16(out, 0);
        putLe16(out, 0);
        putLe16(out, quint16(w));
        putLe16(out, quint16(h));
        out.append('\0');

        QVector<quint8> pixels(w * h, 0);
        const int n = qMin(f.pixels.size(), w * h);
        if (n > 0)
            memcpy(pixels.data(), f.pixels.constData(), size_t(n));

        out.append(char(8)); // LZW minimum code size
        appendSubBlocks(out, lzwEncode(pixels));
    }

    out.append('\x3B'); // trailer

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (err)
            *err = QStringLiteral("Cannot create file: %1").arg(path);
        return false;
    }
    if (file.write(out) != out.size()) {
        if (err)
            *err = QStringLiteral("Failed to write file: %1").arg(path);
        return false;
    }
    file.close();
    return true;
}
