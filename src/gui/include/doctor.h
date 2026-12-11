#ifndef DOCTOR_PAGE_H
#define DOCTOR_PAGE_H

#include <QWidget>
#include <QString>
#include <QList>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;
class QCheckBox;
class QTimer;
class QResizeEvent;
class QHBoxLayout;
class DoctorManager;
class Doctor;

class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(DoctorManager *manager, const QString &storageFilePath = QString(), QWidget *parent = nullptr);

signals:
    void dataChanged();

public slots:
    void refreshAll();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    DoctorManager *doctorManager;
    QString storagePath;

    // Header clock
    QLabel *clockLabel;
    QTimer *clockTimer;

    // KPI Summary labels
    QLabel *totalDoctorsVal;
    QLabel *availableVal;
    QLabel *onDutyVal;
    QLabel *specializationsVal;

    // Left filter card
    QComboBox *specFilterCombo;
    QComboBox *statusFilterCombo;
    QPushButton *filterSearchBtn;
    QPushButton *filterResetBtn;

    // Right doctors list card
    QLineEdit *searchInput;
    QTableWidget *doctorTable;
    QCheckBox *selectAllCheckbox;
    bool isUpdatingChecks;

    // Bottom quick actions
    QPushButton *addDoctorBtn;
    QPushButton *manageScheduleBtn;
    QPushButton *updateStatusBtn;
    QPushButton *removeSelectedBtn;

    // Setup helpers
    void setupUI();
    void setupHeader(class QVBoxLayout *mainLayout);
    void setupKpiCards(class QVBoxLayout *mainLayout);
    void setupFilterCard(QHBoxLayout *middleLayout);
    void setupDoctorsListCard(QHBoxLayout *middleLayout);
    void setupQuickActions(class QVBoxLayout *mainLayout);

    // Data & UI refresh
    void updateClock();
    void updateKpiCards();
    void refreshSpecializationFilter();
    void refreshTable();
    void resetFilters();
    void persistDoctors();

    // Selection helpers
    QList<int> getCheckedDoctorIds() const;
    void onSelectAllToggled(bool checked);
    void onRowCheckboxToggled();
    void positionSelectAllCheckbox();
    void adjustTableColumns();

    // Actions
    void addDoctor();
    void viewDoctorDetails(int docId);
    void editDoctor(int docId);
    void manageSchedule();
    void updateStatus();
    void removeSelectedDoctors();

    // Formatting helpers
    static QString formatDoctorId(int docId);
    static QString effectiveStatus(const Doctor *d);
};

#endif
