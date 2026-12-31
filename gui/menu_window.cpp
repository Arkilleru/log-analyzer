#include "menu_window.h"
#include "main_window.h"
#include "ui_menu_window.h"
#include "../core/analyzer.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QtConcurrentRun>

#include <utility>

MenuWindow::MenuWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MenuWindow)
{
    ui->setupUi(this);
    ui->Source->addItem(tr("Не указан"), static_cast<int>(LogSource::Unspecified));
    ui->Source->addItem("Apache", static_cast<int>(LogSource::Apache));
    ui->Source->addItem("Nginx", static_cast<int>(LogSource::Nginx));
    connect(&analysis_, &QFutureWatcher<AnalysisResult>::finished,
            this, &MenuWindow::ShowAnalysisResult);
}

MenuWindow::~MenuWindow()
{
    delete ui;
}

void MenuWindow::on_Review_clicked()
{
    const QString file_path = QFileDialog::getOpenFileName(
        this, tr("Выберите файл лога"), QString(),
        tr("Log files (*.log *.txt);;All files (*)"));
    if (!file_path.isEmpty()) {
        ui->FilePath->setText(file_path);
    }
}

void MenuWindow::on_Start_clicked()
{
    const auto path = ui->FilePath->text().toStdString();
    if (path.empty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Укажите путь к файлу."));
        return;
    }

    AnalysisOptions options;
    options.source = static_cast<LogSource>(ui->Source->currentData().toInt());
    ui->centralwidget->setEnabled(false);
    ui->Start->setText(tr("Анализ…"));
    analysis_.setFuture(QtConcurrent::run([path, options] {
        return Analyzer{}.analyze(path, options);
    }));
}

void MenuWindow::ShowAnalysisResult()
{
    ui->centralwidget->setEnabled(true);
    ui->Start->setText(tr("Старт"));

    auto result = analysis_.result();
    QString error;
    switch (result.status) {
        case AnalysisStatus::FileNotFound:
            error = tr("Файл не найден.");
            break;
        case AnalysisStatus::OpenError:
            error = tr("Не удалось открыть файл лога.");
            break;
        case AnalysisStatus::ReadError:
            error = tr("Не удалось прочитать файл лога.");
            break;
        case AnalysisStatus::EmptyFile:
            error = tr("Файл пуст.");
            break;
        case AnalysisStatus::InvalidLogs:
            error = tr("В файле нет корректных записей access log. Повреждённых строк: %1.")
                        .arg(static_cast<qulonglong>(result.failed_parses));
            break;
        case AnalysisStatus::Ok:
            break;
    }
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), error);
        return;
    }

    QString title = tr("Результат анализа");
    if (result.source != LogSource::Unspecified) {
        title += QStringLiteral(" — ") + QString::fromLatin1(LogSourceToString(result.source));
    }
    auto* main = new MainWindow(std::move(result));
    main->setWindowTitle(title);
    main->setAttribute(Qt::WA_DeleteOnClose);
    main->show();
}
