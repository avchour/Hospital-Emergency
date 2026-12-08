#ifndef ROOM_PAGE_H
#define ROOM_PAGE_H

#include <QWidget>
#include <QString>

class RoomManager;
class PatientManager;
class QComboBox;
class QTableWidget;
class QLabel;
class QFrame;
class QPushButton;

class RoomPage : public QWidget
{
    Q_OBJECT

public:
    explicit RoomPage(
        RoomManager *rMgr,
        PatientManager *pMgr,
        QWidget *parent = nullptr);

signals:
    void dataChanged();

public slots:
    void refreshAll();
    void refreshPatients();

private:
    RoomManager *roomManager;
    PatientManager *patientManager;

    QComboBox *roomSelector;
    QComboBox *patientSelector;
    QTableWidget *roomTable;

    QLabel *totalValue;
    QLabel *availableValue;
    QLabel *occupiedValue;

    QWidget *buildHeader();
    QFrame *buildSummaryCard(
        const QString &title,
        QLabel *&valueLabel,
        const QString &background,
        const QString &numberColor);
    QFrame *buildPanel(const QString &title);
    QPushButton *makeActionButton(const QString &text, const QString &background);
    void buildInterface();

    void refreshRoomTable();
    void refreshRoomSelector();
    void updateSummaryCards();

    void addRoom();
    void assignPatient();
    void releaseRoom();
};

#endif
