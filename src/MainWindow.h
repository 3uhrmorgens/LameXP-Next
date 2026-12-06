#pragma once
#include <QMainWindow>
class QDragEnterEvent;
class QDropEvent;
#include "JobManager.h"
#include "MetadataScanner.h"
class QListWidget;
class QComboBox;
class QSpinBox;
class QLabel;
class QLineEdit;
class QCheckBox;
class QTableWidget;
class QProgressBar;
class QPushButton;
class QWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
private:
    void addFiles();
    void addInputPaths(const QStringList& paths);
    void updateParameterSummary();
    void startJobs();
    void previewNames();
    void prepare(bool start);
    void finishPreparation();
    QString ffprobePath() const;
    QString chooseOutputDir();
    QList<ConversionJob> plannedJobs(const QString& dir, QStringList& errors);
    QListWidget* files_ = nullptr;
    QComboBox* format_ = nullptr;
    QComboBox* simpleQuality_ = nullptr;
    QCheckBox* expertMode_ = nullptr;
    QWidget* expertPanel_ = nullptr;
    void applySimpleQuality();
    QComboBox* mp3Quality_ = nullptr;
    QComboBox* mp3RateMode_ = nullptr;
    QComboBox* mp3Bitrate_ = nullptr;
    QComboBox* sampleRate_ = nullptr;
    QComboBox* profiles_ = nullptr;
    bool applyingProfile_ = false;
    QComboBox* opusBitrate_ = nullptr;
    QComboBox* channelMode_ = nullptr;
    QLabel* parameters_ = nullptr;
    QSpinBox* workers_ = nullptr;
    QLineEdit* executable_ = nullptr;
    QCheckBox* nativeLame_ = nullptr;
    QLabel* status_ = nullptr;
    QProgressBar* totalProgress_ = nullptr;
    QComboBox* fileFilter_ = nullptr;
    QLabel* fileCounts_ = nullptr;
    QLabel* batchSummary_ = nullptr;
    QHash<QString, int> progressBySource_;
    int batchTotal_ = 0;
    int batchCompleted_ = 0;
    int batchSucceeded_ = 0;
    int batchFailed_ = 0;
    int batchCancelled_ = 0;
    void refreshTotalProgress();
    void refreshFileFilterAndCounts();
    void selectVisibleFiles();
    void clearFinishedFiles();
    void retryFailedSelected();
    void showSelectedErrorDetails();
    void cancelSelectedPending();
    QStringList selectedSources() const;
    QHash<QString, ConversionJob> lastJobs_;
    QHash<QString, QString> failureDetails_;
    QPushButton* pauseButton_ = nullptr;
    QLineEdit* namePattern_ = nullptr;
    QCheckBox* autoNames_ = nullptr;
    QCheckBox* autoFolders_ = nullptr;
    QLineEdit* folderPattern_ = nullptr;
    QTableWidget* preview_ = nullptr;
    QString outputDir_;
    JobManager manager_;
    MetadataScanner scanner_;
    bool preparedStart_ = false;
    bool preparationPending_ = false;
};
