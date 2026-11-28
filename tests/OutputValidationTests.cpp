#ifdef NDEBUG
#undef NDEBUG
#endif
#include "OutputValidation.h"
#include <cassert>

int main() {
    const OutputExpectation mp3{QStringLiteral("mp3"), 2, 44100};
    const QByteArray valid = R"({"streams":[{"codec_type":"audio","codec_name":"mp3","channels":2,"sample_rate":"44100"}]})";
    assert(validateOutputProbe(valid, mp3).isEmpty());
    assert(!validateOutputProbe(QByteArray{}, mp3).isEmpty());
    assert(!validateOutputProbe("not JSON", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"video","codec_name":"mjpeg","channels":2,"sample_rate":"44100"}]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"audio","codec_name":"flac","channels":2,"sample_rate":"44100"}]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"audio","codec_name":"mp3","channels":1,"sample_rate":"44100"}]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"audio","codec_name":"mp3","channels":2,"sample_rate":"48000"}]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"audio","codec_name":"mp3","channels":2}]})", mp3).isEmpty());
    assert(!validateOutputProbe(R"({"streams":[{"codec_type":"audio","codec_name":"mp3","channels":0,"sample_rate":"44100"}]})", mp3).isEmpty());
    assert(validateOutputProbe(valid, {QStringLiteral("mp3"), 0, 0}).isEmpty());
    return 0;
}
