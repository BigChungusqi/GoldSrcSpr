#include "pakform.h"
#include "i18n.h"
#include "pakarchive.h"
#include "progressform.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStyle>
#include <QTableWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QString normalizedName(const QString &name)
{
    QString n = name;
    n.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (n.startsWith(QLatin1Char('/')))
        n.remove(0, 1);
    return n;
}

// Format_FileSize (0x00497d6c): "<n> bytes [ <n> kb] [ <n.nn> mb]".
QString formatFileSize(qint64 bytes)
{
    QString out = QStringLiteral("%1 bytes").arg(bytes);
    if (bytes > 1024)
        out += QStringLiteral(" %1 kb").arg((bytes + 1023) / 1024);
    if (bytes > 1024 * 1024)
        out += QStringLiteral(" %1 mb").arg(QString::number(bytes / (1024.0 * 1024.0), 'f', 2));
    return out;
}
} // namespace

PakForm::PakForm(QWidget *parent)
    : QWidget(parent, Qt::Window)
{
    setWindowTitle(T("Pak file exploration"));
    resize(634, 458);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // MainMenu1 from TPAKFORM.dfm: &File and &Object menus.
    m_menuBar = new QMenuBar(this);
    m_fileMenu = m_menuBar->addMenu(T("&File"));
    m_actOpen = m_fileMenu->addAction(T("&Open..."));
    m_fileMenu->addSeparator();
    m_actClose = m_fileMenu->addAction(T("&Close"));
    m_objectMenu = m_menuBar->addMenu(T("&Object"));
    m_actSaveObject = m_objectMenu->addAction(T("&Save object..."));
    m_actExportObjects = m_objectMenu->addAction(T("&Export object(s)..."));
    root->addWidget(m_menuBar);

    auto *bar = new QWidget(this);
    bar->setFixedHeight(31);
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(6, 3, 6, 3);
    barLayout->setSpacing(4);
    m_btnOpen = new QToolButton(bar);
    m_btnOpen->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
    m_btnOpen->setToolTip(T("Open PAK file"));
    m_btnOpen->setFixedSize(26, 24);
    m_btnExport = new QToolButton(bar);
    m_btnExport->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    m_btnExport->setToolTip(T("Export selected files from pak"));
    m_btnExport->setFixedSize(26, 24);
    m_btnClose = new QToolButton(bar);
    m_btnClose->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
    m_btnClose->setToolTip(T("Close Pak exploration window"));
    m_btnClose->setFixedSize(26, 24);
    barLayout->addWidget(m_btnOpen);
    barLayout->addWidget(m_btnExport);
    barLayout->addSpacing(8);
    barLayout->addWidget(m_btnClose);
    barLayout->addStretch(1);
    root->addWidget(bar);

    auto *body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(2);
    m_tree = new QTreeWidget(this);
    m_tree->setHeaderHidden(true);
    m_tree->setFixedWidth(201);
    m_table = new QTableWidget(this);
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({T("Name"), T("Size"), T("Offset")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    body->addWidget(m_tree);
    body->addWidget(m_table, 1);
    root->addLayout(body, 1);

    auto *statusBar = new QWidget(this);
    statusBar->setFixedHeight(22);
    auto *sl = new QHBoxLayout(statusBar);
    sl->setContentsMargins(6, 0, 6, 0);
    m_status = new QLabel(statusBar);
    sl->addWidget(m_status);
    sl->addStretch(1);
    root->addWidget(statusBar);

    connect(m_btnOpen, &QToolButton::clicked, this, &PakForm::openPakRequested);
    connect(m_btnExport, &QToolButton::clicked, this, &PakForm::onExportClicked);
    connect(m_btnClose, &QToolButton::clicked, this, &PakForm::onCloseClicked);
    connect(m_actOpen, &QAction::triggered, this, &PakForm::openPakRequested);
    connect(m_actClose, &QAction::triggered, this, &PakForm::onCloseClicked);
    connect(m_actSaveObject, &QAction::triggered, this, &PakForm::actionSaveAs);
    connect(m_actExportObjects, &QAction::triggered, this, &PakForm::actionExportSelected);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &PakForm::onTreeSelectionChanged);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &PakForm::onTreeDoubleClicked);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &PakForm::onTableSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &PakForm::onTableDoubleClicked);
    connect(m_table, &QTableWidget::customContextMenuRequested, this, &PakForm::showContextMenu);
    connect(&I18n::instance(), &I18n::languageChanged, this, &PakForm::retranslateUi);
}

void PakForm::setArchive(const PakArchive *archive)
{
    m_archive = archive;
    refresh();
}

void PakForm::refresh()
{
    m_tree->clear();
    m_table->clearContents();
    m_table->setRowCount(0);
    m_folderFiles.clear();
    m_currentFolder.clear();
    if (!m_archive || !m_archive->isOpen()) {
        m_status->setText(T("No PAK file opened"));
        return;
    }

    // Group entries by their folder.
    for (const PakEntry &e : m_archive->entries()) {
        const QString n = normalizedName(e.name);
        const int slash = n.lastIndexOf(QLatin1Char('/'));
        const QString folder = slash < 0 ? QString() : n.left(slash);
        m_folderFiles[folder].append(n);
    }

    // Build folder tree.
    auto *root = new QTreeWidgetItem(m_tree);
    root->setText(0, m_archive->fileName());
    root->setData(0, Qt::UserRole, QString());
    root->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));

    QMap<QString, QTreeWidgetItem *> nodes;
    nodes[QString()] = root;

    QStringList folders = m_folderFiles.keys();
    std::sort(folders.begin(), folders.end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    for (const QString &folder : folders) {
        if (folder.isEmpty())
            continue;
        const QStringList parts = folder.split(QLatin1Char('/'), Qt::SkipEmptyParts);
        QString prefix;
        QTreeWidgetItem *parentItem = root;
        for (const QString &part : parts) {
            if (!prefix.isEmpty())
                prefix += QLatin1Char('/');
            prefix += part;
            auto it = nodes.find(prefix);
            if (it == nodes.end()) {
                auto *node = new QTreeWidgetItem(parentItem);
                node->setText(0, part);
                node->setData(0, Qt::UserRole, prefix);
                node->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
                nodes.insert(prefix, node);
                parentItem = node;
            } else {
                parentItem = it.value();
            }
        }
    }
    m_tree->expandAll();
    m_tree->setCurrentItem(root);
    fillTable(QString());
}

void PakForm::fillTable(const QString &folder)
{
    m_currentFolder = folder;
    m_table->setRowCount(0);
    if (!m_archive)
        return;
    const QStringList files = m_folderFiles.value(folder);
    m_table->setRowCount(files.size());
    for (int row = 0; row < files.size(); ++row) {
        const QString full = files.at(row);
        const int slash = full.lastIndexOf(QLatin1Char('/'));
        const QString base = slash < 0 ? full : full.mid(slash + 1);
        const int idx = m_archive->findEntry(full);
        auto *nameItem = new QTableWidgetItem(base);
        nameItem->setData(Qt::UserRole, idx);
        nameItem->setData(Qt::UserRole + 1, full);
        m_table->setItem(row, 0, nameItem);
        if (idx >= 0) {
            const PakEntry &e = m_archive->entries().at(idx);
            auto *sizeItem = new QTableWidgetItem(QString::number(e.size));
            sizeItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, 1, sizeItem);
            auto *offItem = new QTableWidgetItem(QStringLiteral("0x%1").arg(e.offset, 0, 16));
            m_table->setItem(row, 2, offItem);
        }
    }
    onTableSelectionChanged();
}

void PakForm::onTreeSelectionChanged()
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if (!item)
        return;
    fillTable(item->data(0, Qt::UserRole).toString());
}

void PakForm::onTreeDoubleClicked(QTreeWidgetItem *item, int)
{
    if (!item || !m_archive)
        return;
    const QString folder = item->data(0, Qt::UserRole).toString();
    // TPakForm_TreeDblClick: open the sprite for the clicked tree node
    // and close the PAK exploration window.
    const QString prefix = folder.isEmpty() ? QString() : folder + QLatin1Char('/');
    QStringList candidates;
    for (auto it = m_folderFiles.constBegin(); it != m_folderFiles.constEnd(); ++it) {
        if (!prefix.isEmpty() && it.key() != folder && !it.key().startsWith(prefix))
            continue;
        for (const QString &f : it.value()) {
            if (f.endsWith(QStringLiteral(".spr"), Qt::CaseInsensitive))
                candidates.append(f);
        }
    }
    std::sort(candidates.begin(), candidates.end());
    if (candidates.isEmpty())
        return;
    emit openEntryRequested(candidates.first());
    emit closePakRequested();
}

void PakForm::onTableSelectionChanged()
{
    if (!m_archive) {
        m_status->setText(QString());
        return;
    }
    const QModelIndexList sel = m_table->selectionModel()
                                    ? m_table->selectionModel()->selectedRows()
                                    : QModelIndexList();
    const QString folder = m_currentFolder.isEmpty() ? T("directory") : m_currentFolder;
    QString text = T("Folder: %1").arg(folder);
    text += QStringLiteral("   ") + T("Entries: %1      Selected: %2")
                                        .arg(m_archive->entryCount())
                                        .arg(sel.size());
    // TreeClick / Format_FileSize: summarize folder bytes and selected entry size.
    text += QStringLiteral("   ") + T("Folder size: %1").arg(formatFileSize(folderSize(m_currentFolder)));
    if (sel.size() == 1) {
        QTableWidgetItem *it = m_table->item(sel.first().row(), 0);
        const int idx = it ? it->data(Qt::UserRole).toInt() : -1;
        if (idx >= 0 && idx < m_archive->entryCount())
            text += QStringLiteral("   ") + T("Selected size: %1")
                                                .arg(formatFileSize(m_archive->entries().at(idx).size));
    }
    m_status->setText(text);
}

void PakForm::onTableDoubleClicked()
{
    const int idx = currentEntry();
    if (idx >= 0 && m_archive)
        emit openEntryRequested(m_archive->entries().at(idx).name);
}

void PakForm::onExportClicked()
{
    actionExportSelected();
}

void PakForm::onCloseClicked()
{
    hide();
}

void PakForm::closeEvent(QCloseEvent *event)
{
    event->ignore();
    hide();
}

QList<int> PakForm::selectedEntries() const
{
    QList<int> list;
    if (!m_table->selectionModel())
        return list;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    for (const QModelIndex &mi : rows) {
        QTableWidgetItem *it = m_table->item(mi.row(), 0);
        if (it) {
            const int idx = it->data(Qt::UserRole).toInt();
            if (idx >= 0)
                list.append(idx);
        }
    }
    std::sort(list.begin(), list.end());
    return list;
}

int PakForm::currentEntry() const
{
    QTableWidgetItem *it = m_table->item(m_table->currentRow(), 0);
    return it ? it->data(Qt::UserRole).toInt() : -1;
}

qint64 PakForm::folderSize(const QString &folder) const
{
    if (!m_archive)
        return 0;
    const QString prefix = folder.isEmpty() ? QString() : folder + QLatin1Char('/');
    qint64 total = 0;
    for (const PakEntry &e : m_archive->entries()) {
        const QString n = normalizedName(e.name);
        if (prefix.isEmpty() || n.startsWith(prefix))
            total += e.size;
    }
    return total;
}

bool PakForm::extractToFile(int entryIndex, const QString &path) const
{
    if (!m_archive)
        return false;
    const QByteArray data = m_archive->extract(entryIndex);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const qint64 n = f.write(data);
    f.close();
    return n == data.size();
}

void PakForm::showContextMenu(const QPoint &pos)
{
    const QModelIndex mi = m_table->indexAt(pos);
    if (!mi.isValid())
        return;
    if (!m_table->selectionModel()->isRowSelected(mi.row(), QModelIndex()))
        m_table->selectRow(mi.row());
    QMenu menu(this);
    m_ctxOpen = menu.addAction(T("&Open (only .spr)"));
    m_ctxSave = menu.addAction(T("&Save object..."));
    m_ctxExport = menu.addAction(T("&Export object(s)..."));
    QAction *chosen = menu.exec(m_table->viewport()->mapToGlobal(pos));
    if (chosen == m_ctxOpen)
        actionOpen();
    else if (chosen == m_ctxSave)
        actionSaveAs();
    else if (chosen == m_ctxExport)
        actionExportSelected();
}

void PakForm::actionOpen()
{
    const int idx = currentEntry();
    if (idx >= 0 && m_archive)
        emit openEntryRequested(m_archive->entries().at(idx).name);
}

void PakForm::actionSaveAs()
{
    if (!m_archive)
        return;
    const int idx = currentEntry();
    if (idx < 0)
        return;
    const PakEntry &e = m_archive->entries().at(idx);
    const QString base = QFileInfo(normalizedName(e.name)).fileName();
    const QString path = QFileDialog::getSaveFileName(this, T("Save object as"), base);
    if (path.isEmpty())
        return;
    if (!extractToFile(idx, path))
        QMessageBox::critical(this, T("Error"), T("Failed to write %1").arg(path));
}

void PakForm::actionExportSelected()
{
    if (!m_archive)
        return;
    QList<int> entries = selectedEntries();
    if (entries.isEmpty()) {
        QMessageBox::information(this, T("PAK file exploration"),
                                 T("Select files to export first."));
        return;
    }
    const QString dir = QFileDialog::getExistingDirectory(this, T("Export selected files"));
    if (dir.isEmpty())
        return;
    exportSelectedTo(dir);
}

bool PakForm::exportSelectedTo(const QString &dir, bool notify)
{
    if (!m_archive)
        return false;
    const QList<int> entries = selectedEntries();
    if (entries.isEmpty()) {
        if (notify)
            QMessageBox::information(this, T("PAK file exploration"),
                                     T("Select files to export first."));
        return false;
    }
    if (dir.isEmpty())
        return false;

    // TPakForm_itmExportObjectsClick: ProgressForm_Start / SetText / Finish.
    ProgressForm *pf = ProgressForm::instance();
    pf->start(entries.size(), T("Exporting files from pack..."));

    int fail = 0;
    int done = 0;
    bool canceled = false;
    const QDir outDir(dir);
    for (int idx : entries) {
        if (pf->isCanceled()) {
            canceled = true;
            break;
        }
        const PakEntry &e = m_archive->entries().at(idx);
        const QString rel = normalizedName(e.name);
        const QString targetPath = outDir.filePath(rel);
        QDir().mkpath(QFileInfo(targetPath).absolutePath());
        const QString info = T("Extracting %1 to %2").arg(e.name, targetPath);
        m_status->setText(info);
        pf->setText(info);
        if (pf->isCanceled()) {
            canceled = true;
            break;
        }
        if (extractToFile(idx, targetPath))
            ++done;
        else
            ++fail;
    }
    canceled = canceled || pf->isCanceled();
    pf->finish();

    if (notify) {
        if (canceled) {
            QMessageBox::information(this, T("Export"),
                                     T("Export canceled after %1 file(s).").arg(done));
        } else if (fail > 0) {
            QMessageBox::warning(this, T("Export"),
                                 T("Failed to export %1 file(s).").arg(fail));
        } else {
            QMessageBox::information(this, T("Export"),
                                     T("Exported %1 file(s).").arg(done));
        }
    }
    onTableSelectionChanged();
    return !canceled && fail == 0;
}

void PakForm::retranslateUi()
{
    setWindowTitle(T("Pak file exploration"));
    if (m_fileMenu) m_fileMenu->setTitle(T("&File"));
    if (m_objectMenu) m_objectMenu->setTitle(T("&Object"));
    if (m_actOpen) m_actOpen->setText(T("&Open..."));
    if (m_actClose) m_actClose->setText(T("&Close"));
    if (m_actSaveObject) m_actSaveObject->setText(T("&Save object..."));
    if (m_actExportObjects) m_actExportObjects->setText(T("&Export object(s)..."));
    if (m_ctxOpen) m_ctxOpen->setText(T("&Open (only .spr)"));
    if (m_ctxSave) m_ctxSave->setText(T("&Save object..."));
    if (m_ctxExport) m_ctxExport->setText(T("&Export object(s)..."));
    if (m_btnOpen) m_btnOpen->setToolTip(T("Open PAK file"));
    if (m_btnExport) m_btnExport->setToolTip(T("Export selected files from pak"));
    if (m_btnClose) m_btnClose->setToolTip(T("Close Pak exploration window"));
    if (m_table)
        m_table->setHorizontalHeaderLabels({T("Name"), T("Size"), T("Offset")});
    onTableSelectionChanged();
}
