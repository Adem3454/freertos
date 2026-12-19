#include "mainwindow.h"
#include "telemetryparser.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QTextStream>
#include <QVBoxLayout>

namespace {
// Durum gostergesi renkleri: RAMPA gri, YUKSELME yesil, APOGEE kirmizi (odev bonusu)
const char *kStateColors[] = {"#7f8c8d", "#27ae60", "#c0392b", "#2980b9", "#2c3e50"};
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    refreshPorts();

    connect(&port_, &QSerialPort::readyRead, this, &MainWindow::onSerialReadyRead);
    connect(&port_, &QSerialPort::errorOccurred, this, &MainWindow::onSerialError);
    connect(&replayTimer_, &QTimer::timeout, this, &MainWindow::replayTick);
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("SaeroTech Yer İstasyonu – Canlı Telemetri"));
    resize(1000, 640);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);

    // --- ust satir: port secimi ve butonlar ---
    auto *top = new QHBoxLayout;
    portBox_ = new QComboBox;
    portBox_->setMinimumWidth(160);
    refreshBtn_ = new QPushButton(QStringLiteral("Yenile"));
    connectBtn_ = new QPushButton(QStringLiteral("Bağlan"));
    replayBtn_ = new QPushButton(QStringLiteral("Dosyadan Oynat (SIL)…"));
    shotBtn_ = new QPushButton(QStringLiteral("Ekran Görüntüsü Kaydet"));
    top->addWidget(new QLabel(QStringLiteral("Port:")));
    top->addWidget(portBox_);
    top->addWidget(refreshBtn_);
    top->addWidget(connectBtn_);
    top->addWidget(new QLabel(QStringLiteral("(115200 baud)")));
    top->addStretch();
    top->addWidget(replayBtn_);
    top->addWidget(shotBtn_);
    root->addLayout(top);

    // --- durum satiri: FSM durumu ve paket sayaclari (QLabel'lar) ---
    auto *info = new QHBoxLayout;
    stateLabel_ = new QLabel;
    validLabel_ = new QLabel;
    badLabel_ = new QLabel;
    lastBadLabel_ = new QLabel;
    lastBadLabel_->setStyleSheet(QStringLiteral("color:#7f8c8d;"));
    info->addWidget(stateLabel_);
    info->addSpacing(16);
    info->addWidget(validLabel_);
    info->addSpacing(16);
    info->addWidget(badLabel_);
    info->addSpacing(16);
    info->addWidget(lastBadLabel_, 1);
    root->addLayout(info);

    // --- grafik: zaman-irtifa (sol eksen) ve zaman-ivme (sag eksen) ---
    altSeries_ = new QLineSeries;
    altSeries_->setName(QStringLiteral("İrtifa (m)"));
    altSeries_->setColor(QColor("#2980b9"));
    accSeries_ = new QLineSeries;
    accSeries_->setName(QStringLiteral("İvme (g)"));
    accSeries_->setColor(QColor("#e67e22"));
    apogeeSeries_ = new QScatterSeries;
    apogeeSeries_->setName(QStringLiteral("Apogee (FSM kararı)"));
    apogeeSeries_->setColor(QColor("#c0392b"));
    apogeeSeries_->setMarkerSize(14.0);

    chart_ = new QChart;
    chart_->setTitle(QStringLiteral("Zaman – İrtifa ve İvme"));
    chart_->addSeries(altSeries_);
    chart_->addSeries(accSeries_);
    chart_->addSeries(apogeeSeries_);

    axisX_ = new QValueAxis;
    axisX_->setTitleText(QStringLiteral("Zaman (s)"));
    axisX_->setLabelFormat("%.0f");
    axisAlt_ = new QValueAxis;
    axisAlt_->setTitleText(QStringLiteral("İrtifa (m)"));
    axisAlt_->setLabelFormat("%.0f");
    axisAcc_ = new QValueAxis;
    axisAcc_->setTitleText(QStringLiteral("İvme (g)"));
    axisAcc_->setLabelFormat("%.0f");
    chart_->addAxis(axisX_, Qt::AlignBottom);
    chart_->addAxis(axisAlt_, Qt::AlignLeft);
    chart_->addAxis(axisAcc_, Qt::AlignRight);

    altSeries_->attachAxis(axisX_);
    altSeries_->attachAxis(axisAlt_);
    apogeeSeries_->attachAxis(axisX_);
    apogeeSeries_->attachAxis(axisAlt_);
    accSeries_->attachAxis(axisX_);
    accSeries_->attachAxis(axisAcc_);

    view_ = new QChartView(chart_);
    view_->setRenderHint(QPainter::Antialiasing);
    root->addWidget(view_, 1);

    setCentralWidget(central);

    connect(refreshBtn_, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(connectBtn_, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    connect(replayBtn_, &QPushButton::clicked, this, &MainWindow::chooseReplayFile);
    connect(shotBtn_, &QPushButton::clicked, this, &MainWindow::saveScreenshot);

    resetData();
}

void MainWindow::refreshPorts()
{
    portBox_->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        portBox_->addItem(info.portName());
    }
    if (ports.isEmpty()) {
        portBox_->addItem(QStringLiteral("(port yok)"));
    }
}

void MainWindow::resetData()
{
    altSeries_->clear();
    accSeries_->clear();
    apogeeSeries_->clear();
    valid_ = bad_ = 0;
    maxT_ = 10.0;
    maxAlt_ = 100.0;
    maxAcc_ = 5.0;
    apogeeMarked_ = false;
    updateAxes();
    lastBadLabel_->clear();
    stateLabel_->setText(QStringLiteral("DURUM: —"));
    stateLabel_->setStyleSheet(QStringLiteral(
        "background:#bdc3c7;color:white;padding:6px 14px;font-weight:bold;border-radius:4px;"));
    updateLabels();
}

void MainWindow::updateAxes()
{
    // setRange sonrasi applyNiceNumbers: eksen 922.8 yerine 1000 gibi okunakli sinirlara oturur
    axisX_->setRange(0, maxT_);
    axisAlt_->setRange(0, maxAlt_);
    axisAcc_->setRange(0, maxAcc_);
    axisX_->applyNiceNumbers();
    axisAlt_->applyNiceNumbers();
    axisAcc_->applyNiceNumbers();
}

void MainWindow::updateLabels()
{
    validLabel_->setText(QStringLiteral("Geçerli paket: %1").arg(valid_));
    badLabel_->setText(QStringLiteral("Hatalı paket: %1").arg(bad_));
}

void MainWindow::setStateIndicator(int state)
{
    stateLabel_->setText(QStringLiteral("DURUM: %1").arg(TelemetryParser::stateName(state)));
    stateLabel_->setStyleSheet(QStringLiteral(
        "background:%1;color:white;padding:6px 14px;font-weight:bold;border-radius:4px;")
        .arg(QLatin1String(kStateColors[state])));
}

// ---- seri port ----

void MainWindow::toggleConnection()
{
    if (port_.isOpen()) {
        port_.close();
        connectBtn_->setText(QStringLiteral("Bağlan"));
        return;
    }

    stopReplay();
    const QString name = portBox_->currentText();
    if (name.isEmpty() || name.startsWith(QLatin1Char('('))) {
        QMessageBox::information(this, windowTitle(), QStringLiteral("Önce bir port seçin."));
        return;
    }

    port_.setPortName(name);
    port_.setBaudRate(115200);
    if (!port_.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, windowTitle(),
            QStringLiteral("%1 açılamadı: %2\n\nPort başka bir programda (ör. seri terminal) "
                           "açık olabilir; onu kapatıp tekrar deneyin.")
                .arg(name, port_.errorString()));
        return;
    }
    resetData();
    connectBtn_->setText(QStringLiteral("Bağlantıyı Kes"));
}

void MainWindow::onSerialReadyRead()
{
    while (port_.canReadLine()) {
        processLine(QString::fromUtf8(port_.readLine()));
    }
}

void MainWindow::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError) {   // kablo cekildi vb.
        port_.close();
        connectBtn_->setText(QStringLiteral("Bağlan"));
        QMessageBox::warning(this, windowTitle(), QStringLiteral("Seri port bağlantısı koptu."));
    }
}

// ---- dosyadan oynatma (SIL) ----

void MainWindow::chooseReplayFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Telemetri dosyası seç"), QString(),
        QStringLiteral("Metin dosyaları (*.txt);;Tümü (*)"));
    if (!path.isEmpty()) {
        startReplay(path, 100);
    }
}

void MainWindow::startReplay(const QString &filePath, int intervalMs)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, windowTitle(),
                             QStringLiteral("Dosya açılamadı: %1").arg(filePath));
        return;
    }
    if (port_.isOpen()) {
        port_.close();
        connectBtn_->setText(QStringLiteral("Bağlan"));
    }

    replayLines_ = QTextStream(&f).readAll().split(QLatin1Char('\n'));
    replayIndex_ = 0;
    resetData();
    replayTimer_.start(intervalMs);   // her tikte bir satir: 100 ms = gercek 10 Hz akis
}

void MainWindow::replayTick()
{
    if (replayIndex_ >= replayLines_.size()) {
        stopReplay();
        if (!grabPath_.isEmpty()) {
            QTimer::singleShot(500, this, [this]() {
                grab().save(grabPath_);
                qApp->quit();
            });
        }
        return;
    }
    processLine(replayLines_[replayIndex_++]);
}

void MainWindow::stopReplay()
{
    replayTimer_.stop();
}

// ---- ortak satir isleme ----

void MainWindow::processLine(const QString &line)
{
    if (line.trimmed().isEmpty()) {
        return;
    }

    TelemetryPacket p;
    const TelemetryParser::Result r = TelemetryParser::parse(line, p);
    if (r != TelemetryParser::Ok) {
        ++bad_;   // hatali satir sayilir ve atilir
        lastBadLabel_->setText(QStringLiteral("Son hatalı satır (%1): %2")
            .arg(r == TelemetryParser::BadChecksum ? QStringLiteral("checksum")
                                                    : QStringLiteral("biçim"),
                 line.trimmed().left(40)));
        updateLabels();
        return;
    }

    ++valid_;
    const double t = p.timeMs / 1000.0;
    altSeries_->append(t, p.altitude);
    accSeries_->append(t, p.accel);

    if (p.state == 2 && !apogeeMarked_) {     // bonus: apogee anini isaretle
        apogeeSeries_->append(t, p.altitude);
        apogeeMarked_ = true;
    }

    // eksen araliklarini veriye gore buyut
    bool grew = false;
    if (t > maxT_) { maxT_ = t; grew = true; }
    if (p.altitude * 1.1 > maxAlt_) { maxAlt_ = p.altitude * 1.1; grew = true; }
    if (p.accel * 1.1 > maxAcc_) { maxAcc_ = p.accel * 1.1; grew = true; }
    if (grew) updateAxes();

    setStateIndicator(p.state);
    updateLabels();
}

void MainWindow::saveScreenshot()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Ekran görüntüsünü kaydet"), QStringLiteral("grafik.png"),
        QStringLiteral("PNG (*.png)"));
    if (!path.isEmpty()) {
        grab().save(path);
    }
}
