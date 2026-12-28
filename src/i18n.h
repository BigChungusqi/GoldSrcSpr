#pragma once

#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

struct LanguageInfo
{
    QString code;
    QString name;
    bool builtin = false;
};

struct LanguagePack
{
    QString code;
    QString name;
    QString authors;
    QString version;
    QMap<QString, QString> strings; // source English text -> localized text
};

// Lightweight runtime localization. Source (English) text is used as the lookup key;
// language packs are JSON files stored in resources (en, zh_CN) and in <appDir>/lang/*.json.
class I18n : public QObject
{
    Q_OBJECT
public:
    static I18n &instance();

    void initialize();
    void rescan();

    QList<LanguageInfo> languages() const;
    QStringList codes() const;
    bool hasLanguage(const QString &code) const;

    bool setLanguage(const QString &code, bool persist = true);
    QString currentCode() const { return m_current; }
    QString currentName() const;
    QString languageName(const QString &code) const;

    // Operating-system UI language detection and mapping to available packs.
    QString systemLocaleName() const;
    QString systemLanguageCode() const;
    static QString matchLanguageCode(const QString &locale, const QStringList &codes);
    void detectSystemLanguage(bool persist = false);

    QString text(const QString &source) const;
    QString englishText(const QString &source) const;

    LanguagePack englishPack() const;
    bool languagePack(const QString &code, LanguagePack *out) const;
    bool loadPackFile(const QString &path, LanguagePack *out, QString *err = nullptr) const;
    bool savePackFile(const QString &path, const LanguagePack &pack, QString *err = nullptr) const;

    QString primaryLangDir() const;
    QString langDir(bool create = false) const;
    QString externalPackPath(const QString &code) const;
    void notifyExternalChanged();

signals:
    void languageChanged();
    void languagesChanged();

private:
    I18n();
    void loadBuiltinResources();
    void loadExternalLanguages();
    void readPersistedLanguage();
    QString configPath() const;
    static bool parsePack(const QByteArray &data, const QString &fallbackCode, LanguagePack *out, QString *err);

    QMap<QString, LanguagePack> m_packs;
    QStringList m_order;
    QString m_current = QStringLiteral("en");
    bool m_initialized = false;
};

// Translates a UI source string into the current language (falls back to English).
QString T(const char *source);
