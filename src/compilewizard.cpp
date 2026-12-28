#include "compilewizard.h"
#include "i18n.h"
#include "sprformat.h"
#include "spritecompiler.h"
#include "exporters.h"
#include "previewdialog.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {
QWidget *makeHeader(const QString &title, const QString &hint, QWidget *parent)
{
    auto *frame = new QWidget(parent);
    frame->setStyleSheet(QStringLiteral("background: white;"));
    frame->setFixedHeight(62);
    auto *vl = new QVBoxLayout(frame);
    vl->setContentsMargins(24, 8, 12, 6);
    vl->setSpacing(2);
    auto *t = new QLabel(title, frame);
    QFont f = t->font();
    f.setBold(true);
    t->setFont(f);
    auto *h = new QLabel(hint, frame);
    h->setWordWrap(true);
    vl->addWidget(t);
    vl->addWidget(h);
    return frame;
}
} // namespace

CompileWizard::CompileWizard(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(T("Create new sprite"));
    resize(520, 405);
    setSizeGripEnabled(false);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack, 1);

    // ---------- Page 0: Welcome ----------
    {
        auto *page = new QWidget(this);
        page->setStyleSheet(QStringLiteral("background: white;"));
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(16, 18, 16, 12);
        auto *title = new QLabel(T("Welcome to the Sprite Creation Wizard"), page);
        QFont tf = title->font();
        tf.setPointSize(tf.pointSize() + 4);
        tf.setBold(true);
        title->setFont(tf);
        vl->addWidget(title);
        vl->addSpacing(18);
        auto *text = new QLabel(QStringLiteral(
                                    "This wizard will guide you through the process of creating a new\n"
                                    "Half-Life sprite file. You can either create a new sprite from scratch,\n"
                                    "or compile an existing .qc file.\n\n"
                                    "Please, select the kind of sprite creation:"),
                                page);
        vl->addWidget(text);
        vl->addSpacing(14);
        m_riNew = new QRadioButton(T("Create &new sprite"), page);
        m_riQc = new QRadioButton(T("&Use existing .qc file"), page);
        m_riNew->setChecked(true);
        vl->addWidget(m_riNew);
        vl->addWidget(m_riQc);
        vl->addSpacing(18);
        vl->addWidget(new QLabel(T("Click Next to continue, or cancel to exit this wizard."), page));
        vl->addStretch(1);
        m_stack->addWidget(page);
    }

    // ---------- Page 1: Prepare ----------
    {
        auto *page = new QWidget(this);
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(0, 0, 0, 0);
        vl->setSpacing(4);
        vl->addWidget(makeHeader(T("Add Bitmaps"),
                                 QStringLiteral("On this step you must specify bitmap files, which will be compiled into sprite.\n"
                                                "First image's palette will be global for sprite."),
                                 page));
        m_bitmaps = new QListWidget(page);
        m_bitmaps->setSelectionMode(QAbstractItemView::ExtendedSelection);
        auto *listRow = new QHBoxLayout();
        auto *btnCol = new QVBoxLayout();
        auto *btnAdd = new QPushButton(T("&Add"), page);
        auto *btnRemove = new QPushButton(T("&Remove"), page);
        auto *btnUp = new QPushButton(T("&Up"), page);
        auto *btnDown = new QPushButton(T("&Down"), page);
        auto *btnSort = new QPushButton(T("&Sort"), page);
        auto *btnPreview = new QPushButton(T("&Preview"), page);
        for (QPushButton *b : {btnAdd, btnRemove, btnUp, btnDown, btnSort, btnPreview})
            b->setFixedWidth(70);
        btnCol->addWidget(btnAdd);
        btnCol->addWidget(btnRemove);
        btnCol->addWidget(btnUp);
        btnCol->addWidget(btnDown);
        btnCol->addWidget(btnSort);
        btnCol->addWidget(btnPreview);
        btnCol->addStretch(1);
        listRow->addWidget(m_bitmaps, 1);
        listRow->addLayout(btnCol);
        auto *listWrap = new QWidget(page);
        auto *lw = new QVBoxLayout(listWrap);
        lw->setContentsMargins(40, 8, 12, 4);
        lw->addLayout(listRow);
        vl->addWidget(listWrap, 1);
        auto *note = new QLabel(T("Click Next to try to compile specified bitmaps into sprite file."), page);
        note->setContentsMargins(40, 2, 12, 8);
        vl->addWidget(note);
        m_stack->addWidget(page);

        connect(btnAdd, &QPushButton::clicked, this, &CompileWizard::onAdd);
        connect(btnRemove, &QPushButton::clicked, this, &CompileWizard::onRemove);
        connect(btnUp, &QPushButton::clicked, this, &CompileWizard::onUp);
        connect(btnDown, &QPushButton::clicked, this, &CompileWizard::onDown);
        connect(btnSort, &QPushButton::clicked, this, &CompileWizard::onSort);
        connect(btnPreview, &QPushButton::clicked, this, &CompileWizard::onPreview);
    }

    // ---------- Page 2: Kind ----------
    {
        auto *page = new QWidget(this);
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(0, 0, 0, 0);
        vl->setSpacing(4);
        vl->addWidget(makeHeader(T("Properties"),
                                 T("On this step, you must specify the sprite's properties."), page));

        auto *body = new QWidget(page);
        auto *bl = new QVBoxLayout(body);
        bl->setContentsMargins(30, 4, 30, 8);
        bl->setSpacing(6);

        auto *gbFmt = new QGroupBox(T("Texture format"), body);
        auto *fmtLayout = new QVBoxLayout(gbFmt);
        const QString names[4] = {
            T("Normal (no transparency)"),
            T("Additive"),
            T("Index Alpha (palette index used as alpha)"),
            T("Alpha Test (last palette colour is transparent)")};
        for (int i = 0; i < 4; ++i) {
            m_fmt[i] = new QRadioButton(names[i], gbFmt);
            fmtLayout->addWidget(m_fmt[i]);
        }
        m_fmt[0]->setChecked(true);
        bl->addWidget(gbFmt);

        auto *gbType = new QGroupBox(T("Sprite type"), body);
        auto *tl = new QVBoxLayout(gbType);
        auto *typeInfo = new QLabel(QStringLiteral(
                                        "Describes how sprites are oriented in the world.  It is only a partially implemented\n"
                                        "feature, and Half-Life does not fully respond in all video modes to any adjustment\n"
                                        "of orientation.  Leave this line in, set to \"VP_PARALLEL\" for consistent results in the\n"
                                        "engine."),
                                    gbType);
        typeInfo->setWordWrap(true);
        m_type = new QComboBox(gbType);
        m_type->setEditable(true);
        m_type->addItems({QStringLiteral("VP_PARALLEL_UPRIGHT"), QStringLiteral("FACING_UPRIGHT"),
                          QStringLiteral("VP_PARALLEL"), QStringLiteral("ORIENTED"),
                          QStringLiteral("VP_PARALLEL_ORIENTED")});
        m_type->setCurrentText(QStringLiteral("VP_PARALLEL"));
        tl->addWidget(typeInfo);
        tl->addWidget(m_type);
        bl->addWidget(gbType);

        auto *gbPal = new QGroupBox(T("Palette"), body);
        auto *pl = new QHBoxLayout(gbPal);
        pl->addWidget(new QLabel(T("Active frame (to build palette from):"), gbPal));
        m_activeFrame = new QSpinBox(gbPal);
        m_activeFrame->setRange(0, 0);
        m_activeFrame->setMinimumWidth(180);
        pl->addWidget(m_activeFrame);
        pl->addStretch(1);
        bl->addWidget(gbPal);
        bl->addStretch(1);
        vl->addWidget(body, 1);
        m_stack->addWidget(page);
    }

    // ---------- Page 3: Status ----------
    {
        auto *page = new QWidget(this);
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(0, 0, 0, 0);
        vl->setSpacing(4);
        vl->addWidget(makeHeader(T("Information"),
                                 QStringLiteral("Everything is ready to compile a sprite file. Read the text below for possible\n"
                                                "warnings within compilation process."),
                                 page));
        auto *wrap = new QWidget(page);
        auto *wl = new QVBoxLayout(wrap);
        wl->setContentsMargins(32, 8, 32, 8);
        m_statusText = new QPlainTextEdit(wrap);
        m_statusText->setReadOnly(true);
        wl->addWidget(m_statusText);
        vl->addWidget(wrap, 1);
        m_stack->addWidget(page);
    }

    // ---------- Page 4: Compile ----------
    {
        auto *page = new QWidget(this);
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(0, 0, 0, 0);
        vl->setSpacing(4);
        vl->addWidget(makeHeader(T("Compiling"),
                                 T("Please wait, while Sprite Explorer creates sprite file..."),
                                 page));
        auto *wrap = new QWidget(page);
        auto *wl = new QVBoxLayout(wrap);
        wl->setContentsMargins(32, 20, 32, 8);
        wl->addWidget(new QLabel(T("Compilation progress:"), wrap));
        m_progress = new QProgressBar(wrap);
        m_progress->setFixedHeight(21);
        wl->addWidget(m_progress);
        wl->addStretch(1);
        vl->addWidget(wrap, 1);
        m_stack->addWidget(page);
    }

    // ---------- Page 5: Finished ----------
    {
        auto *page = new QWidget(this);
        page->setStyleSheet(QStringLiteral("background: white;"));
        auto *vl = new QVBoxLayout(page);
        vl->setContentsMargins(24, 24, 24, 24);
        auto *title = new QLabel(T("Sprite compilation complete"), page);
        QFont tf = title->font();
        tf.setPointSize(tf.pointSize() + 3);
        tf.setBold(true);
        title->setFont(tf);
        vl->addWidget(title);
        vl->addSpacing(12);
        m_finishedLabel = new QLabel(page);
        m_finishedLabel->setWordWrap(true);
        vl->addWidget(m_finishedLabel);
        vl->addStretch(1);
        m_stack->addWidget(page);
    }

    // ---------- Navigation ----------
    auto *nav = new QFrame(this);
    nav->setFixedHeight(46);
    auto *nl = new QHBoxLayout(nav);
    nl->setContentsMargins(10, 8, 10, 8);
    m_btnBack = new QPushButton(T("< &Back"), nav);
    m_btnNext = new QPushButton(T("&Next >"), nav);
    m_btnCancel = new QPushButton(T("&Cancel"), nav);
    m_btnBack->setFixedWidth(80);
    m_btnNext->setFixedWidth(80);
    m_btnCancel->setFixedWidth(80);
    nl->addStretch(1);
    nl->addWidget(m_btnBack);
    nl->addWidget(m_btnNext);
    nl->addWidget(m_btnCancel);
    root->addWidget(nav);

    connect(m_btnBack, &QPushButton::clicked, this, &CompileWizard::onBack);
    connect(m_btnNext, &QPushButton::clicked, this, &CompileWizard::onNext);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    setStep(0);
}

bool CompileWizard::preloadQc(const QString &path, QString *err)
{
    if (!parseQcFile(path, err))
        return false;
    m_fromQc = true;
    m_riQc->setChecked(true);
    setStep(1);
    return true;
}

void CompileWizard::setStep(int step)
{
    m_step = step;
    m_stack->setCurrentIndex(step);
    // CompileWizard_Step: Back enabled on pages 1..3, disabled while compiling
    // and on the Finished page; Next disabled on the Compile page.
    m_btnBack->setEnabled(step >= 1 && step <= 3);
    m_btnNext->setEnabled(step != 4);
    m_btnNext->setText(step == 5 ? T("&Finish") : T("&Next >"));
    if (step == 3)
        updateStatusPage();
    if (step == 2) {
        const int count = m_bitmaps->count();
        m_activeFrame->setRange(0, qMax(0, count - 1));
    }
}

bool CompileWizard::parseQcFile(const QString &path, QString *err)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err)
            *err = T("Cannot open QC file.");
        return false;
    }
    const QStringList lines = QString::fromLocal8Bit(f.readAll()).split(QLatin1Char('\n'));
    const QDir qcDir = QFileInfo(path).absoluteDir();
    QStringList files;
    QString name;
    int type = 2;
    int fmt = 0;
    float beam = 0;
    int sync = 0;

    for (QString line : lines) {
        line = line.trimmed();
        if (line.startsWith(QStringLiteral("//")))
            continue;
        if (!line.startsWith(QLatin1Char('$')))
            continue;
        const int sp = line.indexOf(QRegularExpression(QStringLiteral("\\s")));
        const QString key = (sp < 0 ? line : line.left(sp)).toLower();
        const QString val = (sp < 0 ? QString() : line.mid(sp + 1).trimmed());
        if (key == QLatin1String("$load")) {
            if (val.isEmpty())
                continue;
            QString p = val;
            p.remove(QLatin1Char('"'));
            p = QDir::fromNativeSeparators(p);
            const QString full = QDir::isAbsolutePath(p) ? p : qcDir.absoluteFilePath(p);
            files.append(QDir::cleanPath(full));
        } else if (key == QLatin1String("$spritename")) {
            name = val;
        } else if (key == QLatin1String("$type")) {
            const int t = parseSpriteTypeName(val);
            if (t >= 0)
                type = t;
        } else if (key == QLatin1String("$texture")) {
            const int t = parseTexFormatName(val);
            if (t >= 0)
                fmt = t;
        } else if (key == QLatin1String("$beamlength")) {
            beam = val.toFloat();
        } else if (key == QLatin1String("$sync")) {
            sync = val.toInt();
        }
    }
    if (files.isEmpty()) {
        if (err)
            *err = T("No $load entries found in QC file.");
        return false;
    }
    m_bitmaps->clear();
    for (const QString &p : files)
        m_bitmaps->addItem(QDir::toNativeSeparators(p));
    if (!name.isEmpty())
        m_qcPath = path;
    m_beamLength = beam;
    m_syncType = sync;
    m_fmt[qBound(0, fmt, 3)]->setChecked(true);
    m_type->setCurrentText(spriteTypeDescribe(type));
    return true;
}

void CompileWizard::onNext()
{
    switch (m_step) {
    case 0: {
        if (m_riQc->isChecked()) {
            const QString path = QFileDialog::getOpenFileName(this, T("Open QC file"), QString(),
                                                              QStringLiteral("QC scripts (*.qc)|*.qc"));
            if (path.isEmpty())
                return;
            QString err;
            if (!parseQcFile(path, &err)) {
                QMessageBox::critical(this, T("Error"), err);
                return;
            }
            m_fromQc = true;
        }
        setStep(1);
        break;
    }
    case 1: {
        if (m_bitmaps->count() == 0) {
            QMessageBox::warning(this, T("Create new sprite"),
                                 T("You must add at least one bitmap file."));
            return;
        }
        if (m_outputPath.isEmpty()) {
            const QFileInfo first(m_bitmaps->item(0)->text());
            const QString suggestion = first.absolutePath() + QLatin1Char('/') + first.completeBaseName() + QStringLiteral(".spr");
            QString path = QFileDialog::getSaveFileName(this, T("Destination file:"), suggestion,
                                                        QStringLiteral("Half-Life sprites (*.spr)|*.spr"));
            if (path.isEmpty())
                return;
            if (QFileInfo(path).suffix().isEmpty())
                path += QStringLiteral(".spr");
            m_outputPath = path;
        }
        setStep(2);
        break;
    }
    case 2:
        setStep(3);
        break;
    case 3: {
        QStringList paths;
        for (int i = 0; i < m_bitmaps->count(); ++i)
            paths.append(m_bitmaps->item(i)->text());
        for (const QString &p : paths) {
            if (QImage(p).isNull()) {
                QMessageBox::critical(this, T("Error"),
                                      T("Cannot load bitmap: %1").arg(p));
                return;
            }
        }
        // TCompileForm_btn_nextClick case 3: switch to Compile page first,
        // then SaveSpriteFile updates the progress and finishes on page 5.
        setStep(4);
        if (m_progress) {
            m_progress->setRange(0, paths.size() + 2);
            m_progress->setValue(0);
        }
        QTimer::singleShot(0, this, [this, paths]() { runCompile(paths); });
        break;
    }
    case 4:
        // Compile page: Next is disabled; runCompile advances to Finished.
        break;
    case 5:
        accept();
        break;
    default:
        break;
    }
}

void CompileWizard::runCompile(const QStringList &paths)
{
    QVector<QImage> images;
    images.reserve(paths.size());
    for (const QString &p : paths) {
        QImage img(p);
        if (img.isNull()) {
            QMessageBox::critical(this, T("Error"), T("Cannot load bitmap: %1").arg(p));
            return;
        }
        images.append(img);
        if (m_progress)
            m_progress->setValue(images.size());
        QApplication::processEvents();
    }

    CompileOptions opt;
    opt.activeFrame = m_activeFrame->value();
    const int t = parseSpriteTypeName(m_type->currentText());
    opt.spriteType = (t >= 0) ? t : 2;
    for (int i = 0; i < 4; ++i) {
        if (m_fmt[i]->isChecked())
            opt.textureFormat = i;
    }
    opt.beamLength = m_beamLength;
    opt.syncType = m_syncType;

    SprFile spr;
    QString err;
    if (!compileSprite(images, opt, &spr, &err)) {
        QMessageBox::critical(this, T("Error"), err);
        return;
    }
    if (m_progress)
        m_progress->setValue(m_progress->maximum() - 1);
    QApplication::processEvents();

    if (!spr.saveFile(m_outputPath, &err)) {
        QMessageBox::critical(this, T("Error"), err);
        return;
    }
    if (m_progress)
        m_progress->setValue(m_progress->maximum());
    QApplication::processEvents();

    m_finishedLabel->setText(T("Sprite file successfully written:\n%1\n\nFrames: %2   Size: %3 x %4   Type: %5   Texture: %6")
                                 .arg(QDir::toNativeSeparators(m_outputPath))
                                 .arg(spr.frames.size())
                                 .arg(spr.width)
                                 .arg(spr.height)
                                 .arg(spriteTypeName(spr.type), texFormatDescribe(spr.texFormat)));
    QTimer::singleShot(220, this, [this]() { setStep(5); });
}

void CompileWizard::onBack()
{
    if (m_step >= 1 && m_step <= 3)
        setStep(m_step - 1);
}

void CompileWizard::onAdd()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        this, T("Add bitmaps"), QDir::currentPath(),
        QStringLiteral("Bitmap images (*.bmp);;Image files (*.bmp *.png *.jpg *.jpeg *.tga);;All files (*.*)"));
    for (const QString &f : files)
        m_bitmaps->addItem(QDir::toNativeSeparators(f));
}

void CompileWizard::onRemove()
{
    QList<int> rows;
    for (QListWidgetItem *it : m_bitmaps->selectedItems())
        rows.append(m_bitmaps->row(it));
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    for (int r : rows)
        delete m_bitmaps->takeItem(r);
}

void CompileWizard::onUp()
{
    const QList<QListWidgetItem *> sel = m_bitmaps->selectedItems();
    if (sel.isEmpty())
        return;
    QList<int> rows;
    for (auto *it : sel)
        rows.append(m_bitmaps->row(it));
    std::sort(rows.begin(), rows.end());
    if (rows.first() == 0)
        return;
    for (int r : rows) {
        auto *it = m_bitmaps->takeItem(r);
        m_bitmaps->insertItem(r - 1, it);
        it->setSelected(true);
    }
}

void CompileWizard::onDown()
{
    const QList<QListWidgetItem *> sel = m_bitmaps->selectedItems();
    if (sel.isEmpty() || m_bitmaps->count() == 0)
        return;
    QList<int> rows;
    for (auto *it : sel)
        rows.append(m_bitmaps->row(it));
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    if (rows.first() == m_bitmaps->count() - 1)
        return;
    for (int r : rows) {
        auto *it = m_bitmaps->takeItem(r);
        m_bitmaps->insertItem(r + 1, it);
        it->setSelected(true);
    }
}

void CompileWizard::onSort()
{
    const QList<QListWidgetItem *> sel = m_bitmaps->selectedItems();
    QStringList texts;
    for (int i = 0; i < m_bitmaps->count(); ++i)
        texts.append(m_bitmaps->item(i)->text());
    std::sort(texts.begin(), texts.end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    m_bitmaps->clear();
    m_bitmaps->addItems(texts);
    Q_UNUSED(sel);
}

void CompileWizard::onPreview()
{
    QVector<QImage> frames;
    QList<int> rows;
    for (QListWidgetItem *it : m_bitmaps->selectedItems())
        rows.append(m_bitmaps->row(it));
    std::sort(rows.begin(), rows.end());
    if (rows.isEmpty()) {
        for (int i = 0; i < m_bitmaps->count(); ++i)
            rows.append(i);
    }
    for (int r : rows) {
        QImage img(m_bitmaps->item(r)->text());
        if (!img.isNull())
            frames.append(img.convertToFormat(QImage::Format_ARGB32));
    }
    if (frames.isEmpty())
        return;
    auto *dlg = new PreviewDialog(this, frames, 0);
    dlg->setAttribute(Qt::WA_DeleteOnClose, true);
    dlg->show();
}

void CompileWizard::updateStatusPage()
{
    QStringList warnings;
    for (int i = 0; i < m_bitmaps->count(); ++i) {
        const QString path = m_bitmaps->item(i)->text();
        QImage img(path);
        if (img.isNull()) {
            warnings.append(T("      Cannot load bitmap - %1").arg(QFileInfo(path).fileName()));
            continue;
        }
        if ((img.width() % 8) != 0 || (img.height() % 8) != 0)
            warnings.append(T("      Dimensions are not multiple of 8 - %1").arg(path));
        if (img.width() > 256 || img.height() > 256)
            warnings.append(T("      Dimensions are more then 256 pixels - %1").arg(path));
    }
    QString text;
    text += T("Destination file:\n      %1\n\n").arg(QDir::toNativeSeparators(m_outputPath));
    text += T("      Sprite type: %1\n").arg(m_type->currentText().toUpper());
    int fmt = 0;
    for (int i = 0; i < 4; ++i) {
        if (m_fmt[i]->isChecked())
            fmt = i;
    }
    text += T("      Texture format: %1\n").arg(texFormatDescribe(fmt));
    text += T("      Frames count: %1\n").arg(m_bitmaps->count());
    text += T("      Active frame (palette source): %1\n\n").arg(m_activeFrame->value());
    text += T("Possible warnings:\n");
    if (warnings.isEmpty())
        text += T("      No problems found.\n");
    else
        text += warnings.join(QLatin1Char('\n')) + QLatin1Char('\n');
    m_statusText->setPlainText(text);
}
