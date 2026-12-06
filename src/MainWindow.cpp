#include "core/PipelinePlan.h"
#include "core/ResourcePolicy.h"
#include "core/OutputNaming.h"
#include <QProcess>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QHeaderView>
#include <QTableWidget>
#include <QSet>
#include <QCheckBox>
#include "MainWindow.h"
#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QToolButton>
#include <QGroupBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <QStatusBar>
#include <QColor>
#include <QApplication>
#include <QStyle>
#include <QProgressBar>
#include <QSize>
#include <QSizePolicy>
#include <QHash>
#include <QStandardPaths>
#include <QThread>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QEvent>
#include <QSettings>
#include <QInputDialog>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>

namespace {
QString foldPath(const QString& path) {
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath()).toCaseFolded();
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), manager_(this) {
    setWindowTitle(QStringLiteral("LameXP Next — Portable Prototype 0.15"));
    resize(1010, 720);
    setAcceptDrops(true);
    auto* base = new QWidget(this);
    auto* layout = new QVBoxLayout(base);
    auto* headline = new QLabel(QStringLiteral("LameXP Next  ·  Konvertierungsprototyp"), base);
    QFont font = headline->font(); font.setPointSize(17); font.setBold(true); headline->setFont(font);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(9);
    layout->addWidget(headline);
    headline->setText(QStringLiteral("LameXP Next"));
    auto* subtitle = new QLabel(QStringLiteral("Audiodateien einfach konvertieren"), base);
    // Use the normal theme text color: palette(mid) can be nearly invisible in dark mode.
    subtitle->setAccessibleName(QStringLiteral("Audiodateien einfach konvertieren"));
    layout->addWidget(subtitle);
    auto* filesGroup = new QGroupBox(base);
    filesGroup->setObjectName(QStringLiteral("filesGroup"));
    auto* filesLayout = new QVBoxLayout(filesGroup);
    filesLayout->setSpacing(6);
    auto* outputGroup = new QGroupBox(base);
    outputGroup->setObjectName(QStringLiteral("outputGroup"));
    auto* outputLayout = new QVBoxLayout(outputGroup);
    outputLayout->setSpacing(7);
    auto* progressGroup = new QGroupBox(base);
    progressGroup->setObjectName(QStringLiteral("progressGroup"));
    auto* progressLayout = new QVBoxLayout(progressGroup);
    progressLayout->setSpacing(7);
    // Give each workflow step a clear heading, without making the step number compete
    // with the label. Use Qt fonts/palette so Windows text scaling and themes apply.
    const auto heading = [](QGroupBox* group, QVBoxLayout* groupLayout, const QString& number,
                            const QString& title) {
        group->setAccessibleName(number + QStringLiteral(" ") + title);
        auto* headingRow = new QHBoxLayout();
        headingRow->setSpacing(9);
        auto* step = new QLabel(number, group);
        step->setObjectName(QStringLiteral("workflowStep") + number);
        QFont stepFont = step->font();
        stepFont.setPointSizeF(qMax(10.0, stepFont.pointSizeF() + 1.0));
        stepFont.setWeight(QFont::Medium);
        step->setFont(stepFont);
        QPalette muted = step->palette();
        QColor mutedText = muted.color(QPalette::WindowText);
        mutedText.setAlphaF(0.65);
        muted.setColor(QPalette::WindowText, mutedText);
        step->setPalette(muted);
        auto* label = new QLabel(title, group);
        label->setObjectName(QStringLiteral("workflowHeading") + number);
        QFont headingFont = label->font();
        headingFont.setPointSizeF(qMax(12.0, headingFont.pointSizeF() + 1.5));
        headingFont.setWeight(QFont::DemiBold);
        label->setFont(headingFont);
        headingRow->addWidget(step);
        headingRow->addWidget(label);
        headingRow->addStretch();
        groupLayout->insertLayout(0, headingRow);
    };
    heading(filesGroup, filesLayout, QStringLiteral("1"), QStringLiteral("Dateien auswählen"));
    heading(outputGroup, outputLayout, QStringLiteral("2"), QStringLiteral("Ausgabe & Qualität"));
    heading(progressGroup, progressLayout, QStringLiteral("3"),
            QStringLiteral("Konvertierung & Fortschritt"));

    auto* exeRow = new QHBoxLayout();
    const QString localCodec = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("codecs/ffmpeg.exe"));
    const QString portableCodec = QFileInfo(localCodec).isExecutable() ? localCodec : QString{};
    const QString systemCodec = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    executable_ = new QLineEdit(!portableCodec.isEmpty() ? portableCodec : systemCodec, base);
    executable_->setPlaceholderText(QStringLiteral("Vollständiger Pfad zu ffmpeg.exe"));
    nativeLame_ = new QCheckBox(QStringLiteral("Direktes LAME für MP3 (FFmpeg → PCM-Pipe → LAME)"), base);
    nativeLame_->setToolTip(QStringLiteral("Benötigt lame.exe neben ffmpeg.exe. Überträgt PCM direkt per Pipe; Tags und erkanntes Cover werden anschließend übernommen."));
    auto* browseExe = new QPushButton(QStringLiteral("Encoder wählen"), base);
    connect(browseExe, &QPushButton::clicked, this, [this]() {
        const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("ffmpeg.exe auswählen"), {}, QStringLiteral("Programme (*.exe);;Alle Dateien (*)"));
        if (!path.isEmpty()) executable_->setText(path);
    });
    exeRow->addWidget(executable_); exeRow->addWidget(browseExe);
    auto* codecPanel = new QWidget(base);
    auto* codecLayout = new QVBoxLayout(codecPanel);
    codecLayout->setContentsMargins(0, 0, 0, 0);
    codecLayout->addLayout(exeRow);
    codecLayout->addWidget(nativeLame_);
    files_ = new QListWidget(filesGroup); files_->setObjectName(QStringLiteral("conversionFileList")); files_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    files_->setMinimumHeight(155);
    files_->setMaximumHeight(330);
    filesLayout->addWidget(files_);
    files_->setAcceptDrops(true);
    files_->viewport()->setAcceptDrops(true);
    files_->installEventFilter(this);
    files_->viewport()->installEventFilter(this);
    files_->setToolTip(QStringLiteral("Audiodateien hierher ziehen oder über die Schaltfläche hinzufügen."));
    auto* filterRow = new QHBoxLayout();
    filterRow->addWidget(new QLabel(QStringLiteral("Dateiliste:"), base));
    fileFilter_ = new QComboBox(base);
    fileFilter_->setObjectName(QStringLiteral("jobStatusFilter"));
    fileFilter_->addItem(QStringLiteral("Alle"), QStringLiteral("all"));
    fileFilter_->addItem(QStringLiteral("Wartend"), QStringLiteral("pending"));
    fileFilter_->addItem(QStringLiteral("Aktiv"), QStringLiteral("running"));
    fileFilter_->addItem(QStringLiteral("Erfolgreich"), QStringLiteral("done"));
    fileFilter_->addItem(QStringLiteral("Fehlgeschlagen"), QStringLiteral("failed"));
    fileFilter_->addItem(QStringLiteral("Abgebrochen"), QStringLiteral("cancelled"));
    fileFilter_->setToolTip(QStringLiteral("Nur die Anzeige wird gefiltert. Konvertierungsaufträge bleiben unverändert."));
    filterRow->addWidget(fileFilter_);
    auto* selectVisible = new QPushButton(QStringLiteral("Sichtbare auswählen"), base);
    selectVisible->setObjectName(QStringLiteral("selectVisibleFiles"));
    auto* clearFinished = new QPushButton(QStringLiteral("Abgeschlossene aus Liste entfernen"), base);
    clearFinished->setObjectName(QStringLiteral("clearFinishedFiles"));
    clearFinished->setToolTip(QStringLiteral("Entfernt erfolgreiche und abgebrochene Einträge aus der Liste, ohne Ausgabedateien zu löschen. Nur bei ruhender Warteschlange."));
    filterRow->addWidget(selectVisible);
    filterRow->addWidget(clearFinished);
    filterRow->addStretch();
    fileCounts_ = new QLabel(base);
    filterRow->addWidget(fileCounts_);
    filesLayout->insertLayout(1, filterRow);
    connect(fileFilter_, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, [this](int) { refreshFileFilterAndCounts(); });
    connect(selectVisible, &QPushButton::clicked, this, &MainWindow::selectVisibleFiles);
    connect(clearFinished, &QPushButton::clicked, this, &MainWindow::clearFinishedFiles);
    refreshFileFilterAndCounts();
    auto* row = new QHBoxLayout();
    auto* add = new QPushButton(QStringLiteral("Dateien hinzufügen"), base);
    auto* clear = new QPushButton(QStringLiteral("Liste leeren"), base);
    format_ = new QComboBox(base);
    format_->addItem(QStringLiteral("MP3 · LAME"), QStringLiteral("mp3"));
    format_->addItem(QStringLiteral("FLAC · verlustfrei"), QStringLiteral("flac"));
    format_->addItem(QStringLiteral("Opus"), QStringLiteral("opus"));
    workers_ = new QSpinBox(base); workers_->setRange(1, 32);
    workers_->setValue(lamexp::core::recommendedConcurrentJobs(QThread::idealThreadCount()));
    workers_->setToolTip(QStringLiteral("Anzahl gleichzeitig gestarteter Konvertierungen"));
    row->addWidget(add);
    row->addWidget(clear);
    row->addStretch();
    filesLayout->insertLayout(1, row);
    auto* formatRow = new QHBoxLayout();
    formatRow->addWidget(new QLabel(QStringLiteral("Ausgabeformat:"), outputGroup));
    format_->setObjectName(QStringLiteral("outputFormat"));
    formatRow->addWidget(format_);
    formatRow->addStretch();
    outputLayout->addLayout(formatRow);

    auto* simpleRow = new QHBoxLayout();
    auto* qualityLabel = new QLabel(QStringLiteral("Qualität:"), base);
    qualityLabel->setObjectName(QStringLiteral("simpleQualityLabel"));
    simpleRow->addWidget(qualityLabel);
    simpleQuality_ = new QComboBox(base);
    simpleQuality_->setObjectName(QStringLiteral("simpleQuality"));
    simpleQuality_->addItem(QStringLiteral("Hoch"), QStringLiteral("high"));
    simpleQuality_->addItem(QStringLiteral("Standard"), QStringLiteral("standard"));
    simpleQuality_->addItem(QStringLiteral("Platzsparend"), QStringLiteral("compact"));
    simpleQuality_->setCurrentIndex(1);
    simpleQuality_->setToolTip(QStringLiteral("Vereinfachte Qualitätseinstellung. FLAC bleibt stets verlustfrei. Im Experten-Modus gelten die detaillierten Parameter."));
    simpleRow->addWidget(simpleQuality_);
    expertMode_ = new QCheckBox(QStringLiteral("Experten-Modus"), base);
    expertMode_->setObjectName(QStringLiteral("expertMode"));
    simpleRow->addStretch();
    simpleRow->addWidget(expertMode_);
    outputLayout->addLayout(simpleRow);
    expertPanel_ = new QScrollArea(base);
    expertPanel_->setObjectName(QStringLiteral("expertPanel"));
    auto* expertArea = static_cast<QScrollArea*>(expertPanel_);
    expertArea->setWidgetResizable(true);
    expertArea->setFrameShape(QFrame::NoFrame);
    expertArea->setMinimumHeight(120);
    expertArea->setMaximumHeight(270);
    auto* expertContent = new QWidget(expertArea);
    auto* expertLayout = new QVBoxLayout(expertContent);
    expertLayout->setContentsMargins(0, 0, 0, 0);
    expertLayout->setSpacing(7);
    const auto section = [expertContent, expertLayout](const QString& title, const QString& key,
                                                        bool initiallyExpanded) -> QVBoxLayout* {
        auto* header = new QToolButton(expertContent);
        header->setObjectName(key + QStringLiteral("Header"));
        header->setText(title);
        header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        header->setArrowType(initiallyExpanded ? Qt::DownArrow : Qt::RightArrow);
        header->setCheckable(true);
        header->setChecked(initiallyExpanded);
        header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        header->setStyleSheet(QStringLiteral(
            "QToolButton { text-align: left; padding: 7px 9px; font-weight: 600;"
            "border: 1px solid palette(mid); border-radius: 5px; }"));
        expertLayout->addWidget(header);
        auto* content = new QWidget(expertContent);
        content->setObjectName(key + QStringLiteral("Content"));
        auto* body = new QVBoxLayout(content);
        body->setContentsMargins(10, 4, 6, 9);
        body->setSpacing(7);
        expertLayout->addWidget(content);
        content->setVisible(initiallyExpanded);
        QObject::connect(header, &QToolButton::toggled, content, [header, content](bool expanded) {
            content->setVisible(expanded);
            header->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
        });
        return body;
    };
    auto* audioLayout = section(QStringLiteral("Audio"), QStringLiteral("expertAudio"), true);
    auto* metadataLayout = section(QStringLiteral("Metadaten && Dateinamen"),
                                   QStringLiteral("expertMetadata"), false);
    auto* systemLayout = section(QStringLiteral("Encoder && Leistung"),
                                 QStringLiteral("expertSystem"), false);
    auto* workerRow = new QHBoxLayout();
    workerRow->addWidget(new QLabel(QStringLiteral("Jobs parallel:"), expertPanel_));
    workerRow->addWidget(workers_);
    workerRow->addStretch();
    systemLayout->addLayout(workerRow);
    systemLayout->addWidget(codecPanel);
    auto* paramsForm = new QFormLayout();
    paramsForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    mp3RateMode_ = new QComboBox(base); mp3RateMode_->setObjectName(QStringLiteral("mp3RateMode"));
    mp3RateMode_->addItem(QStringLiteral("VBR"), 0);
    mp3RateMode_->addItem(QStringLiteral("ABR"), 1);
    mp3RateMode_->addItem(QStringLiteral("CBR"), 2);
    paramsForm->addRow(QStringLiteral("MP3-Modus:"), mp3RateMode_);
    mp3Bitrate_ = new QComboBox(base);
    for (const int rate : {32,40,48,56,64,80,96,112,128,160,192,224,256,320})
        mp3Bitrate_->addItem(QStringLiteral("%1 kbit/s").arg(rate), rate);
    mp3Bitrate_->setCurrentIndex(10);
    paramsForm->addRow(QStringLiteral("MP3-Bitrate:"), mp3Bitrate_);
    mp3Quality_ = new QComboBox(base); mp3Quality_->setObjectName(QStringLiteral("mp3VbrQuality"));
    for (int q = 0; q <= 9; ++q) mp3Quality_->addItem(QStringLiteral("Qualität %1").arg(q), q);
    mp3Quality_->setCurrentIndex(2);
    mp3Quality_->setToolTip(QStringLiteral("FFmpeg libmp3lame -q:a; VBR 0 = höchste Qualität, 9 = kleinste Datei. Keine feste Bitrate."));
    paramsForm->addRow(QStringLiteral("MP3-VBR:"), mp3Quality_);
    opusBitrate_ = new QComboBox(base); opusBitrate_->setObjectName(QStringLiteral("opusBitrate"));
    for (const int kbps : {64, 96, 128, 160, 192, 256, 320})
        opusBitrate_->addItem(QStringLiteral("%1 kbit/s").arg(kbps), kbps);
    opusBitrate_->setCurrentIndex(2);
    paramsForm->addRow(QStringLiteral("Opus:"), opusBitrate_);
    channelMode_ = new QComboBox(base);
    channelMode_->addItem(QStringLiteral("Original"), 0);
    channelMode_->addItem(QStringLiteral("Mono"), 1);
    channelMode_->addItem(QStringLiteral("Stereo"), 2);
    paramsForm->addRow(QStringLiteral("Kanäle:"), channelMode_);
    sampleRate_ = new QComboBox(base);
    sampleRate_->addItem(QStringLiteral("Quelle (automatisch)"), 0);
    sampleRate_->addItem(QStringLiteral("32.000 Hz"), 32000);
    sampleRate_->addItem(QStringLiteral("44.100 Hz"), 44100);
    sampleRate_->addItem(QStringLiteral("48.000 Hz"), 48000);
    paramsForm->addRow(QStringLiteral("Samplerate:"), sampleRate_);
    audioLayout->addLayout(paramsForm);
    auto* profileRow = new QHBoxLayout();
    profileRow->addWidget(new QLabel(QStringLiteral("Profil:"), base));
    profiles_ = new QComboBox(base); profiles_->setObjectName(QStringLiteral("savedProfiles"));
    profiles_->addItem(QStringLiteral("Benutzerdefiniert"), QStringLiteral("custom"));
    profiles_->addItem(QStringLiteral("MP3 VBR V2"), QStringLiteral("builtin-vbr"));
    profiles_->addItem(QStringLiteral("MP3 CBR 320"), QStringLiteral("builtin-cbr"));
    profiles_->addItem(QStringLiteral("MP3 ABR 192"), QStringLiteral("builtin-abr"));
    profiles_->addItem(QStringLiteral("Opus 128"), QStringLiteral("builtin-opus"));
    profiles_->addItem(QStringLiteral("FLAC verlustfrei"), QStringLiteral("builtin-flac"));
    QSettings portableSettings(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("LameXPNext.ini")), QSettings::IniFormat);
    portableSettings.beginGroup(QStringLiteral("profiles"));
    for (const QString& name : portableSettings.childKeys())
        profiles_->addItem(name, QStringLiteral("user:") + name);
    portableSettings.endGroup();
    // Remember the user's preference in the portable INI, not in the registry.
    expertMode_->setChecked(portableSettings.value(QStringLiteral("ui/expertMode"), false).toBool());
    expertPanel_->setVisible(expertMode_->isChecked());
    simpleQuality_->setEnabled(!expertMode_->isChecked());
    qualityLabel->setVisible(format_->currentData().toString() != QStringLiteral("flac"));
    simpleQuality_->setVisible(format_->currentData().toString() != QStringLiteral("flac"));
    connect(expertMode_, &QCheckBox::toggled, this, [this, qualityLabel](bool enabled) {
        expertPanel_->setVisible(enabled);
        const bool showSimpleQuality = !enabled && format_->currentData().toString() != QStringLiteral("flac");
        qualityLabel->setVisible(showSimpleQuality);
        simpleQuality_->setVisible(showSimpleQuality);
        simpleQuality_->setEnabled(!enabled);
        QSettings settings(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("LameXPNext.ini")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("ui/expertMode"), enabled);
        if (!enabled) applySimpleQuality();
    });
    connect(simpleQuality_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
        [this](int) { if (!expertMode_->isChecked()) applySimpleQuality(); });
    auto* saveProfile = new QPushButton(QStringLiteral("Profil speichern"), base);
    auto* deleteProfile = new QPushButton(QStringLiteral("Profil löschen"), base);
    profileRow->addWidget(profiles_, 1);
    profileRow->addWidget(saveProfile);
    profileRow->addWidget(deleteProfile);
    audioLayout->addLayout(profileRow);
    auto apply = [this](const QVariantMap& profile) {
        applyingProfile_ = true;
        auto select = [](QComboBox* box, const QVariant& value) {
            const int index = box->findData(value);
            if (index >= 0) box->setCurrentIndex(index);
        };
        select(format_, profile.value(QStringLiteral("format")));
        select(mp3RateMode_, profile.value(QStringLiteral("rateMode")));
        select(mp3Quality_, profile.value(QStringLiteral("vbr")));
        select(mp3Bitrate_, profile.value(QStringLiteral("mp3Bitrate")));
        select(opusBitrate_, profile.value(QStringLiteral("opusBitrate")));
        select(channelMode_, profile.value(QStringLiteral("channels")));
        select(sampleRate_, profile.value(QStringLiteral("sampleRate")));
        applyingProfile_ = false;
        updateParameterSummary();
    };
    connect(profiles_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, apply](int) {
        const QString id = profiles_->currentData().toString();
        if (id == QStringLiteral("custom")) return;
        QVariantMap profile{{QStringLiteral("rateMode"),0}, {QStringLiteral("vbr"),2},
                            {QStringLiteral("mp3Bitrate"),192}, {QStringLiteral("opusBitrate"),128},
                            {QStringLiteral("channels"),0}, {QStringLiteral("sampleRate"),0}};
        if (id == QStringLiteral("builtin-vbr")) profile[QStringLiteral("format")] = QStringLiteral("mp3");
        else if (id == QStringLiteral("builtin-cbr")) {
            profile[QStringLiteral("format")] = QStringLiteral("mp3");
            profile[QStringLiteral("rateMode")] = 2;
            profile[QStringLiteral("mp3Bitrate")] = 320;
        } else if (id == QStringLiteral("builtin-abr")) {
            profile[QStringLiteral("format")] = QStringLiteral("mp3");
            profile[QStringLiteral("rateMode")] = 1;
        } else if (id == QStringLiteral("builtin-opus")) profile[QStringLiteral("format")] = QStringLiteral("opus");
        else if (id == QStringLiteral("builtin-flac")) profile[QStringLiteral("format")] = QStringLiteral("flac");
        else if (id.startsWith(QStringLiteral("user:"))) {
            QSettings settings(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("LameXPNext.ini")), QSettings::IniFormat);
            profile = settings.value(QStringLiteral("profiles/") + id.mid(5)).toMap();
        }
        apply(profile);
    });
    connect(saveProfile, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString name = QInputDialog::getText(this, QStringLiteral("Konvertierungsprofil"),
            QStringLiteral("Profilname:"), QLineEdit::Normal, {}, &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        if (!QRegularExpression(QStringLiteral("^[\\p{L}\\p{N} _-]{1,50}$")).match(name).hasMatch()) {
            QMessageBox::warning(this, QStringLiteral("Ungültiger Profilname"),
                QStringLiteral("Bitte höchstens 50 Buchstaben, Zahlen, Leerzeichen, Bindestriche oder Unterstriche eingeben."));
            return;
        }
        QSettings settings(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("LameXPNext.ini")), QSettings::IniFormat);
        const QVariantMap profile{
            {QStringLiteral("format"), format_->currentData()},
            {QStringLiteral("rateMode"), mp3RateMode_->currentData()},
            {QStringLiteral("vbr"), mp3Quality_->currentData()},
            {QStringLiteral("mp3Bitrate"), mp3Bitrate_->currentData()},
            {QStringLiteral("opusBitrate"), opusBitrate_->currentData()},
            {QStringLiteral("channels"), channelMode_->currentData()},
            {QStringLiteral("sampleRate"), sampleRate_->currentData()}};
        settings.setValue(QStringLiteral("profiles/") + name, profile);
        settings.sync();
        if (settings.status() != QSettings::NoError) {
            QMessageBox::warning(this, QStringLiteral("Profil konnte nicht gespeichert werden"),
                QStringLiteral("Der Programmordner ist möglicherweise nicht beschreibbar."));
            return;
        }
        const QString id = QStringLiteral("user:") + name;
        int index = profiles_->findData(id);
        if (index < 0) { profiles_->addItem(name, id); index = profiles_->count()-1; }
        profiles_->setCurrentIndex(index);
    });
    connect(deleteProfile, &QPushButton::clicked, this, [this] {
        const QString id = profiles_->currentData().toString();
        if (!id.startsWith(QStringLiteral("user:"))) {
            QMessageBox::information(this, QStringLiteral("Profil löschen"),
                QStringLiteral("Vordefinierte Profile können nicht gelöscht werden."));
            return;
        }
        QSettings settings(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("LameXPNext.ini")), QSettings::IniFormat);
        settings.remove(QStringLiteral("profiles/") + id.mid(5));
        profiles_->removeItem(profiles_->currentIndex());
        profiles_->setCurrentIndex(0);
    });
    parameters_ = new QLabel(base);
    parameters_->setWordWrap(true);
    outputLayout->addWidget(parameters_);
    connect(format_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, qualityLabel] {
        const bool relevant = !expertMode_->isChecked() &&
            format_->currentData().toString() != QStringLiteral("flac");
        qualityLabel->setVisible(relevant);
        simpleQuality_->setVisible(relevant);
        if (!expertMode_->isChecked() && !applyingProfile_) applySimpleQuality();
        updateParameterSummary();
    });
    connect(mp3Quality_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(mp3RateMode_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(mp3Bitrate_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(sampleRate_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(opusBitrate_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(channelMode_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateParameterSummary(); });
    connect(nativeLame_, &QCheckBox::toggled, this, [this] { updateParameterSummary(); });
    if (!expertMode_->isChecked()) applySimpleQuality();
    updateParameterSummary();
    // A manual edit must not leave a saved preset displayed as though it still matched.
    const auto markCustom = [this](int) {
        if (!applyingProfile_ && profiles_->currentData().toString() != QStringLiteral("custom"))
            profiles_->setCurrentIndex(0);
    };
    for (QComboBox* control : {format_, mp3RateMode_, mp3Quality_, mp3Bitrate_,
                               opusBitrate_, channelMode_, sampleRate_})
        connect(control, QOverload<int>::of(&QComboBox::currentIndexChanged), this, markCustom);
    autoNames_ = new QCheckBox(QStringLiteral("Ausgabedateien automatisch anhand von Metadaten benennen"), base);
    namePattern_ = new QLineEdit(QStringLiteral("{artist} - {album} - {track:02} - {title}"), base);
    namePattern_->setPlaceholderText(QStringLiteral("z.B. {artist} - {album} - {track:02} - {title}"));
    namePattern_->setToolTip(QStringLiteral("Variablen: {artist}, {albumartist}, {album}, {track}, {track:02}, {disc}, {disc:02}, {title}, {year}, {filename}"));
    auto* nameRow = new QHBoxLayout();
    auto* previewButton = new QPushButton(QStringLiteral("Vorschau / Ausgabeordner"), base);
    nameRow->addWidget(namePattern_, 1); nameRow->addWidget(previewButton);
    metadataLayout->addWidget(autoNames_);
    metadataLayout->addLayout(nameRow);
    autoFolders_ = new QCheckBox(QStringLiteral("Unterordner nach Metadaten anlegen (optional)"), base);
    folderPattern_ = new QLineEdit(QStringLiteral("{artist}/{year} - {album}"), base);
    folderPattern_->setPlaceholderText(QStringLiteral("Beispiel: {artist}/{year} - {album}"));
    folderPattern_->setToolTip(QStringLiteral("Ordner mit / trennen. Erlaubt sind die gleichen Variablen wie beim Dateinamen."));
    metadataLayout->addWidget(autoFolders_);
    metadataLayout->addWidget(folderPattern_);
    preview_ = new QTableWidget(base);
    preview_->setColumnCount(2);
    preview_->setHorizontalHeaderLabels({QStringLiteral("Quelle"), QStringLiteral("Geplanter relativer Ausgabepfad")});
    preview_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    preview_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    preview_->setMaximumHeight(140);
    metadataLayout->addWidget(preview_);
    expertArea->setWidget(expertContent);
    outputLayout->addWidget(expertPanel_);
    connect(previewButton, &QPushButton::clicked, this, [this] { prepare(false); });
    auto* action = new QHBoxLayout();
    auto* start = new QPushButton(QStringLiteral("Konvertieren"), base);
    auto* stop = new QPushButton(QStringLiteral("Alle abbrechen"), base);
    status_ = new QLabel(QStringLiteral("Bereit"), base);
    pauseButton_ = new QPushButton(QStringLiteral("Warteschlange pausieren"), base);
    pauseButton_->setToolTip(QStringLiteral("Bereits laufende Konvertierungen werden nicht unterbrochen. Nur neue Aufträge warten."));
    start->setObjectName(QStringLiteral("convertPrimaryAction"));
    start->setMinimumHeight(36);
    start->setDefault(true);
    start->setStyleSheet(QStringLiteral("QPushButton { font-weight: 600; padding-left: 18px; padding-right: 18px; }"));
    action->addWidget(start);
    action->addWidget(pauseButton_);
    action->addWidget(stop);
    action->addStretch(1);
    action->addWidget(status_);
    progressLayout->addLayout(action);
    auto* queueActions = new QHBoxLayout();
    auto* retry = new QPushButton(QStringLiteral("Fehlgeschlagene wiederholen"), base);
    auto* details = new QPushButton(QStringLiteral("Fehlerdetails"), base);
    auto* removePending = new QPushButton(QStringLiteral("Ausgewählte Wartende entfernen"), base);
    queueActions->addWidget(retry); queueActions->addWidget(details);
    queueActions->addWidget(removePending); queueActions->addStretch();
    progressLayout->addLayout(queueActions);
    totalProgress_ = new QProgressBar(base);
    totalProgress_->setRange(0, 100);
    totalProgress_->setValue(0);
    totalProgress_->setFormat(QStringLiteral("Gesamtfortschritt: %p%"));
    totalProgress_->setToolTip(QStringLiteral("Mittelwert über die Dateien; ohne bekannte Audiodauer erscheint die Aktivität ohne Prozentwert."));
    progressLayout->addWidget(totalProgress_);
    batchSummary_ = new QLabel(QStringLiteral("Stapelübersicht: noch keine Konvertierung gestartet."), base);
    batchSummary_->setObjectName(QStringLiteral("batchOutcomeSummary"));
    batchSummary_->setToolTip(QStringLiteral("Zeigt die Ergebnisse des letzten Stapels. Nicht mit dem technischen Fortschrittswert verwechseln."));
    progressLayout->addWidget(batchSummary_);
    filesGroup->setMaximumHeight(390);
    layout->addWidget(filesGroup, 1);
    layout->addWidget(outputGroup);
    layout->addWidget(progressGroup);
    layout->addStretch(1);
    setCentralWidget(base);
    connect(add, &QPushButton::clicked, this, &MainWindow::addFiles);
    connect(clear, &QPushButton::clicked, this, [this] {
        if (manager_.pendingCount() || manager_.runningCount() || scanner_.busy()) {
            QMessageBox::information(this, QStringLiteral("Liste leeren"),
                QStringLiteral("Bitte laufende Konvertierungen oder die Dateianalyse zuerst abschließen."));
            return;
        }
        files_->clear();
        lastJobs_.clear();
        failureDetails_.clear();
        progressBySource_.clear();
        batchTotal_ = batchCompleted_ = batchSucceeded_ = batchFailed_ = batchCancelled_ = 0;
        refreshTotalProgress();
        batchSummary_->setText(QStringLiteral("Stapelübersicht: noch keine Konvertierung gestartet."));
        refreshFileFilterAndCounts();
    });

    connect(start, &QPushButton::clicked, this, [this] { prepare(true); });
    connect(&scanner_, &MetadataScanner::progress, this, [this](int done, int total) {
        status_->setText(QStringLiteral("Analysiere Metadaten: %1 / %2").arg(done).arg(total));
    });
    connect(&scanner_, &MetadataScanner::completed, this, [this](const QStringList& errors) {
        if (!errors.isEmpty()) QMessageBox::warning(this, QStringLiteral("Dateiprüfung"), errors.join(QStringLiteral("\n")));
        finishPreparation();
    });
    connect(stop, &QPushButton::clicked, &manager_, &JobManager::cancelAll);
    connect(pauseButton_, &QPushButton::clicked, this, [this] {
        manager_.setPaused(!manager_.isPaused());
    });
    connect(&manager_, &JobManager::queuePausedChanged, this, [this](bool paused) {
        pauseButton_->setText(paused ? QStringLiteral("Warteschlange fortsetzen")
                                     : QStringLiteral("Warteschlange pausieren"));
        status_->setText(QStringLiteral("Wartend: %1 | Aktiv: %2%3")
            .arg(manager_.pendingCount()).arg(manager_.runningCount())
            .arg(paused ? QStringLiteral(" | Pausiert") : QString{}));
    });
    connect(retry, &QPushButton::clicked, this, &MainWindow::retryFailedSelected);
    connect(details, &QPushButton::clicked, this, &MainWindow::showSelectedErrorDetails);
    connect(removePending, &QPushButton::clicked, this, &MainWindow::cancelSelectedPending);
    connect(&manager_, &JobManager::queueChanged, this, [this](int pending, int running) {
        status_->setText(QStringLiteral("Wartend: %1 | Aktiv: %2%3")
            .arg(pending).arg(running)
            .arg(manager_.isPaused() ? QStringLiteral(" | Pausiert") : QString{}));
    });
    connect(&manager_, &JobManager::jobProgress, this, [this](const QString& source, int percent) {
        progressBySource_[source] = percent;
        for (int i = 0; i < files_->count(); ++i) {
            auto* item = files_->item(i);
            if (item->data(Qt::UserRole + 1).toString() != source) continue;
            auto* bar = files_->itemWidget(item) ? files_->itemWidget(item)->findChild<QProgressBar*>() : nullptr;
            if (bar) {
                if (percent < 0) { bar->setRange(0, 0); bar->setFormat(QStringLiteral("Läuft …")); }
                else { bar->setRange(0, 100); bar->setValue(percent);
                    bar->setFormat(percent >= 98 ? QStringLiteral("Prüfung …") : QStringLiteral("%p%")); }
            }
            item->setToolTip(percent < 0
                ? QStringLiteral("Konvertierung läuft – Quelldauer unbekannt")
                : percent >= 98
                    ? QStringLiteral("Konvertierung abgeschlossen – Ausgabe wird geprüft")
                    : QStringLiteral("Konvertierung: %1 %").arg(percent));
            break;
        }
        refreshTotalProgress();
    });
    connect(&manager_, &JobManager::jobStarted, this, [this](const QString& source) {
        for (int i = 0; i < files_->count(); ++i) {
            auto* item = files_->item(i);
            if (item->data(Qt::UserRole + 1).toString() != source) continue;
            item->setToolTip(QStringLiteral("Konvertierung läuft …"));
            if (auto* widget = files_->itemWidget(item))
                if (auto* label = widget->findChild<QLabel*>())
                    label->setText(QStringLiteral("⟳ %1").arg(QFileInfo(source).fileName()));
            item->setData(Qt::UserRole, QStringLiteral("running"));
            refreshFileFilterAndCounts();
            break;
        }
    });
    connect(&manager_, &JobManager::jobFinished, this, [this](const QString& source, const QString& destination, bool ok, const QString& detail) {
        for (int i = 0; i < files_->count(); ++i) {
            auto* item = files_->item(i);
            if (item->data(Qt::UserRole + 1).toString() != source) continue;
            const bool wasCancelled = detail == QStringLiteral("Abgebrochen.")
                || detail == QStringLiteral("Vor Start abgebrochen.")
                || detail == QStringLiteral("Wartender Auftrag entfernt.");
            item->setData(Qt::UserRole, ok ? QStringLiteral("done")
                                   : wasCancelled ? QStringLiteral("cancelled") : QStringLiteral("failed"));
            if (ok) failureDetails_.remove(source);
            else if (!wasCancelled) failureDetails_.insert(source, detail);
            else failureDetails_.remove(source);
            item->setToolTip(ok
                ? QStringLiteral("Konvertiert und geprüft: %1").arg(destination)
                : wasCancelled ? QStringLiteral("Auftrag abgebrochen: %1").arg(detail)
                    : QStringLiteral("Fehlgeschlagen: %1\nÜber Fehlerdetails lassen sich weitere Informationen anzeigen.").arg(detail));
            // Status is rendered by the row widget, not by the underlying item.
            if (auto* widget = files_->itemWidget(item)) {
                if (auto* bar = widget->findChild<QProgressBar*>()) {
                    bar->setRange(0, 100);
                    bar->setValue(ok ? 100 : 0);
                    bar->setFormat(ok ? QStringLiteral("Konvertiert und geprüft ✓")
                                      : wasCancelled ? QStringLiteral("Abgebrochen") : QStringLiteral("Fehler – Details"));
                }
                if (auto* label = widget->findChild<QLabel*>())
                    label->setText(QStringLiteral("%1 %2").arg(ok ? QStringLiteral("✓") : QStringLiteral("✕"),
                                                             QFileInfo(source).fileName()));
            }
            break;
        }
        if (progressBySource_.contains(source)) {
            progressBySource_[source] = 100; // completed, including error/cancellation
            ++batchCompleted_;
            if (ok) ++batchSucceeded_;
            else if (detail == QStringLiteral("Abgebrochen.")
                     || detail == QStringLiteral("Vor Start abgebrochen.")
                     || detail == QStringLiteral("Wartender Auftrag entfernt."))
                ++batchCancelled_;
            else ++batchFailed_;
            refreshTotalProgress();
            batchSummary_->setText(QStringLiteral("Stapel: %1 erfolgreich · %2 fehlgeschlagen · %3 abgebrochen · %4 von %5 abgeschlossen%6")
                .arg(batchSucceeded_).arg(batchFailed_).arg(batchCancelled_)
                .arg(batchCompleted_).arg(batchTotal_)
                .arg(batchCompleted_ == batchTotal_ ? QStringLiteral(" ✓") : QString{}));
        }
        refreshFileFilterAndCounts();
        statusBar()->showMessage(QFileInfo(source).fileName() + (ok
            ? QStringLiteral(" → ") + QFileInfo(destination).fileName() + QStringLiteral(" konvertiert und geprüft")
            : QStringLiteral(" fehlgeschlagen: ") + detail), 12000);
    });
}
void MainWindow::refreshFileFilterAndCounts() {
    if (!files_ || !fileFilter_ || !fileCounts_) return;
    int pending = 0, running = 0, done = 0, failed = 0, cancelled = 0, ready = 0;
    const QString filter = fileFilter_->currentData().toString();
    for (int i = 0; i < files_->count(); ++i) {
        auto* item = files_->item(i);
        const QString state = item->data(Qt::UserRole).toString();
        if (state == QStringLiteral("pending")) ++pending;
        else if (state == QStringLiteral("running")) ++running;
        else if (state == QStringLiteral("done")) ++done;
        else if (state == QStringLiteral("failed")) ++failed;
        else if (state == QStringLiteral("cancelled")) ++cancelled;
        else ++ready;
        const bool visible = filter == QStringLiteral("all") ||
            (filter == QStringLiteral("pending") && (state == QStringLiteral("pending") || state.isEmpty() || state == QStringLiteral("ready"))) ||
            state == filter;
        item->setHidden(!visible);
        if (!visible) item->setSelected(false);
    }
    fileCounts_->setText(QStringLiteral("%1 Dateien · %2 bereit/wartend · %3 aktiv · %4 erfolgreich · %5 Fehler · %6 abgebrochen")
        .arg(files_->count()).arg(ready + pending).arg(running).arg(done).arg(failed).arg(cancelled));
}
void MainWindow::selectVisibleFiles() {
    for (int i = 0; i < files_->count(); ++i) {
        auto* item = files_->item(i);
        if (!item->isHidden()) item->setSelected(true);
    }
}
void MainWindow::clearFinishedFiles() {
    if (manager_.pendingCount() || manager_.runningCount() || scanner_.busy()) {
        QMessageBox::information(this, QStringLiteral("Dateiliste"),
            QStringLiteral("Abgeschlossene Einträge können erst bei ruhender Warteschlange entfernt werden."));
        return;
    }
    int removed = 0;
    for (int i = files_->count() - 1; i >= 0; --i) {
        auto* item = files_->item(i);
        const QString state = item->data(Qt::UserRole).toString();
        if (state != QStringLiteral("done") && state != QStringLiteral("cancelled")) continue;
        const QString source = item->data(Qt::UserRole + 1).toString();
        delete files_->takeItem(i);
        lastJobs_.remove(source);
        failureDetails_.remove(source);
        progressBySource_.remove(source);
        ++removed;
    }
    refreshFileFilterAndCounts();
    statusBar()->showMessage(QStringLiteral("%1 abgeschlossene Einträge aus der Liste entfernt; Ausgabedateien bleiben erhalten.").arg(removed), 6000);
}
QStringList MainWindow::selectedSources() const {
    QStringList sources;
    for (const auto* item : files_->selectedItems())
        sources << item->data(Qt::UserRole + 1).toString();
    return sources;
}
void MainWindow::cancelSelectedPending() {
    const QStringList sources = selectedSources();
    if (sources.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Warteschlange"),
            QStringLiteral("Bitte wähle zuerst eine oder mehrere wartende Dateien aus."));
        return;
    }
    const int count = manager_.cancelPending(sources);
    statusBar()->showMessage(QStringLiteral("%1 wartende Aufträge entfernt.").arg(count), 6000);
}
void MainWindow::showSelectedErrorDetails() {
    const QStringList sources = selectedSources();
    QStringList details;
    for (const auto& source : sources) {
        if (!failureDetails_.contains(source)) continue;
        const QString raw = failureDetails_.value(source).trimmed();
        QString suggestion = QStringLiteral("Prüfe den Quellpfad, den verfügbaren Speicherplatz und den Encoder-Pfad.");
        if (raw.contains(QStringLiteral("ffprobe"), Qt::CaseInsensitive) ||
            raw.contains(QStringLiteral("Ausgabeprüfung"), Qt::CaseInsensitive))
            suggestion = QStringLiteral("Prüfe ffprobe.exe im codecs-Ordner sowie Format und Lesbarkeit der Ausgabe.");
        else if (raw.contains(QStringLiteral("Permission"), Qt::CaseInsensitive) ||
                 raw.contains(QStringLiteral("denied"), Qt::CaseInsensitive))
            suggestion = QStringLiteral("Prüfe Schreibrechte und ob die Datei von einer anderen Anwendung verwendet wird.");
        details << QStringLiteral("%1\nHinweis: %2\nTechnische Details:\n%3")
            .arg(QFileInfo(source).fileName(), suggestion, raw.left(4000));
    }
    if (details.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Fehlerdetails"),
            QStringLiteral("Bitte wähle eine fehlgeschlagene Konvertierung aus."));
        return;
    }
    QMessageBox dialog(this);
    dialog.setWindowTitle(QStringLiteral("Fehlerdetails"));
    dialog.setIcon(QMessageBox::Warning);
    dialog.setText(QStringLiteral("Fehlgeschlagene Konvertierungen: %1").arg(details.size()));
    dialog.setInformativeText(QStringLiteral("Details und Hinweise lassen sich unten aufklappen."));
    dialog.setDetailedText(details.join(QStringLiteral("\n\n---\n\n")));
    dialog.exec();
}
void MainWindow::retryFailedSelected() {
    if (manager_.runningCount() || manager_.pendingCount()) {
        QMessageBox::information(this, QStringLiteral("Wiederholen"),
            QStringLiteral("Bitte den aktuellen Stapel abschließen, bevor du fehlgeschlagene Aufträge wiederholst."));
        return;
    }
    const QStringList sources = selectedSources();
    QList<ConversionJob> retryJobs;
    for (const auto& source : sources) {
        if (!failureDetails_.contains(source) || !lastJobs_.contains(source)) continue;
        retryJobs.append(lastJobs_.value(source));
    }
    if (retryJobs.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Wiederholen"),
            QStringLiteral("Bitte wähle mindestens eine fehlgeschlagene Datei aus."));
        return;
    }
    progressBySource_.clear();
    batchTotal_ = retryJobs.size();
    batchCompleted_ = batchSucceeded_ = batchFailed_ = batchCancelled_ = 0;
    batchSummary_->setText(QStringLiteral("Stapel: 0 von %1 abgeschlossen").arg(batchTotal_));
    for (const auto& job : retryJobs) progressBySource_.insert(job.source, 0);
    refreshTotalProgress();
    QStringList errors;
    QSet<QString> retryTargets;
    for (auto job : retryJobs) {
        // Preserve encoder options, but reserve a new safe name if a target has
        // appeared since the original attempt.
        const QFileInfo original(job.destination);
        const QString stem = original.completeBaseName();
        const QString extension = original.suffix();
        int suffix = 2;
        while (QFileInfo::exists(job.destination) || retryTargets.contains(foldPath(job.destination))
               || foldPath(job.destination) == foldPath(job.source)) {
            job.destination = original.dir().filePath(
                stem + QStringLiteral(" (%1).").arg(suffix++) + extension);
            if (suffix > 10001) break;
        }
        retryTargets.insert(foldPath(job.destination));
        QString error;
        if (suffix > 10001 || !manager_.enqueue(job, &error)) {
            errors << QFileInfo(job.source).fileName() + QStringLiteral(": ")
                       + (error.isEmpty() ? QStringLiteral("Kein sicherer Ausgabename frei.") : error);
            progressBySource_[job.source] = 100;
            ++batchCompleted_;
        } else {
            lastJobs_.insert(job.source, job);
            failureDetails_.remove(job.source);
        }
    }
    refreshTotalProgress();
    if (!errors.isEmpty())
        QMessageBox::warning(this, QStringLiteral("Wiederholung nicht gestartet"), errors.join(QStringLiteral("\n")));
}
void MainWindow::refreshTotalProgress() {
    if (batchTotal_ <= 0) {
        totalProgress_->setRange(0, 100);
        totalProgress_->setValue(0);
        return;
    }
    int sum = 0;
    bool unknownActive = false;
    for (auto it = progressBySource_.cbegin(); it != progressBySource_.cend(); ++it) {
        if (it.value() < 0) unknownActive = true;
        else sum += it.value();
    }
    if (unknownActive) {
        totalProgress_->setRange(0, 0); // busy/indeterminate rather than invented progress
        totalProgress_->setFormat(QStringLiteral("Verarbeite Dateien ohne bekannte Dauer …"));
    } else {
        totalProgress_->setRange(0, 100);
        totalProgress_->setValue(qBound(0, sum / batchTotal_, 100));
        totalProgress_->setFormat(QStringLiteral("Gesamtfortschritt: %p%"));
    }
}
void MainWindow::applySimpleQuality() {
    if (!simpleQuality_ || !format_ || applyingProfile_) return;
    const QString format = format_->currentData().toString();
    const QString quality = simpleQuality_->currentData().toString();
    auto select = [](QComboBox* box, int value) {
        const int index = box->findData(value);
        if (index >= 0) box->setCurrentIndex(index);
    };
    // The same pipeline and validation are used for both UI modes.
    // VBR 0/2/5 for high/standard/compact MP3. Opus 192/128/96 kbit/s.
    const bool high = quality == QStringLiteral("high");
    const bool compact = quality == QStringLiteral("compact");
    select(mp3RateMode_, 0);
    select(mp3Quality_, high ? 0 : compact ? 5 : 2);
    select(opusBitrate_, high ? 192 : compact ? 96 : 128);
    select(channelMode_, 0);
    select(sampleRate_, 0);
    nativeLame_->setChecked(false);
    if (profiles_ && profiles_->currentIndex() != 0)
        profiles_->setCurrentIndex(0);
    updateParameterSummary();
}
void MainWindow::updateParameterSummary() {
    const QString format = format_->currentData().toString();
    const bool mp3 = format == QStringLiteral("mp3");
    const int mp3Mode = mp3RateMode_->currentData().toInt();
    mp3RateMode_->setEnabled(mp3);
    mp3Quality_->setEnabled(mp3 && mp3Mode == 0);
    mp3Bitrate_->setEnabled(mp3 && mp3Mode != 0);
    sampleRate_->setEnabled(format != QStringLiteral("opus"));
    opusBitrate_->setEnabled(format == QStringLiteral("opus"));
    nativeLame_->setEnabled(mp3);
    const QString channels = channelMode_->currentData().toInt() == 0 ? QStringLiteral("Kanäle beibehalten")
        : channelMode_->currentData().toInt() == 1 ? QStringLiteral("Mono (1 Kanal)")
        : QStringLiteral("Stereo (2 Kanäle)");
    QString details;
    if (mp3) {
        const QString mode = mp3Mode == 0
            ? QStringLiteral("VBR Qualität %1 (variable Bitrate)").arg(mp3Quality_->currentData().toInt())
            : QStringLiteral("%1 %2 kbit/s").arg(mp3Mode == 1 ? QStringLiteral("ABR") : QStringLiteral("CBR"))
                .arg(mp3Bitrate_->currentData().toInt());
        details = QStringLiteral("MP3 · %1 · %2")
            .arg(nativeLame_->isChecked() ? QStringLiteral("direkte LAME-EXE") : QStringLiteral("libmp3lame"), mode);
    } else if (format == QStringLiteral("opus")) {
        details = QStringLiteral("Opus · libopus · %1 kbit/s Zielbitrate").arg(opusBitrate_->currentData().toInt());
    } else {
        details = QStringLiteral("FLAC · verlustfrei · keine feste Zielbitrate");
    }
    const QString sample = format == QStringLiteral("opus")
        ? QStringLiteral("Opus (48 kHz)")
        : sampleRate_->currentData().toInt() == 0 ? QStringLiteral("Quelle")
        : QStringLiteral("%1 Hz").arg(sampleRate_->currentData().toInt());
    parameters_->setText(QStringLiteral("Konvertierungsparameter: %1 · %2 · Samplerate: %3")
        .arg(details, channels, sample));
}
void MainWindow::addInputPaths(const QStringList& paths) {
    int rejected = 0;
    for (const auto& path : paths) {
        const QFileInfo file(path);
        if (!file.isFile() || !file.isReadable()) { ++rejected; continue; }
        bool alreadyAdded = false;
        for (int i = 0; i < files_->count(); ++i)
            if (files_->item(i)->data(Qt::UserRole + 1).toString() == file.absoluteFilePath())
                { alreadyAdded = true; break; }
        if (!alreadyAdded) {
            // QListWidget would otherwise render its own full-path text behind
            // our row widget, causing overlapping labels.
            auto* item = new QListWidgetItem(files_);
            item->setData(Qt::UserRole + 1, file.absoluteFilePath());
            item->setToolTip(file.absoluteFilePath());
            auto* content = new QWidget(files_);
            auto* line = new QHBoxLayout(content);
            line->setContentsMargins(6, 1, 6, 1);
            auto* filename = new QLabel(file.fileName(), content);
            filename->setToolTip(file.absoluteFilePath());
            filename->setMinimumWidth(0);
            filename->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            line->addWidget(filename, 1);
            auto* bar = new QProgressBar(content);
            bar->setRange(0, 100);
            bar->setValue(0);
            bar->setFormat(QStringLiteral("Bereit"));
            bar->setFixedWidth(230);
            line->addWidget(bar);
            item->setSizeHint(content->sizeHint());
            files_->setItemWidget(item, content);
            item->setData(Qt::UserRole, QStringLiteral("ready"));
        }
    }
    refreshFileFilterAndCounts();
    if (rejected) QMessageBox::information(this, QStringLiteral("Dateien übersprungen"),
        QStringLiteral("%1 Einträge sind keine lesbaren Dateien.").arg(rejected));
}
void MainWindow::addFiles() {
    addInputPaths(QFileDialog::getOpenFileNames(this, QStringLiteral("Audiodateien hinzufügen")));
}
bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == files_ || watched == files_->viewport()) {
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto* drag = static_cast<QDragMoveEvent*>(event);
            if (drag->mimeData()->hasUrls()) {
                for (const auto& url : drag->mimeData()->urls()) {
                    if (url.isLocalFile()) { drag->acceptProposedAction(); return true; }
                }
            }
        } else if (event->type() == QEvent::Drop) {
            auto* drop = static_cast<QDropEvent*>(event);
            QStringList paths;
            for (const auto& url : drop->mimeData()->urls())
                if (url.isLocalFile()) paths << url.toLocalFile();
            if (!paths.isEmpty()) { addInputPaths(paths); drop->acceptProposedAction(); return true; }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        for (const auto& url : event->mimeData()->urls()) {
            if (url.isLocalFile()) { event->acceptProposedAction(); return; }
        }
    }
    event->ignore();
}
void MainWindow::dropEvent(QDropEvent* event) {
    QStringList paths;
    for (const auto& url : event->mimeData()->urls())
        if (url.isLocalFile()) paths << url.toLocalFile();
    addInputPaths(paths);
    event->acceptProposedAction();
}
QString MainWindow::ffprobePath() const {
    return QDir(QFileInfo(executable_->text().trimmed()).absolutePath()).filePath(QStringLiteral("ffprobe.exe"));
}
void MainWindow::prepare(bool start) {
    if (scanner_.busy()) { status_->setText(QStringLiteral("Analyse läuft bereits …")); return; }
    const bool needsTags = true; // Always validate an actual audio stream, regardless of extension.
    if (!needsTags) {
        if (start) startJobs(); else previewNames();
        return;
    }
    const auto probe = ffprobePath();
    if (!QFileInfo(probe).isExecutable()) {
        QMessageBox::warning(this, QStringLiteral("FFprobe fehlt"), QStringLiteral("ffprobe.exe muss neben ffmpeg.exe liegen."));
        return;
    }
    QStringList sources;
    for (int i = 0; i < files_->count(); ++i) sources << files_->item(i)->data(Qt::UserRole + 1).toString();
    if (sources.isEmpty()) return;
    preparedStart_ = start;
    preparationPending_ = true;
    scanner_.scan(sources, probe);
}
void MainWindow::finishPreparation() {
    if (!preparationPending_) return;
    preparationPending_ = false;
    if (preparedStart_) startJobs(); else previewNames();
}
QString MainWindow::chooseOutputDir() {
    if(!outputDir_.isEmpty() && QDir(outputDir_).exists()) return outputDir_;
    outputDir_=QFileDialog::getExistingDirectory(this,QStringLiteral("Ausgabeordner wählen"));
    return outputDir_;
}
QList<ConversionJob> MainWindow::plannedJobs(const QString& dir, QStringList& errors) {
    QList<ConversionJob> jobs;
    const QString executable=executable_->text().trimmed();
    const QString codec=format_->currentData().toString();
    const bool useLame=nativeLame_->isChecked() && codec==QStringLiteral("mp3");
    const QString lamePath=QDir(QFileInfo(executable).absolutePath()).filePath(QStringLiteral("lame.exe"));
    const QString ffprobe=ffprobePath();
    if((autoNames_->isChecked() || autoFolders_->isChecked()) && !QFileInfo(ffprobe).isExecutable()) {
        errors << QStringLiteral("Automatische Benennung benötigt ffprobe.exe im gleichen Ordner wie ffmpeg.exe.");
        return jobs;
    }
    QSet<QString> reserved;
    for(int i=0;i<files_->count();++i) {
        const auto source=files_->item(i)->data(Qt::UserRole + 1).toString();
        const auto scan = scanner_.result(source);
        if (!scan.error.isEmpty() || !scan.hasAudio) {
            errors << QFileInfo(source).fileName() + QStringLiteral(": Keine konvertierbare Audiospur gefunden.");
            continue;
        }
        QString stem=QFileInfo(source).completeBaseName();
        const auto tags = (autoNames_->isChecked() || autoFolders_->isChecked())
            ? scanner_.result(source).tags : lamexp::core::Tags{};
        QString relativeDir;
        if(autoFolders_->isChecked()) {
            const auto pattern=folderPattern_->text().toUtf8();
            const auto base=stem.toUtf8();
            const auto result=lamexp::core::renderFolders(std::string(pattern.constData(),size_t(pattern.size())),tags,
                                                       std::string(base.constData(),size_t(base.size())));
            if(!result.error.empty()) {errors << QFileInfo(source).fileName()+QStringLiteral(": ")+QString::fromStdString(result.error);continue;}
            for(const auto& folder : result.components) relativeDir=QDir(relativeDir).filePath(QString::fromStdString(folder));
        }
        if(autoNames_->isChecked()) {
            const auto pattern=namePattern_->text().toUtf8();
            const auto base=stem.toUtf8();
            const auto result=lamexp::core::renderName(std::string(pattern.constData(),size_t(pattern.size())),tags,
                                                       std::string(base.constData(),size_t(base.size())));
            if(!result.error.empty()) { errors << QFileInfo(source).fileName()+QStringLiteral(": ")+QString::fromStdString(result.error); continue; }
            stem=QString::fromUtf8(result.stem.c_str(),qsizetype(result.stem.size()));
        }
        QString destination=QDir(QDir(dir).filePath(relativeDir)).filePath(stem+QStringLiteral(".")+codec);
        // Always avoid existing files, collisions between input/output and batch duplicates.
        // This applies even when metadata-based naming is disabled.
        int number=2;
        const QString targetFolder = QDir(dir).filePath(relativeDir);
        while(QFileInfo::exists(destination) || reserved.contains(foldPath(destination))
              || foldPath(destination)==foldPath(source)) {
            destination=QDir(targetFolder).filePath(stem+QStringLiteral(" (%1).").arg(number++)+codec);
        }
        if(reserved.contains(foldPath(destination))) {
            errors << QFileInfo(source).fileName()+QStringLiteral(": Doppelter Ausgabename"); continue;
        }
        reserved.insert(foldPath(destination));
        lamexp::core::PipelineOptions options;
        options.useNativeLame=useLame;
        options.mp3VbrQuality=mp3Quality_->currentData().toInt();
        const int mode = mp3RateMode_->currentData().toInt();
        options.mp3RateMode = mode == 1 ? lamexp::core::RateMode::ABR :
            mode == 2 ? lamexp::core::RateMode::CBR : lamexp::core::RateMode::VBR;
        options.mp3BitrateKbps=mp3Bitrate_->currentData().toInt();
        options.sampleRateHz=codec==QStringLiteral("opus") ? 0 : sampleRate_->currentData().toInt();
        options.opusBitrateKbps=opusBitrate_->currentData().toInt();
        options.outputChannels=channelMode_->currentData().toInt();
        if(codec==QStringLiteral("mp3")) {
            // Determine whether an attached picture exists, not simply any video stream.
            options.hasAttachedCover=scanner_.result(source).attachedCover;
        }
        if(codec==QStringLiteral("flac")) options.format=lamexp::core::OutputFormat::FLAC;
        else if(codec==QStringLiteral("opus")) options.format=lamexp::core::OutputFormat::Opus;
        else options.format=lamexp::core::OutputFormat::MP3;
        const auto plan=lamexp::core::planPipeline(options);
        const int channels = options.outputChannels;
        const int sampleRate = options.format == lamexp::core::OutputFormat::Opus ? 48000 : options.sampleRateHz;
        jobs.append({source,destination,plan,executable,lamePath,
            scan.durationUs, codec == QStringLiteral("mp3") ? QStringLiteral("mp3") :
                codec == QStringLiteral("flac") ? QStringLiteral("flac") : QStringLiteral("opus"),
            channels, sampleRate});
    }
    return jobs;
}
void MainWindow::previewNames() {
    const auto dir=chooseOutputDir(); if(dir.isEmpty()) return;
    QStringList errors;
    auto jobs=plannedJobs(dir,errors);
    preview_->setRowCount(jobs.size());
    for(int i=0;i<jobs.size();++i) {
        preview_->setItem(i,0,new QTableWidgetItem(QFileInfo(jobs[i].source).fileName()));
        preview_->setItem(i,1,new QTableWidgetItem(QDir(dir).relativeFilePath(jobs[i].destination)));
    }
    if(!errors.isEmpty()) QMessageBox::warning(this,QStringLiteral("Vorschauhinweise"),errors.join(QStringLiteral("\n")));
}
void MainWindow::startJobs() {
    const QString executable=executable_->text().trimmed();
    if(!QFileInfo(executable).isFile() || !QFileInfo(executable).isExecutable()) {
        QMessageBox::warning(this,QStringLiteral("Encoder fehlt"),QStringLiteral("Keine ffmpeg.exe gefunden. Prüfe codecs/ffmpeg.exe im Programmordner oder wähle sie manuell.")); return;
    }
    const auto dir=chooseOutputDir(); if(dir.isEmpty()) return;
    const bool useLame=nativeLame_->isChecked() && format_->currentData().toString()==QStringLiteral("mp3");
    const QString lamePath=QDir(QFileInfo(executable).absolutePath()).filePath(QStringLiteral("lame.exe"));
    if(useLame && !QFileInfo(lamePath).isExecutable()) {
        QMessageBox::warning(this,QStringLiteral("LAME fehlt"),QStringLiteral("lame.exe muss neben ffmpeg.exe liegen.")); return;
    }
    QStringList errors;
    auto jobs=plannedJobs(dir,errors);
    if (manager_.pendingCount() > 0 || manager_.runningCount() > 0) {
        QMessageBox::information(this, QStringLiteral("Konvertierung läuft"),
            QStringLiteral("Bitte den aktuellen Stapel abschließen, bevor ein neuer gestartet wird."));
        return;
    }
    batchTotal_ = jobs.size();
    batchCompleted_ = batchSucceeded_ = batchFailed_ = batchCancelled_ = 0;
    batchSummary_->setText(QStringLiteral("Stapel: 0 von %1 abgeschlossen").arg(batchTotal_));
    progressBySource_.clear();
    lastJobs_.clear();
    failureDetails_.clear();
    for (const auto& job : jobs) {
        lastJobs_.insert(job.source, job);
        for (int i = 0; i < files_->count(); ++i) {
            auto* item = files_->item(i);
            if (item->data(Qt::UserRole + 1).toString() != job.source) continue;
            item->setData(Qt::UserRole, QStringLiteral("pending"));
            if (auto* widget = files_->itemWidget(item)) {
                if (auto* bar = widget->findChild<QProgressBar*>()) {
                    bar->setRange(0, 100); bar->setValue(0);
                    bar->setFormat(QStringLiteral("Wartend"));
                }
                if (auto* label = widget->findChild<QLabel*>())
                    label->setText(QFileInfo(job.source).fileName());
            }
            break;
        }
    }
    for (const auto& job : jobs) progressBySource_.insert(job.source, 0);
    refreshTotalProgress();
    refreshFileFilterAndCounts();
    manager_.setConcurrency(workers_->value());
    for(auto& job:jobs) {
        QString error;
        auto source=job.source;
        if(!manager_.enqueue(std::move(job),&error)) errors << QFileInfo(source).fileName()+QStringLiteral(": ")+error;
    }
    if(!errors.isEmpty()) QMessageBox::warning(this,QStringLiteral("Einige Jobs übersprungen"),errors.join(QStringLiteral("\n")));
}
