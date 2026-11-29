#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MainWindow.h"
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <cassert>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    MainWindow window;
    auto* list = window.findChild<QListWidget*>(QStringLiteral("conversionFileList"));
    auto* filter = window.findChild<QComboBox*>(QStringLiteral("jobStatusFilter"));
    auto* select = window.findChild<QPushButton*>(QStringLiteral("selectVisibleFiles"));
    auto* cleanup = window.findChild<QPushButton*>(QStringLiteral("clearFinishedFiles"));
    auto* summary = window.findChild<QLabel*>(QStringLiteral("batchOutcomeSummary"));
    assert(list && filter && select && cleanup && summary);
    assert(filter->count() == 6);
    assert(summary->text().contains(QStringLiteral("noch keine Konvertierung")));
    const QStringList statuses{QStringLiteral("ready"), QStringLiteral("pending"),
        QStringLiteral("running"), QStringLiteral("done"),
        QStringLiteral("failed"), QStringLiteral("cancelled")};
    for (const auto& status : statuses) {
        auto* item = new QListWidgetItem(list);
        item->setData(Qt::UserRole, status);
        item->setData(Qt::UserRole + 1, status + QStringLiteral(".wav"));
    }
    const auto choose = [&](const QString& value) {
        const int index = filter->findData(value);
        assert(index >= 0);
        filter->setCurrentIndex(index);
        QCoreApplication::processEvents();
    };
    choose(QStringLiteral("failed"));
    for (int i = 0; i < list->count(); ++i)
        assert(list->item(i)->isHidden() == (statuses.at(i) != QStringLiteral("failed")));
    select->click();
    assert(list->selectedItems().size() == 1);
    assert(list->selectedItems().first()->data(Qt::UserRole).toString() == QStringLiteral("failed"));
    choose(QStringLiteral("pending")); // shows ready + pending
    assert(!list->item(0)->isHidden() && !list->item(1)->isHidden());
    assert(list->item(2)->isHidden());
    assert(list->selectedItems().isEmpty()); // hidden selection is cleared
    choose(QStringLiteral("all"));
    for (int i = 0; i < list->count(); ++i) assert(!list->item(i)->isHidden());
    cleanup->click(); // completed and canceled rows only, never files on disk
    assert(list->count() == 4);
    for (int i = 0; i < list->count(); ++i) {
        const auto status = list->item(i)->data(Qt::UserRole).toString();
        assert(status != QStringLiteral("done") && status != QStringLiteral("cancelled"));
    }
    return 0;
}
