#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MainWindow.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QWidget>
#include <QToolButton>
#include <QGroupBox>
#include <QLabel>
#include <QLayout>
#include <QListWidget>
#include <cassert>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    MainWindow window;
    auto* expert = window.findChild<QCheckBox*>(QStringLiteral("expertMode"));
    auto* panel = window.findChild<QWidget*>(QStringLiteral("expertPanel"));
    auto* quality = window.findChild<QComboBox*>(QStringLiteral("simpleQuality"));
    auto* format = window.findChild<QComboBox*>(QStringLiteral("outputFormat"));
    auto* mode = window.findChild<QComboBox*>(QStringLiteral("mp3RateMode"));
    auto* mp3 = window.findChild<QComboBox*>(QStringLiteral("mp3VbrQuality"));
    auto* opus = window.findChild<QComboBox*>(QStringLiteral("opusBitrate"));
    auto* profiles = window.findChild<QComboBox*>(QStringLiteral("savedProfiles"));
    assert(expert && panel && quality && format && mode && mp3 && opus && profiles);
    auto* outputGroup = window.findChild<QGroupBox*>(QStringLiteral("outputGroup"));
    auto* progressGroup = window.findChild<QGroupBox*>(QStringLiteral("progressGroup"));
    assert(outputGroup && progressGroup);
    auto* step1 = window.findChild<QLabel*>(QStringLiteral("workflowStep1"));
    auto* step2 = window.findChild<QLabel*>(QStringLiteral("workflowStep2"));
    auto* step3 = window.findChild<QLabel*>(QStringLiteral("workflowStep3"));
    auto* heading1 = window.findChild<QLabel*>(QStringLiteral("workflowHeading1"));
    auto* heading2 = window.findChild<QLabel*>(QStringLiteral("workflowHeading2"));
    auto* heading3 = window.findChild<QLabel*>(QStringLiteral("workflowHeading3"));
    assert(step1 && step2 && step3 && heading1 && heading2 && heading3);
    assert(step1->text() == QStringLiteral("1"));
    assert(step2->text() == QStringLiteral("2"));
    assert(step3->text() == QStringLiteral("3"));
    assert(heading1->text() == QStringLiteral("Dateien auswählen"));
    assert(heading2->text() == QStringLiteral("Ausgabe & Qualität"));
    assert(heading3->text() == QStringLiteral("Konvertierung & Fortschritt"));
    assert(heading1->font().weight() >= QFont::DemiBold);
    assert(heading2->font().pointSizeF() > step2->font().pointSizeF());
    auto* filesGroup = window.findChild<QGroupBox*>(QStringLiteral("filesGroup"));
    auto* list = window.findChild<QListWidget*>(QStringLiteral("conversionFileList"));
    assert(filesGroup && list);
    auto* filesLayout = filesGroup->layout();
    assert(filesLayout && filesLayout->count() >= 4);
    // Title first, followed by action row, filter row and finally the file list.
    assert(filesLayout->itemAt(0)->layout());
    assert(filesLayout->itemAt(0)->layout()->itemAt(1)->widget() == heading1);
    assert(filesLayout->itemAt(1)->layout());
    assert(filesLayout->itemAt(2)->layout());
    assert(filesLayout->itemAt(3)->widget() == list);
    expert->setChecked(false);
    assert(!panel->isVisible() && quality->isEnabled());
    format->setCurrentIndex(format->findData(QStringLiteral("mp3")));
    quality->setCurrentIndex(quality->findData(QStringLiteral("high")));
    assert(mp3->currentData().toInt() == 0 && mode->currentData().toInt() == 0);
    quality->setCurrentIndex(quality->findData(QStringLiteral("compact")));
    assert(mp3->currentData().toInt() == 5);
    format->setCurrentIndex(format->findData(QStringLiteral("opus")));
    quality->setCurrentIndex(quality->findData(QStringLiteral("high")));
    assert(opus->currentData().toInt() == 192);
    quality->setCurrentIndex(quality->findData(QStringLiteral("standard")));
    assert(opus->currentData().toInt() == 128);
    window.show();
    QCoreApplication::processEvents();
    format->setCurrentIndex(format->findData(QStringLiteral("flac")));
    assert(!quality->isVisible()); // FLAC is always lossless
    format->setCurrentIndex(format->findData(QStringLiteral("mp3")));
    assert(quality->isVisible()); // quality is relevant for MP3
    format->setCurrentIndex(format->findData(QStringLiteral("opus")));
    assert(quality->isVisible()); // and for Opus
    expert->setChecked(true);
    QCoreApplication::processEvents();
    assert(panel->isVisible() && !quality->isEnabled());
    auto* audioHeader = window.findChild<QToolButton*>(QStringLiteral("expertAudioHeader"));
    auto* metadataHeader = window.findChild<QToolButton*>(QStringLiteral("expertMetadataHeader"));
    auto* systemHeader = window.findChild<QToolButton*>(QStringLiteral("expertSystemHeader"));
    auto* audioContent = window.findChild<QWidget*>(QStringLiteral("expertAudioContent"));
    auto* metadataContent = window.findChild<QWidget*>(QStringLiteral("expertMetadataContent"));
    auto* systemContent = window.findChild<QWidget*>(QStringLiteral("expertSystemContent"));
    assert(audioHeader && metadataHeader && systemHeader);
    assert(audioContent && metadataContent && systemContent);
    assert(audioHeader->isChecked() && !metadataHeader->isChecked() && !systemHeader->isChecked());
    assert(audioContent->isVisible() && !metadataContent->isVisible() && !systemContent->isVisible());
    metadataHeader->click();
    QCoreApplication::processEvents();
    assert(metadataHeader->isChecked() && metadataContent->isVisible());
    assert(!systemContent->isVisible());
    systemHeader->click();
    QCoreApplication::processEvents();
    assert(systemHeader->isChecked() && systemContent->isVisible());
    metadataHeader->click();
    assert(!metadataHeader->isChecked() && !metadataContent->isVisible());
    // Advanced settings must not be silently overwritten by the simple preset.
    mode->setCurrentIndex(mode->findData(2));
    assert(mode->currentData().toInt() == 2);
    quality->setCurrentIndex(quality->findData(QStringLiteral("compact")));
    assert(mode->currentData().toInt() == 2);
    expert->setChecked(false);
    assert(!panel->isVisible() && quality->isEnabled());
    assert(mode->currentData().toInt() == 0); // simple mode restores VBR preset
    expert->setChecked(true); // leave portable preference on for the next test run
    return 0;
}
