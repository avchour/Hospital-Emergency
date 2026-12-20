#ifndef TREATMENT_PAGE_H
#define TREATMENT_PAGE_H

#include <QWidget>
#include <QString>
#include <QVector>

class QTableWidget;
class QPushButton;
class QLabel;
class QLineEdit;
class QTimer;
class PatientManager;
class PriorityQueue;
class RoomManager;
class DoctorManager;
class PaymentManager;

struct TreatmentLog
{
    QString timestamp;
    int patientId;
    QString patientName;
    QString serviceType;
    QString timeSpent;
    QString outcome;
};

struct ActiveOperation
{
    int opId;
    QString startTime;
    int patientId;
    QString patientName;
    QString serviceType;
    QString outcome;
    QTimer *timer;
    int elapsedSeconds;
    QPushButton *operationBtn;
};

class TreatmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit TreatmentPage(
        PatientManager *mgr,
        PriorityQueue *emergencyQueue,
        RoomManager *rooms,
        DoctorManager *doctors,
        QWidget *parent = nullptr);

    void addTreatmentLog(int patientId, const QString &name, const QString &type, const QString &outcome, const QString &timeSpent = "-");
    void addEmergencyOperation(int patientId, const QString &patientName, const QString &priorityName,
                               const QString &roomNumber, const QString &doctorName);
    void setPaymentManager(PaymentManager *pm);
    const QVector<TreatmentLog> &getTreatmentHistory() const { return treatmentHistory; }

signals:
    void dataChanged();
    void historyChanged();

public slots:
    void refreshQueue();

public:
    PatientManager *patientManager;
    PriorityQueue *emergencyQueue;
    RoomManager *roomManager;
    DoctorManager *doctorManager;
    PaymentManager *paymentManager;

    QLabel *waitingCountLabel;
    QTableWidget *queueTable;
    QTableWidget *onOperationTable;
    QTableWidget *historyTable;
    QPushButton *callNextButton;

    int nextOperationId;
    QVector<ActiveOperation> activeOperations;
    QVector<TreatmentLog> treatmentHistory;

    void setupUI();
    void callNextPatient();
    void addOperationRow(int patientId, const QString &patientName,
                         const QString &serviceType, const QString &outcome,
                         const QString &savedStart = QString(),
                         int elapsed = 0, bool running = false);
    void startOperationTimer(int opId);
    void confirmOperation(int opId);
    QString formatElapsedTime(int totalSeconds) const;
    void refreshHistoryTable();

    bool saveTreatmentData() const;
    bool loadTreatmentData();
};

#endif
