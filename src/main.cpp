#include "mainwindow.h"
#include "i18n.h"
#include "progressform.h"
#include "splashscreen.h"

#include <QApplication>
#include <QFont>
#include <QMessageBox>
#include <QPalette>
#include <QRect>
#include <QStyleFactory>
#include <exception>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("GoldSrcSpr"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));
    QApplication::setOrganizationName(QStringLiteral("GoldSrcSpr"));
    I18n::instance().initialize();

    // Classic light Windows look (the original is a 2003 Delphi VCL application).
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
    pal.setColor(QPalette::ToolTipBase, QColor(0xFF, 0xFF, 0xDC));
    pal.setColor(QPalette::ToolTipText, Qt::black);
    QApplication::setPalette(pal);
    QApplication::setFont(QFont(QStringLiteral("MS Shell Dlg 2"), 8));

    int rc = 0;
    try {
        // TSplash / TimerSplash (1200 ms) shown while the main form initializes.
        SplashScreen::showSplash(QRect(), 1200);

        MainWindow w;
        w.show();

        const QStringList args = QApplication::arguments();
        if (args.size() > 1) {
            const QString file = args.at(1);
            if (file.endsWith(QStringLiteral(".pak"), Qt::CaseInsensitive))
                w.openPakPath(file);
            else
                w.loadFile(file);
        }
        rc = app.exec();
        SplashScreen::closeActive();
        ProgressForm::resetInstance();
    } catch (const std::exception &e) {
        SplashScreen::closeActive();
        QMessageBox::critical(nullptr, T("GoldSrcSpr"),
                              T("Exception caught in GoldSrcSpr\r\n\r\nMessage: %1")
                                  .arg(QString::fromLocal8Bit(e.what())));
        rc = 1;
    } catch (...) {
        QMessageBox::critical(nullptr, T("GoldSrcSpr"),
                              T("Exception caught in GoldSrcSpr\r\n\r\nUnknown error."));
        rc = 1;
    }
    return rc;
}
