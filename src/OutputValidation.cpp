#include "OutputValidation.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

QString validateOutputProbe(const QByteArray& probeJson, const OutputExpectation& expected) {
    if (expected.codec.isEmpty()) return QStringLiteral("Kein erwarteter Audio-Codec angegeben.");
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(probeJson, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return QStringLiteral("Ungültige FFprobe-Ausgabe.");
    const QJsonArray streams = document.object().value(QStringLiteral("streams")).toArray();
    for (const QJsonValue& value : streams) {
        if (!value.isObject()) continue;
        const QJsonObject stream = value.toObject();
        if (stream.value(QStringLiteral("codec_type")).toString() != QStringLiteral("audio")) continue;
        const QString codec = stream.value(QStringLiteral("codec_name")).toString();
        const int channels = stream.value(QStringLiteral("channels")).toInt();
        bool ok = false;
        const int sampleRate = stream.value(QStringLiteral("sample_rate")).toString().toInt(&ok);
        if (codec != expected.codec)
            return QStringLiteral("Falscher Audio-Codec: %1 statt %2.").arg(codec, expected.codec);
        if (channels < 1 || (expected.channels > 0 && channels != expected.channels))
            return QStringLiteral("Unerwartete Anzahl Audiokanäle.");
        if (!ok || sampleRate < 1 || (expected.sampleRate > 0 && sampleRate != expected.sampleRate))
            return QStringLiteral("Unerwartete Samplerate.");
        return {};
    }
    return QStringLiteral("Die Ausgabedatei enthält keine prüfbare Audiospur.");
}
