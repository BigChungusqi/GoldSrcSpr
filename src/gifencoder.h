#pragma once

#include <QString>
#include <QVector>

struct SprFile;

// Writes a GIF89a file (single image or looping animation) from sprite frames.
// Palette comes from the sprite; transparency index:
//   alphatest (3)  -> 255
//   indexalpha (2) -> 0
//   otherwise      -> none
bool writeGifFile(const QString &path, const SprFile &spr, const QVector<int> &frameIndices,
                  bool animated, QString *err = nullptr);
