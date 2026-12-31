#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QWidget>

#include "../core/common.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(AnalysisResult res, QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    AnalysisResult result_;

    void UpdateGeneralStats();
    void IPTable(const Counts& ip);
    void ErrorsTypeTable(const Counts& types);
    void TimeDistributionTable(const Counts& time);
};

#endif // MAIN_WINDOW_H
