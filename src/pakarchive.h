#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

struct PakEntry
{
    QString name;
    quint32 offset = 0;
    quint32 size = 0;
};

// Reader for Half-Life PACK files ("PACK" + dirOffset + dirSize, 64-byte entries).
class PakArchive
{
public:
    bool load(const QString &path, QString *err = nullptr);
    void close();
    bool isOpen() const { return m_open; }
    QString path() const { return m_path; }
    QString fileName() const;
    int entryCount() const { return m_entries.size(); }
    const QVector<PakEntry> &entries() const { return m_entries; }
    QByteArray extract(int index) const;
    int findEntry(const QString &name) const;

private:
    bool m_open = false;
    QString m_path;
    QByteArray m_data;
    QVector<PakEntry> m_entries;
};
