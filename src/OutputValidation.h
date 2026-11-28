#pragma once
#include <QByteArray>
#include <QString>

struct OutputExpectation {
    QString codec;
    int channels = 0;      // 0: accept any positive channel count
    int sampleRate = 0;    // 0: accept any positive sample rate
};

// Returns an empty string ONLY when the probe output proves the expected audio
// stream exists. A nonempty error means the staged file must not be published.
QString validateOutputProbe(const QByteArray& probeJson, const OutputExpectation& expected);
