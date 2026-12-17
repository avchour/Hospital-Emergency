#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>
#include <QVector>

class QLabel;
class QTableWidget;
class QPushButton;
class PatientManager;
class PriorityQueue;
class RoomManager;
class DoctorManager;
class PaymentManager;
class TreatmentPage;
class PriorityDonutChart;

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(
        PatientManager *mgr = nullptr,
        PriorityQueue *pq = nullptr,
        RoomManager *roomMgr = nullptr,
        DoctorManager *doctorMgr = nullptr,
        PaymentManager *paymentMgr = nullptr,
        QWidget *parent = nullptr
    );

public slots:
    void refreshStats();
    void setTreatmentPage(TreatmentPage *page);
    void setPaymentManager(PaymentManager *mgr);

private:
    PatientManager *patientManager;
    PriorityQueue *priorityQueue;
    RoomManager *roomManager;
    DoctorManager *doctorManager;
    PaymentManager *paymentManager;
    TreatmentPage *treatmentPage;

    QLabel *totalPatientsVal;
    QLabel *availableDoctorsVal;
    QLabel *availableRoomsVal;
    QLabel *completedEmergencyVal;
    QLabel *availableRoomsDesc;
    QLabel *completedEmergencyDesc;

    PriorityDonutChart *donutChart;
    QLabel *priorityCountLabels[5];
    QTableWidget *queueTable;
    QTableWidget *treatmentHistoryTable;

    // Emergency Revenue Card widgets
    QLabel *revenuePriceVal;
    QLabel *revenueTotalVal;
    QLabel *revenueCaseCountVal;
    QTableWidget *revenueTable;
    QPushButton *viewRevenueReportBtn;

    void setupUI();
    void updateData();
};

#endif
