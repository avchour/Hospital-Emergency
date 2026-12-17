#ifndef mainwindow_H
#define mainwindow_H

#include <QMainWindow>
#include <QList>
#include "../../include/PatientManager.h"
#include "../../include/PriorityQueue.h"
#include "../../include/RoomManager.h"
#include "../../include/DoctorManager.h"
#include "../../include/PaymentManager.h"
class QStackedWidget;
class QPushButton;
class Dashboard;
class PatientPage;
class EmergencyQueue;
class DoctorPage;
class RoomPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    // Shared backend instances
    PatientManager patientManager;
    PriorityQueue priorityQueue;
    RoomManager roomManager;
    DoctorManager doctorManager;
    PaymentManager paymentManager;

        // GUI Pages
        Dashboard *dashboardPage;
    PatientPage *patientPage;
    EmergencyQueue *emergencyQueuePage;
    DoctorPage *doctorPage;
    RoomPage *roomPage;

    // Navigation
    QStackedWidget *pages;
    QList<QPushButton *> navButtons;

    void setupUI();
    void initSampleData();
    void changePage(int index);
    void setActiveButton(int activeIndex);
};

#endif
