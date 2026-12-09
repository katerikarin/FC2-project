#include "mainwindow.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFont>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setWindowIcon(QIcon(QStringLiteral(":/sprites/app_icon.png")));

    const int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/ruins_pixel.ttf"));
    if (fontId != -1) {
        const QString family = QFontDatabase::applicationFontFamilies(fontId).value(0);
        QFont pixelFont(family, 10);
        pixelFont.setStyleStrategy(QFont::NoAntialias);
        a.setFont(pixelFont);
        a.setStyleSheet(QStringLiteral("* { font-family: '%1'; }").arg(family));
    }

    MainWindow w;
    w.show();
    return QApplication::exec();
}