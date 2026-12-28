#pragma once

#include <QMap>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QWidget>

class PakArchive;
class QAction;
class QLabel;
class QMenu;
class QMenuBar;
class QTableWidget;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

// "Pak file exploration" window: folder tree on the left, file list on the right.
class PakForm : public QWidget
{
    Q_OBJECT
public:
    explicit PakForm(QWidget *parent = nullptr);
    void setArchive(const PakArchive *archive);
    void refresh();
    bool exportSelectedTo(const QString &dir, bool notify = true);

signals:
    void openPakRequested();
    void openEntryRequested(const QString &entryName);
    void closePakRequested();

protected:
    void closeEvent(class QCloseEvent *event) override;

private slots:
    void onTreeSelectionChanged();
    void onTreeDoubleClicked(QTreeWidgetItem *item, int column);
    void onTableSelectionChanged();
    void onTableDoubleClicked();
    void onExportClicked();
    void onCloseClicked();
    void showContextMenu(const QPoint &pos);
    void actionOpen();
    void actionSaveAs();
    void actionExportSelected();
    void retranslateUi();

private:
    void buildTree();
    void fillTable(const QString &folder);
    QList<int> selectedEntries() const;
    int currentEntry() const;
    qint64 folderSize(const QString &folder) const;
    bool extractToFile(int entryIndex, const QString &path) const;

    const PakArchive *m_archive = nullptr;
    QMenuBar *m_menuBar = nullptr;
    QMenu *m_fileMenu = nullptr;
    QMenu *m_objectMenu = nullptr;
    QAction *m_actOpen = nullptr;
    QAction *m_actClose = nullptr;
    QAction *m_actSaveObject = nullptr;
    QAction *m_actExportObjects = nullptr;
    QAction *m_ctxOpen = nullptr;
    QAction *m_ctxSave = nullptr;
    QAction *m_ctxExport = nullptr;
    QToolButton *m_btnOpen = nullptr;
    QToolButton *m_btnExport = nullptr;
    QToolButton *m_btnClose = nullptr;
    QTreeWidget *m_tree = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_status = nullptr;
    QMap<QString, QStringList> m_folderFiles; // folder path -> entry names
    QString m_currentFolder;
};
