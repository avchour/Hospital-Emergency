#include "../include/treatment.h"
#include "../include/UiHelpers.h"
#include "../../include/PatientManager.h"
#include "../../include/PriorityQueue.h"
#include "../../include/RoomManager.h"
#include "../../include/DoctorManager.h"
#include "../../include/PaymentManager.h"
#include "../../model/triage.h"
#include "../../model/room.h"
#include "../../model/Doctor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QDialog>
#include <QSpinBox>
#include <QLineEdit>
#include <QComboBox>
#include <QMessageBox>
#include <QDate>
#include <QDateTime>
#include <QColor>
#include <fstream>
#include <iomanip>
#include <QFile>
#include <QTimer>

TreatmentPage::TreatmentPage(
    PatientManager *mgr,
    PriorityQueue *emergencyQueue,
    RoomManager *rooms,
    DoctorManager *doctors,
    QWidget *parent)
    : QWidget(parent),
      patientManager(mgr),
      emergencyQueue(emergencyQueue),
      roomManager(rooms),
      doctorManager(doctors),
      paymentManager(nullptr),
      waitingCountLabel(nullptr),
      queueTable(nullptr),
      onOperationTable(nullptr),
      historyTable(nullptr),
      callNextButton(nullptr),
      nextOperationId(1)
{
    setupUI();
    refreshQueue();
}

void TreatmentPage::setupUI()
{
    setObjectName("treatmentPage");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Title
    QLabel *title = new QLabel("Clinical Treatment Management");

    // Main page title
    title->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #172554;"
        "background: transparent;");

    // Section 1: Emergency Waiting List
    QHBoxLayout *queueHeader = new QHBoxLayout();
    QLabel *qTitle = new QLabel("Waiting List for Surgery Room");

    // Waiting list title
    qTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;"
        "background: transparent;");

    waitingCountLabel = new QLabel("Emergency Waiting: 0");
    waitingCountLabel->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 14px; font-weight: bold; color: #2563EB;");

    callNextButton = new QPushButton("Call Next Patient");
    callNextButton->setMinimumHeight(38);
    callNextButton->setCursor(Qt::PointingHandCursor);
    callNextButton->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", QString(), 6, "8px 16px"));

    connect(callNextButton, &QPushButton::clicked, this, &TreatmentPage::callNextPatient);

    queueHeader->addWidget(qTitle);
    queueHeader->addWidget(waitingCountLabel);
    queueHeader->addStretch();
    queueHeader->addWidget(callNextButton);
    mainLayout->addLayout(queueHeader);

    // Queue Table
    queueTable = new QTableWidget();
    queueTable->setColumnCount(7);

    queueTable->setHorizontalHeaderLabels({"Queue Order",
                                           "Queue Type",
                                           "Patient ID",
                                           "Full Name",
                                           "Age",
                                           "Priority",
                                           "Status"});

    queueTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    UiHelpers::configureSmoothTable(queueTable, true);
    queueTable->setMaximumHeight(220);
    queueTable->setStyleSheet(UiHelpers::tableStyle(8, true));
    mainLayout->addWidget(queueTable);

    // Section 2: ON OPERATION
    QLabel *onOpTitle = new QLabel("ON OPERATION");

    onOpTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;"
        "background: transparent;");

    mainLayout->addWidget(onOpTitle);

    onOperationTable = new QTableWidget();
    onOperationTable->setColumnCount(6);

    onOperationTable->setHorizontalHeaderLabels({"Time",
                                                 "Patient ID",
                                                 "Patient Name",
                                                 "Department / Type",
                                                 "Clinical Outcome",
                                                 "Action"});

    onOperationTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    onOperationTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    onOperationTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    onOperationTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    onOperationTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    onOperationTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);

    onOperationTable->setColumnWidth(5, 250);
    UiHelpers::configureSmoothTable(onOperationTable, true);
    onOperationTable->setMinimumHeight(140);
    onOperationTable->setMaximumHeight(220);
    onOperationTable->setStyleSheet(UiHelpers::tableStyle(8, true));

    mainLayout->addWidget(onOperationTable);

    // Section 3: TREATMENT HISTORY
    QLabel *historyTitle = new QLabel("TREATMENT HISTORY");

    historyTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;"
        "background: transparent;");

    mainLayout->addWidget(historyTitle);

    historyTable = new QTableWidget();
    historyTable->setColumnCount(7);

    historyTable->setHorizontalHeaderLabels({"Time",
                                             "Patient ID",
                                             "Patient Name",
                                             "Department / Type",
                                             "Time Spent",
                                             "Clinical Outcome",
                                             "Status"});

    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    historyTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    historyTable->setColumnWidth(6, 110);

    UiHelpers::configureSmoothTable(historyTable, true);
    historyTable->setStyleSheet(UiHelpers::tableStyle(8, true));

    mainLayout->addWidget(historyTable);
}

void TreatmentPage::setPaymentManager(PaymentManager *pm)
{
    paymentManager = pm;
}

void TreatmentPage::refreshQueue()
{
    if (!queueTable)
        return;

    queueTable->setRowCount(0);

    int position = 1;

    const int emergencyWaiting = emergencyQueue
                                     ? emergencyQueue->getQueueCount()
                                     : 0;

    // Populate the waiting list strictly from the emergency priority queue.
    if (emergencyQueue && patientManager)
    {
        for (int i = 0; i < emergencyQueue->getQueueCount(); ++i)
        {
            TriageRecord *record = emergencyQueue->getQueueRecordAt(i);

            if (!record)
                continue;

            Patient *patient = patientManager->findPatientInfo(record->patientID);

            const int row = queueTable->rowCount();
            queueTable->insertRow(row);

            queueTable->setItem(row, 0, new QTableWidgetItem("#" + QString::number(position++)));
            queueTable->setItem(row, 1, new QTableWidgetItem("Emergency"));
            queueTable->setItem(row, 2, new QTableWidgetItem(QString::number(record->patientID)));
            queueTable->setItem(row, 3, new QTableWidgetItem(patient ? QString::fromStdString(patient->name) : "Unknown"));
            queueTable->setItem(row, 4, new QTableWidgetItem(patient ? QString::number(patient->age) : "-"));
            queueTable->setItem(row, 5, new QTableWidgetItem(UiHelpers::triagePriorityName(record->priority)));
            queueTable->setItem(row, 6, new QTableWidgetItem("Waiting for emergency treatment"));

            QTableWidgetItem *priorityItem = queueTable->item(row, 5);

            if (priorityItem)
                priorityItem->setForeground(QColor(UiHelpers::triagePriorityColor(record->priority)));
        }
    }

    if (waitingCountLabel)
    {
        waitingCountLabel->setText(
            QString("Emergency Waiting: %1").arg(emergencyWaiting));
    }
}

void TreatmentPage::refreshHistoryTable()
{
    historyTable->setRowCount(0);

    for (int i = treatmentHistory.size() - 1; i >= 0; i--)
    {
        const auto &log = treatmentHistory[i];

        int row = historyTable->rowCount();
        historyTable->insertRow(row);

        historyTable->setItem(row, 0, new QTableWidgetItem(log.timestamp));
        historyTable->setItem(row, 1, new QTableWidgetItem(QString::number(log.patientId)));
        historyTable->setItem(row, 2, new QTableWidgetItem(log.patientName));
        historyTable->setItem(row, 3, new QTableWidgetItem(log.serviceType));
        historyTable->setItem(row, 4, new QTableWidgetItem(log.timeSpent));
        historyTable->setItem(row, 5, new QTableWidgetItem(log.outcome));

        QPushButton *doneBtn = new QPushButton("Done");

        doneBtn->setEnabled(false);
        doneBtn->setMinimumSize(80, 28);

        doneBtn->setStyleSheet(
            "QPushButton {"
            "  background-color: #8ed1e6;"
            "  color: #FFFFFF;"
            "  font-weight: bold;"
            "  border: none;"
            "  border-radius: 6px;"
            "  padding: 4px 12px;"
            "}");

        QWidget *statusWidget = new QWidget();

        QHBoxLayout *statusLayout = new QHBoxLayout(statusWidget);
        statusLayout->setContentsMargins(0, 0, 0, 0);
        statusLayout->setAlignment(Qt::AlignCenter);
        statusLayout->addWidget(doneBtn);

        historyTable->setCellWidget(row, 6, statusWidget);
        historyTable->setRowHeight(row, 40);
    }
}

void TreatmentPage::addTreatmentLog(
    int patientId,
    const QString &name,
    const QString &type,
    const QString &outcome,
    const QString &timeSpent)
{
    TreatmentLog log;

    log.timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    log.patientId = patientId;
    log.patientName = name;
    log.serviceType = type;
    log.timeSpent = timeSpent;
    log.outcome = outcome;

    treatmentHistory.append(log);

    refreshHistoryTable();

    emit historyChanged();
}

void TreatmentPage::addEmergencyOperation(
    int patientId,
    const QString &patientName,
    const QString &priorityName,
    const QString &roomNumber,
    const QString &doctorName)
{
    if (patientId <= 0)
        return;

    // Prevent duplicate active rows if the admission signal
    // is delivered more than once.
    for (const ActiveOperation &operation : activeOperations)
    {
        if (operation.patientId == patientId)
            return;
    }

    addOperationRow(
        patientId,
        patientName,
        QString("Emergency (%1)").arg(priorityName),
        QString("Room: %1 | Doctor: %2").arg(roomNumber, doctorName));
}

QString TreatmentPage::formatElapsedTime(int totalSeconds) const
{
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    const int seconds = totalSeconds % 60;

    if (hours > 0)
    {
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }

    return QString("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

void TreatmentPage::addOperationRow(
    int patientId,
    const QString &patientName,
    const QString &serviceType,
    const QString &outcome,
    const QString &savedStart,
    int elapsed,
    bool running)
{
    if (!onOperationTable)
        return;

    const int opId = nextOperationId++;

    const QString startTime = savedStart.isEmpty()
                                  ? QDateTime::currentDateTime().toString("hh:mm:ss")
                                  : savedStart;

    QTimer *rowTimer = new QTimer(this);

    rowTimer->setInterval(1000);

    QWidget *actionWidget = new QWidget();

    QHBoxLayout *actionLayout = new QHBoxLayout(actionWidget);

    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(8);
    actionLayout->setAlignment(Qt::AlignCenter);

    QPushButton *opBtn = new QPushButton("Operation");

    opBtn->setMinimumHeight(28);
    opBtn->setCursor(Qt::PointingHandCursor);
    opBtn->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", QString(), 5, "4px 10px"));

    QPushButton *confirmBtn = new QPushButton("Confirm");

    confirmBtn->setMinimumHeight(28);
    confirmBtn->setCursor(Qt::PointingHandCursor);
    confirmBtn->setStyleSheet(UiHelpers::buttonStyle("#15803D", "#166534", QString(), 5, "4px 10px"));

    actionLayout->addWidget(opBtn);
    actionLayout->addWidget(confirmBtn);

    ActiveOperation op;

    op.opId = opId;
    op.startTime = startTime;
    op.patientId = patientId;
    op.patientName = patientName;
    op.serviceType = serviceType;
    op.outcome = outcome;
    op.timer = rowTimer;
    op.elapsedSeconds = elapsed;
    op.operationBtn = opBtn;

    activeOperations.append(op);

    const int row = onOperationTable->rowCount();

    onOperationTable->insertRow(row);

    QTableWidgetItem *timeItem = new QTableWidgetItem(startTime);
    timeItem->setData(Qt::UserRole, opId);

    onOperationTable->setItem(row, 0, timeItem);
    onOperationTable->setItem(row, 1, new QTableWidgetItem(QString::number(patientId)));
    onOperationTable->setItem(row, 2, new QTableWidgetItem(patientName));
    onOperationTable->setItem(row, 3, new QTableWidgetItem(serviceType));
    onOperationTable->setItem(row, 4, new QTableWidgetItem(outcome));
    onOperationTable->setCellWidget(row, 5, actionWidget);
    onOperationTable->setRowHeight(row, 42);

    connect(rowTimer, &QTimer::timeout, this, [this, opId]()
            {
        for (int i = 0; i < activeOperations.size(); ++i)
        {
            if (activeOperations[i].opId == opId)
            {
                ++activeOperations[i].elapsedSeconds;

                if (activeOperations[i].operationBtn)
                {
                    activeOperations[i].operationBtn->setText(
                        QString("Operation (%1)").arg(formatElapsedTime(activeOperations[i].elapsedSeconds)));
                }

                break;
            }
        } });

    connect(opBtn, &QPushButton::clicked, this, [this, opId]()
            { startOperationTimer(opId); });

    connect(confirmBtn, &QPushButton::clicked, this, [this, opId]()
            { confirmOperation(opId); });

    // Restore saved elapsed time
    if (elapsed > 0 || running)
    {
        opBtn->setText(
            QString("Operation (%1)").arg(formatElapsedTime(elapsed)));
    }

    // Resume saved active timer
    if (running)
    {
        rowTimer->start(1000);
    }
}

void TreatmentPage::startOperationTimer(int opId)
{
    for (int i = 0; i < activeOperations.size(); ++i)
    {
        ActiveOperation &op = activeOperations[i];

        if (op.opId != opId)
            continue;

        if (op.timer && !op.timer->isActive())
        {
            if (op.operationBtn)
            {
                op.operationBtn->setText(
                    QString("Operation (%1)").arg(formatElapsedTime(op.elapsedSeconds)));
            }

            op.timer->start(1000);

            emit dataChanged();
        }

        break;
    }
}

void TreatmentPage::confirmOperation(int opId)
{
    int foundIdx = -1;

    for (int i = 0; i < activeOperations.size(); ++i)
    {
        if (activeOperations[i].opId == opId)
        {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx < 0)
        return;

    ActiveOperation op = activeOperations[foundIdx];

    activeOperations.removeAt(foundIdx);

    if (op.timer)
    {
        op.timer->stop();
        op.timer->deleteLater();
    }

    if (onOperationTable)
    {
        for (int r = 0; r < onOperationTable->rowCount(); ++r)
        {
            QTableWidgetItem *item = onOperationTable->item(r, 0);

            if (item && item->data(Qt::UserRole).toInt() == opId)
            {
                onOperationTable->removeRow(r);
                break;
            }
        }
    }

    // Record payment only after treatment is confirmed, using the assigned doctor.
    if (paymentManager && op.serviceType.startsWith("Emergency", Qt::CaseInsensitive))
    {
        Doctor *assignedDoctor = doctorManager
                                     ? doctorManager->findByPatientId(op.patientId)
                                     : nullptr;

        const int doctorId = assignedDoctor ? assignedDoctor->Doc_id : 0;
        const int nextPayId = paymentManager->getNextPaymentId();

        Payment completedPayment(
            nextPayId,
            op.patientId,
            doctorId,
            1000.0,
            "Cash",
            op.serviceType.toStdString(),
            QDate::currentDate().toString("yyyy-MM-dd").toStdString(),
            true,
            op.patientName.toStdString());

        paymentManager->addPayment(completedPayment);
    }

    // Treatment is complete: free the patient's room and doctor assignment.
    if (roomManager)
        roomManager->releasePatient(op.patientId);

    if (doctorManager)
        doctorManager->releasePatient(op.patientId);

    const QString timeSpent = formatElapsedTime(op.elapsedSeconds);

    addTreatmentLog(
        op.patientId,
        op.patientName,
        op.serviceType,
        QString("Completed: %1").arg(op.outcome),
        timeSpent);

    emit dataChanged();
}

void TreatmentPage::callNextPatient()
{
    // Emergency cases are called first, following PriorityQueue triage order.
    if (emergencyQueue && emergencyQueue->getQueueCount() > 0)
    {
        if (!patientManager || !roomManager)
        {
            QMessageBox::warning(this, "Treatment Unavailable",
                                 "Patient or room management is not connected.");

            return;
        }

        TriageRecord *nextRecord = emergencyQueue->getQueueRecordAt(0);

        if (!nextRecord)
        {
            QMessageBox::warning(this, "Queue Error",
                                 "The next emergency record could not be read.");

            return;
        }

        const int patientId = nextRecord->patientID;

        Patient *patient = patientManager->findPatientInfo(patientId);

        if (!patient)
        {
            QMessageBox::warning(this, "Patient Not Found",
                                 "The next emergency patient has no registered patient record. "
                                 "The queue was not changed.");

            return;
        }

        // Reuse an existing room assignment, otherwise reserve the first available room.
        Room *assignedRoom = nullptr;
        bool roomAssignedNow = false;

        for (int i = 0; i < roomManager->getRoomCount(); ++i)
        {
            Room *room = roomManager->getRoomAt(i);

            if (room && room->status == OCCUPIED && room->patientID == patientId)
            {
                assignedRoom = room;
                break;
            }
        }

        if (!assignedRoom)
        {
            for (int i = 0; i < roomManager->getRoomCount(); ++i)
            {
                Room *room = roomManager->getRoomAt(i);

                if (room && room->status == AVAILABLE &&
                    roomManager->assignRoom(room->roomID, patientId, *patientManager))
                {
                    assignedRoom = room;
                    roomAssignedNow = true;
                    break;
                }
            }
        }

        if (!assignedRoom)
        {
            QMessageBox::warning(this, "No Available Room",
                                 "No available emergency room was found. "
                                 "The patient remains in the emergency queue.");

            return;
        }

        Doctor *assignedDoctor = doctorManager
                                     ? doctorManager->findByPatientId(patientId)
                                     : nullptr;

        bool doctorAssignedNow = false;

        if (!assignedDoctor && doctorManager)
        {
            Doctor *candidate = doctorManager->getAvailableBySpeciality("Emergency Medicine");

            if (!candidate)
                candidate = doctorManager->getFirstAvailable();

            if (candidate && doctorManager->assignPatient(candidate->Doc_id, patientId))
            {
                assignedDoctor = candidate;
                doctorAssignedNow = true;
            }
        }

        TriageRecord *completedRecord = emergencyQueue->removePatient(patientId);

        if (!completedRecord)
        {
            if (roomAssignedNow)
                roomManager->releasePatient(patientId);

            if (doctorAssignedNow && assignedDoctor)
                doctorManager->releaseDoctor(assignedDoctor->Doc_id);

            QMessageBox::warning(this, "Treatment Failed",
                                 "The emergency queue could not be updated. "
                                 "The patient remains waiting.");

            return;
        }

        const QString patientName = QString::fromStdString(patient->name);

        const QString priorityName =
            UiHelpers::triagePriorityName(completedRecord->priority);

        const QString roomNumber =
            QString::fromStdString(assignedRoom->roomNumber);

        const QString doctorName = assignedDoctor
                                       ? QString::fromStdString(assignedDoctor->Doc_name)
                                       : QString("Pending assignment");

        delete completedRecord;

        addOperationRow(
            patientId,
            patientName,
            QString("Emergency (%1)").arg(priorityName),
            QString("Admitted to %1 | Doctor: %2").arg(roomNumber, doctorName));

        refreshQueue();

        emit dataChanged();

        return;
    }

    QMessageBox::information(this, "Emergency Queue Empty",
                             "There are no emergency patients waiting for treatment.");
}

// =====================================================
// FILE HANDLING
// =====================================================

bool TreatmentPage::saveTreatmentData() const
{
    // Save treatment history
    std::ofstream historyFile("treatment_history.txt");

    if (!historyFile.is_open())
        return false;

    for (const TreatmentLog &log : treatmentHistory)
    {
        historyFile << log.patientId << " "
                    << std::quoted(log.timestamp.toStdString()) << " "
                    << std::quoted(log.patientName.toStdString()) << " "
                    << std::quoted(log.serviceType.toStdString()) << " "
                    << std::quoted(log.timeSpent.toStdString()) << " "
                    << std::quoted(log.outcome.toStdString()) << "\n";
    }

    historyFile.close();

    if (historyFile.fail())
        return false;

    // Save active operations
    std::ofstream activeFile("active_operations.txt");

    if (!activeFile.is_open())
        return false;

    for (const ActiveOperation &op : activeOperations)
    {
        activeFile << op.patientId << " "
                   << std::quoted(op.startTime.toStdString()) << " "
                   << std::quoted(op.patientName.toStdString()) << " "
                   << std::quoted(op.serviceType.toStdString()) << " "
                   << std::quoted(op.outcome.toStdString()) << " "
                   << op.elapsedSeconds << " "
                   << (op.timer && op.timer->isActive()) << "\n";
    }

    activeFile.close();

    return !activeFile.fail();
}

bool TreatmentPage::loadTreatmentData()
{
    // Load treatment history
    if (QFile::exists("treatment_history.txt"))
    {
        std::ifstream historyFile("treatment_history.txt");

        if (!historyFile.is_open())
            return false;

        int patientId;

        std::string timestamp, patientName;
        std::string serviceType, timeSpent, outcome;

        while (historyFile >> std::ws && !historyFile.eof())
        {
            if (!(historyFile >> patientId >> std::quoted(timestamp) >> std::quoted(patientName) >> std::quoted(serviceType) >> std::quoted(timeSpent) >> std::quoted(outcome)))
            {
                return false;
            }

            TreatmentLog log;

            log.patientId = patientId;
            log.timestamp = QString::fromStdString(timestamp);
            log.patientName = QString::fromStdString(patientName);
            log.serviceType = QString::fromStdString(serviceType);
            log.timeSpent = QString::fromStdString(timeSpent);
            log.outcome = QString::fromStdString(outcome);

            treatmentHistory.append(log);
        }

        if (!historyFile.eof() || historyFile.bad())
            return false;

        historyFile.close();
    }

    // Load active operations
    if (QFile::exists("active_operations.txt"))
    {
        std::ifstream activeFile("active_operations.txt");

        if (!activeFile.is_open())
            return false;

        int patientId;
        int elapsed;
        bool running;

        std::string startTime, patientName;
        std::string serviceType, outcome;

        while (activeFile >> std::ws && !activeFile.eof())
        {
            if (!(activeFile >> patientId >> std::quoted(startTime) >> std::quoted(patientName) >> std::quoted(serviceType) >> std::quoted(outcome) >> elapsed >> running))
            {
                return false;
            }

            if (elapsed < 0)
                return false;

            addOperationRow(
                patientId,
                QString::fromStdString(patientName),
                QString::fromStdString(serviceType),
                QString::fromStdString(outcome),
                QString::fromStdString(startTime),
                elapsed,
                running);
        }

        if (!activeFile.eof() || activeFile.bad())
            return false;

        activeFile.close();
    }

    refreshHistoryTable();
    refreshQueue();

    return true;
}