#ifndef EMERGENCY_H
#define EMERGENCY_H

#include <QWidget>
#include <QString>
#include <QVector>

#include "../../model/Patient.h"
#include "../../model/triage.h"

class QVBoxLayout;
class QLabel;
class QTableWidget;
class QLineEdit;
class QPushButton;
class QCheckBox;
class QButtonGroup;
class QResizeEvent;
class PatientManager;
class PriorityQueue;
class RoomManager;
class DoctorManager;
class PaymentManager;

class EmergencyQueue : public QWidget
{
    Q_OBJECT

public:
    explicit EmergencyQueue(
        PatientManager *mgr = nullptr,
        PriorityQueue *pq = nullptr,
        QWidget *parent = nullptr
    );
    ~EmergencyQueue() override;

    void setBackend(PatientManager *mgr, PriorityQueue *pq);
    void setRoomManager(RoomManager *rm);
    void setDoctorManager(DoctorManager *dm);
    void setPaymentManager(PaymentManager *pm);

signals:
    void dataChanged();
    void patientTreated(int patientId, const QString &patientName, const QString &priorityName,
                        const QString &roomNumber, const QString &doctorName);

public slots:
    void refreshQueue();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    PatientManager *patientManager;
    PriorityQueue *priorityQueue;
    RoomManager *roomManager;
    DoctorManager *doctorManager;
    PaymentManager *paymentManager;
    bool ownsBackend;

    // Main layout
    QVBoxLayout *mainLayout;

    // Header summary badge
    QLabel *totalHeaderLabel;

    // Priority summary card counters
    QLabel *resuscitationCount;
    QLabel *emergentCount;
    QLabel *urgentCount;
    QLabel *lessUrgentCount;
    QLabel *nonUrgentCount;

    // Left priority filter panel
    QLabel *totalFilterLabel;
    QButtonGroup *filterGroup;
    QPushButton *filterButtons[6]; // 0 = All, 1..5 = TriagePriority
    int selectedPriorityFilter;

    // Patient queue controls
    QTableWidget *patientTable;
    QLineEdit *searchInput;

    // Quick action buttons
    QPushButton *addButton;
    QPushButton *treatButton;
    QPushButton *updateStatusButton;
    QPushButton *removeButton;

    // Checkbox single-selection state
    int selectedPatientId;
    bool isUpdatingSelection;

    // UI setup
    void setupUI();
    void setupHeader();
    void setupPriorityCards();
    void setupFilterPanel(class QHBoxLayout *contentLayout);
    void setupPatientTablePanel(class QHBoxLayout *contentLayout);
    void setupQuickActions();

    // Data & Actions
    void loadSamplePatients();
    void addPatient();
    void treatSelectedPatient();
    void updateSelectedStatus();
    void removeSelectedPatient();
    void displayPatients();
    void updatePriorityCounts();
    void viewPatientDetails(int patientID);

    // Selection & layout helpers
    void onPatientCheckboxToggled(int patientId, bool checked, QCheckBox *senderCheckBox);
    void selectPatientFromRow(int row, int column);
    void setSelectedPatient(int patientId);
    void updateActionButtons();
    void highlightRow(int row, bool selected);
    void adjustTableColumns();
};

#endif
