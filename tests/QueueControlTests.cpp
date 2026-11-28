#ifdef NDEBUG
#undef NDEBUG
#endif
#include "JobManager.h"
#include <QCoreApplication>
#include <QFile>
#include <QDir>
#include <QTemporaryDir>
#include <cassert>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    assert(dir.isValid());
    const QString first = QDir(dir.path()).filePath(QStringLiteral("first.wav"));
    const QString second = QDir(dir.path()).filePath(QStringLiteral("second.wav"));
    {
        QFile a(first); assert(a.open(QIODevice::WriteOnly)); a.write("RIFF"); a.close();
        QFile b(second); assert(b.open(QIODevice::WriteOnly)); b.write("RIFF"); b.close();
    }
    JobManager manager;
    manager.setPaused(true);
    assert(manager.isPaused());
    int canceled = 0;
    QObject::connect(&manager, &JobManager::jobFinished, &app,
        [&](const QString&, const QString&, bool ok, const QString& detail) {
            assert(!ok);
            assert(detail.contains(QStringLiteral("entfernt")) ||
                   detail.contains(QStringLiteral("abgebrochen")));
            ++canceled;
        });
    auto makeJob = [&](const QString& source, const QString& target) {
        ConversionJob job;
        job.source = source;
        job.destination = target;
        job.ffmpegExecutable = QCoreApplication::applicationFilePath();
        job.plan.steps.push_back({lamexp::core::Backend::FFmpeg, {"-version"}});
        return job;
    };
    const QString targetA = QDir(dir.path()).filePath(QStringLiteral("a.mp3"));
    const QString targetB = QDir(dir.path()).filePath(QStringLiteral("b.mp3"));
    QString error;
    assert(manager.enqueue(makeJob(first, targetA), &error));
    assert(manager.enqueue(makeJob(second, targetB), &error));
    assert(manager.pendingCount() == 2);
    assert(manager.runningCount() == 0); // pause blocks new launches
    assert(manager.cancelPending({first}) == 1);
    assert(manager.pendingCount() == 1);
    assert(canceled == 1);
    assert(manager.cancelPending({first}) == 0);
    assert(manager.enqueue(makeJob(first, targetA), &error)); // retry can be queued
    assert(manager.pendingCount() == 2);
    assert(!manager.enqueue(makeJob(second, targetB), &error)); // duplicate destination rejected
    manager.cancelAll();
    assert(manager.pendingCount() == 0);
    assert(manager.runningCount() == 0);
    assert(canceled == 3);
    manager.setPaused(false);
    assert(!manager.isPaused());
    return 0;
}
