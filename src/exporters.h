#pragma once

#include <QByteArray>
#include <QString>

struct SprFile;

// BMP / TGA image export, QC decompilation and palette export helpers.
bool writeBmp24File(const QString &path, const SprFile &spr, int frameIndex, QString *err = nullptr);
bool writeTga24File(const QString &path, const SprFile &spr, int frameIndex, QString *err = nullptr);

// Writes "<dir>/<n>.bmp" for every frame plus a .qc script at qcPath.
bool exportQcFile(const QString &qcPath, const SprFile &spr, QString *err = nullptr);

bool exportPaletteRaw(const QString &path, const SprFile &spr, QString *err = nullptr);
bool exportPaletteJasc(const QString &path, const SprFile &spr, QString *err = nullptr);

QByteArray buildBmp24(const SprFile &spr, int frameIndex);
QByteArray buildTga24(const SprFile &spr, int frameIndex);
