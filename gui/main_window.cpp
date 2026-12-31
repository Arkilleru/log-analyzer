#include "main_window.h"
#include "ui_main_window.h"

#include <QHeaderView>

#include <algorithm>
#include <utility>

namespace {
QString CountText(Count count) {
    return QString::number(static_cast<qulonglong>(count));
}
}

void MainWindow::TimeDistributionTable(const Counts& time) {
    ui->TimeDistributionTable->setRowCount(24);
    for (int i = 0; i < 24; ++i) {
        const auto hour = QStringLiteral("%1:00").arg(i, 2, 10, QLatin1Char('0'));
        const auto match = time.find(hour.toStdString());
        const Count count = match == time.end() ? 0 : match->second;
        ui->TimeDistributionTable->setItem(i, 0, new QTableWidgetItem(hour));
        ui->TimeDistributionTable->setItem(i, 1, new QTableWidgetItem(CountText(count)));
    }
}

void MainWindow::ErrorsTypeTable(const Counts& types) {
    ui->ErrorsTypeTable->setRowCount(static_cast<int>(types.size()));
    int row = 0;
    for (const auto& [type, count] : types) {
        ui->ErrorsTypeTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(type)));
        ui->ErrorsTypeTable->setItem(row, 1, new QTableWidgetItem(CountText(count)));
        ++row;
    }
    ui->ErrorsTypeTable->sortItems(0);
}

void MainWindow::IPTable(const Counts& addresses) {
    QVector<QPair<QString, Count>> data;
    for (const auto& [ip, count] : addresses) {
        data.append({QString::fromStdString(ip), count});
    }

    std::sort(data.begin(), data.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    ui->IPTable->setRowCount(static_cast<int>(std::min<qsizetype>(10, data.size())));
    for (int i = 0; i < ui->IPTable->rowCount(); ++i) {
        ui->IPTable->setItem(i, 0, new QTableWidgetItem(data[i].first));
        ui->IPTable->setItem(i, 1, new QTableWidgetItem(CountText(data[i].second)));
    }
}

void MainWindow::UpdateGeneralStats() {
    ui->total->setText(CountText(result_.total_processed));
    ui->failed_parses->setText(CountText(result_.failed_parses));
    ui->successful->setText(CountText(result_.successful_requests));
    ui->errors->setText(CountText(result_.error_requests));

    IPTable(result_.ip);
    ErrorsTypeTable(result_.error_counts);
    TimeDistributionTable(result_.time_distribution);
}

MainWindow::MainWindow(AnalysisResult res, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MainWindow)
    , result_(std::move(res))
{
    ui->setupUi(this);
    for (auto* table : {ui->IPTable, ui->ErrorsTypeTable, ui->TimeDistributionTable}) {
        table->verticalHeader()->hide();
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    }
    UpdateGeneralStats();
}

MainWindow::~MainWindow()
{
    delete ui;
}
