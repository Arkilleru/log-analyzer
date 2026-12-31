#ifndef MENU_WINDOW_H
#define MENU_WINDOW_H

#include <QFutureWatcher>
#include <QMainWindow>

#include "../core/common.h"

namespace Ui {
class MenuWindow;
}

class MenuWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MenuWindow(QWidget *parent = nullptr);
    ~MenuWindow();

private slots:
    void on_Review_clicked();
    void on_Start_clicked();
    void ShowAnalysisResult();

private:
    Ui::MenuWindow *ui;
    QFutureWatcher<AnalysisResult> analysis_;
};

#endif // MENU_WINDOW_H
