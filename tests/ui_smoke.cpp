// GUI smoke test: constructs each restored window, drives the compile wizard end-to-end
// and saves screenshots of every form for visual verification.
#include "aboutdialog.h"
#include "compilewizard.h"
#include "configdialog.h"
#include "i18n.h"
#include "langmaker.h"
#include "exportbmpdialog.h"
#include "exporters.h"
#include "gifencoder.h"
#include "mainwindow.h"
#include "pakarchive.h"
#include "pakform.h"
#include "palettedialog.h"
#include "previewdialog.h"
#include "progressform.h"
#include "splashscreen.h"
#include "sprformat.h"

#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QGroupBox>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QProgressBar>
#include <QRadioButton>
#include <QWidgetAction>
#include <QTableWidget>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QStackedWidget>
#include <QPainter>
#include <QPalette>
#include <QAbstractButton>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtEndian>
#include <cstdio>

static int failures = 0;
static void check(bool cond, const char *what)
{
    std::printf("%s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond)
        ++failures;
}

static void pump(int ms = 160)
{
    for (int i = 0; i < 4; ++i) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        QThread::msleep(ms / 4);
    }
}

static QPushButton *findButton(QWidget *root, const QString &contains)
{
    for (QPushButton *b : root->findChildren<QPushButton *>()) {
        if (b->text().contains(contains, Qt::CaseInsensitive))
            return b;
    }
    return nullptr;
}


static void autoCompleteFileDialog(const QString &absPath, const QString &buttonHint)
{
    auto *timer = new QTimer(qApp);
    timer->setInterval(80);
    QObject::connect(timer, &QTimer::timeout, [timer, absPath, buttonHint]() {
        auto *dlg = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        if (!dlg)
            return;
        QLineEdit *edit = dlg->findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
        if (!edit) {
            const QList<QLineEdit *> edits = dlg->findChildren<QLineEdit *>();
            if (!edits.isEmpty())
                edit = edits.first();
        }
        if (!edit)
            return;
        if (edit->text() != absPath)
            edit->setText(absPath);
        QPushButton *target = nullptr;
        for (QDialogButtonBox *box : dlg->findChildren<QDialogButtonBox *>()) {
            QPushButton *pb = nullptr;
            if (buttonHint == QLatin1String("Open"))
                pb = box->button(QDialogButtonBox::Open);
            else if (buttonHint == QLatin1String("Save"))
                pb = box->button(QDialogButtonBox::Save);
            if (!pb)
                pb = box->button(QDialogButtonBox::Ok);
            if (pb && pb->isEnabled()) {
                target = pb;
                break;
            }
        }
        if (!target) {
            for (QPushButton *b : dlg->findChildren<QPushButton *>()) {
                QString t = b->text();
                t.remove(QLatin1Char('&'));
                if (t.contains(buttonHint, Qt::CaseInsensitive) && b->isEnabled()) {
                    target = b;
                    break;
                }
            }
        }
        if (target) {
            std::printf("  [dialog] %s -> %s\n", buttonHint.toLocal8Bit().constData(), absPath.toLocal8Bit().constData());
            target->click();
            timer->stop();
            timer->deleteLater();
        }
    });
    timer->start();
}

static QByteArray makePak(const QString &name1, const QByteArray &d1, const QString &name2, const QByteArray &d2)
{
    auto put32 = [](QByteArray &b, quint32 v) {
        quint8 t[4];
        qToLittleEndian(v, t);
        b.append(reinterpret_cast<const char *>(t), 4);
    };
    QByteArray out;
    out += "PACK";
    put32(out, 12);
    put32(out, 128);
    const quint32 off1 = 12 + 128;
    const quint32 off2 = off1 + quint32(d1.size());
    auto rec = [&](const QString &name, quint32 off, quint32 sz) {
        QByteArray n = name.toLatin1();
        n.resize(56);
        out += n;
        put32(out, off);
        put32(out, sz);
    };
    rec(name1, off1, quint32(d1.size()));
    rec(name2, off2, quint32(d2.size()));
    out += d1;
    out += d2;
    return out;
}

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs, true);
    setvbuf(stdout, nullptr, _IONBF, 0);
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette pal = QApplication::style()->standardPalette();
    pal.setColor(QPalette::Window, QColor(0xF0, 0xF0, 0xF0));
    pal.setColor(QPalette::WindowText, Qt::black);
    pal.setColor(QPalette::Base, Qt::white);
    pal.setColor(QPalette::AlternateBase, QColor(0xF5, 0xF5, 0xF5));
    pal.setColor(QPalette::Text, Qt::black);
    pal.setColor(QPalette::Button, QColor(0xF0, 0xF0, 0xF0));
    pal.setColor(QPalette::ButtonText, Qt::black);
    pal.setColor(QPalette::Highlight, QColor(0x33, 0x99, 0xFF));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    QApplication::setPalette(pal);
    QApplication::setFont(QFont(QStringLiteral("MS Shell Dlg 2"), 8));
    I18n::instance().initialize();

    // ---- System language detection ----
    {
        const QStringList packs = {QStringLiteral("en"), QStringLiteral("zh_CN")};
        check(I18n::matchLanguageCode(QStringLiteral("zh-CN"), packs) == QStringLiteral("zh_CN"),
              "matchLanguageCode maps zh-CN to zh_CN");
        check(I18n::matchLanguageCode(QStringLiteral("zh_CN"), packs) == QStringLiteral("zh_CN"),
              "matchLanguageCode maps zh_CN to zh_CN");
        check(I18n::matchLanguageCode(QStringLiteral("en-US"), packs) == QStringLiteral("en"),
              "matchLanguageCode maps en-US to en");
        check(I18n::matchLanguageCode(QStringLiteral("fr_FR"), packs).isEmpty(),
              "matchLanguageCode returns empty for unsupported locale");
        const QString sysLocale = I18n::instance().systemLocaleName();
        const QString sysCode = I18n::instance().systemLanguageCode();
        check(!sysLocale.isEmpty() && I18n::instance().codes().contains(sysCode),
              "system locale resolved to an available language pack");
        I18n::instance().setLanguage(QStringLiteral("en"), false);
        I18n::instance().detectSystemLanguage(false);
        check(I18n::instance().currentCode() == sysCode,
              "detectSystemLanguage selects the OS language by default");
        I18n::instance().setLanguage(QStringLiteral("en"), false);
    }

    const QString samplePath = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                                          : QStringLiteral("../ghidra_work/out/samples/visual_raw.spr");
    QTemporaryDir tmp;
    const QString shotsDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("shots"));
    QDir().mkpath(shotsDir);
    const QString shotDir = (argc > 2) ? QString::fromLocal8Bit(argv[2]) : shotsDir;
    QDir().mkpath(shotDir);
    auto shot = [&](QWidget *w, const QString &name) {
        pump();
        const QString path = QDir(shotDir).filePath(name);
        w->grab().save(path);
        std::printf("shot %s\n", path.toLocal8Bit().constData());
    };

    // Prepare two bitmap frames.
    QImage bmpA(16, 16, QImage::Format_RGB32);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
            bmpA.setPixelColor(x, y, ((x + y) % 4 == 0) ? QColor(255, 255, 0) : ((x < 8) ? QColor(220, 30, 30) : QColor(30, 80, 220)));
    QImage bmpB(16, 16, QImage::Format_RGB32);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
            bmpB.setPixelColor(x, y, (y < 8) ? QColor(40, 200, 60) : QColor(240, 240, 240));
    const QString bmp1 = tmp.filePath(QStringLiteral("frame_a.bmp"));
    const QString bmp2 = tmp.filePath(QStringLiteral("frame_b.bmp"));
    bmpA.save(bmp1);
    bmpB.save(bmp2);

    // ---- Startup splash (TSplash / TimerSplash, Interval=1200) ----
    {
        SplashScreen::showSplash(QRect(), 1200);
        SplashScreen *sp = SplashScreen::active();
        check(sp != nullptr && sp->isVisible(), "SplashScreen shown at startup");
        if (sp) {
            check(sp->width() == 300 && sp->height() == 200, "SplashScreen matches 300x200 TSPLASH.dfm");
            check((sp->windowFlags() & Qt::FramelessWindowHint) != 0, "SplashScreen is frameless");
            check((sp->windowFlags() & Qt::WindowStaysOnTopHint) != 0, "SplashScreen stays on top");
            shot(sp, QStringLiteral("00_splash.png"));
            pump(1400);
            check(SplashScreen::active() == nullptr, "TimerSplash closes splash after 1200 ms");
        }
        SplashScreen::showSplash(QRect(), 0);
        sp = SplashScreen::active();
        check(sp != nullptr, "SplashScreen can be shown again");
        if (sp) {
            QMouseEvent click(QEvent::MouseButtonPress, QPointF(10, 10),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(sp, &click);
            pump(60);
            check(SplashScreen::active() == nullptr, "SplashScreen closes on click");
        }
    }

    // ---- Global progress form (TProgressForm) ----
    {
        ProgressForm *pf = ProgressForm::instance();
        check(pf != nullptr && pf->size() == QSize(379, 120), "ProgressForm matches 379x120 TPROGRESSFORM.dfm");
        QGroupBox *grp = pf->findChild<QGroupBox *>();
        QLineEdit *ed = pf->findChild<QLineEdit *>();
        QProgressBar *bar = pf->findChild<QProgressBar *>();
        QPushButton *cancelBtn = findButton(pf, QStringLiteral("Cancel"));
        check(grp && grp->title() == QStringLiteral("&Progress"), "ProgressForm GroupBox &Progress");
        check(ed && ed->isReadOnly(), "ProgressForm edInfo is read-only");
        check(bar != nullptr, "ProgressForm ProgressBar exists");
        check(cancelBtn && cancelBtn->text() == QStringLiteral("&Cancel") && cancelBtn->isFlat(),
              "ProgressForm flat &Cancel button");
        pf->start(3, QStringLiteral("Exporting files from pack..."));
        check(pf->isVisible() && pf->maximum() == 3 && pf->progress() == 0,
              "ProgressForm_Start shows with maximum");
        check(pf->infoText() == QStringLiteral("Exporting files from pack..."),
              "ProgressForm_Start sets info text");
        pf->setText(QStringLiteral("Extracting a to out/a"));
        pf->setText(QStringLiteral("Extracting b to out/b"));
        check(pf->progress() == 2 && pf->infoText().contains(QStringLiteral("Extracting b")),
              "ProgressForm_SetText advances progress");
        shot(pf, QStringLiteral("06a_progressform.png"));
        if (cancelBtn)
            cancelBtn->click();
        check(pf->isCanceled(), "TProgressForm_btnCancelClick sets cancel flag");
        pf->finish();
        check(!pf->isVisible() && !pf->isCanceled() && pf->progress() == 0,
              "ProgressForm_Finish hides and resets");
    }

    // ---- Main window ----
    {
        MainWindow w;
        w.show();
        pump();

        // HTML Manual menu and toolbar button removed.
        bool anyHtmlManual = false;
        for (QAction *a : w.findChildren<QAction *>()) {
            if (a->text().contains(QStringLiteral("HTML Manual"), Qt::CaseInsensitive)
                || a->toolTip().contains(QStringLiteral("HTML manual"), Qt::CaseInsensitive))
                anyHtmlManual = true;
        }
        check(!anyHtmlManual, "HTML Manual menu and toolbar action removed");
        QMenu *helpMenu = nullptr;
        QMenu *langMenu = nullptr;
        for (QAction *top : w.menuBar()->actions()) {
            if (QMenu *m = top->menu()) {
                if (m->title() == QStringLiteral("&Help")) helpMenu = m;
                if (m->title() == QStringLiteral("&Language")) langMenu = m;
            }
        }
        check(helpMenu && helpMenu->actions().size() == 1
                  && helpMenu->actions().first()->text() == QStringLiteral("&About..."),
              "Help menu contains only About");
        check(langMenu != nullptr, "Language menu exists");
        if (langMenu) {
            const QList<QAction *> acts = langMenu->actions();
            check(!acts.isEmpty() && !acts.first()->isEnabled()
                      && acts.first()->text().startsWith(QStringLiteral("System language:"))
                      && acts.first()->text().contains(I18n::instance().systemLocaleName()),
                  "Language menu displays detected system language");
            int marked = 0;
            for (QAction *a : acts) {
                if (a->text().contains(QStringLiteral(" [system]")))
                    ++marked;
            }
            check(marked == 1, "Language menu marks OS-matched pack");
            langMenu->popup(QPoint(160, 60));
            pump(60);
            langMenu->grab().save(QDir(shotDir).filePath(QStringLiteral("00d_language_menu.png")));
            langMenu->close();
            std::printf("  [i18n] OS locale=%s matched=%s\n",
                        I18n::instance().systemLocaleName().toLocal8Bit().constData(),
                        I18n::instance().systemLanguageCode().toLocal8Bit().constData());
        }

        w.loadFile(samplePath);
        pump();
        check(w.isVisible(), "main window visible");
        check(w.windowTitle().contains(QStringLiteral("GoldSrcSpr 1.0 -")) && w.windowTitle().contains(QStringLiteral("visual_raw.spr")),
              "main window title updated");
        check(w.statusPageIndex() == 1, "StatusBar returns to default page after loading");
        bool hasFsStatus = false;
        for (QLabel *l : w.findChildren<QLabel *>()) {
            if (l->text() == QStringLiteral("[FS]"))
                hasFsStatus = true;
        }
        check(hasFsStatus, "Idle status label shows [FS] for file-system sprite");
        shot(&w, QStringLiteral("00_main.png"));

        // StatusBar TNotebook "loading" page (Label1 + ProgressBar).
        w.setLoadingPage(true, 42);
        pump(60);
        check(w.statusPageIndex() == 0, "StatusBar loading page activated");
        QProgressBar *loadingBar = w.findChild<QProgressBar *>();
        check(loadingBar && loadingBar->value() == 42, "StatusBar loading progress driven");
        shot(&w, QStringLiteral("00b_loading_page.png"));
        w.setLoadingPage(false);
        check(w.statusPageIndex() == 1, "StatusBar default page restored");

        // ---- Frame list context popup (popup_viewer_eng) ----
        {
            QMenu *popup = nullptr;
            for (QMenu *m : w.findChildren<QMenu *>()) {
                bool copy = false, single = false, multi = false;
                for (QAction *a : m->actions()) {
                    if (a->text() == QStringLiteral("&Copy")) copy = true;
                    if (a->text() == QStringLiteral("&Single selection")) single = true;
                    if (a->text() == QStringLiteral("&Multiple selection")) multi = true;
                }
                if (copy && single && multi) { popup = m; break; }
            }
            check(popup != nullptr, "frame list popup_viewer_eng exists");
            if (popup) {
                QWidgetAction *titleAct = nullptr;
                QAction *copyAct = nullptr, *singleAct = nullptr, *multiAct = nullptr;
                for (QAction *a : popup->actions()) {
                    if (auto *wa = qobject_cast<QWidgetAction *>(a)) titleAct = wa;
                    else if (a->text() == QStringLiteral("&Copy")) copyAct = a;
                    else if (a->text() == QStringLiteral("&Single selection")) singleAct = a;
                    else if (a->text() == QStringLiteral("&Multiple selection")) multiAct = a;
                }
                check(titleAct && titleAct->defaultWidget(), "popup owner-drawn header exists");
                check(copyAct && singleAct && multiAct, "popup Copy/Single/Multi actions exist");
                check(singleAct && singleAct->menu() && singleAct->menu()->actions().size() == 2,
                      "popup Single selection submenu has BMP/TGA");
                check(multiAct && multiAct->menu() && multiAct->menu()->actions().size() == 2,
                      "popup Multiple selection submenu has GIF/BMP array");
                if (singleAct && singleAct->menu())
                    check(singleAct->menu()->actions().at(0)->text() == QStringLiteral("Save to &Bitmap")
                          && singleAct->menu()->actions().at(1)->text() == QStringLiteral("Save to &Tga Image"),
                          "popup single item captions match DFM");
                if (multiAct && multiAct->menu())
                    check(multiAct->menu()->actions().at(0)->text() == QStringLiteral("Export to &Animated Gif")
                          && multiAct->menu()->actions().at(1)->text() == QStringLiteral("Export to &Bitmaps Array"),
                          "popup multi item captions match DFM");
                QMetaObject::invokeMethod(&w, "prepareFramePopup", Q_ARG(int, 0));
                pump(40);
                check(titleAct && titleAct->defaultWidget()->accessibleName() == QStringLiteral("Frame Index <0>"),
                      "popup header shows frame index");
                check(copyAct && copyAct->isEnabled() && singleAct && singleAct->isEnabled(),
                      "popup Copy/Single enabled when frame loaded");
                QListWidget *frameList = w.findChild<QListWidget *>();
                const bool multiExpected = frameList && frameList->count() > 1;
                check(multiAct && multiAct->isEnabled() == multiExpected,
                      "popup Multi enabled depends on frame count");
            }
        }

        // Save sprite through the public export helper and verify.
        SprFile spr;
        QString err;
        QFile sf(samplePath);
        sf.open(QIODevice::ReadOnly);
        SprFile::loadData(sf.readAll(), &spr, &err);
        const QString tga = tmp.filePath(QStringLiteral("ui_frame.tga"));
        check(writeTga24File(tga, spr, 0, &err), "ui export TGA");
        ExportBmpDialog exp(&w, spr, {0});
        exp.show();
        pump();
        shot(&exp, QStringLiteral("08_export_bmp.png"));
        exp.close();

        // ---- Palette dialog ----
        PaletteDialog pd(&w, spr);
        pd.show();
        pump();
        shot(&pd, QStringLiteral("09_palette.png"));
        pd.close();

        // ---- Preview window ----
        QVector<QImage> previewFrames{spr.frameImage(0), spr.frameImage(0)};
        PreviewDialog pv(&w, previewFrames, 0);
        pv.show();
        pump();
        shot(&pv, QStringLiteral("07_preview.png"));
        pv.close();
    }

    // ---- About / Config ----
    {
        AboutDialog ab;
        ab.show();
        pump();
        shot(&ab, QStringLiteral("10_about.png"));
        ab.close();
        ConfigDialog cf;
        cf.show();
        pump();
        shot(&cf, QStringLiteral("11_config.png"));
        cf.close();
    }

    // ---- Compile wizard end-to-end ----
    {
        CompileWizard wiz;
        wiz.show();
        pump();
        shot(&wiz, QStringLiteral("01_wizard_welcome.png"));

        QListWidget *list = wiz.findChild<QListWidget *>();
        check(list != nullptr, "wizard bitmap list exists");
        if (list) {
            list->addItem(bmp1);
            list->addItem(bmp2);
        }
        QPushButton *next = findButton(&wiz, QStringLiteral("Next"));
        QPushButton *back = findButton(&wiz, QStringLiteral("Back"));
        check(next != nullptr && back != nullptr, "wizard buttons exist");
        next->click();
        pump();
        shot(&wiz, QStringLiteral("02_wizard_prepare.png"));

        // Prepare -> Next prompts for destination sprite path.
        const QString outSpr = tmp.filePath(QStringLiteral("wizard_out.spr"));
        autoCompleteFileDialog(tmp.filePath(QStringLiteral("wizard_out.spr")), QStringLiteral("Save"));
        next->click();
        pump(250);
        shot(&wiz, QStringLiteral("03_wizard_kind.png"));

        next->click();
        pump();
        shot(&wiz, QStringLiteral("04_wizard_status.png"));

        // Status -> Compile progress page -> Finished (6 pages total).
        QProgressBar *progress = wiz.findChild<QProgressBar *>();
        QStackedWidget *wizStack = wiz.findChild<QStackedWidget *>();
        check(progress != nullptr && wizStack && wizStack->count() == 6, "wizard Compile page and 6 steps exist");
        next->click();
        check(!next->isEnabled() && wizStack && wizStack->currentIndex() == 4,
              "wizard enters Compile page and disables Next");
        pump(60);
        shot(&wiz, QStringLiteral("04b_wizard_compile.png"));
        pump(350);
        check(progress && progress->value() == progress->maximum(), "wizard Compile progress reaches 100%");
        check(next->text().contains(QStringLiteral("Finish")), "wizard advances from Compile to Finished");
        shot(&wiz, QStringLiteral("05_wizard_finished.png"));

        next->click(); // Finish
        pump();
        check(QFile::exists(outSpr), "wizard wrote output .spr");
        SprFile compiled;
        QString err;
        if (SprFile::loadFile(outSpr, &compiled, &err)) {
            check(compiled.frames.size() == 2 && compiled.width == 16 && compiled.height == 16,
                  "wizard compiled sprite 2 frames 16x16");
            check(compiled.texFormat == 0 && compiled.type == 2, "wizard default type VP_PARALLEL / normal");
            check(compiled.frames.at(0).originX == -8 && compiled.frames.at(0).originY == -8, "wizard frame origin");
            const QString gif = tmp.filePath(QStringLiteral("wizard_anim.gif"));
            check(writeGifFile(gif, compiled, {0, 1}, true, &err) && QFileInfo(gif).size() > 40, "wizard sprite -> animated GIF");
        } else {
            check(false, "reload wizard output sprite");
        }
    }

    // ---- PAK explorer ----
    {
        QByteArray sprData;
        {
            QFile f(samplePath);
            f.open(QIODevice::ReadOnly);
            sprData = f.readAll();
        }
        const QByteArray pakBytes = makePak(QStringLiteral("sprites/visual_raw.spr"), sprData,
                                           QStringLiteral("docs/readme.txt"), QByteArray("hello pak"));
        const QString pakPath = tmp.filePath(QStringLiteral("sample.pak"));
        {
            QFile pf(pakPath);
            pf.open(QIODevice::WriteOnly);
            pf.write(pakBytes);
        }
        PakArchive pak;
        QString err;
        check(pak.load(pakPath, &err), "gui pak load");
        PakForm form;
        form.setArchive(&pak);
        form.show();
        pump();
        shot(&form, QStringLiteral("06_pakform.png"));

        // &File / &Object menu bar and Format_FileSize summary.
        QMenuBar *pakBar = form.findChild<QMenuBar *>();
        check(pakBar && pakBar->actions().size() == 2, "PakForm has &File and &Object menus");
        if (pakBar) {
            bool hasOpen = false, hasClose = false, hasSave = false, hasExport = false;
            for (QAction *top : pakBar->actions()) {
                QMenu *menu = top->menu();
                if (menu) {
                    for (QAction *a : menu->actions()) {
                        if (a->text() == QStringLiteral("&Open...")) hasOpen = true;
                        if (a->text() == QStringLiteral("&Close")) hasClose = true;
                        if (a->text() == QStringLiteral("&Save object...")) hasSave = true;
                        if (a->text() == QStringLiteral("&Export object(s)...")) hasExport = true;
                    }
                }
            }
            check(hasOpen && hasClose && hasSave && hasExport, "PakForm menu items match DFM");
        }
        QString pakStatus;
        for (QLabel *l : form.findChildren<QLabel *>())
            pakStatus += l->text() + QLatin1Char(' ');
        check(pakStatus.contains(QStringLiteral("Folder size:")) && pakStatus.contains(QStringLiteral("bytes")),
              "PakForm TreeClick shows Format_FileSize folder summary");
        QTableWidget *pakTable = form.findChild<QTableWidget *>();
        if (pakTable && pakTable->rowCount() > 0) {
            pakTable->selectRow(0);
            pump();
            QString selStatus;
            for (QLabel *l : form.findChildren<QLabel *>())
                selStatus += l->text() + QLatin1Char(' ');
            check(selStatus.contains(QStringLiteral("Selected size:")),
                  "PakForm shows selected entry size");
        }
        form.close();

        // ProgressForm integration in PAK batch export (ProgressForm_Start/SetText/Finish + Cancel).
        {
            auto put32 = [](QByteArray &b, quint32 v) {
                quint8 t[4];
                qToLittleEndian(v, t);
                b.append(reinterpret_cast<const char *>(t), 4);
            };
            const QStringList names = {QStringLiteral("a.txt"), QStringLiteral("b.txt"), QStringLiteral("c.txt")};
            const QList<QByteArray> datas = {QByteArray("AAA"), QByteArray("BBBB"), QByteArray("CCCCC")};
            QByteArray b3;
            b3 += "PACK";
            put32(b3, 12);
            put32(b3, quint32(names.size() * 64));
            quint32 off = 12 + quint32(names.size() * 64);
            for (int i = 0; i < names.size(); ++i) {
                QByteArray n = names.at(i).toLatin1();
                n.resize(56);
                b3 += n;
                put32(b3, off);
                put32(b3, quint32(datas.at(i).size()));
                off += quint32(datas.at(i).size());
            }
            for (const QByteArray &d : datas)
                b3 += d;
            const QString p3 = tmp.filePath(QStringLiteral("export3.pak"));
            {
                QFile f3(p3);
                f3.open(QIODevice::WriteOnly);
                f3.write(b3);
            }
            PakArchive pak3;
            check(pak3.load(p3, &err), "3-entry PAK for progress export loads");
            PakForm expForm;
            expForm.setArchive(&pak3);
            expForm.show();
            pump();
            QTableWidget *tbl = expForm.findChild<QTableWidget *>();
            if (tbl)
                tbl->selectAll();
            pump();

            ProgressForm *pf = ProgressForm::instance();
            int advanced = 0;
            QMetaObject::Connection c1 = QObject::connect(
                pf, &ProgressForm::advanced, pf, [&](int) { ++advanced; });
            const QString outDir = tmp.filePath(QStringLiteral("exported"));
            QDir().mkpath(outDir);
            check(expForm.exportSelectedTo(outDir, false), "PAK batch export completes all entries");
            QObject::disconnect(c1);
            check(advanced == 3 && !pf->isVisible() && pf->progress() == 0,
                  "ProgressForm drove 3 steps and finished");
            check(QFile::exists(QDir(outDir).filePath(QStringLiteral("a.txt")))
                      && QFile::exists(QDir(outDir).filePath(QStringLiteral("b.txt")))
                      && QFile::exists(QDir(outDir).filePath(QStringLiteral("c.txt"))),
                  "PAK batch export wrote all 3 files");

            const QString cancelDir = tmp.filePath(QStringLiteral("canceled"));
            QDir().mkpath(cancelDir);
            int seen = 0;
            QMetaObject::Connection c2 = QObject::connect(
                pf, &ProgressForm::advanced, pf, [&](int) {
                    ++seen;
                    if (seen == 2)
                        pf->cancel();
                });
            bool ok = expForm.exportSelectedTo(cancelDir, false);
            QObject::disconnect(c2);
            check(!ok && seen == 2, "ProgressForm cancel aborts PAK export");
            check(QFile::exists(QDir(cancelDir).filePath(QStringLiteral("a.txt")))
                      && !QFile::exists(QDir(cancelDir).filePath(QStringLiteral("b.txt")))
                      && !QFile::exists(QDir(cancelDir).filePath(QStringLiteral("c.txt"))),
                  "Cancel stops remaining PAK extractions");
            check(!pf->isVisible() && !pf->isCanceled(), "ProgressForm finished after cancel");
            expForm.close();
        }
    }


    // ---- QC compile scenario ----
    {
        const QString qcPath = tmp.filePath(QStringLiteral("compiled.qc"));
        {
            QFile qf(qcPath);
            qf.open(QIODevice::WriteOnly);
            qf.write("$spritename    qc_sprite\n$type          VP_PARALLEL_ORIENTED\n$texture       INDEXALPHA\n"
                     "$beamlength    16\n$sync          1\n"
                     "$load          frame_a.bmp\n$load          frame_b.bmp\n"
                     "$frame         1   0   0   0\n$frame         2   0   0   0\n");
        }
        CompileWizard wiz;
        wiz.show();
        pump();
        QString qerr;
        check(wiz.preloadQc(qcPath, &qerr), "wizard preloads QC file");
        pump();
        QListWidget *list = wiz.findChild<QListWidget *>();
        check(list && list->count() == 2, "QC parse loaded 2 bitmaps");
        shot(&wiz, QStringLiteral("12_wizard_qc_prepare.png"));
        QPushButton *next = findButton(&wiz, QStringLiteral("Next"));
        autoCompleteFileDialog(tmp.filePath(QStringLiteral("qc_out.spr")), QStringLiteral("Save"));
        next->click();
        pump(250);
        int checkedFmt = -1;
        for (QRadioButton *rb : wiz.findChildren<QRadioButton *>()) {
            if (rb->isChecked() && rb->text().contains(QStringLiteral("Index Alpha")))
                checkedFmt = 2;
        }
        check(checkedFmt == 2, "QC $texture INDEXALPHA selected in wizard");
        bool typeSet = false;
        for (QComboBox *cb : wiz.findChildren<QComboBox *>()) {
            if (cb->currentText() == QStringLiteral("VP_PARALLEL_ORIENTED"))
                typeSet = true;
        }
        check(typeSet, "QC $type applied in wizard");
        shot(&wiz, QStringLiteral("13_wizard_qc_kind.png"));
        next->click();
        pump();
        shot(&wiz, QStringLiteral("14_wizard_qc_status.png"));
        next->click();
        pump(60);
        shot(&wiz, QStringLiteral("14b_wizard_qc_compile.png"));
        pump(350);
        bool finished = false;
        for (QPushButton *b : wiz.findChildren<QPushButton *>()) {
            if (b->text().contains(QStringLiteral("Finish")))
                finished = true;
        }
        check(finished, "QC scenario compiled to finished page");
        SprFile qcOut;
        QString err;
        if (SprFile::loadFile(tmp.filePath(QStringLiteral("qc_out.spr")), &qcOut, &err)) {
            check(qcOut.texFormat == 2, "QC compiled texture format = indexalpha");
            check(qcOut.type == 4, "QC compiled sprite type = vp_parallel_oriented");
            check(qcOut.frames.size() == 2, "QC compiled 2 frames");
            check(qcOut.beamLength > 15.9f && qcOut.beamLength < 16.1f, "QC beamlength applied");
            check(qcOut.syncType == 1, "QC sync applied");
        } else {
            check(false, "QC compiled sprite readable");
        }
        wiz.close();
    }

    // ---- Main window navigation + PAK integration ----
    {
        const QString navDir = tmp.filePath(QStringLiteral("nav"));
        QDir().mkpath(navDir);
        QByteArray data;
        {
            QFile f(samplePath);
            f.open(QIODevice::ReadOnly);
            data = f.readAll();
        }
        for (const QString &n : {QStringLiteral("a.spr"), QStringLiteral("b.spr"), QStringLiteral("c.spr")}) {
            QFile f(QDir(navDir).filePath(n));
            f.open(QIODevice::WriteOnly);
            f.write(data);
        }
        MainWindow w;
        w.show();
        pump();
        check(w.loadFile(QDir(navDir).filePath(QStringLiteral("a.spr"))), "nav load a.spr");
        pump();
        QComboBox *combo = nullptr;
        for (QComboBox *c : w.findChildren<QComboBox *>()) {
            if (c->count() == 3)
                combo = c;
        }
        check(combo != nullptr, "nav combo lists 3 sprites");
        QMetaObject::invokeMethod(&w, "onNext");
        pump();
        check(w.windowTitle().endsWith(QStringLiteral("b.spr")), "Next -> b.spr");
        QMetaObject::invokeMethod(&w, "onNext");
        pump();
        check(w.windowTitle().endsWith(QStringLiteral("c.spr")), "Next -> c.spr");
        QMetaObject::invokeMethod(&w, "onNext");
        pump();
        check(w.windowTitle().endsWith(QStringLiteral("a.spr")), "Next wraps -> a.spr");
        QMetaObject::invokeMethod(&w, "onPrev");
        pump();
        check(w.windowTitle().endsWith(QStringLiteral("c.spr")), "Prev wraps -> c.spr");
        if (combo) {
            QMetaObject::invokeMethod(&w, "onComboActivated", Q_ARG(int, 1));
            pump();
            check(w.windowTitle().endsWith(QStringLiteral("b.spr")), "combo selection loads b.spr");
        }
        w.showMinimized();
        w.close();
        pump();

        // Open PAK via MainWindow and load sprite from PAK.
        QByteArray sprData;
        {
            QFile f(samplePath);
            f.open(QIODevice::ReadOnly);
            sprData = f.readAll();
        }
        const QString pakPath = tmp.filePath(QStringLiteral("nav/sample.pak"));
        {
            QFile pf(pakPath);
            pf.open(QIODevice::WriteOnly);
            pf.write(makePak(QStringLiteral("sprites/visual_raw.spr"), sprData,
                             QStringLiteral("docs/readme.txt"), QByteArray("hello pak")));
        }
        MainWindow wp;
        wp.show();
        pump();
        check(wp.openPakPath(pakPath), "main opens PAK");
        pump();
        PakForm *form = wp.findChild<PakForm *>();
        check(form != nullptr, "PakForm created by MainWindow");
        if (form) {
            QTreeWidget *tree = form->findChild<QTreeWidget *>();
            QTableWidget *table = form->findChild<QTableWidget *>();
            check(tree && table, "PakForm tree/table exist");
            if (tree && table) {
                QTreeWidgetItem *spritesItem = nullptr;
                for (QTreeWidgetItemIterator it(tree); *it; ++it) {
                    if ((*it)->text(0) == QStringLiteral("sprites"))
                        spritesItem = *it;
                }
                check(spritesItem != nullptr, "PAK tree has sprites folder");
                if (spritesItem) {
                    tree->setCurrentItem(spritesItem);
                    pump();
                    check(table->rowCount() == 1 && table->item(0, 0)->text() == QStringLiteral("visual_raw.spr"),
                          "PAK folder lists visual_raw.spr");
                    shot(form, QStringLiteral("13_pakform_files.png"));

                    // TPakForm_TreeDblClick: open the .spr and close the PAK window.
                    emit tree->itemDoubleClicked(spritesItem, 0);
                    pump();
                    check(wp.windowTitle().contains(QStringLiteral("visual_raw.spr")),
                          "PAK tree double-click loads .spr");
                    check(!form->isVisible(), "PAK tree double-click closes exploration window");
                    form->show();
                    pump();
                }
            }
            QMetaObject::invokeMethod(&wp, "onPakEntryRequested", Q_ARG(QString, QStringLiteral("sprites/visual_raw.spr")));
            pump();
            check(wp.windowTitle().contains(QStringLiteral("visual_raw.spr")), "sprite loaded from PAK");
            shot(&wp, QStringLiteral("14_main_from_pak.png"));
        }
        QMetaObject::invokeMethod(&wp, "onClosePak");
        pump();
        check(!wp.windowTitle().contains(QStringLiteral("visual_raw.spr")), "Close PAK clears PAK sprite");
    }


    // ---- About dialog content and multi-language / Language Maker ----
    {
        AboutDialog about;
        about.show();
        pump();
        QStringList aboutTexts;
        for (QLabel *l : about.findChildren<QLabel *>())
            aboutTexts.append(l->text());
        const QString allAbout = aboutTexts.join(QLatin1Char('\n'));
        check(allAbout.contains(QStringLiteral("GoldSrcSpr")), "About shows GoldSrcSpr");
        check(allAbout.contains(QStringLiteral("BigChungusqi")) && allAbout.contains(QStringLiteral("deepseek")),
              "About authors = BigChungusqi, deepseek");
        check(allAbout.contains(QStringLiteral("reverse engineering")) && allAbout.contains(QStringLiteral("SprExplorer.exe")),
              "About emphasizes reverse engineering of SprExplorer.exe");
        check(!allAbout.contains(QStringLiteral("Vyacheslav"), Qt::CaseInsensitive)
                  && !allAbout.contains(QStringLiteral("Djura"), Qt::CaseInsensitive)
                  && !allAbout.contains(QStringLiteral("wrenchsoftware"), Qt::CaseInsensitive)
                  && !allAbout.contains(QStringLiteral("hoaxer"), Qt::CaseInsensitive)
                  && !allAbout.contains(QStringLiteral("http"), Qt::CaseInsensitive),
              "About removed original content and web links");
        shot(&about, QStringLiteral("10_about.png"));
        about.close();

        // Runtime language switch to Simplified Chinese.
        MainWindow w;
        w.show();
        pump();
        w.loadFile(samplePath);
        pump();
        I18n::instance().setLanguage(QStringLiteral("zh_CN"));
        pump();
        check(I18n::instance().currentCode() == QStringLiteral("zh_CN"), "language switched to zh_CN");
        bool fileActionChinese = false;
        for (QMenu *m : w.findChildren<QMenu *>()) {
            if (m->title() == QStringLiteral("&文件") || m->title() == QStringLiteral("文件"))
                fileActionChinese = true;
        }
        for (QAction *a : w.findChildren<QAction *>()) {
            if (a->property("i18n_text").toString() == QStringLiteral("&New Sprite")
                && a->text().contains(QStringLiteral("新建精灵")))
                fileActionChinese = true;
        }
        check(fileActionChinese, "main window menus retranslated live");
        bool sysLangChinese = false, sysMarkChinese = false, htmlManualChinese = false;
        for (QMenu *m : w.findChildren<QMenu *>()) {
            for (QAction *a : m->actions()) {
                if (a->text().startsWith(QStringLiteral("系统语言：")))
                    sysLangChinese = true;
                if (a->text().contains(QStringLiteral(" [系统]")))
                    sysMarkChinese = true;
                if (a->text().contains(QStringLiteral("HTML 手册")))
                    htmlManualChinese = true;
            }
        }
        check(sysLangChinese && sysMarkChinese, "system language info retranslated in Chinese");
        check(!htmlManualChinese, "no HTML Manual action in Chinese UI");
        for (QMenu *m : w.findChildren<QMenu *>()) {
            if (m->title().contains(QStringLiteral("语言"))) {
                m->popup(QPoint(160, 60));
                pump(60);
                m->grab().save(QDir(shotDir).filePath(QStringLiteral("00e_language_menu_zh_CN.png")));
                m->close();
                break;
            }
        }
        bool loadingChinese = false;
        for (QLabel *l : w.findChildren<QLabel *>()) {
            if (l->text().contains(QStringLiteral("正在加载精灵")))
                loadingChinese = true;
        }
        check(loadingChinese, "StatusBar loading label retranslated live");
        ProgressForm *pfZh = ProgressForm::instance();
        QGroupBox *pgZh = pfZh->findChild<QGroupBox *>();
        check(pgZh && pgZh->title().contains(QStringLiteral("进度"))
                  && findButton(pfZh, QStringLiteral("取消")) != nullptr,
              "ProgressForm retranslated live");
        SplashScreen::showSplash(QRect(), 0);
        if (SplashScreen::active())
            shot(SplashScreen::active(), QStringLiteral("00c_splash_zh_CN.png"));
        SplashScreen::closeActive();
        shot(&w, QStringLiteral("15_main_zh_CN.png"));

        // Language Maker in Chinese UI.
        {
            LanguageMaker lm(&w);
            lm.show();
            pump();
            check(lm.findChild<QTableWidget *>() != nullptr, "Language Maker has string table");
            shot(&lm, QStringLiteral("16_langmaker_zh_CN.png"));
            lm.close();
        }

        // Language Maker: create a new language, translate a key, apply and verify.
        I18n::instance().setLanguage(QStringLiteral("en"));
        pump();
        const QString testCode = QStringLiteral("tlh");
        const QString testFile = I18n::instance().externalPackPath(testCode);
        QFile::remove(testFile);
        {
            LanguageMaker lm(&w);
            lm.show();
            pump();
            QPushButton *newBtn = findButton(&lm, QStringLiteral("New language"));
            check(newBtn != nullptr, "Language Maker New button exists");
            if (newBtn) {
                newBtn->click();
                pump();
                QLineEdit *codeEdit = nullptr;
                QLineEdit *nameEdit = nullptr;
                for (QLineEdit *e : lm.findChildren<QLineEdit *>()) {
                    if (e->placeholderText().contains(QStringLiteral("fr, de")))
                        codeEdit = e;
                }
                const QList<QLineEdit *> edits = lm.findChildren<QLineEdit *>();
                if (edits.size() >= 4)
                    nameEdit = edits.at(1);
                check(codeEdit != nullptr, "Language Maker code field found");
                if (codeEdit) {
                    codeEdit->setText(testCode);
                    if (nameEdit)
                        nameEdit->setText(QStringLiteral("Test Language"));
                }
                QTableWidget *table = lm.findChild<QTableWidget *>();
                QPlainTextEdit *transEdit = nullptr;
                const QList<QPlainTextEdit *> plains = lm.findChildren<QPlainTextEdit *>();
                if (plains.size() >= 2)
                    transEdit = plains.at(1);
                int rowFile = -1;
                if (table) {
                    for (int r = 0; r < table->rowCount(); ++r) {
                        if (table->item(r, 0) && table->item(r, 0)->data(Qt::UserRole).toString() == QStringLiteral("&File")) {
                            rowFile = r;
                            break;
                        }
                    }
                    if (rowFile >= 0) {
                        table->selectRow(rowFile);
                        pump(60);
                    }
                }
                check(rowFile >= 0 && transEdit != nullptr, "Language Maker found &File row and editor");
                if (rowFile >= 0 && transEdit) {
                    transEdit->setPlainText(QStringLiteral("FILE_TEST"));
                    QPushButton *applyRow = findButton(&lm, QStringLiteral("Apply translation"));
                    if (applyRow)
                        applyRow->click();
                    pump(60);
                    QPushButton *applyLang = findButton(&lm, QStringLiteral("Apply language"));
                    check(applyLang != nullptr, "Language Maker Apply language button exists");
                    if (applyLang)
                        applyLang->click();
                    pump(200);
                }
            }
        }
        check(QFile::exists(testFile), "Language Maker wrote external language json");
        check(I18n::instance().currentCode() == testCode, "Language Maker applied new language");
        check(I18n::instance().text(QStringLiteral("&File")) == QStringLiteral("FILE_TEST"), "new translation active at runtime");
        bool liveActionUpdated = false;
        for (QMenu *m : w.findChildren<QMenu *>()) {
            if (m->title() == QStringLiteral("FILE_TEST"))
                liveActionUpdated = true;
        }
        check(liveActionUpdated, "MainWindow menu retranslated by Language Maker");
        QFile::remove(testFile);
        I18n::instance().rescan();
        I18n::instance().setLanguage(QStringLiteral("en"));
        pump();
        check(I18n::instance().text(QStringLiteral("&File")) == QStringLiteral("&File"), "language restored to English");
    }

    std::printf("\n%s (%d failure(s))\n", failures == 0 ? "UI SMOKE PASSED" : "UI SMOKE FAILED", failures);
    return failures == 0 ? 0 : 1;
}
