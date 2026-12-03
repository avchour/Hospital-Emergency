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

signals:
    void dataChanged();

public slots:
    void refreshQueue();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    PatientManager *patientManager;
    PriorityQueue *priorityQueue;
    RoomManager *roomManager;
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
    void updateActionButtons();
    void highlightRow(int row, bool selected);
    void adjustTableColumns();

    // Priority helpers
    QString getPriorityName(TriagePriority priority) const;
    QString getPriorityColor(TriagePriority priority) const;
    QString getPriorityBadgeBg(TriagePriority priority) const;
};

#endif
