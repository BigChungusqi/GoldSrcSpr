#include "i18n.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLocale>
#include <QSettings>

namespace {
QString normalizeLocale(const QString &s)
{
    QString t = s.trimmed().toLower();
    t.replace(QLatin1Char('-'), QLatin1Char('_'));
    return t;
}
} // namespace

I18n &I18n::instance()
{
    static I18n inst;
    return inst;
}

I18n::I18n()
{
}

QString I18n::configPath() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("GoldSrcSpr.ini"));
}

QString I18n::primaryLangDir() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("lang"));
}

QString I18n::langDir(bool create) const
{
    const QString dir = primaryLangDir();
    if (create)
        QDir().mkpath(dir);
    return dir;
}

QString I18n::externalPackPath(const QString &code) const
{
    return QDir(primaryLangDir()).filePath(code + QStringLiteral(".json"));
}

bool I18n::parsePack(const QByteArray &data, const QString &fallbackCode, LanguagePack *out, QString *err)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (err)
            *err = QStringLiteral("Invalid JSON: %1").arg(pe.errorString());
        return false;
    }
    const QJsonObject root = doc.object();
    LanguagePack pack;
    pack.code = root.value(QStringLiteral("code")).toString(fallbackCode);
    if (pack.code.isEmpty())
        pack.code = fallbackCode;
    pack.name = root.value(QStringLiteral("name")).toString(pack.code);
    pack.authors = root.value(QStringLiteral("authors")).toString();
    pack.version = root.value(QStringLiteral("version")).toString();
    const QJsonObject strings = root.value(QStringLiteral("strings")).toObject();
    for (auto it = strings.begin(); it != strings.end(); ++it) {
        if (it.value().isString())
            pack.strings.insert(it.key(), it.value().toString());
    }
    *out = pack;
    return true;
}

bool I18n::loadPackFile(const QString &path, LanguagePack *out, QString *err) const
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err)
            *err = QStringLiteral("Cannot open language file: %1").arg(path);
        return false;
    }
    const QByteArray data = f.readAll();
    f.close();
    const QString fallback = QFileInfo(path).completeBaseName();
    return parsePack(data, fallback, out, err);
}

bool I18n::savePackFile(const QString &path, const LanguagePack &pack, QString *err) const
{
    const QFileInfo fi(path);
    QDir().mkpath(fi.absolutePath());
    QJsonObject root;
    root.insert(QStringLiteral("code"), pack.code);
    root.insert(QStringLiteral("name"), pack.name);
    root.insert(QStringLiteral("authors"), pack.authors);
    root.insert(QStringLiteral("version"), pack.version);
    QJsonObject strings;
    for (auto it = pack.strings.constBegin(); it != pack.strings.constEnd(); ++it) {
        if (!it.value().isEmpty())
            strings.insert(it.key(), it.value());
    }
    root.insert(QStringLiteral("strings"), strings);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (err)
            *err = QStringLiteral("Cannot write language file: %1").arg(path);
        return false;
    }
    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    const bool ok = (f.write(data) == data.size());
    f.close();
    if (!ok && err)
        *err = QStringLiteral("Failed to write language file: %1").arg(path);
    return ok;
}

void I18n::loadBuiltinResources()
{
    const QStringList builtins = {QStringLiteral("en"), QStringLiteral("zh_CN")};
    for (const QString &code : builtins) {
        LanguagePack pack;
        QString err;
        if (loadPackFile(QStringLiteral(":/lang/%1.json").arg(code), &pack, &err)) {
            if (pack.code.isEmpty())
                pack.code = code;
            if (!pack.name.isEmpty() || !pack.strings.isEmpty()) {
                m_packs.insert(pack.code, pack);
                m_order.append(pack.code);
            }
        }
    }
    // Guarantee that at least an empty English pack exists.
    if (!m_packs.contains(QStringLiteral("en"))) {
        LanguagePack en;
        en.code = QStringLiteral("en");
        en.name = QStringLiteral("English");
        en.version = QStringLiteral("1.0");
        m_packs.insert(en.code, en);
        m_order.prepend(en.code);
    }
}

void I18n::loadExternalLanguages()
{
    const QDir dir(primaryLangDir());
    if (!dir.exists())
        return;
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const QString &fn : files) {
        LanguagePack pack;
        QString err;
        if (!loadPackFile(dir.filePath(fn), &pack, &err)) {
            continue;
        }
        const QString code = pack.code.isEmpty() ? QFileInfo(fn).completeBaseName() : pack.code;
        pack.code = code;
        if (!m_packs.contains(code))
            m_order.append(code);
        m_packs.insert(code, pack);
    }
}

void I18n::readPersistedLanguage()
{
    QSettings s(configPath(), QSettings::IniFormat);
    const QString saved = s.value(QStringLiteral("CONFIG/Language")).toString();
    if (!saved.isEmpty() && m_packs.contains(saved)) {
        m_current = saved;
        return;
    }
    // No explicit user preference: follow the operating-system UI language.
    detectSystemLanguage(false);
}

void I18n::detectSystemLanguage(bool persist)
{
    const QString sys = systemLanguageCode();
    setLanguage(m_packs.contains(sys) ? sys : QStringLiteral("en"), persist);
}

QString I18n::matchLanguageCode(const QString &locale, const QStringList &codes)
{
    const QString loc = normalizeLocale(locale);
    if (loc.isEmpty() || codes.isEmpty())
        return QString();
    for (const QString &c : codes) {
        if (normalizeLocale(c) == loc)
            return c;
    }
    const QString primary = loc.section(QLatin1Char('_'), 0, 0);
    if (!primary.isEmpty()) {
        for (const QString &c : codes) {
            if (normalizeLocale(c).section(QLatin1Char('_'), 0, 0) == primary)
                return c;
        }
    }
    return QString();
}

QString I18n::systemLocaleName() const
{
    return QLocale::system().name();
}

QString I18n::systemLanguageCode() const
{
    QStringList candidates = QLocale::system().uiLanguages();
    const QString name = QLocale::system().name();
    if (!candidates.contains(name))
        candidates.prepend(name);
    for (const QString &cand : candidates) {
        const QString matched = matchLanguageCode(cand, m_order);
        if (!matched.isEmpty())
            return matched;
    }
    return m_packs.contains(QStringLiteral("en")) ? QStringLiteral("en") : QString();
}

QString I18n::languageName(const QString &code) const
{
    const auto it = m_packs.constFind(code);
    if (it == m_packs.constEnd())
        return code;
    return it.value().name.isEmpty() ? code : it.value().name;
}

void I18n::initialize()
{
    if (m_initialized) {
        setLanguage(m_current, false);
        return;
    }
    m_initialized = true;
    m_packs.clear();
    m_order.clear();
    loadBuiltinResources();
    loadExternalLanguages();
    readPersistedLanguage();
}

void I18n::rescan()
{
    const QString keep = m_current;
    m_packs.clear();
    m_order.clear();
    loadBuiltinResources();
    loadExternalLanguages();
    if (m_packs.contains(keep))
        m_current = keep;
    else if (!m_packs.contains(m_current))
        m_current = QStringLiteral("en");
    emit languagesChanged();
}

QList<LanguageInfo> I18n::languages() const
{
    QList<LanguageInfo> list;
    for (const QString &code : m_order) {
        const LanguagePack &p = m_packs.value(code);
        LanguageInfo li;
        li.code = code;
        li.name = p.name.isEmpty() ? code : p.name;
        li.builtin = !QFileInfo::exists(externalPackPath(code));
        list.append(li);
    }
    return list;
}

QStringList I18n::codes() const
{
    return m_order;
}

bool I18n::hasLanguage(const QString &code) const
{
    return m_packs.contains(code);
}

bool I18n::setLanguage(const QString &code, bool persist)
{
    if (!m_packs.contains(code))
        return false;
    const bool changed = (m_current != code);
    m_current = code;
    if (persist) {
        QSettings s(configPath(), QSettings::IniFormat);
        s.setValue(QStringLiteral("CONFIG/Language"), code);
        s.sync();
    }
    if (changed || persist)
        emit languageChanged();
    return true;
}

QString I18n::currentName() const
{
    const auto it = m_packs.constFind(m_current);
    if (it == m_packs.constEnd())
        return QStringLiteral("English");
    return it.value().name.isEmpty() ? m_current : it.value().name;
}

QString I18n::text(const QString &source) const
{
    const auto cur = m_packs.constFind(m_current);
    if (cur != m_packs.constEnd()) {
        const auto it = cur.value().strings.constFind(source);
        if (it != cur.value().strings.constEnd() && !it.value().isEmpty())
            return it.value();
    }
    const auto en = m_packs.constFind(QStringLiteral("en"));
    if (en != m_packs.constEnd()) {
        const auto it = en.value().strings.constFind(source);
        if (it != en.value().strings.constEnd() && !it.value().isEmpty())
            return it.value();
    }
    return source;
}

QString I18n::englishText(const QString &source) const
{
    const auto en = m_packs.constFind(QStringLiteral("en"));
    if (en != m_packs.constEnd()) {
        const auto it = en.value().strings.constFind(source);
        if (it != en.value().strings.constEnd() && !it.value().isEmpty())
            return it.value();
    }
    return source;
}

LanguagePack I18n::englishPack() const
{
    return m_packs.value(QStringLiteral("en"));
}

bool I18n::languagePack(const QString &code, LanguagePack *out) const
{
    const auto it = m_packs.constFind(code);
    if (it == m_packs.constEnd())
        return false;
    *out = it.value();
    return true;
}

void I18n::notifyExternalChanged()
{
    rescan();
    emit languageChanged();
}

QString T(const char *source)
{
    return I18n::instance().text(QString::fromUtf8(source));
}
