#include "telemetryparser.h"

#include <QStringList>

quint8 TelemetryParser::checksum(const QByteArray &data)
{
    quint8 cs = 0;
    for (char c : data) {
        cs ^= static_cast<quint8>(c);
    }
    return cs;
}

QString TelemetryParser::stateName(int state)
{
    static const char *names[] = {"RAMPA", "YUKSELME", "APOGEE", "INIS", "INDI"};
    return (state >= 0 && state <= 4) ? QString::fromLatin1(names[state]) : QStringLiteral("?");
}

TelemetryParser::Result TelemetryParser::parse(const QString &rawLine, TelemetryPacket &out)
{
    const QString line = rawLine.trimmed();

    // '$' ile baslamali, sonda '*' + tam 2 hex hane olmali
    if (!line.startsWith(QLatin1Char('$'))) {
        return BadFormat;
    }
    const int star = line.lastIndexOf(QLatin1Char('*'));
    if (star < 0 || line.size() - star != 3) {
        return BadFormat;
    }

    bool ok = false;
    const uint received = line.mid(star + 1).toUInt(&ok, 16);
    if (!ok) {
        return BadFormat;
    }

    const QString body = line.mid(1, star - 1);   // '$' ve '*' arasi
    if (checksum(body.toLatin1()) != received) {
        return BadChecksum;
    }

    // checksum tuttu: alanlari coz  (SAERO, zaman, irtifa, ivme, durum)
    const QStringList f = body.split(QLatin1Char(','));
    if (f.size() != 5 || f[0] != QLatin1String("SAERO")) {
        return BadFormat;
    }

    bool okT = false, okA = false, okG = false, okS = false;
    const quint32 t = f[1].toUInt(&okT);
    const double  a = f[2].toDouble(&okA);
    const double  g = f[3].toDouble(&okG);
    const int     s = f[4].toInt(&okS);
    if (!(okT && okA && okG && okS) || s < 0 || s > 4) {
        return BadFormat;
    }

    out.timeMs = t;
    out.altitude = a;
    out.accel = g;
    out.state = s;
    return Ok;
}
