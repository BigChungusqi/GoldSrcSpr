#include "spritecompiler.h"
#include "sprformat.h"

#include <QImage>
#include <cmath>

namespace {
inline QRgb pixelAt(const QImage &img, int x, int y)
{
    const QRgb c = reinterpret_cast<const QRgb *>(img.constScanLine(y))[x];
    return c & 0x00ffffffu;
}
} // namespace

bool compileSprite(const QVector<QImage> &images, const CompileOptions &opt, SprFile *out, QString *err)
{
    auto fail = [&](const QString &m) {
        if (err)
            *err = m;
        return false;
    };
    if (images.isEmpty())
        return fail(QStringLiteral("No bitmaps to compile."));
    const int active = qBound(0, opt.activeFrame, images.size() - 1);

    QVector<QImage> frames;
    frames.reserve(images.size());
    for (const QImage &src : images) {
        if (src.isNull())
            return fail(QStringLiteral("One of the bitmaps could not be loaded."));
        frames.append(src.convertToFormat(QImage::Format_ARGB32));
    }

    const QImage &act = frames.at(active);
    const int aw = act.width();
    const int ah = act.height();
    if (aw <= 0 || ah <= 0)
        return fail(QStringLiteral("Active frame has invalid dimensions."));

    const bool alphaTest = (opt.textureFormat == 3);
    quint32 transparentRgb = 0;
    if (alphaTest)
        transparentRgb = pixelAt(act, aw - 1, ah - 1);

    quint8 pal[768];
    memset(pal, 0, sizeof(pal));
    int count = 0;

    auto findExact = [&](quint32 rgb) -> int {
        for (int i = 0; i < count; ++i) {
            const quint32 v = (quint32(pal[i * 3]) << 16) | (quint32(pal[i * 3 + 1]) << 8) | pal[i * 3 + 2];
            if (v == rgb)
                return i;
        }
        return -1;
    };
    auto addColor = [&](quint32 rgb) {
        if (count >= 256)
            return;
        pal[count * 3] = quint8((rgb >> 16) & 0xff);
        pal[count * 3 + 1] = quint8((rgb >> 8) & 0xff);
        pal[count * 3 + 2] = quint8(rgb & 0xff);
        ++count;
    };

    const int cap = alphaTest ? 255 : 256;
    for (int y = 0; y < ah; ++y) {
        for (int x = 0; x < aw; ++x) {
            const quint32 c = pixelAt(act, x, y);
            if (alphaTest && c == transparentRgb)
                continue;
            if (findExact(c) < 0 && count < cap)
                addColor(c);
        }
    }
    if (alphaTest) {
        pal[255 * 3] = quint8((transparentRgb >> 16) & 0xff);
        pal[255 * 3 + 1] = quint8((transparentRgb >> 8) & 0xff);
        pal[255 * 3 + 2] = quint8(transparentRgb & 0xff);
    }

    const int searchLimit = alphaTest ? qMin(count, 255) : count;
    auto nearestIndex = [&](quint32 rgb) -> quint8 {
        if (alphaTest && rgb == transparentRgb)
            return 255;
        const int r = int((rgb >> 16) & 0xff);
        const int g = int((rgb >> 8) & 0xff);
        const int b = int(rgb & 0xff);
        double best = 1e30;
        int bestIdx = 0;
        for (int i = 0; i < searchLimit; ++i) {
            const int dr = int(pal[i * 3]) - r;
            const int dg = int(pal[i * 3 + 1]) - g;
            const int db = int(pal[i * 3 + 2]) - b;
            const double d = 0.3 * dr * dr + 0.6 * dg * dg + 0.1 * db * db;
            if (d < best) {
                best = d;
                bestIdx = i;
            }
        }
        return quint8(bestIdx);
    };

    SprFile s;
    s.ident = 0x50534449u;
    s.version = 2;
    s.type = opt.spriteType;
    s.texFormat = opt.textureFormat;
    s.beamLength = opt.beamLength;
    s.syncType = opt.syncType;
    s.width = aw;
    s.height = ah;
    s.numFrames = frames.size();
    const int hw = aw / 2;
    const int hh = ah / 2;
    s.radius = float(std::sqrt(double(hw * hw + hh * hh)));
    s.paletteCount = 256;
    s.palette.resize(768);
    memcpy(s.palette.data(), pal, 768);

    s.frames.reserve(frames.size());
    for (const QImage &img : frames) {
        const int w = img.width();
        const int h = img.height();
        SprFrame fr;
        fr.width = w;
        fr.height = h;
        fr.originX = -(w / 2);
        fr.originY = -(h / 2);
        fr.pixels.resize(w * h);
        for (int y = 0; y < h; ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
            quint8 *dst = fr.pixels.data() + y * w;
            for (int x = 0; x < w; ++x)
                dst[x] = nearestIndex(line[x] & 0x00ffffffu);
        }
        s.frames.append(fr);
    }

    *out = s;
    return true;
}
