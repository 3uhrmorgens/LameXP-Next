#pragma once
#include "core/PipelinePlan.h"
#include <QObject>
#include <QProcess>
#include <QQueue>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <memory>

struct ConversionJob {
    QString source;
    QString destination;
    lamexp::core::PipelinePlan plan;
    QString ffmpegExecutable;
    QString lameExecutable;
    qint64 sourceDurationUs = 0;
    QString expectedCodec;
    int expectedChannels = 0;
    int expectedSampleRate = 0;
};

class JobManager final : public QObject {
    Q_OBJECT
public:
    explicit JobManager(QObject* parent = nullptr);
    void setConcurrency(int concurrentJobs);
    bool enqueue(ConversionJob job, QString* error = nullptr);
    void cancelAll();
    void setPaused(bool paused);
    [[nodiscard]] bool isPaused() const;
    int cancelPending(const QStringList& sources);
    [[nodiscard]] int pendingCount() const;
    [[nodiscard]] int runningCount() const;
signals:
    void jobStarted(QString source);
    void jobFinished(QString source, QString destination, bool success, QString detail);
    void queueChanged(int pending, int running);
    void queuePausedChanged(bool paused);
    void jobProgress(QString source, int percent); // -1 when source duration unavailable
private:
    struct ActiveJob {
        ConversionJob job;
        std::unique_ptr<QTemporaryDir> temporary;
        QString stagedOutput;
        QString encodedPath;
        QProcess* validator = nullptr;
        QByteArray validationOutput;
        QByteArray progressBuffer;
        int percent = -1;
        int step = 0;
        bool cancelled = false;
        QProcess* decoder = nullptr;
        bool decoderDone = false;
        bool encoderDone = false;
        bool decoderOk = false;
        bool encoderOk = false;
        QByteArray decoderErrorTail;
        QByteArray errorTail;
    };
    void pump();
    void startStep(QProcess* process);
    void completeStreamPair(QProcess* encoder);
    void startValidation(QProcess* encoder);
    void consumeProgress(QProcess* encoder, const QByteArray& chunk);
    void finish(QProcess* process, bool success, const QString& detail);
    int concurrency_ = 1;
    QQueue<ConversionJob> waiting_;
    QHash<QProcess*, std::shared_ptr<ActiveJob>> running_;
    bool cancelling_ = false;
    bool paused_ = false;
};
