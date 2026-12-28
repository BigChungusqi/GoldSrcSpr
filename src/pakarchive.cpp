#include "pakarchive.h"

#include <QFile>
#include <QFileInfo>
#include <QtEndian>

namespace {
quint32 rd32(const char *p)
{
    quint32 v;
    memcpy(&v, p, 4);
    return qFromLittleEndian(v);
}
} // namespace

bool PakArchive::load(const QString &path, QString *err)
{
    close();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err)
            *err = QStringLiteral("Cannot open PAK file: %1").arg(path);
        return false;
    }
    const QByteArray data = f.readAll();
    f.close();
    if (data.size() < 12 || memcmp(data.constData(), "PACK", 4) != 0) {
        if (err)
            *err = QStringLiteral("Not a valid PACK file.");
        return false;
    }
    const quint32 dirOffset = rd32(data.constData() + 4);
    const quint32 dirSize = rd32(data.constData() + 8);
    if (quint64(dirOffset) + quint64(dirSize) > quint64(data.size()) || dirSize == 0 || (dirSize % 64) != 0) {
        if (err)
            *err = QStringLiteral("Corrupted PAK directory.");
        return false;
    }

    QVector<PakEntry> entries;
    const int count = int(dirSize / 64);
    entries.reserve(count);
    for (int i = 0; i < count; ++i) {
        const char *rec = data.constData() + dirOffset + i * 64;
        char nameBuf[57];
        memcpy(nameBuf, rec, 56);
        nameBuf[56] = '\0';
        PakEntry e;
        e.name = QString::fromLatin1(nameBuf);
        e.offset = rd32(rec + 56);
        e.size = rd32(rec + 60);
        entries.append(e);
    }
    m_open = true;
    m_path = QFileInfo(path).absoluteFilePath();
    m_data = data;
    m_entries = entries;
    return true;
}

void PakArchive::close()
{
    m_open = false;
    m_path.clear();
    m_data.clear();
    m_entries.clear();
}

QString PakArchive::fileName() const
{
    return QFileInfo(m_path).fileName();
}

QByteArray PakArchive::extract(int index) const
{
    if (!m_open || index < 0 || index >= m_entries.size())
        return QByteArray();
    const PakEntry &e = m_entries.at(index);
    if (quint64(e.offset) + quint64(e.size) > quint64(m_data.size()))
        return QByteArray();
    return m_data.mid(int(e.offset), int(e.size));
}

int PakArchive::findEntry(const QString &name) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).name.compare(name, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}
