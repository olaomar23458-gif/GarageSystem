#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>

namespace Ui {
class Dashboard;
}

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(QWidget *parent = nullptr);
    ~Dashboard();

private slots:
    void updateMap();
    void onEntryClicked();
    void onExitClicked();
    void onSearchClicked();
    void onExportClicked();

private:
    Ui::Dashboard *ui;
};

#endif // DASHBOARD_H
