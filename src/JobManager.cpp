#include "JobManager.h"
#include "core/ResourcePolicy.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTimer>
#include <QThread>
#include <QUuid>
#include <algorithm>

namespace {
QString norm(const QString& path) {
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath()).toCaseFolded();
}
QStringList substitute(const std::vector<std::string>& tokens, const QString& source,
                       const QString& encoded, const QString& output) {
    QStringList args;
    for (const auto& token : tokens) {
        if (token == lamexp::core::kSource) args << source;
        else if (token == lamexp::core::kEncoded) args << encoded;
        else if (token == lamexp::core::kOutput) args << output;
        else args << QString::fromStdString(token);
    }
    return args;
}
}
JobManager::JobManager(QObject* parent) : QObject(parent) {
    concurrency_ = lamexp::core::recommendedConcurrentJobs(QThread::idealThreadCount());
}
void JobManager::setConcurrency(int n) { concurrency_ = std::clamp(n, 1, 32); pump(); }
int JobManager::pendingCount() const { return waiting_.size(); }
int JobManager::runningCount() const { return running_.size(); }
bool JobManager::enqueue(ConversionJob job, QString* error) {
    auto fail = [&](const QString& msg) { if (error) *error = msg; return false; };
    const QFileInfo in(job.source), out(job.destination);
    if (!in.isFile() || !in.isReadable()) return fail(QStringLiteral("Quelldatei nicht lesbar."));
    if (job.destination.isEmpty() || job.plan.steps.empty()) return fail(QStringLiteral("Ausgabepfad oder Pipeline fehlt."));
    if (norm(job.source) == norm(job.destination)) return fail(QStringLiteral("Quelle und Ziel sind identisch."));
    if (out.exists()) return fail(QStringLiteral("Zieldatei existiert bereits."));
    if (!out.dir().exists() && !QDir().mkpath(out.dir().absolutePath()))
        return fail(QStringLiteral("Ausgabeordner konnte nicht angelegt werden."));
    if (!QFileInfo(job.ffmpegExecutable).isExecutable()) return fail(QStringLiteral("FFmpeg fehlt."));
    for (const auto& step : job.plan.steps) {
        if (step.executable == lamexp::core::Backend::NativeLame &&
            !QFileInfo(job.lameExecutable).isExecutable()) return fail(QStringLiteral("LAME fehlt."));
    }
    for (const auto& pending : waiting_) if (norm(pending.destination) == norm(job.destination))
        return fail(QStringLiteral("Ziel bereits in Warteschlange."));
    for (const auto& active : running_) if (norm(active->job.destination) == norm(job.destination))
        return fail(QStringLiteral("Ziel bereits in Bearbeitung."));
    waiting_.enqueue(std::move(job)); pump(); return true;
}
void JobManager::cancelAll() {
    cancelling_ = true;
    while (!waiting_.isEmpty()) {
        auto job = waiting_.dequeue();
        emit jobFinished(job.source, job.destination, false, QStringLiteral("Vor Start abgebrochen."));
    }
    // Mark BEFORE killing: finished() may arrive asynchronously.
    for (auto it = running_.begin(); it != running_.end(); ++it) {
        it.value()->cancelled = true;
        it.key()->kill();
        if (it.value()->decoder) it.value()->decoder->kill();
        if (it.value()->validator) it.value()->validator->kill();
    }
    emit queueChanged(waiting_.size(), running_.size());
    cancelling_ = false;
}
void JobManager::pump() {
    while (!cancelling_ && running_.size() < concurrency_ && !waiting_.isEmpty()) {
        auto job = waiting_.dequeue();
        auto active = std::make_shared<ActiveJob>();
        active->job = std::move(job);
        active->temporary = std::make_unique<QTemporaryDir>();
        if (!active->temporary->isValid()) {
            emit jobFinished(active->job.source, active->job.destination, false, QStringLiteral("Temporärordner konnte nicht erstellt werden."));
            continue;
        }
        active->encodedPath = QDir(active->temporary->path()).filePath(QStringLiteral("encoded.mp3"));
        emit jobProgress(active->job.source, active->job.sourceDurationUs > 0 ? 0 : -1);
        const QFileInfo dest(active->job.destination);
        const QString token = QUuid::createUuid().toString(QUuid::WithoutBraces);
        // Keep final extension for FFmpeg container detection, hidden random file in same output directory.
        active->stagedOutput = dest.dir().filePath(QStringLiteral(".lamexp-%1.%2").arg(token, dest.suffix()));
        auto* proc = new QProcess(this);
        proc->setProcessChannelMode(QProcess::SeparateChannels);
        running_.insert(proc, active);
        connect(proc, &QProcess::readyReadStandardError, this, [this, proc] {
            const auto active = running_.value(proc);
            if (!active) return;
            const QByteArray chunk = proc->readAllStandardError();
            consumeProgress(proc, chunk);
            active->errorTail += chunk;
            if (active->errorTail.size() > 4096) active->errorTail = active->errorTail.right(4096);
        });
        connect(proc, &QProcess::readyReadStandardOutput, this, [proc] { (void)proc->readAllStandardOutput(); });
        connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) finish(proc, false, proc->errorString());
        });
        connect(proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus status) {
            auto active = running_.value(proc);
            if (!active) return;
            if (active->cancelled) {
                active->encoderDone = true;
                if (active->decoder) active->decoder->kill();
                if (!active->decoder || active->decoderDone) finish(proc, false, QStringLiteral("Abgebrochen."));
                return;
            }
            if (active->decoder) {
                active->encoderDone = true;
                active->encoderOk = status == QProcess::NormalExit && exitCode == 0;
                if (!active->encoderOk && !active->decoderDone) active->decoder->kill();
                completeStreamPair(proc);
                return;
            }
            if (status != QProcess::NormalExit || exitCode != 0) {
                finish(proc, false, active->errorTail.isEmpty() ? QStringLiteral("Codec-Prozess fehlgeschlagen.") : QString::fromUtf8(active->errorTail));
                return;
            }
            ++active->step;
            if (active->step < static_cast<int>(active->job.plan.steps.size())) {
                startStep(proc);
                return;
            }
            const QFileInfo staged(active->stagedOutput);
            if (!staged.isFile() || staged.size() == 0) {
                finish(proc, false, QStringLiteral("Keine gültige Ausgabedatei erzeugt.")); return;
            }
            startValidation(proc);
        });
        emit jobStarted(active->job.source);
        startStep(proc);
    }
    emit queueChanged(waiting_.size(), running_.size());
}
void JobManager::startValidation(QProcess* proc) {
    const auto active = running_.value(proc);
    if (!active || active->cancelled) {
        if (active) finish(proc, false, QStringLiteral("Abgebrochen."));
        return;
    }
    auto* validator = new QProcess(this);
    active->validator = validator;
    active->validationOutput.clear();
    auto* timeout = new QTimer(validator);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, this, [this, proc, validator] {
        if (running_.contains(proc) && validator->state() != QProcess::NotRunning) validator->kill();
    });
    connect(validator, &QProcess::readyReadStandardOutput, this, [this, proc, validator] {
        const auto active = running_.value(proc);
        if (!active) return;
        active->validationOutput += validator->readAllStandardOutput();
        if (active->validationOutput.size() > 1024 * 1024) validator->kill();
    });
    connect(validator, &QProcess::finished, this, [this, proc, validator, timeout](int code, QProcess::ExitStatus status) {
        const auto active = running_.value(proc);
        if (!active) return;
        timeout->stop();
        active->validationOutput += validator->readAllStandardOutput();
        if (active->cancelled) { finish(proc, false, QStringLiteral("Abgebrochen.")); return; }
        if (status != QProcess::NormalExit || code != 0) {
            finish(proc, false, QStringLiteral("Ausgabeprüfung fehlgeschlagen (FFprobe-Prozess).")); return;
        }
        QJsonParseError parseError;
        const auto doc = QJsonDocument::fromJson(active->validationOutput, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            finish(proc, false, QStringLiteral("Ausgabeprüfung: ungültige FFprobe-Daten.")); return;
        }
        const auto streams = doc.object().value(QStringLiteral("streams")).toArray();
        bool valid = false;
        for (const auto& value : streams) {
            const auto stream = value.toObject();
            if (stream.value(QStringLiteral("codec_type")).toString() != QStringLiteral("audio")) continue;
            const QString codec = stream.value(QStringLiteral("codec_name")).toString();
            const int channels = stream.value(QStringLiteral("channels")).toInt();
            const int rate = stream.value(QStringLiteral("sample_rate")).toString().toInt();
            const auto& job = active->job;
            valid = codec == job.expectedCodec && channels >= 1 && rate > 0
                && (job.expectedChannels == 0 || channels == job.expectedChannels)
                && (job.expectedSampleRate == 0 || rate == job.expectedSampleRate);
            break;
        }
        if (!valid) {
            finish(proc, false, QStringLiteral("Ausgabeprüfung: Codec, Kanäle oder Samplerate stimmen nicht.")); return;
        }
        // Output might have been created after queue planning. Retry suffixes without
            // overwriting the original, any queued target or an active target.
            const QString basePath = active->job.destination;
            const QFileInfo baseFile(basePath);
            const QString stem = baseFile.completeBaseName();
            const QString ext = baseFile.suffix();
            bool renamed = false;
            for (int suffix = 1; suffix <= 10000 && !renamed; ++suffix) {
                const QString candidate = suffix == 1 ? basePath :
                    baseFile.dir().filePath(stem + QStringLiteral(" (%1).").arg(suffix) + ext);
                if (QFileInfo::exists(candidate) || norm(candidate) == norm(active->job.source))
                    continue;
                bool reserved = false;
                for (const auto& pending : waiting_)
                    if (norm(pending.destination) == norm(candidate)) { reserved = true; break; }
                for (auto it = running_.cbegin(); it != running_.cend() && !reserved; ++it)
                    if (it.key() != proc && norm(it.value()->job.destination) == norm(candidate)) reserved = true;
                if (reserved) continue;
                // QFile::rename does not deliberately overwrite an existing destination.
                if (QFile::rename(active->stagedOutput, candidate)) {
                    active->job.destination = candidate;
                    renamed = true;
                } else if (!QFileInfo::exists(candidate)) {
                    // An I/O error (rather than a concurrent target) cannot be repaired by suffixing.
                    break;
                }
            }
            if (!renamed) {
                finish(proc, false, QStringLiteral("Ausgabe konnte nicht sicher übernommen werden (Zielkonflikt oder I/O-Fehler)."));
                return;
            }
            emit jobProgress(active->job.source, 100);
            finish(proc, true, QStringLiteral("Konvertiert und geprüft."));
    });
    connect(validator, &QProcess::errorOccurred, this, [this, proc, validator](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && running_.contains(proc))
            finish(proc, false, QStringLiteral("FFprobe für die Ausgabeprüfung konnte nicht gestartet werden: ") + validator->errorString());
    });
    const QString probe = QDir(QFileInfo(active->job.ffmpegExecutable).absolutePath()).filePath(QStringLiteral("ffprobe.exe"));
    if (!QFileInfo(probe).isExecutable()) {
        finish(proc, false, QStringLiteral("Ausgabeprüfung benötigt ffprobe.exe neben ffmpeg.exe.")); return;
    }
    validator->setProgram(probe);
    validator->setArguments({QStringLiteral("-v"), QStringLiteral("error"),
        QStringLiteral("-show_entries"), QStringLiteral("stream=codec_type,codec_name,channels,sample_rate"),
        QStringLiteral("-of"), QStringLiteral("json"), active->stagedOutput});
    validator->start();
    timeout->start(15000);
}
void JobManager::startStep(QProcess* proc) {
    const auto active = running_.value(proc);
    if (!active) return;
    active->errorTail.clear();
    active->progressBuffer.clear();
    const auto& step = active->job.plan.steps.at(static_cast<size_t>(active->step));
    proc->setProgram(step.executable == lamexp::core::Backend::NativeLame ? active->job.lameExecutable : active->job.ffmpegExecutable);
    auto stepArgs = substitute(step.args, active->job.source, active->encodedPath, active->stagedOutput);
    if (step.executable == lamexp::core::Backend::FFmpeg)
        stepArgs = QStringList{QStringLiteral("-progress"), QStringLiteral("pipe:2")} + stepArgs;
    proc->setArguments(stepArgs);
    // The first two stages are connected by a kernel-managed pipe, not a WAV file.
    if (active->step == 0 && active->job.plan.steps.size() >= 2 &&
        step.executable == lamexp::core::Backend::FFmpeg &&
        active->job.plan.steps[1].executable == lamexp::core::Backend::NativeLame) {
        auto* decoder = new QProcess(this);
        active->decoder = decoder;
        active->decoderDone = active->encoderDone = false;
        active->decoderOk = active->encoderOk = false;
        const auto& encode = active->job.plan.steps[1];
        proc->setProgram(active->job.lameExecutable);
        proc->setArguments(substitute(encode.args, active->job.source, active->encodedPath, active->stagedOutput));
        decoder->setProgram(active->job.ffmpegExecutable);
        auto decodeArgs = substitute(step.args, active->job.source, active->encodedPath, active->stagedOutput);
        decodeArgs = QStringList{QStringLiteral("-progress"), QStringLiteral("pipe:2")} + decodeArgs;
        decoder->setArguments(decodeArgs);
        decoder->setProcessChannelMode(QProcess::SeparateChannels);
        decoder->setStandardOutputProcess(proc);
        connect(decoder, &QProcess::readyReadStandardError, this, [this, proc, decoder] {
            const auto active = running_.value(proc);
            if (!active || active->decoder != decoder) return;
            const QByteArray chunk = decoder->readAllStandardError();
            consumeProgress(proc, chunk);
            active->decoderErrorTail += chunk;
            if (active->decoderErrorTail.size() > 4096)
                active->decoderErrorTail = active->decoderErrorTail.right(4096);
        });
        connect(decoder, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
            auto active = running_.value(proc);
            if (!active || error != QProcess::FailedToStart) return;
            active->decoderDone = true;
            active->decoderOk = false;
            proc->kill();
            completeStreamPair(proc);
        });
        connect(decoder, &QProcess::finished, this, [this, proc](int code, QProcess::ExitStatus status) {
            auto active = running_.value(proc);
            if (!active) return;
            active->decoderDone = true;
            active->decoderOk = code == 0 && status == QProcess::NormalExit;
            if (!active->decoderOk && !active->encoderDone) proc->kill();
            completeStreamPair(proc);
        });
        // Start receiver first, then producer. No shell process or manual pipe buffer.
        proc->start();
        if (running_.contains(proc)) decoder->start();
        return;
    }
    proc->start();
}
void JobManager::completeStreamPair(QProcess* encoder) {
    const auto active = running_.value(encoder);
    if (!active || !active->decoderDone || !active->encoderDone) return;
    if (active->cancelled) { finish(encoder, false, QStringLiteral("Abgebrochen.")); return; }
    if (!active->decoderOk || !active->encoderOk) {
        const auto details = !active->decoderOk ? active->decoderErrorTail : active->errorTail;
        finish(encoder, false, details.isEmpty() ? QStringLiteral("PCM-Streaming fehlgeschlagen.") : QString::fromUtf8(details));
        return;
    }
    // Skip the two coordinated processes and continue with the MP3 metadata remux.
    active->decoder->deleteLater();
    active->decoder = nullptr;
    active->step = 2;
    if (active->step < static_cast<int>(active->job.plan.steps.size())) startStep(encoder);
    else finish(encoder, false, QStringLiteral("Fehlender MP3-Remux-Schritt."));
}
void JobManager::finish(QProcess* proc, bool success, const QString& detail) {
    if (!running_.contains(proc)) return;
    const auto active = running_.take(proc);
    // On success stagedOutput has been renamed; on failure always delete remnants.
    QFile::remove(active->stagedOutput);
    if (active->decoder) {
        if (active->decoder->state() != QProcess::NotRunning) active->decoder->kill();
        active->decoder->deleteLater();
    }
    if (active->validator) {
        if (active->validator->state() != QProcess::NotRunning) active->validator->kill();
        active->validator->deleteLater();
    }
    // QTemporaryDir cleans intermediate MP3 on destruction after this scope.
    emit jobFinished(active->job.source, active->job.destination, success, detail);
    proc->deleteLater();
    emit queueChanged(waiting_.size(), running_.size());
    pump();
}

void JobManager::consumeProgress(QProcess* proc, const QByteArray& chunk) {
    const auto active = running_.value(proc);
    if (!active || active->job.sourceDurationUs <= 0) return;
    active->progressBuffer += chunk;
    if (active->progressBuffer.size() > 16384)
        active->progressBuffer = active->progressBuffer.right(4096);
    int end;
    while ((end = active->progressBuffer.indexOf('\n')) >= 0) {
        const QByteArray line = active->progressBuffer.left(end).trimmed();
        active->progressBuffer.remove(0, end + 1);
        // FFmpeg documents out_time_us in microseconds; out_time_ms is a legacy alias.
        QByteArray number;
        if (line.startsWith("out_time_us=")) number = line.mid(12);
        else if (line.startsWith("out_time_ms=")) number = line.mid(12);
        else continue;
        bool ok = false;
        const qint64 micros = number.toLongLong(&ok);
        if (!ok || micros < 0) continue;
        // Reserve the final 2% for independent FFprobe validation and final commit.
        const int percent = int(std::clamp(micros * 98.0 / active->job.sourceDurationUs, 0.0, 98.0));
        if (percent > active->percent) {
            active->percent = percent;
            emit jobProgress(active->job.source, percent);
        }
    }
}
