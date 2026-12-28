#pragma once

#include "i18n.h"

#include <QDialog>
#include <QMap>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

// "Language Maker": interactive editor for language pack JSON files.
class LanguageMaker : public QDialog
{
    Q_OBJECT
public:
    explicit LanguageMaker(QWidget *parent = nullptr);

private slots:
    void onLanguageSelected(int index);
    void onNewLanguage();
    void onDeleteLanguage();
    void onSearchChanged();
    void onRowChanged();
    void onApply();
    void onCopySource();
    void onClear();
    void onSaveFile();
    void onSaveAs();
    void onApplyLanguage();

private:
    void reloadLanguages(const QString &selectCode = QString());
    void loadPackIntoEditor(const LanguagePack &pack, const QString &path, bool isNew);
    void rebuildTable();
    void applyFilter();
    void refreshStatus();
    void setMetaEnabled(bool enabled);
    bool gatherMeta();
    bool validateCode(const QString &code);
    QString selectedKey() const;

    LanguagePack m_pack;
    QString m_path; // external JSON path (empty for new / untouched builtin)
    QStringList m_keys;
    QMap<QString, QString> m_english;
    bool m_isNew = false;
    bool m_loading = false;

    QComboBox *m_langCombo = nullptr;
    QPushButton *m_btnNew = nullptr;
    QPushButton *m_btnDelete = nullptr;
    QLineEdit *m_edCode = nullptr;
    QLineEdit *m_edName = nullptr;
    QLineEdit *m_edAuthors = nullptr;
    QLineEdit *m_edVersion = nullptr;
    QLineEdit *m_search = nullptr;
    QCheckBox *m_onlyMissing = nullptr;
    QTableWidget *m_table = nullptr;
    QPlainTextEdit *m_source = nullptr;
    QPlainTextEdit *m_trans = nullptr;
    QPushButton *m_btnApplyRow = nullptr;
    QPushButton *m_btnCopy = nullptr;
    QPushButton *m_btnClear = nullptr;
    QPushButton *m_btnSave = nullptr;
    QPushButton *m_btnSaveAs = nullptr;
    QPushButton *m_btnApplyLang = nullptr;
    QPushButton *m_btnClose = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_lblLanguage = nullptr;
    QLabel *m_lblCode = nullptr;
    QLabel *m_lblName = nullptr;
    QLabel *m_lblAuthors = nullptr;
    QLabel *m_lblVersion = nullptr;
    QLabel *m_lblSource = nullptr;
    QLabel *m_lblTrans = nullptr;
};
