#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Istege bagli komut satiri secenekleri (arayuzu elle kullanmak icin gerekmez):
    //   --replay telemetri.txt   acilista dosyayi oynat
    //   --speed 100              satirlar arasi ms (varsayilan 100)
    //   --grab grafik.png        oynatma bitince goruntuyu kaydedip kapan
    QCommandLineParser cli;
    cli.addHelpOption();
    QCommandLineOption replayOpt("replay", "Telemetri dosyasini oynat.", "dosya");
    QCommandLineOption speedOpt("speed", "Satirlar arasi ms.", "ms", "100");
    QCommandLineOption grabOpt("grab", "Bitince ekran goruntusunu kaydet ve cik.", "png");
    cli.addOption(replayOpt);
    cli.addOption(speedOpt);
    cli.addOption(grabOpt);
    cli.process(app);

    MainWindow w;
    w.show();

    if (cli.isSet(replayOpt)) {
        if (cli.isSet(grabOpt)) {
            w.setGrabOnFinish(cli.value(grabOpt));
        }
        w.startReplay(cli.value(replayOpt), cli.value(speedOpt).toInt());
    }
    return app.exec();
}
