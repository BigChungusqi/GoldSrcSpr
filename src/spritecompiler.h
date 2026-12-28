#pragma once

#include <QString>
#include <QVector>

class QImage;
struct SprFile;

struct CompileOptions
{
    int activeFrame = 0;   // frame used to build the global palette / header dimensions
    int spriteType = 0;
    int textureFormat = 0;
    float beamLength = 0.0f;
    int syncType = 0;
};

// Compiles a list of images into a sprite using the same rules as Sprite Explorer 2.12:
//  - the palette is built from unique colours of the active frame (scan order, max 256)
//    using weights 0.3*dR^2 + 0.6*dG^2 + 0.1*dB^2 for nearest colour lookup;
//  - for alphatest (format 3) the bottom-right pixel of the active frame is reserved
//    as palette index 255 (transparent) and is excluded from the regular palette;
//  - each frame gets origin (-(width/2), -(height/2)); header radius is
//    sqrt((w/2)^2 + (h/2)^2) using integer halves;
//  - header width/height are taken from the active frame.
bool compileSprite(const QVector<QImage> &images, const CompileOptions &opt, SprFile *out, QString *err = nullptr);
