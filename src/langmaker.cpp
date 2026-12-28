#include "langmaker.h"
#include "i18n.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QVBoxLayout>

LanguageMaker::LanguageMaker(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(T("Language Maker"));
    resize(900, 620);
    setMinimumSize(760, 500);

    m_english = I18n::instance().englishPack().strings;

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 8, 10, 8);
    root->setSpacing(6);

    // Language selector row.
    auto *top = new QHBoxLayout();
    m_lblLanguage = new QLabel(T("Language:"), this);
    m_langCombo = new QComboBox(this);
    m_langCombo->setMinimumWidth(220);
    m_btnNew = new QPushButton(T("&New language"), this);
    m_btnDelete = new QPushButton(T("&Delete file"), this);
    m_btnDelete->setToolTip(T("Delete external language file from the program lang folder"));
    top->addWidget(m_lblLanguage);
    top->addWidget(m_langCombo, 1);
    top->addWidget(m_btnNew);
    top->addWidget(m_btnDelete);
    root->addLayout(top);

    // Metadata.
    auto *meta = new QGridLayout();
    meta->setHorizontalSpacing(6);
    meta->setVerticalSpacing(3);
    m_lblCode = new QLabel(T("Code:"), this);
    m_lblName = new QLabel(T("Display name:"), this);
    m_lblAuthors = new QLabel(T("Authors:"), this);
    m_lblVersion = new QLabel(T("Version:"), this);
    m_edCode = new QLineEdit(this);
    m_edCode->setPlaceholderText(T("e.g. fr, de, zh_CN"));
    m_edName = new QLineEdit(this);
    m_edAuthors = new QLineEdit(this);
    m_edVersion = new QLineEdit(this);
    meta->addWidget(m_lblCode, 0, 0);
    meta->addWidget(m_edCode, 0, 1);
    meta->addWidget(m_lblName, 0, 2);
    meta->addWidget(m_edName, 0, 3);
    meta->addWidget(m_lblAuthors, 1, 0);
    meta->addWidget(m_edAuthors, 1, 1);
    meta->addWidget(m_lblVersion, 1, 2);
    meta->addWidget(m_edVersion, 1, 3);
    meta->setColumnStretch(1, 1);
    meta->setColumnStretch(3, 1);
    root->addLayout(meta);

    // Search / filter row.
    auto *filterRow = new QHBoxLayout();
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(T("Search source or translation..."));
    m_onlyMissing = new QCheckBox(T("Only untranslated entries"), this);
    filterRow->addWidget(m_search, 1);
    filterRow->addWidget(m_onlyMissing);
    root->addLayout(filterRow);

    // Table + editor split.
    auto *body = new QHBoxLayout();
    body->setSpacing(8);
    m_table = new QTableWidget(this);
    m_table->setColumnCount(2);
    m_table->setHorizontalHeaderLabels({T("Source (English)"), T("Translation")});
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    body->addWidget(m_table, 3);

    auto *editPanel = new QVBoxLayout();
    editPanel->setSpacing(4);
    m_lblSource = new QLabel(T("Source text:"), this);
    m_source = new QPlainTextEdit(this);
    m_source->setReadOnly(true);
    m_source->setMaximumHeight(120);
    m_lblTrans = new QLabel(T("Translation:"), this);
    m_trans = new QPlainTextEdit(this);
    m_trans->setMaximumHeight(150);
    auto *editBtns = new QHBoxLayout();
    m_btnCopy = new QPushButton(T("Copy source"), this);
    m_btnClear = new QPushButton(T("Clear"), this);
    m_btnApplyRow = new QPushButton(T("&Apply translation"), this);
    editBtns->addWidget(m_btnCopy);
    editBtns->addWidget(m_btnClear);
    editBtns->addStretch(1);
    editBtns->addWidget(m_btnApplyRow);
    auto *help = new QLabel(T("Tip: keep placeholders such as %1, %2, %d unchanged. Empty translation falls back to English."), this);
    help->setWordWrap(true);
    editPanel->addWidget(m_lblSource);
    editPanel->addWidget(m_source);
    editPanel->addWidget(m_lblTrans);
    editPanel->addWidget(m_trans);
    editPanel->addLayout(editBtns);
    editPanel->addWidget(help);
    editPanel->addStretch(1);
    body->addLayout(editPanel, 2);
    root->addLayout(body, 1);

    // Bottom bar.
    auto *bottom = new QHBoxLayout();
    m_status = new QLabel(this);
    m_btnSave = new QPushButton(T("&Save file"), this);
    m_btnSaveAs = new QPushButton(T("Save &As..."), this);
    m_btnApplyLang = new QPushButton(T("Apply language"), this);
    m_btnApplyLang->setToolTip(T("Save to the program lang folder and switch the interface to this language"));
    m_btnClose = new QPushButton(T("&Close"), this);
    bottom->addWidget(m_status, 1);
    bottom->addWidget(m_btnSave);
    bottom->addWidget(m_btnSaveAs);
    bottom->addWidget(m_btnApplyLang);
    bottom->addWidget(m_btnClose);
    root->addLayout(bottom);

    connect(m_langCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LanguageMaker::onLanguageSelected);
    connect(m_btnNew, &QPushButton::clicked, this, &LanguageMaker::onNewLanguage);
    connect(m_btnDelete, &QPushButton::clicked, this, &LanguageMaker::onDeleteLanguage);
    connect(m_search, &QLineEdit::textChanged, this, &LanguageMaker::onSearchChanged);
    connect(m_onlyMissing, &QCheckBox::toggled, this, &LanguageMaker::onSearchChanged);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &LanguageMaker::onRowChanged);
    connect(m_btnApplyRow, &QPushButton::clicked, this, &LanguageMaker::onApply);
    connect(m_btnCopy, &QPushButton::clicked, this, &LanguageMaker::onCopySource);
    connect(m_btnClear, &QPushButton::clicked, this, &LanguageMaker::onClear);
    connect(m_btnSave, &QPushButton::clicked, this, &LanguageMaker::onSaveFile);
    connect(m_btnSaveAs, &QPushButton::clicked, this, &LanguageMaker::onSaveAs);
    connect(m_btnApplyLang, &QPushButton::clicked, this, &LanguageMaker::onApplyLanguage);
    connect(m_btnClose, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_trans, &QPlainTextEdit::textChanged, this, [this]() {
        if (!m_loading)
            m_btnApplyRow->setEnabled(!selectedKey().isEmpty());
    });

    reloadLanguages(I18n::instance().currentCode());
}

void LanguageMaker::reloadLanguages(const QString &selectCode)
{
    m_loading = true;
    m_langCombo->clear();
    const QList<LanguageInfo> langs = I18n::instance().languages();
    int sel = -1;
    for (int i = 0; i < langs.size(); ++i) {
        const LanguageInfo &li = langs.at(i);
        m_langCombo->addItem(QStringLiteral("%1 (%2)").arg(li.name, li.code), li.code);
        if (li.code == selectCode)
            sel = i;
    }
    m_langCombo->setCurrentIndex(sel);
    m_loading = false;
    if (sel >= 0)
        onLanguageSelected(sel);
}

void LanguageMaker::setMetaEnabled(bool enabled)
{
    m_edCode->setEnabled(enabled);
    m_edName->setEnabled(true);
    m_edAuthors->setEnabled(true);
    m_edVersion->setEnabled(true);
    m_btnDelete->setEnabled(enabled && !m_isNew && !m_path.isEmpty());
}

void LanguageMaker::loadPackIntoEditor(const LanguagePack &pack, const QString &path, bool isNew)
{
    m_loading = true;
    m_pack = pack;
    m_path = path;
    m_isNew = isNew;
    m_edCode->setText(pack.code);
    m_edName->setText(pack.name);
    m_edAuthors->setText(pack.authors);
    m_edVersion->setText(pack.version);
    // Built-in packs cannot change their code (copy-on-save creates an override).
    m_edCode->setEnabled(isNew);
    m_btnDelete->setEnabled(!isNew && !path.isEmpty());
    m_loading = false;
    rebuildTable();
}

bool LanguageMaker::validateCode(const QString &code)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_\\-]{2,20}$"));
    return re.match(code).hasMatch();
}

void LanguageMaker::rebuildTable()
{
    m_keys.clear();
    m_keys = m_english.keys();
    for (auto it = m_pack.strings.constBegin(); it != m_pack.strings.constEnd(); ++it) {
        if (!m_keys.contains(it.key()))
            m_keys.append(it.key());
    }
    std::sort(m_keys.begin(), m_keys.end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });

    m_loading = true;
    m_table->clearContents();
    m_table->setRowCount(m_keys.size());
    for (int row = 0; row < m_keys.size(); ++row) {
        const QString &key = m_keys.at(row);
        const QString src = m_english.value(key, key);
        const QString tr = m_pack.strings.value(key);
        auto *srcItem = new QTableWidgetItem(src);
        srcItem->setToolTip(src);
        srcItem->setData(Qt::UserRole, key);
        auto *trItem = new QTableWidgetItem(tr);
        trItem->setToolTip(tr);
        if (tr.isEmpty()) {
            trItem->setForeground(QColor(0x90, 0x90, 0x90));
            trItem->setText(QStringLiteral("<%1>").arg(T("untranslated")));
        }
        m_table->setItem(row, 0, srcItem);
        m_table->setItem(row, 1, trItem);
    }
    m_loading = false;
    m_source->clear();
    m_trans->clear();
    m_btnApplyRow->setEnabled(false);
    applyFilter();
    refreshStatus();
    if (m_table->rowCount() > 0)
        m_table->selectRow(0);
}

void LanguageMaker::applyFilter()
{
    const QString needle = m_search->text().trimmed();
    const bool onlyMissing = m_onlyMissing->isChecked();
    for (int row = 0; row < m_table->rowCount(); ++row) {
        const QString key = m_table->item(row, 0)->data(Qt::UserRole).toString();
        const bool missing = m_pack.strings.value(key).isEmpty();
        bool show = true;
        if (onlyMissing && !missing)
            show = false;
        if (show && !needle.isEmpty()) {
            const QString src = m_english.value(key, key);
            const QString tr = m_pack.strings.value(key);
            if (!src.contains(needle, Qt::CaseInsensitive) && !tr.contains(needle, Qt::CaseInsensitive))
                show = false;
        }
        m_table->setRowHidden(row, !show);
    }
}

void LanguageMaker::refreshStatus()
{
    int translated = 0;
    for (const QString &key : m_keys) {
        if (!m_pack.strings.value(key).isEmpty())
            ++translated;
    }
    const int total = m_keys.size();
    const int pct = total > 0 ? (translated * 100 / total) : 0;
    const QString code = m_edCode->text().trimmed();
    m_status->setText(T("Translated: %1 / %2 (%3%)   Code: %4").arg(translated).arg(total).arg(pct).arg(code.isEmpty() ? QStringLiteral("-") : code));
}

void LanguageMaker::onSearchChanged()
{
    applyFilter();
}

QString LanguageMaker::selectedKey() const
{
    const QList<QTableWidgetItem *> sel = m_table->selectedItems();
    if (sel.isEmpty())
        return QString();
    const int row = sel.first()->row();
    QTableWidgetItem *it = m_table->item(row, 0);
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void LanguageMaker::onRowChanged()
{
    if (m_loading)
        return;
    const QString key = selectedKey();
    if (key.isEmpty()) {
        m_source->clear();
        m_trans->clear();
        m_btnApplyRow->setEnabled(false);
        return;
    }
    m_source->setPlainText(m_english.value(key, key));
    m_trans->setPlainText(m_pack.strings.value(key));
    m_btnApplyRow->setEnabled(true);
}

void LanguageMaker::onCopySource()
{
    const QString key = selectedKey();
    if (key.isEmpty())
        return;
    m_trans->setPlainText(m_english.value(key, key));
}

void LanguageMaker::onClear()
{
    m_trans->clear();
}

void LanguageMaker::onApply()
{
    const QString key = selectedKey();
    if (key.isEmpty())
        return;
    const QString text = m_trans->toPlainText();
    if (text.isEmpty())
        m_pack.strings.remove(key);
    else
        m_pack.strings.insert(key, text);
    // Update the table cell without rebuilding everything (keeps selection/filter).
    const int row = m_table->currentRow();
    if (row >= 0 && m_table->item(row, 0) && m_table->item(row, 0)->data(Qt::UserRole).toString() == key) {
        auto *trItem = m_table->item(row, 1);
        trItem->setText(text.isEmpty() ? QStringLiteral("<%1>").arg(T("untranslated")) : text);
        trItem->setToolTip(text);
        trItem->setForeground(text.isEmpty() ? QColor(0x90, 0x90, 0x90) : QColor(0, 0, 0));
    }
    refreshStatus();
    applyFilter();
}

void LanguageMaker::onLanguageSelected(int index)
{
    if (m_loading || index < 0)
        return;
    const QString code = m_langCombo->itemData(index).toString();
    if (code.isEmpty())
        return;
    LanguagePack pack;
    if (!I18n::instance().languagePack(code, &pack))
        return;
    const QString ext = I18n::instance().externalPackPath(code);
    const QString path = QFileInfo::exists(ext) ? ext : QString();
    loadPackIntoEditor(pack, path, false);
}

void LanguageMaker::onNewLanguage()
{
    LanguagePack pack;
    pack.code = QStringLiteral("xx");
    pack.name = QStringLiteral("New language");
    pack.version = QStringLiteral("1.0");
    pack.authors = QStringLiteral("BigChungusqi, deepseek");
    m_loading = true;
    m_langCombo->setCurrentIndex(-1);
    m_loading = false;
    loadPackIntoEditor(pack, QString(), true);
    m_edCode->setFocus();
    m_edCode->selectAll();
}

void LanguageMaker::onDeleteLanguage()
{
    if (m_path.isEmpty())
        return;
    if (QMessageBox::question(this, T("Language Maker"),
                              T("Delete language file:\n%1 ?").arg(QDir::toNativeSeparators(m_path)))
        != QMessageBox::Yes)
        return;
    QFile::remove(m_path);
    I18n::instance().rescan();
    reloadLanguages(I18n::instance().currentCode());
    m_status->setText(T("Language file deleted."));
}

bool LanguageMaker::gatherMeta()
{
    const QString code = m_edCode->text().trimmed();
    const QString name = m_edName->text().trimmed();
    if (!validateCode(code)) {
        QMessageBox::warning(this, T("Language Maker"),
                             T("Language code must be 2-20 characters: letters, digits, '_' or '-'."));
        return false;
    }
    if (name.isEmpty()) {
        QMessageBox::warning(this, T("Language Maker"), T("Display name must not be empty."));
        return false;
    }
    m_pack.code = code;
    m_pack.name = name;
    m_pack.authors = m_edAuthors->text().trimmed();
    m_pack.version = m_edVersion->text().trimmed();
    return true;
}

void LanguageMaker::onSaveFile()
{
    if (!gatherMeta())
        return;
    QString target = m_path;
    if (target.isEmpty())
        target = I18n::instance().externalPackPath(m_pack.code);
    QString err;
    if (!I18n::instance().savePackFile(target, m_pack, &err)) {
        QMessageBox::critical(this, T("Language Maker"), err);
        return;
    }
    m_path = target;
    m_isNew = false;
    m_edCode->setEnabled(false);
    m_btnDelete->setEnabled(true);
    I18n::instance().rescan();
    m_status->setText(T("Saved: %1").arg(QDir::toNativeSeparators(target)));
}

void LanguageMaker::onSaveAs()
{
    if (!gatherMeta())
        return;
    QString target = QFileDialog::getSaveFileName(this, T("Save language file as"),
                                                  QDir(I18n::instance().langDir(true)).filePath(m_pack.code + QStringLiteral(".json")),
                                                  T("Language files (*.json)|*.json"));
    if (target.isEmpty())
        return;
    if (QFileInfo(target).suffix().isEmpty())
        target += QStringLiteral(".json");
    QString err;
    if (!I18n::instance().savePackFile(target, m_pack, &err)) {
        QMessageBox::critical(this, T("Language Maker"), err);
        return;
    }
    m_path = target;
    m_isNew = false;
    m_edCode->setEnabled(false);
    m_btnDelete->setEnabled(true);
    I18n::instance().rescan();
    m_status->setText(T("Saved: %1").arg(QDir::toNativeSeparators(target)));
}

void LanguageMaker::onApplyLanguage()
{
    if (!gatherMeta())
        return;
    const QString target = I18n::instance().externalPackPath(m_pack.code);
    QString err;
    if (!I18n::instance().savePackFile(target, m_pack, &err)) {
        QMessageBox::critical(this, T("Language Maker"), err);
        return;
    }
    I18n::instance().rescan();
    I18n::instance().setLanguage(m_pack.code);
    accept();
}
