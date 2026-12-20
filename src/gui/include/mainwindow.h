#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QCloseEvent>

#include "../../include/DoctorManager.h"
#include "../../include/PatientManager.h"
#include "../../include/PaymentManager.h"
#include "../../include/PriorityQueue.h"
#include "../../include/RoomManager.h"

class QStackedWidget;
class QPushButton;
class Dashboard;
class PatientPage;
class EmergencyQueue;
class DoctorPage;
class RoomPage;
class TreatmentPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    // Shared backend instances
    DoctorManager doctorManager;
    PatientManager patientManager;
    PaymentManager paymentManager;
    PriorityQueue priorityQueue;
    RoomManager roomManager;

    // GUI Pages
    Dashboard *dashboardPage;
    PatientPage *patientPage;
    EmergencyQueue *emergencyQueuePage;
    DoctorPage *doctorPage;
    RoomPage *roomPage;
    TreatmentPage *treatmentPage;

    // Navigation
    QStackedWidget *pages;
    QList<QPushButton *> navButtons;

    void setupUI();
    void initSampleData();
    void refreshAllPages(QWidget *source = nullptr);
    void changePage(int index);
    void setActiveButton(int activeIndex);
};

#endif