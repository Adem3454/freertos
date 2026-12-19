#ifndef TELEMETRYPARSER_H
#define TELEMETRYPARSER_H

#include <QString>

// Bir telemetri satiri:  $SAERO,<zaman_ms>,<irtifa_m>,<ivme_g>,<durum>*<CS>
// CS = '$' ile '*' arasindaki karakterlerin XOR'u (2 haneli HEX). C tarafindaki
// telemetry.c ile ayni kural.
struct TelemetryPacket {
    quint32 timeMs = 0;
    double  altitude = 0.0;   // m
    double  accel = 0.0;      // g
    int     state = 0;        // 0 RAMPA, 1 YUKSELME, 2 APOGEE, 3 INIS, 4 INDI
};

class TelemetryParser
{
public:
    enum Result { Ok, BadFormat, BadChecksum };

    // Satiri dogrular ve cozer. Sondaki \r \n bosluklari yok sayilir.
    static Result parse(const QString &line, TelemetryPacket &out);

    static quint8 checksum(const QByteArray &data);
    static QString stateName(int state);
};

#endif // TELEMETRYPARSER_H
