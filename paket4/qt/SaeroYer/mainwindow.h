#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QTimer>
#include <QStringList>

#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QScatterSeries>
#include <QValueAxis>

class QComboBox;
class QPushButton;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Kart yokken test (SIL): dosyadaki satirlari intervalMs araliklarla okur
    void startReplay(const QString &filePath, int intervalMs = 100);
    // Oynatma bitince pencerenin goruntusunu kaydedip programi kapatir (grafik.png icin)
    void setGrabOnFinish(const QString &pngPath) { grabPath_ = pngPath; }

private slots:
    void refreshPorts();
    void toggleConnection();
    void onSerialReadyRead();
    void onSerialError(QSerialPort::SerialPortError error);
    void chooseReplayFile();
    void replayTick();
    void saveScreenshot();

private:
    void buildUi();
    void resetData();
    void processLine(const QString &line);
    void updateLabels();
    void updateAxes();
    void setStateIndicator(int state);
    void stopReplay();

    // arayuz
    QComboBox   *portBox_ = nullptr;
    QPushButton *refreshBtn_ = nullptr;
    QPushButton *connectBtn_ = nullptr;
    QPushButton *replayBtn_ = nullptr;
    QPushButton *shotBtn_ = nullptr;
    QLabel      *stateLabel_ = nullptr;
    QLabel      *validLabel_ = nullptr;
    QLabel      *badLabel_ = nullptr;
    QLabel      *lastBadLabel_ = nullptr;

    // grafik
    QChart         *chart_ = nullptr;
    QChartView     *view_ = nullptr;
    QLineSeries    *altSeries_ = nullptr;
    QLineSeries    *accSeries_ = nullptr;
    QScatterSeries *apogeeSeries_ = nullptr;
    QValueAxis     *axisX_ = nullptr;
    QValueAxis     *axisAlt_ = nullptr;
    QValueAxis     *axisAcc_ = nullptr;

    // veri kaynaklari
    QSerialPort port_;
    QTimer      replayTimer_;
    QStringList replayLines_;
    int         replayIndex_ = 0;
    QString     grabPath_;

    // sayaclar
    int    valid_ = 0;
    int    bad_ = 0;
    double maxT_ = 0.0;
    double maxAlt_ = 0.0;
    double maxAcc_ = 0.0;
    bool   apogeeMarked_ = false;
};

#endif // MAINWINDOW_H
