#include "mainwindow.h"
#include "compilewizard.h"
#include "configdialog.h"
#include "exportbmpdialog.h"
#include "exporters.h"
#include "gifencoder.h"
#include "palettedialog.h"
#include "pakform.h"
#include "previewcanvas.h"
#include "previewdialog.h"
#include "aboutdialog.h"
#include "i18n.h"
#include "langmaker.h"
#include "splashscreen.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QProgressBar>
#include <QResizeEvent>
#include <QSettings>
#include <QStatusBar>
#include <QStatusTipEvent>
#include <QStyleOptionFrame>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <algorithm>

namespace {


static QIcon appIcon(const QString &kind)
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const auto page = [&](const QColor &edge = QColor(0x5a, 0x7a, 0xa5)) {
        p.setPen(edge);
        p.setBrush(Qt::white);
        p.drawRoundedRect(QRectF(2.5, 1.5, 11, 13), 1.2, 1.2);
    };
    const auto arrow = [&](bool left) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x2f, 0x6f, 0xb0));
        QPolygonF poly;
        if (left)
            poly << QPointF(1.5, 8) << QPointF(6.5, 3.5) << QPointF(6.5, 6) << QPointF(14, 6)
                 << QPointF(14, 10) << QPointF(6.5, 10) << QPointF(6.5, 12.5);
        else
            poly << QPointF(14.5, 8) << QPointF(9.5, 3.5) << QPointF(9.5, 6) << QPointF(2, 6)
                 << QPointF(2, 10) << QPointF(9.5, 10) << QPointF(9.5, 12.5);
        p.drawPolygon(poly);
    };

    if (kind == QLatin1String("new")) {
        page();
        p.setPen(QPen(QColor(0x2e, 0x7d, 0x32), 2.0));
        p.drawLine(QPointF(8, 4.5), QPointF(8, 10.5));
        p.drawLine(QPointF(5, 7.5), QPointF(11, 7.5));
    } else if (kind == QLatin1String("open")) {
        p.setPen(QColor(0xa0, 0x78, 0x20));
        p.setBrush(QColor(0xf3, 0xc0, 0x3f));
        p.drawRoundedRect(QRectF(1.5, 4.5, 13, 9), 1, 1);
        p.drawRect(QRectF(1.5, 2.5, 6, 4));
    } else if (kind == QLatin1String("prev")) {
        arrow(true);
    } else if (kind == QLatin1String("next")) {
        arrow(false);
    } else if (kind == QLatin1String("copy")) {
        p.setPen(QColor(0x70, 0x70, 0x70));
        p.setBrush(QColor(0xf5, 0xf5, 0xf5));
        p.drawRect(QRectF(5.5, 4.5, 8, 10));
        p.setBrush(Qt::white);
        p.drawRect(QRectF(2.5, 1.5, 8, 10));
        p.setPen(QColor(0x90, 0x90, 0x90));
        for (int y = 4; y <= 9; y += 2)
            p.drawLine(QPointF(4, y), QPointF(9, y));
    } else if (kind == QLatin1String("bmp")) {
        page();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x64, 0xb5, 0xf6));
        p.drawRect(QRectF(4, 4, 8, 7));
        p.setBrush(QColor(0x43, 0xa0, 0x47));
        QPolygonF hill;
        hill << QPointF(4, 11) << QPointF(7, 7) << QPointF(9.5, 9.5) << QPointF(11, 8) << QPointF(12, 11);
        p.drawPolygon(hill);
        p.setBrush(QColor(0xff, 0xd5, 0x4f));
        p.drawEllipse(QPointF(10, 5.5), 1.2, 1.2);
    } else if (kind == QLatin1String("tga")) {
        page();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x9c, 0x27, 0xb0));
        p.drawRect(QRectF(4, 4, 8, 8));
        p.setPen(QPen(Qt::white, 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(5, 5.5), QPointF(11, 5.5));
        p.drawLine(QPointF(8, 5.5), QPointF(8, 10.5));
    } else if (kind == QLatin1String("gif")) {
        page();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x2e, 0x9e, 0x4f));
        p.drawRect(QRectF(4, 4, 8, 8));
        p.setBrush(Qt::white);
        QPolygonF tri;
        tri << QPointF(6.5, 5.8) << QPointF(10.2, 8) << QPointF(6.5, 10.2);
        p.drawPolygon(tri);
    } else if (kind == QLatin1String("gifseq")) {
        p.setPen(QColor(0x2e, 0x7d, 0x32));
        p.setBrush(QColor(0x81, 0xc7, 0x84));
        p.drawRect(QRectF(1.5, 4.5, 13, 9));
        p.setBrush(Qt::white);
        p.setPen(Qt::NoPen);
        for (int x = 3; x <= 11; x += 4)
            p.drawRect(QRectF(x, 6, 2, 2));
        p.setBrush(QColor(0x1b, 0x5e, 0x20));
        p.drawRect(QRectF(2, 2, 12, 2.5));
    } else if (kind == QLatin1String("qc")) {
        page();
        p.setPen(QPen(QColor(0x37, 0x47, 0x4f), 1.0));
        p.drawLine(QPointF(5, 5), QPointF(11, 5));
        p.drawLine(QPointF(5, 7.5), QPointF(11, 7.5));
        p.drawLine(QPointF(5, 10), QPointF(9, 10));
    } else if (kind == QLatin1String("bmps")) {
        p.setPen(QColor(0x5a, 0x7a, 0xa5));
        p.setBrush(Qt::white);
        p.drawRect(QRectF(1.5, 3.5, 6, 8));
        p.drawRect(QRectF(8.5, 4.5, 6, 8));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x64, 0xb5, 0xf6));
        p.drawRect(QRectF(2.5, 4.5, 4, 5));
        p.setBrush(QColor(0xf3, 0xc0, 0x3f));
        p.drawRect(QRectF(9.5, 5.5, 4, 5));
    } else if (kind == QLatin1String("about")) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x1e, 0x88, 0xe5));
        p.drawEllipse(QRectF(1.5, 1.5, 13, 13));
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(8, 4.8), 1.2, 1.2);
        p.drawRoundedRect(QRectF(7.0, 6.5, 2.0, 5.5), 0.8, 0.8);
    } else if (kind == QLatin1String("exit")) {
        p.setPen(QColor(0x8a, 0x3a, 0x3a));
        p.setBrush(QColor(0xef, 0x9a, 0x9a));
        p.drawRect(QRectF(2.5, 2.5, 7.5, 11));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0xb7, 0x1c, 0x1c));
        QPolygonF a;
        a << QPointF(15, 8) << QPointF(10.5, 4.5) << QPointF(10.5, 6.5) << QPointF(6.5, 6.5)
          << QPointF(6.5, 9.5) << QPointF(10.5, 9.5) << QPointF(10.5, 11.5);
        p.drawPolygon(a);
    } else {
        page();
    }
    p.end();
    return QIcon(pm);
}

class FrameDelegate : public QStyledItemDelegate
{
public:
    std::function<QImage(int)> imageProvider;

    explicit FrameDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return QSize(120, 44);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        painter->save();
        const QRect r = option.rect;
        painter->fillRect(r, QColor(255, 255, 255));
        QRect box = r.adjusted(1, 1, -1, -3);
        const bool sel = (option.state & QStyle::State_Selected) != 0;
        if (sel) {
            painter->fillRect(box.adjusted(1, 1, -1, -1), QColor(0xCC, 0xE4, 0xFF));
        }
        painter->setPen(QColor(0xB0, 0xB0, 0xB0));
        painter->drawRect(box);

        const int idx = index.data(Qt::UserRole).toInt();
        QImage img = imageProvider ? imageProvider(idx) : QImage();
        const QRect thumb(box.left() + 5, box.top() + 5, 32, 31);
        if (!img.isNull()) {
            const QImage scaled = img.scaled(thumb.size(), Qt::KeepAspectRatio, Qt::FastTransformation);
            const QRect dst(thumb.left() + (thumb.width() - scaled.width()) / 2,
                            thumb.top() + (thumb.height() - scaled.height()) / 2,
                            scaled.width(), scaled.height());
            painter->drawImage(dst, scaled);
        } else {
            painter->setPen(QColor(0xC8, 0xC8, 0xC8));
            painter->drawRect(thumb);
            painter->setPen(QColor(0, 0, 0));
        }

        painter->setPen(QColor(0, 0, 0));
        painter->drawText(box.left() + 44, box.top() + 15, T("Frame index: %1").arg(idx));
        painter->drawText(box.left() + 44, box.top() + 30, index.data(Qt::UserRole + 1).toString());
        painter->restore();
    }
};

} // namespace

// Owner-drawn disabled header item of popup_viewer_eng (Selectedframed1DrawItem):
// sunken edge frame with "Frame Index <%d>" text, fixed 16 px height.
class FramePopupHeader : public QFrame
{
public:
    explicit FramePopupHeader(QWidget *parent = nullptr)
        : QFrame(parent)
    {
        setFixedHeight(16);
    }

    void setHeaderText(const QString &text)
    {
        m_text = text;
        setAccessibleName(text);
        update();
    }
    QString headerText() const { return m_text; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QStyleOptionFrame opt;
        opt.initFrom(this);
        opt.frameShape = QFrame::StyledPanel;
        opt.state |= QStyle::State_Sunken;
        style()->drawControl(QStyle::CE_ShapedFrame, &opt, &p, this);
        p.setPen(palette().color(QPalette::WindowText));
        p.drawText(rect().adjusted(4, 0, -4, 0), Qt::AlignLeft | Qt::AlignVCenter, m_text);
    }

private:
    QString m_text;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(T("GoldSrcSpr 1.0"));
    resize(558, 420);
    setMinimumSize(480, 320);

    loadConfig();
    buildUi();
    buildActions();
    buildMenus();
    buildToolBar();
    buildCentral();

    m_animTimer = new QTimer(this);
    m_animTimer->setInterval(100);
    connect(m_animTimer, &QTimer::timeout, this, &MainWindow::onAnimTick);
    m_animTimer->start();

    rebuildRecentMenus();
    rebuildLanguageMenu();
    connect(&I18n::instance(), &I18n::languageChanged, this, &MainWindow::retranslateUi);
    connect(&I18n::instance(), &I18n::languagesChanged, this, &MainWindow::rebuildLanguageMenu);
    retranslateUi();
    updateActions();
}

MainWindow::~MainWindow()
{
    writeConfig();
}

bool MainWindow::event(QEvent *event)
{
    if (event->type() == QEvent::StatusTip) {
        if (m_hintLabel) {
            auto *e = static_cast<QStatusTipEvent *>(event);
            m_hintLabel->setText(e->tip());
        }
        return true;
    }
    return QMainWindow::event(event);
}

QString MainWindow::iniPath() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("GoldSrcSpr.ini"));
}

void MainWindow::loadConfig()
{
    QSettings s(iniPath(), QSettings::IniFormat);
    m_lastDir = s.value(QStringLiteral("CONFIG/Directory")).toString();
    m_recentSpr.clear();
    m_recentPak.clear();
    for (int i = 0; i < 5; ++i) {
        const QString a = s.value(QStringLiteral("RECENT_SPR/%1").arg(i)).toString();
        if (!a.isEmpty())
            m_recentSpr.append(a);
        const QString b = s.value(QStringLiteral("RECENT_PAK/%1").arg(i)).toString();
        if (!b.isEmpty())
            m_recentPak.append(b);
    }
}

void MainWindow::writeConfig()
{
    QSettings s(iniPath(), QSettings::IniFormat);
    s.clear();
    if (!m_lastDir.isEmpty())
        s.setValue(QStringLiteral("CONFIG/Directory"), m_lastDir);
    s.setValue(QStringLiteral("CONFIG/Language"), I18n::instance().currentCode());
    for (int i = 0; i < m_recentSpr.size() && i < 5; ++i)
        s.setValue(QStringLiteral("RECENT_SPR/%1").arg(i), m_recentSpr.at(i));
    for (int i = 0; i < m_recentPak.size() && i < 5; ++i)
        s.setValue(QStringLiteral("RECENT_PAK/%1").arg(i), m_recentPak.at(i));
    s.sync();
}

void MainWindow::addRecentSpr(const QString &path)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    m_recentSpr.removeAll(full);
    for (int i = m_recentSpr.size() - 1; i >= 0; --i) {
        if (m_recentSpr.at(i).compare(full, Qt::CaseInsensitive) == 0)
            m_recentSpr.removeAt(i);
    }
    m_recentSpr.prepend(full);
    while (m_recentSpr.size() > 5)
        m_recentSpr.removeLast();
    writeConfig();
    rebuildRecentMenus();
}

void MainWindow::addRecentPak(const QString &path)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    for (int i = m_recentPak.size() - 1; i >= 0; --i) {
        if (m_recentPak.at(i).compare(full, Qt::CaseInsensitive) == 0)
            m_recentPak.removeAt(i);
    }
    m_recentPak.prepend(full);
    while (m_recentPak.size() > 5)
        m_recentPak.removeLast();
    writeConfig();
    rebuildRecentMenus();
}

void MainWindow::rebuildRecentMenus()
{
    if (!m_recentSprMenu || !m_recentPakMenu)
        return;
    m_recentSprMenu->clear();
    m_recentPakMenu->clear();
    if (m_recentSpr.isEmpty()) {
        m_recentSprMenu->addAction(T("(empty)"))->setEnabled(false);
    } else {
        for (const QString &p : m_recentSpr) {
            QAction *a = m_recentSprMenu->addAction(QDir::toNativeSeparators(p));
            connect(a, &QAction::triggered, this, [this, p]() { loadFile(p); });
        }
    }
    if (m_recentPak.isEmpty()) {
        m_recentPakMenu->addAction(T("(empty)"))->setEnabled(false);
    } else {
        for (const QString &p : m_recentPak) {
            QAction *a = m_recentPakMenu->addAction(QDir::toNativeSeparators(p));
            connect(a, &QAction::triggered, this, [this, p]() { openPakPath(p); });
        }
    }
}

QAction *MainWindow::makeAction(const QString &textKey, const QString &iconKind, const QString &shortcut,
                                const QString &tipKey, void (MainWindow::*slot)())
{
    auto *a = new QAction(appIcon(iconKind), QString(), this);
    a->setProperty("i18n_text", textKey);
    a->setProperty("i18n_tip", tipKey);
    if (!shortcut.isEmpty())
        a->setShortcut(QKeySequence(shortcut));
    m_allActions.append(a);
    connect(a, &QAction::triggered, this, slot);
    connect(a, &QAction::hovered, this, [this, a]() {
        if (m_hintLabel)
            m_hintLabel->setText(a->statusTip());
    });
    return a;
}

QAction *MainWindow::makePlainAction(const QString &textKey, const QString &tipKey, void (MainWindow::*slot)())
{
    auto *a = new QAction(this);
    a->setProperty("i18n_text", textKey);
    a->setProperty("i18n_tip", tipKey);
    m_allActions.append(a);
    connect(a, &QAction::triggered, this, slot);
    connect(a, &QAction::hovered, this, [this, a]() {
        if (m_hintLabel)
            m_hintLabel->setText(a->statusTip());
    });
    return a;
}

void MainWindow::buildUi()
{
    // StatusBar TNotebook from TSPRITEEXPLORER.dfm:
    // page 0 "loading" (Label1 + ProgressBar), page 1 "default" (label_hint + label_status).
    auto *sb = new QStatusBar(this);
    sb->setSizeGripEnabled(false);
    m_hintLabel = new QLabel(sb);
    m_statusLabel = new QLabel(QStringLiteral("[FAT]"), sb);
    m_statusLabel->setToolTip(T("Shows whether active sprite is loaded from PAK (pak file) or FS (from file system - directly from .spr file)"));
    sb->addWidget(m_hintLabel, 1);
    sb->addPermanentWidget(m_statusLabel);
    setStatusBar(sb);

    // Overlay occupying the exact status-bar rectangle for the "loading" notebook page.
    m_loadingWidget = new QWidget(this);
    m_loadingWidget->setObjectName(QStringLiteral("loadingStatusPage"));
    m_loadingWidget->setAutoFillBackground(true);
    QPalette loadPal = m_loadingWidget->palette();
    loadPal.setColor(QPalette::Window, QColor(0xF0, 0xF0, 0xF0));
    m_loadingWidget->setPalette(loadPal);
    auto *ll = new QHBoxLayout(m_loadingWidget);
    ll->setContentsMargins(6, 1, 6, 1);
    ll->setSpacing(8);
    m_loadingLabel = new QLabel(T("Loading sprite..."), m_loadingWidget);
    m_loadingLabel->setMinimumWidth(110);
    m_loadingBar = new QProgressBar(m_loadingWidget);
    m_loadingBar->setFixedHeight(17);
    m_loadingBar->setRange(0, 100);
    m_loadingBar->setValue(0);
    m_loadingBar->setTextVisible(true);
    ll->addWidget(m_loadingLabel);
    ll->addWidget(m_loadingBar, 1);
    m_loadingWidget->hide();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_loadingWidget && statusBar())
        m_loadingWidget->setGeometry(statusBar()->geometry());
}

void MainWindow::setLoadingPage(bool active, int percent)
{
    if (!m_loadingWidget || !statusBar())
        return;
    m_loadingWidget->setGeometry(statusBar()->geometry());
    m_loadingWidget->setVisible(active);
    if (active)
        m_loadingWidget->raise();
    if (m_loadingBar) {
        m_loadingBar->setRange(0, 100);
        m_loadingBar->setValue(std::max(0, std::min(100, percent)));
    }
    if (active)
        QApplication::processEvents();
}

int MainWindow::statusPageIndex() const
{
    return (m_loadingWidget && m_loadingWidget->isVisible()) ? 0 : 1;
}

void MainWindow::buildActions()
{
    m_actNew = makeAction("&New Sprite", QStringLiteral("new"), QStringLiteral("Ctrl+N"),
                          "Create new Half-Life sprite file", &MainWindow::onNewSprite);
    m_actOpen = makeAction("&Load Sprite...", QStringLiteral("open"), QStringLiteral("Ctrl+O"),
                           "Open Half-Life sprite file", &MainWindow::onOpenSprite);
    m_actReset = makePlainAction("&Reset", "Reset preview", &MainWindow::onReset);
    m_actPalette = makePlainAction("Show &Palette", "View sprite palette", &MainWindow::onShowPalette);
    m_actNext = makeAction("Load &Next", QStringLiteral("next"), QStringLiteral("W"),
                           "Next file in folder", &MainWindow::onNext);
    m_actPrev = makeAction("Load &Previous", QStringLiteral("prev"), QStringLiteral("Q"),
                           "Previous file in folder", &MainWindow::onPrev);
    m_actOpenPak = makePlainAction("Open &PAK file...", "Open Half-Life package", &MainWindow::onOpenPak);
    m_actClosePak = makePlainAction("C&lose PAK file", "Close PAK file", &MainWindow::onClosePak);
    m_actListPak = makePlainAction("&Show PAK file window", "Show PAK exploration window", &MainWindow::onShowPakWindow);
    m_actExit = makeAction("&Exit", QStringLiteral("exit"), QStringLiteral("Alt+F4"),
                           "Quit GoldSrcSpr", &MainWindow::onExit);

    m_actCopy = makeAction("&Copy", QStringLiteral("copy"), QStringLiteral("Ctrl+C"),
                           "Copy frame into clipboard", &MainWindow::onCopy);
    m_actSelAll = makePlainAction("Select &All", "Select all frames", &MainWindow::onSelectAll);
    m_actSelAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+A")));
    m_actSelNone = makePlainAction("Select &None", "Clear frame selection", &MainWindow::onSelectNone);
    m_actSelInvert = makePlainAction("&Invert Selection", "Invert frame selection", &MainWindow::onInvertSelection);
    m_actSelInvert->setShortcut(QKeySequence(QStringLiteral("Ctrl+I")));
    m_actConfig = makePlainAction("&Configuration...", "Open configuration dialog", &MainWindow::onConfig);

    m_actBmpSp = makeAction("&Save to &Bmp", QStringLiteral("bmp"), QString(),
                            "Save single frame to bmp", &MainWindow::onExportBmpSingle);
    m_actTgaSp = makeAction("Save to &Tga", QStringLiteral("tga"), QString(),
                            "Save single frame to tga", &MainWindow::onExportTgaSingle);
    m_actGifMp = makeAction("&Export to &Gif", QStringLiteral("gif"), QString(),
                            "Save selected frames to gif", &MainWindow::onExportGifMulti);
    m_actBmpMp = makeAction("Export to &Bmp's", QStringLiteral("bmps"), QString(),
                            "Save selected frames to multiple bmp's", &MainWindow::onExportBmpMulti);
    m_actQcSeq = makeAction("&Export to &QC", QStringLiteral("qc"), QString(),
                            "Save sequence to QC file and bmp's", &MainWindow::onExportQc);
    m_actGifSeq = makeAction("&Export to &GIF", QStringLiteral("gifseq"), QString(),
                             "Save sequence to separate gif file", &MainWindow::onExportGifSeq);

    m_actZoomActual = makePlainAction("&Original size", "Actual size", &MainWindow::onZoomActual);
    m_actZoomFit = makePlainAction("&Fit area", "Fit preview area", &MainWindow::onZoomFit);
    m_actFullPreview = makePlainAction("Full &preview", "Full preview", &MainWindow::onFullPreview);

    m_actAbout = makeAction("&About...", QStringLiteral("about"), QStringLiteral("Alt+A"),
                            "About GoldSrcSpr", &MainWindow::onAbout);

    m_actLangMaker = makePlainAction("Language Maker...", "Open the multi-language editor", &MainWindow::onLanguageMaker);
    m_actOpenLangDir = makePlainAction("Open language folder", "Open the external language folder", &MainWindow::onOpenLangFolder);

    m_spriteActions = {m_actReset, m_actPalette, m_actCopy, m_actSelAll, m_actSelNone, m_actSelInvert,
                       m_actBmpSp, m_actTgaSp, m_actGifMp, m_actBmpMp, m_actQcSeq, m_actGifSeq,
                       m_actZoomActual, m_actZoomFit, m_actFullPreview, m_actNext, m_actPrev};
}

void MainWindow::buildMenus()
{
    m_fileMenu = menuBar()->addMenu(T("&File"));
    m_fileMenu->addAction(m_actNew);
    m_fileMenu->addAction(m_actOpen);
    m_fileMenu->addAction(m_actReset);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actPalette);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actNext);
    m_fileMenu->addAction(m_actPrev);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actOpenPak);
    m_fileMenu->addAction(m_actClosePak);
    m_fileMenu->addAction(m_actListPak);
    m_fileMenu->addSeparator();
    m_recentSprMenu = m_fileMenu->addMenu(T("&Recent Sprites"));
    m_recentPakMenu = m_fileMenu->addMenu(T("Recent &PAK files"));
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actExit);

    m_editMenu = menuBar()->addMenu(T("&Edit"));
    m_editMenu->addAction(m_actCopy);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_actSelAll);
    m_editMenu->addAction(m_actSelNone);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_actSelInvert);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_actConfig);

    m_frameMenu = menuBar()->addMenu(T("&Frame"));
    m_singleMenu = m_frameMenu->addMenu(T("&Single selection"));
    m_singleMenu->addAction(m_actBmpSp);
    m_singleMenu->addAction(m_actTgaSp);
    m_multiMenu = m_frameMenu->addMenu(T("&Multiple selection"));
    m_multiMenu->addAction(m_actGifMp);
    m_multiMenu->addAction(m_actBmpMp);

    m_seqMenu = menuBar()->addMenu(T("&Sequence"));
    m_seqMenu->addAction(m_actQcSeq);
    m_seqMenu->addAction(m_actGifSeq);

    m_previewMenu = menuBar()->addMenu(T("&Preview"));
    m_previewMenu->addAction(m_actZoomActual);
    m_previewMenu->addAction(m_actZoomFit);
    m_previewMenu->addSeparator();
    m_previewMenu->addAction(m_actFullPreview);

    m_languageMenu = menuBar()->addMenu(T("&Language"));

    m_helpMenu = menuBar()->addMenu(T("&Help"));
    m_helpMenu->addAction(m_actAbout);
}

void MainWindow::buildToolBar()
{
    m_toolbar = addToolBar(T("Toolbar"));
    m_toolbar->setMovable(false);
    m_toolbar->setFloatable(false);
    m_toolbar->setIconSize(QSize(16, 16));
    m_toolbar->setStyleSheet(QStringLiteral("QToolBar { spacing: 1px; padding: 2px; }"));
    m_toolbar->addAction(m_actNew);
    m_toolbar->addAction(m_actOpen);
    m_toolbar->addAction(m_actPrev);
    m_toolbar->addAction(m_actNext);

    m_combo = new QComboBox(m_toolbar);
    m_combo->setFixedWidth(150);
    m_combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_combo->setToolTip(T("Sprites in current folder or PAK"));
    m_toolbar->addWidget(m_combo);
    connect(m_combo, QOverload<int>::of(&QComboBox::activated), this, &MainWindow::onComboActivated);

    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actCopy);
    m_toolbar->addAction(m_actBmpSp);
    m_toolbar->addAction(m_actTgaSp);
    m_toolbar->addAction(m_actGifMp);
    m_toolbar->addAction(m_actBmpMp);
    m_toolbar->addAction(m_actQcSeq);
    m_toolbar->addAction(m_actGifSeq);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actAbout);
    m_toolbar->addAction(m_actExit);
}

void MainWindow::buildCentral()
{
    auto *central = new QWidget(this);
    auto *hl = new QHBoxLayout(central);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(0);

    m_frameList = new QListWidget(central);
    m_frameList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_frameList->setUniformItemSizes(true);
    m_frameList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_frameList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_frameList->setStyleSheet(QStringLiteral("QListWidget { background: white; border: 1px solid #A0A0A0; }"));
    m_frameList->setContextMenuPolicy(Qt::CustomContextMenu);
    auto *delegate = new FrameDelegate(m_frameList);
    delegate->imageProvider = [this](int idx) -> QImage {
        if (m_hasSprite && idx >= 0 && idx < m_spr.frames.size())
            return m_spr.frameImage(idx);
        return QImage();
    };
    m_frameList->setItemDelegate(delegate);
    connect(m_frameList, &QListWidget::currentRowChanged, this, &MainWindow::onFrameRowChanged);
    connect(m_frameList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (!item || !m_hasSprite)
            return;
        const int r = m_frameList->row(item);
        if (r >= 0) {
            m_previewFrame = r;
            m_preview->update();
        }
    });
    hl->addWidget(m_frameList, 1);

    auto *right = new QWidget(central);
    right->setFixedWidth(180);
    auto *rl = new QVBoxLayout(right);
    rl->setContentsMargins(5, 0, 5, 4);
    rl->setSpacing(4);

    m_previewGroup = new QGroupBox(T("Preview"), right);
    m_previewGroup->setFixedHeight(162);
    auto *pl = new QVBoxLayout(m_previewGroup);
    pl->setContentsMargins(2, 10, 2, 2);
    pl->setSpacing(1);
    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(2);
    btnRow->addStretch(1);
    m_btnZoomActual = new QToolButton(m_previewGroup);
    m_btnZoomActual->setText(QStringLiteral("1:1"));
    m_btnZoomActual->setToolTip(T("Actual size"));
    m_btnZoomActual->setCheckable(true);
    m_btnZoomActual->setChecked(true);
    m_btnZoomStretch = new QToolButton(m_previewGroup);
    m_btnZoomStretch->setText(T("Fit"));
    m_btnZoomStretch->setToolTip(T("Fit preview area"));
    m_btnZoomStretch->setCheckable(true);
    m_btnFullPreview = new QToolButton(m_previewGroup);
    m_btnFullPreview->setText(T("Full"));
    m_btnFullPreview->setToolTip(T("Full preview"));
    for (QToolButton *b : {m_btnZoomActual, m_btnZoomStretch, m_btnFullPreview}) {
        b->setFixedSize(28, 15);
        QFont f = b->font();
        f.setPointSize(7);
        b->setFont(f);
        btnRow->addWidget(b);
    }
    pl->addLayout(btnRow);
    m_preview = new ImageCanvas(m_previewGroup);
    m_preview->setBackground(QColor(0x80, 0x80, 0x80));
    m_preview->setFit(false);
    m_preview->setImageProvider([this]() -> QImage {
        if (m_hasSprite && m_previewFrame >= 0 && m_previewFrame < m_spr.frames.size())
            return m_spr.frameImage(m_previewFrame);
        return QImage();
    });
    pl->addWidget(m_preview, 1);
    rl->addWidget(m_previewGroup);

    m_infoGroup = new QGroupBox(T("Information"), right);
    m_infoGroup->setVisible(false);
    auto *grid = new QGridLayout(m_infoGroup);
    grid->setContentsMargins(4, 6, 2, 4);
    grid->setHorizontalSpacing(4);
    grid->setVerticalSpacing(3);
    auto addInfo = [&](const QString &title, int row, QLabel **titleOut) -> QLabel * {
        auto *t = new QLabel(title, m_infoGroup);
        *titleOut = t;
        QFont f = t->font();
        f.setBold(true);
        f.setPointSizeF(7.5);
        t->setFont(f);
        auto *v = new QLabel(m_infoGroup);
        QFont vf = v->font();
        vf.setPointSizeF(7.5);
        v->setFont(vf);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(t, row, 0, Qt::AlignLeft | Qt::AlignTop);
        grid->addWidget(v, row, 1, Qt::AlignLeft | Qt::AlignTop);
        return v;
    };
    m_infoType = addInfo(T("Type:"), 0, &m_lblType);
    m_infoFormat = addInfo(T("Format:"), 1, &m_lblFormat);
    m_infoDims = addInfo(T("Dimensions:"), 2, &m_lblDims);
    m_infoFrames = addInfo(T("Frames:"), 3, &m_lblFrames);
    m_infoBound = addInfo(T("Bounding:"), 4, &m_lblBound);
    rl->addWidget(m_infoGroup);
    rl->addStretch(1);
    hl->addWidget(right);

    setCentralWidget(central);

    connect(m_btnZoomActual, &QToolButton::clicked, this, &MainWindow::onZoomActual);
    connect(m_btnZoomStretch, &QToolButton::clicked, this, &MainWindow::onZoomFit);
    connect(m_btnFullPreview, &QToolButton::clicked, this, &MainWindow::onFullPreview);
    connect(m_frameList, &QListWidget::customContextMenuRequested,
            this, &MainWindow::onFrameListContextMenu);

    buildFramePopup();
}

void MainWindow::buildFramePopup()
{
    // popup_viewer_eng from TSPRITEEXPLORER.dfm: owner-drawn header, Copy,
    // Single selection (BMP/TGA) and Multiple selection (GIF/BMP array).
    m_framePopup = new QMenu(m_frameList);
    m_popupTitleAction = new QWidgetAction(m_framePopup);
    m_popupTitle = new FramePopupHeader(m_framePopup);
    m_popupTitleAction->setDefaultWidget(m_popupTitle);
    m_framePopup->addAction(m_popupTitleAction);

    auto addPopupAction = [this](QMenu *menu, const QString &text, void (MainWindow::*slot)()) -> QAction * {
        QAction *a = menu->addAction(I18n::instance().text(text));
        a->setProperty("i18n_text", text);
        m_allActions.append(a);
        connect(a, &QAction::triggered, this, slot);
        return a;
    };

    m_popupCopy = addPopupAction(m_framePopup, QStringLiteral("&Copy"), &MainWindow::onCopy);
    m_framePopup->addSeparator();

    m_popupSingleMenu = m_framePopup->addAction(T("&Single selection"));
    m_popupSingleMenu->setProperty("i18n_text", QStringLiteral("&Single selection"));
    m_allActions.append(m_popupSingleMenu);
    m_popupSingle = new QMenu(m_framePopup);
    m_popupSingleMenu->setMenu(m_popupSingle);
    addPopupAction(m_popupSingle, QStringLiteral("Save to &Bitmap"), &MainWindow::onExportBmpSingle);
    addPopupAction(m_popupSingle, QStringLiteral("Save to &Tga Image"), &MainWindow::onExportTgaSingle);

    m_popupMultiMenu = m_framePopup->addAction(T("&Multiple selection"));
    m_popupMultiMenu->setProperty("i18n_text", QStringLiteral("&Multiple selection"));
    m_allActions.append(m_popupMultiMenu);
    m_popupMulti = new QMenu(m_framePopup);
    m_popupMultiMenu->setMenu(m_popupMulti);
    addPopupAction(m_popupMulti, QStringLiteral("Export to &Animated Gif"), &MainWindow::onExportGifMulti);
    addPopupAction(m_popupMulti, QStringLiteral("Export to &Bitmaps Array"), &MainWindow::onExportBmpMulti);
}

void MainWindow::prepareFramePopup(int frameIndex)
{
    const bool canSingle = m_hasSprite && !m_spr.frames.isEmpty();
    const bool canMulti = m_hasSprite && m_spr.frames.size() > 1;
    if (m_popupTitle)
        m_popupTitle->setHeaderText(T("Frame Index <%1>").arg(frameIndex));
    if (m_popupCopy)
        m_popupCopy->setEnabled(canSingle);
    if (m_popupSingleMenu)
        m_popupSingleMenu->setEnabled(canSingle);
    if (m_popupMultiMenu)
        m_popupMultiMenu->setEnabled(canMulti);
}

void MainWindow::onFrameListContextMenu(const QPoint &pos)
{
    if (!m_hasSprite || !m_frameList)
        return;
    QListWidgetItem *item = m_frameList->itemAt(pos);
    if (!item)
        return;
    const int row = m_frameList->row(item);
    if (row < 0 || row >= m_spr.frames.size())
        return;
    if (!item->isSelected()) {
        m_frameList->clearSelection();
        item->setSelected(true);
        m_frameList->setCurrentItem(item);
    }
    prepareFramePopup(row);
    m_framePopup->exec(m_frameList->viewport()->mapToGlobal(pos));
}

void MainWindow::updateActions()
{
    for (QAction *a : m_spriteActions)
        a->setEnabled(m_hasSprite);
    m_actClosePak->setEnabled(m_pakLoaded);
    m_actListPak->setEnabled(m_pakLoaded);
    m_actZoomActual->setChecked(m_zoomMode == 1);
    m_actZoomFit->setChecked(m_zoomMode == 0);
    m_btnZoomActual->setChecked(m_zoomMode == 1);
    m_btnZoomStretch->setChecked(m_zoomMode == 0);
}

void MainWindow::setZoomMode(int mode)
{
    m_zoomMode = mode;
    m_preview->setFit(mode == 0);
    updateActions();
}

void MainWindow::updateInfoPanel()
{
    if (!m_hasSprite) {
        m_infoGroup->setVisible(false);
        return;
    }
    m_infoType->setText(spriteTypeName(m_spr.type));
    m_infoFormat->setText(texFormatDescribe(m_spr.texFormat));
    m_infoDims->setText(QStringLiteral("%1x%2").arg(m_spr.width).arg(m_spr.height));
    m_infoFrames->setText(QString::number(m_spr.frames.size()));
    m_infoBound->setText(QString::number(int(m_spr.radius)));
    m_infoGroup->setVisible(true);
}

void MainWindow::applyLoadedSprite()
{
    setWindowTitle(T("GoldSrcSpr 1.0 - %1").arg(m_currentDisplay));
    {
        const QSignalBlocker blocker(m_frameList);
        m_frameList->clear();
        for (int i = 0; i < m_spr.frames.size(); ++i) {
            const SprFrame &f = m_spr.frames.at(i);
            auto *item = new QListWidgetItem(m_frameList);
            item->setData(Qt::UserRole, i);
            item->setData(Qt::UserRole + 1, T("Dimensions: %1 x %2").arg(f.width).arg(f.height));
            item->setSizeHint(QSize(120, 44));
        }
        if (m_frameList->count() > 0)
            m_frameList->setCurrentRow(0);
    }
    m_previewFrame = 0;
    updateInfoPanel();
    m_preview->update();
    updateActions();
}

bool MainWindow::loadFile(const QString &path, bool addRecent)
{
    SplashScreen::closeActive();
    setLoadingPage(true, 10);
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly)) {
        setLoadingPage(false);
        QMessageBox::critical(this, T("Error"),
                              T("Cannot load sprite:\n%1\n%2")
                                  .arg(QDir::toNativeSeparators(path), in.errorString()));
        return false;
    }
    const QByteArray raw = in.readAll();
    in.close();
    setLoadingPage(true, 35);

    SprFile s;
    QString err;
    if (!SprFile::loadData(raw, &s, &err)) {
        setLoadingPage(false);
        QMessageBox::critical(this, T("Error"),
                              T("Cannot load sprite:\n%1\n%2").arg(QDir::toNativeSeparators(path), err));
        return false;
    }
    setLoadingPage(true, 70);
    m_spr = s;
    m_hasSprite = true;
    m_fromPak = false;
    m_currentPakEntry.clear();
    const QFileInfo fi(path);
    m_currentDir = fi.absoluteDir().absolutePath();
    m_lastDir = m_currentDir;
    m_currentDisplay = QDir::toNativeSeparators(fi.absoluteFilePath());
    if (addRecent)
        addRecentSpr(fi.absoluteFilePath());
    // ApplicationEvents1Idle sets [FS] for file-system sprites and [PAK] for PAK entries.
    m_statusLabel->setText(QStringLiteral("[FS]"));
    applyLoadedSprite();
    refreshFolderCombo();
    setLoadingPage(true, 100);
    setLoadingPage(false);
    if (m_hintLabel)
        m_hintLabel->setText(T("Loaded: %1").arg(m_currentDisplay));
    return true;
}

bool MainWindow::loadPakEntry(const QString &entryName)
{
    if (!m_pakLoaded)
        return false;
    SplashScreen::closeActive();
    setLoadingPage(true, 20);
    const int idx = m_pak.findEntry(entryName);
    if (idx < 0) {
        setLoadingPage(false);
        QMessageBox::critical(this, T("Error"),
                              T("Entry not found in PAK: %1").arg(entryName));
        return false;
    }
    const QByteArray data = m_pak.extract(idx);
    setLoadingPage(true, 55);
    SprFile s;
    QString err;
    if (!SprFile::loadData(data, &s, &err)) {
        setLoadingPage(false);
        QMessageBox::critical(this, T("Error"),
                              T("Cannot load sprite from PAK:\n%1\n%2").arg(entryName, err));
        return false;
    }
    setLoadingPage(true, 80);
    m_spr = s;
    m_hasSprite = true;
    m_fromPak = true;
    m_currentPakEntry = entryName;
    m_currentDisplay = QDir::toNativeSeparators(m_pak.path()) + QLatin1Char('/') + entryName;
    applyLoadedSprite();
    m_statusLabel->setText(QStringLiteral("[PAK]"));
    refreshPakCombo(entryName);
    setLoadingPage(true, 100);
    setLoadingPage(false);
    if (m_hintLabel)
        m_hintLabel->setText(T("Loaded from PAK: %1").arg(entryName));
    return true;
}

void MainWindow::clearSprite()
{
    m_spr = SprFile();
    m_hasSprite = false;
    m_currentDisplay.clear();
    {
        const QSignalBlocker blocker(m_frameList);
        m_frameList->clear();
    }
    m_infoGroup->setVisible(false);
    m_preview->update();
    m_combo->clear();
    m_comboData.clear();
    setLoadingPage(false);
    m_statusLabel->setText(QStringLiteral("[FS]"));
    setWindowTitle(T("GoldSrcSpr 1.0"));
    updateActions();
}

void MainWindow::refreshFolderCombo()
{
    const QSignalBlocker blocker(m_combo);
    m_combo->clear();
    m_comboData.clear();
    m_comboPakMode = false;
    if (m_currentDir.isEmpty())
        return;
    const QDir dir(m_currentDir);
    const QStringList files = dir.entryList({QStringLiteral("*.spr")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
    int current = -1;
    for (const QString &f : files) {
        const QString full = dir.absoluteFilePath(f);
        m_comboData.append(full);
        m_combo->addItem(QDir::toNativeSeparators(full));
        if (m_currentDisplay.compare(QDir::toNativeSeparators(full), Qt::CaseInsensitive) == 0)
            current = m_combo->count() - 1;
    }
    if (current < 0 && !m_currentDisplay.isEmpty()) {
        m_combo->addItem(m_currentDisplay);
        if (m_combo->count() == 1)
            current = 0;
    }
    if (current >= 0)
        m_combo->setCurrentIndex(current);
}

void MainWindow::refreshPakCombo(const QString &currentEntry)
{
    const QSignalBlocker blocker(m_combo);
    m_combo->clear();
    m_comboData.clear();
    m_comboPakMode = true;
    QStringList names;
    for (const PakEntry &e : m_pak.entries()) {
        if (e.name.endsWith(QStringLiteral(".spr"), Qt::CaseInsensitive))
            names.append(e.name);
    }
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    int current = -1;
    for (const QString &name : names) {
        m_comboData.append(name);
        m_combo->addItem(QDir::toNativeSeparators(m_pak.path()) + QLatin1Char('/') + name);
        if (name.compare(currentEntry, Qt::CaseInsensitive) == 0)
            current = m_combo->count() - 1;
    }
    if (current >= 0)
        m_combo->setCurrentIndex(current);
}

void MainWindow::onComboActivated(int index)
{
    if (index < 0 || index >= m_comboData.size())
        return;
    if (m_comboPakMode)
        loadPakEntry(m_comboData.at(index));
    else
        loadFile(m_comboData.at(index));
}

void MainWindow::onFrameRowChanged(int row)
{
    if (!m_hasSprite || row < 0)
        return;
    m_previewFrame = row;
    m_preview->update();
}

void MainWindow::onAnimTick()
{
    if (!m_hasSprite || m_spr.frames.size() < 2)
        return;
    m_previewFrame = (m_previewFrame + 1) % m_spr.frames.size();
    m_preview->update();
}

void MainWindow::onNewSprite()
{
    CompileWizard dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        if (m_hintLabel)
            m_hintLabel->setText(T("Sprite created."));
    }
}

void MainWindow::onOpenSprite()
{
    const QString startDir = !m_currentDir.isEmpty() ? m_currentDir : m_lastDir;
    const QString path = QFileDialog::getOpenFileName(this, T("Open Half-Life Sprite file"), startDir,
                                                      QStringLiteral("Half-Life sprites (*.spr)|*.spr"));
    if (path.isEmpty())
        return;
    loadFile(path);
}

void MainWindow::onReset()
{
    if (!m_hasSprite)
        return;
    {
        const QSignalBlocker blocker(m_frameList);
        m_frameList->clearSelection();
        m_frameList->setCurrentRow(0);
    }
    m_previewFrame = 0;
    setZoomMode(1);
    m_preview->update();
}

void MainWindow::onShowPalette()
{
    if (!m_hasSprite)
        return;
    auto *dlg = new PaletteDialog(this, m_spr);
    dlg->setAttribute(Qt::WA_DeleteOnClose, true);
    dlg->show();
}

void MainWindow::onNext()
{
    if (!m_hasSprite)
        return;
    if (m_fromPak && m_pakLoaded) {
        QStringList names;
        for (const PakEntry &e : m_pak.entries()) {
            if (e.name.endsWith(QStringLiteral(".spr"), Qt::CaseInsensitive))
                names.append(e.name);
        }
        std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
            return a.compare(b, Qt::CaseInsensitive) < 0;
        });
        if (names.isEmpty())
            return;
        int idx = -1;
        for (int i = 0; i < names.size(); ++i) {
            if (names.at(i).compare(m_currentPakEntry, Qt::CaseInsensitive) == 0) {
                idx = i;
                break;
            }
        }
        loadPakEntry(names.at((idx + 1 + names.size()) % names.size()));
    } else {
        if (m_currentDir.isEmpty())
            return;
        const QDir dir(m_currentDir);
        const QStringList files = dir.entryList({QStringLiteral("*.spr")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
        if (files.isEmpty())
            return;
        const QString cur = QFileInfo(m_currentDisplay).fileName();
        int idx = -1;
        for (int i = 0; i < files.size(); ++i) {
            if (files.at(i).compare(cur, Qt::CaseInsensitive) == 0) {
                idx = i;
                break;
            }
        }
        const QString next = files.at((idx + 1 + files.size()) % files.size());
        loadFile(dir.absoluteFilePath(next));
    }
}

void MainWindow::onPrev()
{
    if (!m_hasSprite)
        return;
    if (m_fromPak && m_pakLoaded) {
        QStringList names;
        for (const PakEntry &e : m_pak.entries()) {
            if (e.name.endsWith(QStringLiteral(".spr"), Qt::CaseInsensitive))
                names.append(e.name);
        }
        std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
            return a.compare(b, Qt::CaseInsensitive) < 0;
        });
        if (names.isEmpty())
            return;
        int idx = -1;
        for (int i = 0; i < names.size(); ++i) {
            if (names.at(i).compare(m_currentPakEntry, Qt::CaseInsensitive) == 0) {
                idx = i;
                break;
            }
        }
        loadPakEntry(names.at((idx - 1 + names.size()) % names.size()));
    } else {
        if (m_currentDir.isEmpty())
            return;
        const QDir dir(m_currentDir);
        const QStringList files = dir.entryList({QStringLiteral("*.spr")}, QDir::Files, QDir::Name | QDir::IgnoreCase);
        if (files.isEmpty())
            return;
        const QString cur = QFileInfo(m_currentDisplay).fileName();
        int idx = -1;
        for (int i = 0; i < files.size(); ++i) {
            if (files.at(i).compare(cur, Qt::CaseInsensitive) == 0) {
                idx = i;
                break;
            }
        }
        const QString prev = files.at((idx - 1 + files.size()) % files.size());
        loadFile(dir.absoluteFilePath(prev));
    }
}

void MainWindow::onOpenPak()
{
    const QString startDir = !m_lastDir.isEmpty() ? m_lastDir : QString();
    const QString path = QFileDialog::getOpenFileName(this, T("Open PAK file"), startDir,
                                                      QStringLiteral("Half-Life packages (*.pak)|*.pak"));
    if (path.isEmpty())
        return;
    openPakPath(path);
}

bool MainWindow::openPakPath(const QString &path)
{
    PakArchive a;
    QString err;
    if (!a.load(path, &err)) {
        QMessageBox::critical(this, T("Error"), err);
        return false;
    }
    m_pak = a;
    m_pakLoaded = true;
    m_lastDir = QFileInfo(path).absolutePath();
    addRecentPak(m_pak.path());

    if (!m_pakForm) {
        m_pakForm = new PakForm(this);
        connect(m_pakForm, &PakForm::openPakRequested, this, &MainWindow::onPakOpenRequested);
        connect(m_pakForm, &PakForm::openEntryRequested, this, &MainWindow::onPakEntryRequested);
        connect(m_pakForm, &PakForm::closePakRequested, this, &MainWindow::onPakCloseWindowRequested);
    }
    m_pakForm->setArchive(&m_pak);
    m_pakForm->show();
    m_pakForm->raise();
    m_pakForm->activateWindow();
    if (m_hintLabel)
        m_hintLabel->setText(T("Opened PAK: %1").arg(QDir::toNativeSeparators(m_pak.path())));
    updateActions();
    return true;
}

void MainWindow::onPakOpenRequested()
{
    onOpenPak();
}

void MainWindow::onPakEntryRequested(const QString &entryName)
{
    if (!m_pakLoaded)
        return;
    if (entryName.endsWith(QStringLiteral(".spr"), Qt::CaseInsensitive)) {
        loadPakEntry(entryName);
    } else {
        const int idx = m_pak.findEntry(entryName);
        if (idx >= 0) {
            QMessageBox::information(this, T("PAK file exploration"),
                                     T("Entry %1 is not a sprite file.").arg(entryName));
        }
    }
}

void MainWindow::onPakCloseWindowRequested()
{
    // TPakForm_TreeDblClick closes the exploration window after opening a sprite,
    // while keeping the PAK and the loaded sprite active (main window still shows [PAK]).
    if (m_pakForm)
        m_pakForm->hide();
}

void MainWindow::onClosePak()
{
    if (!m_pakLoaded)
        return;
    if (m_pakForm)
        m_pakForm->hide();
    m_pak.close();
    m_pakLoaded = false;
    if (m_fromPak) {
        m_fromPak = false;
        m_currentPakEntry.clear();
        clearSprite();
    }
    updateActions();
}

void MainWindow::onShowPakWindow()
{
    if (m_pakLoaded && m_pakForm) {
        m_pakForm->show();
        m_pakForm->raise();
        m_pakForm->activateWindow();
    } else {
        QMessageBox::information(this, T("Information"), T("You must open pak file first!"));
    }
}

int MainWindow::currentFrame() const
{
    if (!m_hasSprite || m_spr.frames.isEmpty())
        return -1;
    int row = m_frameList ? m_frameList->currentRow() : -1;
    if (row < 0 && m_frameList) {
        // use first selected frame if any
        const QList<QListWidgetItem *> sel = m_frameList->selectedItems();
        if (!sel.isEmpty()) {
            row = m_frameList->row(sel.first());
            for (QListWidgetItem *it : sel)
                row = qMin(row, m_frameList->row(it));
        }
    }
    if (row < 0)
        row = m_previewFrame;
    return (row >= 0 && row < m_spr.frames.size()) ? row : -1;
}

QVector<int> MainWindow::selectedFrames() const
{
    QVector<int> out;
    if (!m_frameList)
        return out;
    for (int i = 0; i < m_frameList->count(); ++i) {
        if (m_frameList->item(i)->isSelected())
            out.append(i);
    }
    return out;
}

QString MainWindow::defaultExportDir() const
{
    if (!m_fromPak && !m_currentDir.isEmpty())
        return m_currentDir;
    if (!m_lastDir.isEmpty())
        return m_lastDir;
    return QDir::currentPath();
}

QString MainWindow::defaultBaseName() const
{
    if (!m_currentDisplay.isEmpty())
        return QFileInfo(m_currentDisplay).completeBaseName();
    return QStringLiteral("sprite");
}

void MainWindow::onCopy()
{
    const int idx = currentFrame();
    if (idx < 0)
        return;
    const QImage img = m_spr.frameImage(idx);
    if (!img.isNull())
        QApplication::clipboard()->setImage(img);
    if (m_hintLabel)
        m_hintLabel->setText(T("Frame %1 copied to clipboard.").arg(idx));
}

void MainWindow::onSelectAll()
{
    if (m_frameList)
        m_frameList->selectAll();
}

void MainWindow::onSelectNone()
{
    if (m_frameList)
        m_frameList->clearSelection();
}

void MainWindow::onInvertSelection()
{
    if (!m_frameList)
        return;
    for (int i = 0; i < m_frameList->count(); ++i) {
        QListWidgetItem *it = m_frameList->item(i);
        it->setSelected(!it->isSelected());
    }
}

void MainWindow::onConfig()
{
    ConfigDialog dlg(this);
    connect(&dlg, &ConfigDialog::clearRecentRequested, this, &MainWindow::onClearRecents);
    dlg.exec();
}

void MainWindow::onClearRecents()
{
    m_recentSpr.clear();
    m_recentPak.clear();
    writeConfig();
    rebuildRecentMenus();
    if (m_hintLabel)
        m_hintLabel->setText(T("Recent files list cleared."));
}

void MainWindow::onExportBmpSingle()
{
    const int idx = currentFrame();
    if (idx < 0) {
        QMessageBox::information(this, T("GoldSrcSpr"), T("You must select a frame first!"));
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, T("Save to "),
                                                QDir(defaultExportDir()).filePath(defaultBaseName() + QStringLiteral("_%1.bmp").arg(idx)),
                                                QStringLiteral("Bitmap images (*.bmp)|*.bmp"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".bmp");
    QString err;
    if (!writeBmp24File(path, m_spr, idx, &err)) {
        QMessageBox::critical(this, T("Error!"), err);
        return;
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Saved: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::onExportTgaSingle()
{
    const int idx = currentFrame();
    if (idx < 0) {
        QMessageBox::information(this, T("GoldSrcSpr"), T("You must select a frame first!"));
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, T("Save to "),
                                                QDir(defaultExportDir()).filePath(defaultBaseName() + QStringLiteral("_%1.tga").arg(idx)),
                                                QStringLiteral("Targa images (*.tga)|*.tga"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".tga");
    QString err;
    if (!writeTga24File(path, m_spr, idx, &err)) {
        QMessageBox::critical(this, T("Error!"), err);
        return;
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Saved: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::onExportGifMulti()
{
    const QVector<int> frames = selectedFrames();
    if (frames.isEmpty()) {
        QMessageBox::information(this, T("GoldSrcSpr"), T("You must select frames to export!"));
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, T("Save to "),
                                                QDir(defaultExportDir()).filePath(defaultBaseName() + QStringLiteral(".gif")),
                                                QStringLiteral("GIF images (*.gif)|*.gif"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".gif");
    QString err;
    if (!writeGifFile(path, m_spr, frames, frames.size() > 1, &err)) {
        QMessageBox::critical(this, T("Error!"), err);
        return;
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Saved: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::onExportBmpMulti()
{
    const QVector<int> frames = selectedFrames();
    if (frames.isEmpty()) {
        QMessageBox::information(this, T("GoldSrcSpr"), T("You must select frames to export!"));
        return;
    }
    ExportBmpDialog dlg(this, m_spr, frames);
    dlg.exec();
}

void MainWindow::onExportQc()
{
    if (!m_hasSprite)
        return;
    QString path = QFileDialog::getSaveFileName(this, T("Save to "),
                                                QDir(defaultExportDir()).filePath(defaultBaseName() + QStringLiteral(".qc")),
                                                QStringLiteral("QC scripts (*.qc)|*.qc"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".qc");
    QString err;
    if (!exportQcFile(path, m_spr, &err)) {
        QMessageBox::critical(this, T("Error!"), err);
        return;
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Exported QC sequence: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::onExportGifSeq()
{
    if (!m_hasSprite)
        return;
    QString path = QFileDialog::getSaveFileName(this, T("Save to "),
                                                QDir(defaultExportDir()).filePath(defaultBaseName() + QStringLiteral(".gif")),
                                                QStringLiteral("GIF images (*.gif)|*.gif"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".gif");
    QVector<int> frames;
    for (int i = 0; i < m_spr.frames.size(); ++i)
        frames.append(i);
    QString err;
    if (!writeGifFile(path, m_spr, frames, true, &err)) {
        QMessageBox::critical(this, T("Error!"), err);
        return;
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Saved: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::onZoomActual()
{
    setZoomMode(1);
}

void MainWindow::onZoomFit()
{
    setZoomMode(0);
}

void MainWindow::onFullPreview()
{
    if (!m_hasSprite)
        return;
    QVector<QImage> frames;
    frames.reserve(m_spr.frames.size());
    for (int i = 0; i < m_spr.frames.size(); ++i)
        frames.append(m_spr.frameImage(i));
    auto *dlg = new PreviewDialog(this, frames, qBound(0, m_previewFrame, frames.size() - 1));
    dlg->setAttribute(Qt::WA_DeleteOnClose, true);
    dlg->show();
}

void MainWindow::onAbout()
{
    AboutDialog dlg(this);
    dlg.exec();
}


void MainWindow::retranslateUi()
{
    for (QAction *a : m_allActions) {
        const QString textKey = a->property("i18n_text").toString();
        const QString tipKey = a->property("i18n_tip").toString();
        if (!textKey.isEmpty())
            a->setText(I18n::instance().text(textKey));
        if (!tipKey.isEmpty()) {
            const QString tip = I18n::instance().text(tipKey);
            a->setToolTip(tip);
            a->setStatusTip(tip);
        }
    }
    if (m_fileMenu) m_fileMenu->setTitle(T("&File"));
    if (m_editMenu) m_editMenu->setTitle(T("&Edit"));
    if (m_frameMenu) m_frameMenu->setTitle(T("&Frame"));
    if (m_singleMenu) m_singleMenu->setTitle(T("&Single selection"));
    if (m_multiMenu) m_multiMenu->setTitle(T("&Multiple selection"));
    if (m_seqMenu) m_seqMenu->setTitle(T("&Sequence"));
    if (m_previewMenu) m_previewMenu->setTitle(T("&Preview"));
    if (m_languageMenu) m_languageMenu->setTitle(T("&Language"));
    if (m_helpMenu) m_helpMenu->setTitle(T("&Help"));
    if (m_recentSprMenu) m_recentSprMenu->setTitle(T("&Recent Sprites"));
    if (m_recentPakMenu) m_recentPakMenu->setTitle(T("Recent &PAK files"));
    rebuildRecentMenus();
    rebuildLanguageMenu();

    if (m_previewGroup) m_previewGroup->setTitle(T("Preview"));
    if (m_infoGroup) m_infoGroup->setTitle(T("Information"));
    if (m_lblType) m_lblType->setText(T("Type:"));
    if (m_lblFormat) m_lblFormat->setText(T("Format:"));
    if (m_lblDims) m_lblDims->setText(T("Dimensions:"));
    if (m_lblFrames) m_lblFrames->setText(T("Frames:"));
    if (m_lblBound) m_lblBound->setText(T("Bounding:"));
    if (m_btnZoomActual) m_btnZoomActual->setToolTip(T("Actual size"));
    if (m_btnZoomStretch) {
        m_btnZoomStretch->setText(T("Fit"));
        m_btnZoomStretch->setToolTip(T("Fit preview area"));
    }
    if (m_btnFullPreview) {
        m_btnFullPreview->setText(T("Full"));
        m_btnFullPreview->setToolTip(T("Full preview"));
    }
    if (m_combo) m_combo->setToolTip(T("Sprites in current folder or PAK"));
    if (m_loadingLabel)
        m_loadingLabel->setText(T("Loading sprite..."));
    if (m_statusLabel)
        m_statusLabel->setToolTip(T("Shows whether active sprite is loaded from PAK (pak file) or FS (from file system - directly from .spr file)"));
    if (m_frameList && m_hasSprite) {
        for (int i = 0; i < m_frameList->count() && i < m_spr.frames.size(); ++i) {
            const SprFrame &f = m_spr.frames.at(i);
            m_frameList->item(i)->setData(Qt::UserRole + 1, T("Dimensions: %1 x %2").arg(f.width).arg(f.height));
        }
    }
    if (m_hintLabel)
        m_hintLabel->setText(T("Ready."));
    if (m_hasSprite)
        setWindowTitle(T("GoldSrcSpr 1.0 - %1").arg(m_currentDisplay));
    else
        setWindowTitle(T("GoldSrcSpr 1.0"));
    if (m_hasSprite)
        updateInfoPanel();
    if (m_popupTitle)
        m_popupTitle->setHeaderText(T("Frame Index <%1>").arg(qMax(0, currentFrame())));
    if (m_frameList)
        m_frameList->viewport()->update();
}

void MainWindow::rebuildLanguageMenu()
{
    if (!m_languageMenu)
        return;
    m_languageMenu->clear();
    const I18n &i18n = I18n::instance();
    const QString sysName = i18n.systemLocaleName();
    const QString sysCode = i18n.systemLanguageCode();

    // Show the detected OS UI language and which pack it maps to.
    QAction *sysInfo = m_languageMenu->addAction(
        T("System language: %1 (%2)").arg(sysName, i18n.languageName(sysCode)));
    sysInfo->setEnabled(false);
    m_languageMenu->addSeparator();

    const QList<LanguageInfo> langs = i18n.languages();
    for (const LanguageInfo &li : langs) {
        const QString label = li.name + ((li.code == sysCode) ? T(" [system]") : QString());
        QAction *a = m_languageMenu->addAction(label);
        a->setCheckable(true);
        a->setChecked(li.code == i18n.currentCode());
        const QString code = li.code;
        connect(a, &QAction::triggered, this, [this, code]() {
            I18n::instance().setLanguage(code);
        });
    }
    m_languageMenu->addSeparator();
    if (m_actLangMaker) {
        m_languageMenu->addAction(m_actLangMaker);
        m_languageMenu->addAction(m_actOpenLangDir);
    }
}

void MainWindow::onLanguageMaker()
{
    LanguageMaker dlg(this);
    dlg.exec();
}

void MainWindow::onOpenLangFolder()
{
    const QString dir = I18n::instance().langDir(true);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::onExit()
{
    close();
}
