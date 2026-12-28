#include "sprformat.h"

#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtMath>
#include <cmath>

namespace {
constexpr int kMaxDimension = 8192;

bool fail(QString *err, const QString &message)
{
    if (err)
        *err = message;
    return false;
}
} // namespace

QColor SprFile::paletteColor(int index) const
{
    if (index < 0 || index * 3 + 2 >= palette.size())
        return QColor(0, 0, 0);
    return QColor(palette[index * 3], palette[index * 3 + 1], palette[index * 3 + 2]);
}

QRgb SprFile::paletteRgb(int index) const
{
    const QColor c = paletteColor(index);
    return qRgb(c.red(), c.green(), c.blue());
}

QImage SprFile::frameImage(int frameIndex, bool respectTransparency) const
{
    if (frameIndex < 0 || frameIndex >= frames.size())
        return QImage();
    const SprFrame &f = frames.at(frameIndex);
    if (f.width <= 0 || f.height <= 0)
        return QImage();
    QImage img(f.width, f.height, QImage::Format_ARGB32);
    if (img.isNull())
        return img;
    const int n = qMin(f.pixels.size(), f.width * f.height);
    const bool indexAlpha = respectTransparency && texFormat == 2;
    const bool alphaTest = respectTransparency && texFormat == 3;
    for (int y = 0; y < f.height; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        const int row = y * f.width;
        for (int x = 0; x < f.width; ++x) {
            const int pos = row + x;
            if (pos >= n) {
                line[x] = qRgba(0, 0, 0, 0);
                continue;
            }
            const int idx = f.pixels.at(pos);
            const QColor c = paletteColor(idx);
            int a = 255;
            if (indexAlpha)
                a = idx;
            else if (alphaTest && idx == 255)
                a = 0;
            line[x] = qRgba(c.red(), c.green(), c.blue(), a);
        }
    }
    return img;
}

bool SprFile::loadFile(const QString &path, SprFile *out, QString *err)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return fail(err, QStringLiteral("Cannot open file: %1").arg(path));
    }
    const QByteArray data = f.readAll();
    return loadData(data, out, err);
}

bool SprFile::loadData(const QByteArray &data, SprFile *out, QString *err)
{
    if (data.size() < 40)
        return fail(err, QStringLiteral("File is too small to be a Half-Life sprite."));

    QDataStream in(data);
    in.setByteOrder(QDataStream::LittleEndian);
    in.setFloatingPointPrecision(QDataStream::SinglePrecision);

    SprFile s;
    qint32 type = 0, fmt = 0, w = 0, h = 0, nframes = 0, sync = 0;
    float rad = 0, beam = 0;
    in >> s.ident >> s.version >> type >> fmt >> rad >> w >> h >> nframes >> beam >> sync;
    if (in.status() != QDataStream::Ok)
        return fail(err, QStringLiteral("Failed to read sprite header."));
    if (s.ident != 0x50534449u) {
        return fail(err, QStringLiteral("Invalid sprite signature (IDSP expected)."));
    }
    if (s.version != 2) {
        return fail(err, QStringLiteral("Unsupported sprite version %1.").arg(s.version));
    }
    if (nframes <= 0 || nframes > 100000 || w <= 0 || h <= 0 || w > kMaxDimension || h > kMaxDimension)
        return fail(err, QStringLiteral("Invalid sprite header dimensions or frame count."));

    s.type = type;
    s.texFormat = fmt;
    s.radius = rad;
    s.width = w;
    s.height = h;
    s.numFrames = nframes;
    s.beamLength = beam;
    s.syncType = sync;

    quint16 palCount = 0;
    in >> palCount;
    if (in.status() != QDataStream::Ok || palCount == 0 || palCount > 256)
        return fail(err, QStringLiteral("Invalid palette size."));
    s.paletteCount = palCount;
    const int palBytes = int(palCount) * 3;
    s.palette.resize(palBytes);
    if (in.readRawData(reinterpret_cast<char *>(s.palette.data()), palBytes) != palBytes)
        return fail(err, QStringLiteral("Unexpected end of file while reading palette."));

    s.frames.reserve(nframes);
    for (int i = 0; i < nframes; ++i) {
        qint32 frameType = 0;
        in >> frameType;
        if (in.status() != QDataStream::Ok)
            return fail(err, QStringLiteral("Unexpected end of file while reading frame %1.").arg(i));
        if (frameType != 0) {
            // Grouped frames are not produced by Sprite Explorer; they are not supported
            // by the original reader either (it only consumes single frames).
            return fail(err, QStringLiteral("Grouped frame type %1 is not supported (frame %2).").arg(frameType).arg(i));
        }
        SprFrame fr;
        in >> fr.originX >> fr.originY >> fr.width >> fr.height;
        if (in.status() != QDataStream::Ok)
            return fail(err, QStringLiteral("Failed to read frame descriptor %1.").arg(i));
        if (fr.width <= 0 || fr.height <= 0 || fr.width > kMaxDimension || fr.height > kMaxDimension)
            return fail(err, QStringLiteral("Invalid dimensions in frame %1.").arg(i));
        const qint64 bytes = qint64(fr.width) * fr.height;
        if (bytes <= 0 || bytes > (64 * 1024 * 1024) || in.device()->bytesAvailable() < bytes)
            return fail(err, QStringLiteral("Unexpected end of file while reading pixel data of frame %1.").arg(i));
        fr.pixels.resize(int(bytes));
        if (in.readRawData(reinterpret_cast<char *>(fr.pixels.data()), int(bytes)) != int(bytes))
            return fail(err, QStringLiteral("Failed to read pixel data of frame %1.").arg(i));
        s.frames.append(fr);
    }

    *out = s;
    return true;
}

QByteArray SprFile::toBytes() const
{
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::LittleEndian);
    out.setFloatingPointPrecision(QDataStream::SinglePrecision);

    const qint32 n = frames.size();
    const qint32 w = width > 0 ? width : (n > 0 ? frames.first().width : 0);
    const qint32 h = height > 0 ? height : (n > 0 ? frames.first().height : 0);
    out << ident << version << type << texFormat << radius << w << h << n << beamLength << syncType;

    QVector<quint8> pal = palette;
    const int palCount = paletteCount > 0 ? qMin<int>(paletteCount, 256) : 256;
    pal.resize(palCount * 3);
    out << quint16(palCount);
    out.writeRawData(reinterpret_cast<const char *>(pal.constData()), pal.size());

    for (const SprFrame &fr : frames) {
        out << qint32(0); // single-frame marker
        out << fr.originX << fr.originY << fr.width << fr.height;
        QVector<quint8> px = fr.pixels;
        px.resize(fr.width * fr.height);
        out.writeRawData(reinterpret_cast<const char *>(px.constData()), px.size());
    }
    return data;
}

bool SprFile::saveFile(const QString &path, QString *err) const
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return fail(err, QStringLiteral("Cannot create file: %1").arg(path));
    }
    const QByteArray data = toBytes();
    if (f.write(data) != data.size()) {
        return fail(err, QStringLiteral("Failed to write file: %1").arg(path));
    }
    f.close();
    return true;
}

QString spriteTypeName(int type)
{
    switch (type) {
    case 0: return QStringLiteral("vp_parallel_upright");
    case 1: return QStringLiteral("facing_upright");
    case 2: return QStringLiteral("vp_parallel");
    case 3: return QStringLiteral("oriented");
    case 4: return QStringLiteral("vp_parallel_oriented");
    default: return QStringLiteral("unknown");
    }
}

QString spriteTypeDescribe(int type)
{
    switch (type) {
    case 0: return QStringLiteral("VP_PARALLEL_UPRIGHT");
    case 1: return QStringLiteral("FACING_UPRIGHT");
    case 2: return QStringLiteral("VP_PARALLEL");
    case 3: return QStringLiteral("ORIENTED");
    case 4: return QStringLiteral("VP_PARALLEL_ORIENTED");
    default: return QStringLiteral("UNKNOWN");
    }
}

QString texFormatDescribe(int fmt)
{
    switch (fmt) {
    case 0: return QStringLiteral("normal");
    case 1: return QStringLiteral("additive");
    case 2: return QStringLiteral("indexalpha");
    case 3: return QStringLiteral("alphatest");
    default: return QStringLiteral("unknown");
    }
}

int parseSpriteTypeName(const QString &text)
{
    const QString t = text.trimmed().toLower();
    if (t == QLatin1String("vp_parallel_upright")) return 0;
    if (t == QLatin1String("facing_upright")) return 1;
    if (t == QLatin1String("vp_parallel")) return 2;
    if (t == QLatin1String("oriented")) return 3;
    if (t == QLatin1String("vp_parallel_oriented")) return 4;
    return -1;
}

int parseTexFormatName(const QString &text)
{
    const QString t = text.trimmed().toLower();
    if (t == QLatin1String("normal")) return 0;
    if (t == QLatin1String("additive")) return 1;
    if (t == QLatin1String("indexalpha")) return 2;
    if (t == QLatin1String("alphatest")) return 3;
    return -1;
}

QString formatFrameTemplate(const QString &pattern, int frameIndex)
{
    // Supports printf-style integer placeholders such as %d, %i, %03d.
    QRegularExpression re(QStringLiteral("%(0?)(\\d*)[di]"));
    QString out;
    int last = 0;
    auto it = re.globalMatch(pattern);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += pattern.mid(last, m.capturedStart() - last);
        const QString zero = m.captured(1);
        const int widthSpec = m.captured(2).isEmpty() ? 0 : m.captured(2).toInt();
        QString num = QString::number(frameIndex);
        if (widthSpec > num.size()) {
            if (!zero.isEmpty())
                num = num.rightJustified(widthSpec, QLatin1Char('0'));
            else
                num = num.rightJustified(widthSpec, QLatin1Char(' '));
        }
        out += num;
        last = m.capturedEnd();
    }
    out += pattern.mid(last);
    return out;
}
