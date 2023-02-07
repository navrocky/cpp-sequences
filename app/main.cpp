#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>
#include <iostream>

using namespace std;

int main(int argc, char* argv[])
{
    QCoreApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString& locale : uiLanguages) {
        const QString baseName = "signer_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    cout << "Signer" << endl;

    //    return a.exec();
    return 0;
}
