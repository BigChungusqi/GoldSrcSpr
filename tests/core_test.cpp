#include "exporters.h"
#include "gifencoder.h"
#include "pakarchive.h"
#include "sprformat.h"
#include "spritecompiler.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QTemporaryDir>
#include <QtEndian>
#include <cmath>
#include <cstdio>

static int failures = 0;
static void check(bool cond, const char *what)
{
    std::printf("%s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond)
        ++failures;
}

static QImage solid(int w, int h, QColor c)
{
    QImage img(w, h, QImage::Format_ARGB32);
    img.fill(c);
    return img;
}

static void put32le(QByteArray &b, quint32 v)
{
    quint8 t[4];
    qToLittleEndian(v, t);
    b.append(reinterpret_cast<const char *>(t), 4);
}

static QByteArray makePak(const QString &name1, const QByteArray &d1, const QString &name2, const QByteArray &d2)
{
    QByteArray out;
    out += "PACK";
    put32le(out, 12);
    put32le(out, 128);
    const quint32 off1 = 12 + 128;
    const quint32 off2 = off1 + quint32(d1.size());
    auto rec = [&](const QString &name, quint32 off, quint32 sz) {
        QByteArray n = name.toLatin1();
        n.resize(56);
        out += n;
        put32le(out, off);
        put32le(out, sz);
    };
    rec(name1, off1, quint32(d1.size()));
    rec(name2, off2, quint32(d2.size()));
    out += d1;
    out += d2;
    return out;
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QTemporaryDir tmp;
    if (!tmp.isValid()) {
        std::printf("FAIL cannot create temp dir\n");
        return 1;
    }
    const QString samplePath = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                                          : QStringLiteral("../ghidra_work/out/samples/visual_raw.spr");

    // 1. Load existing Sprite Explorer sample.
    SprFile s;
    QString err;
    check(SprFile::loadFile(samplePath, &s, &err), "load visual_raw.spr sample");
    check(s.frames.size() == 1 && s.width == 32 && s.height == 32, "sample header 32x32 / 1 frame");
    check(s.frames.size() == 1 && s.frames[0].pixels.size() == 1024, "sample pixel count");
    check(s.texFormat == 0 && s.type == 0, "sample type/format");
    if (!s.frames.isEmpty()) {
        const QImage img = s.frameImage(0);
        check(img.size() == QSize(32, 32), "frameImage size");
        const int idx = s.frames[0].pixels[0];
        check(img.pixel(0, 0) == s.paletteRgb(idx), "frameImage palette colour");
    }
    const QString rtPath = tmp.filePath(QStringLiteral("roundtrip.spr"));
    check(s.saveFile(rtPath, &err), "save roundtrip.spr");
    SprFile s2;
    check(SprFile::loadFile(rtPath, &s2, &err), "reload roundtrip.spr");
    check(s2.toBytes() == s.toBytes(), "roundtrip bytes identical");

    // 2. Compile from QImages: normal + alphatest.
    QImage f0 = solid(8, 8, QColor(255, 0, 0));
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 4; ++x)
            f0.setPixelColor(x, y, QColor(0, 0, 255));
    QImage f1 = solid(8, 8, QColor(0, 255, 0));
    QVector<QImage> imgs{f0, f1};
    CompileOptions opt;
    opt.activeFrame = 0;
    opt.spriteType = 2;
    opt.textureFormat = 0;
    SprFile comp;
    check(compileSprite(imgs, opt, &comp, &err), "compile normal sprite");
    check(comp.frames.size() == 2 && comp.width == 8 && comp.height == 8 && comp.numFrames == 2, "compiled header dims");
    check(comp.frames[0].originX == -4 && comp.frames[0].originY == -4, "compiled origin -(w/2)");
    check(std::fabs(comp.radius - std::sqrt(4.0 * 4 + 4.0 * 4)) < 0.01f, "compiled bounding radius");
    check(comp.palette.size() == 768 && comp.paletteCount == 256, "compiled palette 256 colours");
    check(comp.frames[0].pixels.value(0) == 0 && comp.frames[0].pixels.value(4) == 1,
          "palette scan order: blue=0, red=1");
    // Green is closer to blue (weight 0.1 for B) than to red (weight 0.3 for R) per 0.3/0.6/0.1 weights.
    check(comp.frames[1].pixels.value(0) == 0, "nearest colour uses 0.3R+0.6G+0.1B weights");
    const QString compPath = tmp.filePath(QStringLiteral("compiled.spr"));
    check(comp.saveFile(compPath, &err), "save compiled.spr");
    SprFile compReload;
    check(SprFile::loadFile(compPath, &compReload, &err), "reload compiled.spr");
    check(compReload.frames.size() == 2 && compReload.type == 2 && compReload.texFormat == 0, "reloaded compiled sprite");

    QImage at = solid(4, 4, QColor(255, 255, 255));
    at.setPixelColor(3, 3, QColor(255, 0, 255));
    at.setPixelColor(0, 0, QColor(10, 20, 30));
    QVector<QImage> atImgs{at};
    CompileOptions optAt;
    optAt.activeFrame = 0;
    optAt.textureFormat = 3;
    SprFile atSpr;
    check(compileSprite(atImgs, optAt, &atSpr, &err), "compile alphatest sprite");
    check(atSpr.palette.at(255 * 3) == 255 && atSpr.palette.at(255 * 3 + 1) == 0 && atSpr.palette.at(255 * 3 + 2) == 255,
          "alphatest palette[255] = bottom-right colour");
    check(atSpr.frames[0].pixels.value(3 * 4 + 3) == 255, "alphatest background pixel -> index 255");
    check(atSpr.frames[0].pixels.value(0) != 255, "alphatest opaque pixel != 255");
    const QImage atImg = atSpr.frameImage(0);
    check(qAlpha(atImg.pixel(3, 3)) == 0 && qAlpha(atImg.pixel(0, 0)) == 255, "alphatest frameImage alpha");

    // 3. BMP / TGA export.
    const QString bmpPath = tmp.filePath(QStringLiteral("frame0.bmp"));
    check(writeBmp24File(bmpPath, s, 0, &err), "write BMP24");
    QImage bmpImg(bmpPath);
    check(!bmpImg.isNull() && bmpImg.size() == QSize(32, 32), "BMP reload size");
    if (!bmpImg.isNull() && !s.frames.isEmpty()) {
        const int idx = s.frames[0].pixels[0];
        check(bmpImg.pixel(0, 0) == s.paletteRgb(idx), "BMP pixel matches palette");
    }
    const QString tgaPath = tmp.filePath(QStringLiteral("frame0.tga"));
    check(writeTga24File(tgaPath, s, 0, &err), "write TGA24");
    QFile tgaFile(tgaPath);
    tgaFile.open(QIODevice::ReadOnly);
    const QByteArray tga = tgaFile.readAll();
    check(tga.size() == 18 + 32 * 32 * 3 && quint8(tga.at(2)) == 2 && quint8(tga.at(16)) == 24, "TGA header / size");
    if (!s.frames.isEmpty()) {
        const int idx = s.frames[0].pixels[(31) * 32 + 0]; // bottom-left pixel (first written row)
        const QColor c = s.paletteColor(idx);
        check(quint8(tga.at(18)) == c.blue() && quint8(tga.at(19)) == c.green() && quint8(tga.at(20)) == c.red(),
              "TGA first pixel is bottom-left BGR");
    }

    // 4. QC export.
    const QString qcPath = tmp.filePath(QStringLiteral("decomp.qc"));
    check(exportQcFile(qcPath, comp, &err), "export QC sequence");
    check(QFile::exists(tmp.filePath(QStringLiteral("0.bmp"))) && QFile::exists(tmp.filePath(QStringLiteral("1.bmp"))),
          "QC export writes 0.bmp/1.bmp");
    QFile qcFile(qcPath);
    qcFile.open(QIODevice::ReadOnly);
    const QString qc = QString::fromLocal8Bit(qcFile.readAll());
    check(qc.contains(QStringLiteral("$spritename    decomp")) && qc.contains(QStringLiteral("$type          vp_parallel"))
              && qc.contains(QStringLiteral("$texture       normal")) && qc.contains(QStringLiteral("$load\t\t0.bmp"))
              && qc.contains(QStringLiteral("$frame\t\t1   0   0   0")),
          "QC content format");

    // 5. Palette export.
    const QString palRaw = tmp.filePath(QStringLiteral("out.pal"));
    const QString palJasc = tmp.filePath(QStringLiteral("out_jasc.pal"));
    check(exportPaletteRaw(palRaw, s, &err), "export RAW palette");
    QFile rf(palRaw);
    rf.open(QIODevice::ReadOnly);
    const QByteArray raw = rf.readAll();
    check(raw.size() == 768 && quint8(raw.at(0)) == s.palette.at(0) && quint8(raw.at(767)) == s.palette.at(767),
          "RAW palette 768 bytes");
    check(exportPaletteJasc(palJasc, s, &err), "export JASC palette");
    QFile jf(palJasc);
    jf.open(QIODevice::ReadOnly);
    const QByteArray jasc = jf.readAll();
    check(jasc.startsWith("JASC-PAL") && jasc.contains("0100") && jasc.contains("256") && jasc.count('\n') >= 259,
          "JASC palette header/lines");

    // 6. GIF encoding (single + animated), decoded back by Qt's GIF plugin.
    const QString gif1 = tmp.filePath(QStringLiteral("single.gif"));
    check(writeGifFile(gif1, s, {0}, false, &err), "write single GIF");
    QImageReader r1(gif1);
    check(r1.format() == "gif" && r1.imageCount() == 1, "single GIF decodes (1 image)");
    const QImage g1 = r1.read();
    check(!g1.isNull() && g1.size() == QSize(32, 32), "single GIF size");
    if (!g1.isNull() && !s.frames.isEmpty()) {
        const int idx = s.frames[0].pixels[0];
        check(g1.pixel(0, 0) == (s.paletteRgb(idx) | 0xff000000u), "single GIF pixel colour");
    }
    const QString gif2 = tmp.filePath(QStringLiteral("anim.gif"));
    check(writeGifFile(gif2, comp, {0, 1}, true, &err), "write animated GIF");
    QImageReader r2(gif2);
    check(r2.format() == "gif" && r2.imageCount() == 2, "animated GIF decodes (2 images)");
    const QImage ga0 = r2.read();
    check(!ga0.isNull() && ga0.pixel(0, 0) == (qRgb(0, 0, 255) | 0xff000000u), "animated GIF frame 0 colour");
    const QImage ga1 = r2.read();
    // Frame 1 was green; nearest colour in the 2-colour palette (blue/red) is blue (0.1 vs 0.3 weight).
    check(!ga1.isNull() && ga1.pixel(0, 0) == (qRgb(0, 0, 255) | 0xff000000u), "animated GIF frame 1 colour");

    // 7. PAK archive.
    QByteArray sprBytes;
    {
        QFile sf(compPath);
        if (sf.open(QIODevice::ReadOnly))
            sprBytes = sf.readAll();
    }
    const QByteArray pakBytes = makePak(QStringLiteral("sprites/test.spr"), sprBytes, QStringLiteral("readme.txt"), QByteArray("hello"));
    const QString pakPath = tmp.filePath(QStringLiteral("test.pak"));
    {
        QFile pf(pakPath);
        pf.open(QIODevice::WriteOnly);
        pf.write(pakBytes);
    }
    PakArchive pak;
    check(pak.load(pakPath, &err), "load synthetic PAK");
    check(pak.entryCount() == 2, "PAK entry count");
    const int spIdx = pak.findEntry(QStringLiteral("sprites/test.spr"));
    check(spIdx >= 0 && pak.entries().at(spIdx).name == QStringLiteral("sprites/test.spr"), "PAK find entry");
    check(pak.extract(spIdx) == sprBytes, "PAK extract sprite bytes");
    const int txIdx = pak.findEntry(QStringLiteral("readme.txt"));
    check(txIdx >= 0 && pak.extract(txIdx) == QByteArray("hello"), "PAK extract text");
    SprFile fromPak;
    check(SprFile::loadData(pak.extract(spIdx), &fromPak, &err) && fromPak.frames.size() == 2, "load sprite from PAK data");

    // 8. Format helpers.
    check(formatFrameTemplate(QStringLiteral("sprite_frame_%d.bmp"), 3) == QStringLiteral("sprite_frame_3.bmp"), "template %d");
    check(formatFrameTemplate(QStringLiteral("f_%03d.bmp"), 7) == QStringLiteral("f_007.bmp"), "template %03d");
    check(spriteTypeName(2) == QStringLiteral("vp_parallel") && texFormatDescribe(3) == QStringLiteral("alphatest"), "descriptions");
    check(parseTexFormatName(QStringLiteral("INDEXALPHA")) == 2 && parseSpriteTypeName(QStringLiteral("VP_PARALLEL")) == 2,
          "name parsing");

    std::printf("\n%s (%d failure(s))\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", failures);
    return failures == 0 ? 0 : 1;
}
