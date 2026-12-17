#ifndef DOCTOR_PAGE_H
#define DOCTOR_PAGE_H

#include <QString>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QResizeEvent;
class QTableWidget;
class QTimer;
class DoctorManager;
class PatientManager;

class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(
        DoctorManager *dMgr,
        PatientManager *pMgr = nullptr,
        QWidget *parent = nullptr
    );

signals:
    void dataChanged();

public slots:
    void refreshDoctors();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    DoctorManager *doctorManager;
    PatientManager *patientManager;

    // Header clock
    QLabel *dateTimeLabel;
    QTimer *clockTimer;

    // Summary card counters
    QLabel *totalDoctorsValue;
    QLabel *availableValue;
    QLabel *onDutyValue;
    QLabel *specializationsValue;

    // Filter panel
    QComboBox *specializationFilter;
    QComboBox *statusFilter;
    QLineEdit *searchInput;

    // Doctors table
    QTableWidget *doctorTable;

    // Quick action bar
    QPushButton *addButton;
    QPushButton *scheduleButton;
    QPushButton *removeButton;
    QLabel *selectionHintLabel;

    // Selection state
    int selectedDoctorId;
    bool isUpdatingSelection;

    void setupUI();
    void setupHeader(class QVBoxLayout *rootLayout);
    void setupSummaryCards(class QVBoxLayout *rootLayout);
    void setupFilterPanel(class QHBoxLayout *contentLayout);
    void setupTablePanel(class QHBoxLayout *contentLayout);
    void setupQuickActions(class QVBoxLayout *rootLayout);

    void updateDateTime();
    void updateSummaryCards();
    void populateSpecializationFilter();
    void displayDoctors();
    void resetFilters();

    void addDoctor();
    void viewDoctorDetails(int doctorId);
    void editDoctor(int doctorId);
    void manageSchedule();
    void removeSelectedDoctor();

    void onDoctorCheckboxToggled(int doctorId, bool checked, QCheckBox *senderCheckBox);
    void selectDoctorFromRow(int row, int column);
    void setSelectedDoctor(int doctorId);
    void updateActionButtons();
    void highlightRow(int row, bool selected);
    void adjustTableColumns();

    static QString formatDoctorId(int id);
};

#endif // DOCTOR_PAGE_H
