#pragma once

#include "sprformat.h"
#include "pakarchive.h"

#include <QMainWindow>
#include <QStringList>
#include <QStyle>

class QAction;
class QComboBox;
class QGroupBox;
class QLabel;
class QListWidget;
class QMenu;
class QProgressBar;
class QTimer;
class QToolButton;
class QToolBar;
class QWidgetAction;
class FramePopupHeader;
class ImageCanvas;
class PakForm;

// Main window "GoldSrcSpr" (reverse-engineered from SprExplorer.exe TSpriteExplorer).
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    bool loadFile(const QString &path, bool addRecent = true);
    bool openPakPath(const QString &path);

    // StatusBar TNotebook pages: 0 = "loading", 1 = "default".
    void setLoadingPage(bool active, int percent = 0);
    int statusPageIndex() const;

protected:
    bool event(QEvent *event) override;
    void resizeEvent(class QResizeEvent *event) override;

private slots:
    void onNewSprite();
    void onOpenSprite();
    void onReset();
    void onShowPalette();
    void onNext();
    void onPrev();
    void onOpenPak();
    void onClosePak();
    void onShowPakWindow();
    void onCopy();
    void onSelectAll();
    void onSelectNone();
    void onInvertSelection();
    void onConfig();
    void onExportBmpSingle();
    void onExportTgaSingle();
    void onExportGifMulti();
    void onExportBmpMulti();
    void onExportQc();
    void onExportGifSeq();
    void onZoomActual();
    void onZoomFit();
    void onFullPreview();
    void onAbout();
    void onExit();
    void onComboActivated(int index);
    void onFrameRowChanged(int row);
    void onAnimTick();
    void onClearRecents();
    void onPakOpenRequested();
    void onPakEntryRequested(const QString &entryName);
    void onPakCloseWindowRequested();
    void onLanguageMaker();
    void onOpenLangFolder();
    void onFrameListContextMenu(const QPoint &pos);
    void prepareFramePopup(int frameIndex);

private:
    QAction *makeAction(const QString &text, const QString &iconKind, const QString &shortcut,
                        const QString &tip, void (MainWindow::*slot)());
    QAction *makePlainAction(const QString &text, const QString &tip, void (MainWindow::*slot)());

    void buildUi();
    void buildActions();
    void buildMenus();
    void buildToolBar();
    void buildCentral();
    void buildFramePopup();

    void applyLoadedSprite();
    bool loadPakEntry(const QString &entryName);
    void clearSprite();
    void refreshFolderCombo();
    void refreshPakCombo(const QString &currentEntry);
    void updateInfoPanel();
    void updateActions();
    void setZoomMode(int mode);
    int currentFrame() const;
    QVector<int> selectedFrames() const;
    QString defaultExportDir() const;
    QString defaultBaseName() const;

    void retranslateUi();
    void rebuildLanguageMenu();
    void loadConfig();
    void writeConfig();
    void addRecentSpr(const QString &path);
    void addRecentPak(const QString &path);
    void rebuildRecentMenus();
    QString iniPath() const;

    // State
    SprFile m_spr;
    bool m_hasSprite = false;
    bool m_fromPak = false;
    QString m_currentPakEntry;
    QString m_currentDir;
    QString m_currentDisplay;
    QString m_lastDir;
    int m_previewFrame = 0;
    int m_zoomMode = 1; // 1 = actual size, 0 = fit area

    PakArchive m_pak;
    bool m_pakLoaded = false;
    PakForm *m_pakForm = nullptr;

    QStringList m_recentSpr;
    QStringList m_recentPak;

    // Widgets
    QListWidget *m_frameList = nullptr;
    ImageCanvas *m_preview = nullptr;
    QGroupBox *m_infoGroup = nullptr;
    QLabel *m_infoType = nullptr;
    QLabel *m_infoFormat = nullptr;
    QLabel *m_infoDims = nullptr;
    QLabel *m_infoFrames = nullptr;
    QLabel *m_infoBound = nullptr;
    QComboBox *m_combo = nullptr;
    QWidget *m_loadingWidget = nullptr;
    QLabel *m_loadingLabel = nullptr;
    QProgressBar *m_loadingBar = nullptr;
    QLabel *m_hintLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QTimer *m_animTimer = nullptr;
    QToolButton *m_btnZoomActual = nullptr;
    QToolButton *m_btnZoomStretch = nullptr;
    QToolButton *m_btnFullPreview = nullptr;
    QGroupBox *m_previewGroup = nullptr;
    QToolBar *m_toolbar = nullptr;
    QLabel *m_lblType = nullptr;
    QLabel *m_lblFormat = nullptr;
    QLabel *m_lblDims = nullptr;
    QLabel *m_lblFrames = nullptr;
    QLabel *m_lblBound = nullptr;

    QStringList m_comboData;
    bool m_comboPakMode = false;

    // Actions
    QAction *m_actNew = nullptr;
    QAction *m_actOpen = nullptr;
    QAction *m_actReset = nullptr;
    QAction *m_actPalette = nullptr;
    QAction *m_actNext = nullptr;
    QAction *m_actPrev = nullptr;
    QAction *m_actOpenPak = nullptr;
    QAction *m_actClosePak = nullptr;
    QAction *m_actListPak = nullptr;
    QAction *m_actExit = nullptr;
    QAction *m_actCopy = nullptr;
    QAction *m_actSelAll = nullptr;
    QAction *m_actSelNone = nullptr;
    QAction *m_actSelInvert = nullptr;
    QAction *m_actConfig = nullptr;
    QAction *m_actBmpSp = nullptr;
    QAction *m_actTgaSp = nullptr;
    QAction *m_actGifMp = nullptr;
    QAction *m_actBmpMp = nullptr;
    QAction *m_actQcSeq = nullptr;
    QAction *m_actGifSeq = nullptr;
    QAction *m_actZoomActual = nullptr;
    QAction *m_actZoomFit = nullptr;
    QAction *m_actFullPreview = nullptr;
    QAction *m_actAbout = nullptr;
    QAction *m_actLangMaker = nullptr;
    QAction *m_actOpenLangDir = nullptr;

    QMenu *m_fileMenu = nullptr;
    QMenu *m_editMenu = nullptr;
    QMenu *m_frameMenu = nullptr;
    QMenu *m_singleMenu = nullptr;
    QMenu *m_multiMenu = nullptr;
    QMenu *m_seqMenu = nullptr;
    QMenu *m_previewMenu = nullptr;
    QMenu *m_helpMenu = nullptr;
    QMenu *m_languageMenu = nullptr;
    QMenu *m_recentSprMenu = nullptr;
    QMenu *m_recentPakMenu = nullptr;

    // Frame list popup (popup_viewer_eng, owner-drawn header)
    QMenu *m_framePopup = nullptr;
    QMenu *m_popupSingle = nullptr;
    QMenu *m_popupMulti = nullptr;
    QWidgetAction *m_popupTitleAction = nullptr;
    FramePopupHeader *m_popupTitle = nullptr;
    QAction *m_popupCopy = nullptr;
    QAction *m_popupSingleMenu = nullptr;
    QAction *m_popupMultiMenu = nullptr;

    QList<QAction *> m_spriteActions;
    QList<QAction *> m_allActions;
};
