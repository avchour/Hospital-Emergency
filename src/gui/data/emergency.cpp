#include "../include/emergency.h"
#include "../include/UiHelpers.h"
#include "../../include/DoctorManager.h"
#include "../../include/PatientManager.h"
#include "../../include/PriorityQueue.h"
#include "../../include/RoomManager.h"
#include "../../include/PaymentManager.h"
#include "../../model/Doctor.h"
#include "../../model/room.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCompleter>
#include <QDate>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPoint>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>
#include <array>

EmergencyQueue::EmergencyQueue(PatientManager *mgr, PriorityQueue *pq, QWidget *parent)
    : QWidget(parent),
      patientManager(mgr),
      priorityQueue(pq),
      roomManager(nullptr),
      doctorManager(nullptr),
      paymentManager(nullptr),
      ownsBackend(false),
      mainLayout(nullptr),
      totalHeaderLabel(nullptr),
      resuscitationCount(nullptr),
      emergentCount(nullptr),
      urgentCount(nullptr),
      lessUrgentCount(nullptr),
      nonUrgentCount(nullptr),
      totalFilterLabel(nullptr),
      filterGroup(nullptr),
      selectedPriorityFilter(0),
      patientTable(nullptr),
      searchInput(nullptr),
      addButton(nullptr),
      treatButton(nullptr),
      updateStatusButton(nullptr),
      removeButton(nullptr),
      selectedPatientId(-1),
      isUpdatingSelection(false)
{
    for (int i = 0; i < 6; ++i)
        filterButtons[i] = nullptr;

    if (!patientManager || !priorityQueue)
    {
        patientManager = new PatientManager();
        priorityQueue = new PriorityQueue();
        ownsBackend = true;
        loadSamplePatients();
    }

    setupUI();
    refreshQueue();
}

EmergencyQueue::~EmergencyQueue()
{
    if (ownsBackend)
    {
        delete priorityQueue;
        delete patientManager;
    }
}

void EmergencyQueue::setBackend(PatientManager *mgr, PriorityQueue *pq)
{
    if (ownsBackend)
    {
        delete priorityQueue;
        delete patientManager;
        ownsBackend = false;
    }
    patientManager = mgr;
    priorityQueue = pq;
    selectedPatientId = -1;
    refreshQueue();
}

void EmergencyQueue::setRoomManager(RoomManager *rm)
{
    roomManager = rm;
    refreshQueue();
}

void EmergencyQueue::setDoctorManager(DoctorManager *dm)
{
    doctorManager = dm;
    refreshQueue();
}

void EmergencyQueue::setPaymentManager(PaymentManager *pm)
{
    paymentManager = pm;
}

void EmergencyQueue::refreshQueue()
{
    updatePriorityCounts();
    displayPatients();
}

void EmergencyQueue::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    adjustTableColumns();
}

void EmergencyQueue::setupUI()
{
    setStyleSheet("background-color: #F7F8FA;");

    mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    // 1. Dark Navy-Blue Page Header
    setupHeader();

    // 2. Five Triage Priority Summary Cards
    setupPriorityCards();

    // 3. Middle Section: Left Priority Filter Panel + Right Emergency Patient Queue
    QHBoxLayout *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(16);

    setupFilterPanel(contentLayout);
    setupPatientTablePanel(contentLayout);

    mainLayout->addLayout(contentLayout, 1);

    // 4. Bottom Quick Actions Bar
    setupQuickActions();

    adjustTableColumns();
}

void EmergencyQueue::setupHeader()
{
    QFrame *headerCard = new QFrame();
    headerCard->setStyleSheet(
        "QFrame {"
        "background-color: #151D2B;"
        "border-radius: 12px;"
        "border: 1px solid #243247;"
        "}");

    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(24, 18, 24, 18);
    headerLayout->setSpacing(16);

    QLabel *iconBadge = new QLabel("♥");
    iconBadge->setFixedSize(46, 46);
    iconBadge->setAlignment(Qt::AlignCenter);
    iconBadge->setStyleSheet(
        "background-color: #DC2626;"
        "color: white;"
        "font-size: 22px;"
        "font-weight: bold;"
        "border-radius: 10px;"
        "border: none;");

    QVBoxLayout *titleBlock = new QVBoxLayout();
    titleBlock->setSpacing(4);

    QLabel *title = new QLabel("Emergency Management");
    title->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 24px;"
        "font-weight: bold;"
        "color: #FFFFFF;"
        "border: none;"
        "background: transparent;");

    QLabel *subtitle = new QLabel("Unified triage assessment, priority filtering, and emergency queue control");
    subtitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 13px;"
        "color: #CBD5E1;"
        "border: none;"
        "background: transparent;");

    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    totalHeaderLabel = new QLabel("Total Emergency: 0");
    totalHeaderLabel->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #243247;"
        "color: #F8FAFC;"
        "font-size: 13px;"
        "font-weight: bold;"
        "padding: 8px 16px;"
        "border-radius: 8px;"
        "border: 1px solid #334155;");

    headerLayout->addWidget(iconBadge);
    headerLayout->addLayout(titleBlock);
    headerLayout->addStretch();
    headerLayout->addWidget(totalHeaderLabel);

    mainLayout->addWidget(headerCard);
}

void EmergencyQueue::setupPriorityCards()
{
    QHBoxLayout *cardLayout = new QHBoxLayout();
    cardLayout->setSpacing(12);

    auto createCard = [](const QString &nameStr, const QString &iconStr, const QString &accentColor,
                         const QString &bgTint, QLabel *&countRef) -> QFrame *
    {
        QFrame *card = new QFrame();
        card->setStyleSheet(
            QString(
                "QFrame {"
                "background-color: #FFFFFF;"
                "border: 1px solid #E2E8F0;"
                "border-top: 4px solid %1;"
                "border-radius: 10px;"
                "}")
                .arg(accentColor));

        QHBoxLayout *outer = new QHBoxLayout(card);
        outer->setContentsMargins(14, 12, 14, 12);
        outer->setSpacing(12);

        QVBoxLayout *textCol = new QVBoxLayout();
        textCol->setSpacing(4);

        QLabel *name = new QLabel(nameStr);
        name->setStyleSheet(
            QString(
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "font-size: 12px;"
                "font-weight: bold;"
                "color: %1;"
                "border: none;"
                "background: transparent;")
                .arg(accentColor));

        countRef = new QLabel("0");
        countRef->setStyleSheet(
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "font-size: 26px;"
            "font-weight: bold;"
            "color: #0F172A;"
            "border: none;"
            "background: transparent;");

        QLabel *desc = new QLabel("Patients in queue");
        desc->setStyleSheet(
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "font-size: 11px;"
            "color: #64748B;"
            "border: none;"
            "background: transparent;");

        textCol->addWidget(name);
        textCol->addWidget(countRef);
        textCol->addWidget(desc);

        QLabel *iconLabel = new QLabel(iconStr);
        iconLabel->setFixedSize(40, 40);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(
            QString(
                "background-color: %1;"
                "color: %2;"
                "font-size: 18px;"
                "font-weight: bold;"
                "border-radius: 8px;"
                "border: none;")
                .arg(bgTint, accentColor));

        outer->addLayout(textCol);
        outer->addStretch();
        outer->addWidget(iconLabel, 0, Qt::AlignTop);

        return card;
    };

    cardLayout->addWidget(createCard("RESUSCITATION", "!", "#B91C1C", "#FEE2E2", resuscitationCount));
    cardLayout->addWidget(createCard("EMERGENT", "!", "#9A3412", "#FFEDD5", emergentCount));
    cardLayout->addWidget(createCard("URGENT", "!", "#92400E", "#FEF3C7", urgentCount));
    cardLayout->addWidget(createCard("LESS URGENT", "+", "#166534", "#DCFCE7", lessUrgentCount));
    cardLayout->addWidget(createCard("NON-URGENT", "i", "#1D4ED8", "#DBEAFE", nonUrgentCount));

    mainLayout->addLayout(cardLayout);
}

void EmergencyQueue::setupFilterPanel(QHBoxLayout *contentLayout)
{
    QFrame *filterPanel = new QFrame();
    filterPanel->setFixedWidth(235);
    filterPanel->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}");

    QVBoxLayout *panelLayout = new QVBoxLayout(filterPanel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QLabel *filterTitle = new QLabel("Priority Filter");
    filterTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 15px;"
        "font-weight: bold;"
        "color: #151D2B;"
        "border: none;"
        "background: transparent;");

    totalFilterLabel = new QLabel("Total Emergency: 0");
    totalFilterLabel->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 12px;"
        "font-weight: bold;"
        "color: #475569;"
        "background-color: #F1F5F9;"
        "padding: 6px 10px;"
        "border-radius: 6px;"
        "border: none;");

    panelLayout->addWidget(filterTitle);
    panelLayout->addWidget(totalFilterLabel);

    QFrame *divider = new QFrame();
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet("background-color: #E2E8F0; max-height: 1px; border: none;");
    panelLayout->addWidget(divider);

    filterGroup = new QButtonGroup(this);
    filterGroup->setExclusive(true);

    struct FilterSpec
    {
        QString label;
        QString accent;
    };
    const FilterSpec specs[6] = {
        {"All Patients", "#151D2B"},
        {"Resuscitation", "#B91C1C"},
        {"Emergent", "#9A3412"},
        {"Urgent", "#92400E"},
        {"Less Urgent", "#166534"},
        {"Non-Urgent", "#1D4ED8"}};

    for (int i = 0; i < 6; ++i)
    {
        QPushButton *btn = new QPushButton(specs[i].label);
        btn->setCheckable(true);
        btn->setMinimumHeight(40);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            QString(
                "QPushButton {"
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "font-size: 13px;"
                "font-weight: 500;"
                "color: #334155;"
                "background-color: #F8FAFC;"
                "border: 1px solid #E2E8F0;"
                "border-left: 4px solid %1;"
                "border-radius: 8px;"
                "text-align: left;"
                "padding: 0 12px;"
                "}"
                "QPushButton:hover {"
                "background-color: #F1F5F9;"
                "color: #0F172A;"
                "}"
                "QPushButton:checked {"
                "background-color: #151D2B;"
                "color: #FFFFFF;"
                "font-weight: bold;"
                "border: 1px solid #151D2B;"
                "border-left: 4px solid %1;"
                "}")
                .arg(specs[i].accent));

        filterGroup->addButton(btn, i);
        filterButtons[i] = btn;
        panelLayout->addWidget(btn);

        connect(btn, &QPushButton::clicked, this, [this, i]()
                {
            selectedPriorityFilter = i;
            displayPatients(); });
    }

    filterButtons[0]->setChecked(true);
    panelLayout->addStretch();

    contentLayout->addWidget(filterPanel);
}

void EmergencyQueue::setupPatientTablePanel(QHBoxLayout *contentLayout)
{
    QFrame *tableCard = new QFrame();
    tableCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}");

    QVBoxLayout *cardLayout = new QVBoxLayout(tableCard);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(12);

    // Top bar inside queue card: Title + Search
    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->setSpacing(12);

    QLabel *queueTitle = new QLabel("Emergency Patient Queue");
    queueTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 17px;"
        "font-weight: bold;"
        "color: #151D2B;"
        "border: none;"
        "background: transparent;");

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search by Patient ID or Name...");
    searchInput->setMinimumHeight(36);
    searchInput->setMaximumWidth(320);
    searchInput->setStyleSheet(
        "QLineEdit {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 0 12px;"
        "color: #0F172A;"
        "}"
        "QLineEdit:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }");
    connect(searchInput, &QLineEdit::textChanged, this, &EmergencyQueue::displayPatients);

    topBar->addWidget(queueTitle);
    topBar->addStretch();
    topBar->addWidget(searchInput);

    cardLayout->addLayout(topBar);

    // Patient Table with exact 6 columns
    patientTable = new QTableWidget();
    patientTable->setColumnCount(6);
    patientTable->setHorizontalHeaderLabels({"Select", "Patient ID", "Patient Name", "Age", "Status", "Detail"});

    patientTable->horizontalHeader()->setMinimumSectionSize(60);
    UiHelpers::configureSmoothTable(patientTable, false);
    connect(patientTable, &QTableWidget::cellClicked, this, &EmergencyQueue::selectPatientFromRow);
    patientTable->verticalHeader()->setDefaultSectionSize(46);
    patientTable->setStyleSheet(UiHelpers::tableStyle(8, true));

    cardLayout->addWidget(patientTable, 1);
    contentLayout->addWidget(tableCard, 1);
}

void EmergencyQueue::setupQuickActions()
{
    QFrame *actionBar = new QFrame();
    actionBar->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}");

    QHBoxLayout *barLayout = new QHBoxLayout(actionBar);
    barLayout->setContentsMargins(16, 12, 16, 12);
    barLayout->setSpacing(12);

    QLabel *actionTitle = new QLabel("Quick Actions:");
    actionTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 13px;"
        "font-weight: bold;"
        "color: #475569;"
        "border: none;"
        "background: transparent;");

    addButton = new QPushButton("+ Add Emergency Patient");
    addButton->setMinimumHeight(40);
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setStyleSheet(UiHelpers::buttonStyle("#15803D", "#166534"));
    connect(addButton, &QPushButton::clicked, this, &EmergencyQueue::addPatient);

    treatButton = new QPushButton("Treat Patient");
    treatButton->setMinimumHeight(40);
    treatButton->setEnabled(false);
    treatButton->setCursor(Qt::PointingHandCursor);
    treatButton->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8"));
    connect(treatButton, &QPushButton::clicked, this, &EmergencyQueue::treatSelectedPatient);

    updateStatusButton = new QPushButton("Update Status");
    updateStatusButton->setMinimumHeight(40);
    updateStatusButton->setEnabled(false);
    updateStatusButton->setCursor(Qt::PointingHandCursor);
    updateStatusButton->setStyleSheet(UiHelpers::buttonStyle("#B45309", "#92400E"));
    connect(updateStatusButton, &QPushButton::clicked, this, &EmergencyQueue::updateSelectedStatus);

    removeButton = new QPushButton("Remove Patient");
    removeButton->setMinimumHeight(40);
    removeButton->setEnabled(false);
    removeButton->setCursor(Qt::PointingHandCursor);
    removeButton->setStyleSheet(UiHelpers::buttonStyle("#DC2626", "#B91C1C"));
    connect(removeButton, &QPushButton::clicked, this, &EmergencyQueue::removeSelectedPatient);

    barLayout->addWidget(actionTitle);
    barLayout->addStretch();
    barLayout->addWidget(addButton);
    barLayout->addWidget(treatButton);
    barLayout->addWidget(updateStatusButton);
    barLayout->addWidget(removeButton);

    mainLayout->addWidget(actionBar);
}

void EmergencyQueue::adjustTableColumns()
{
    // Select, Patient ID, Patient Name, Age, Status, Detail
    const int minW[6] = {65, 95, 180, 70, 150, 95};
    UiHelpers::adjustTableColumns(patientTable, minW, 6, 1);
}

void EmergencyQueue::highlightRow(int row, bool selected)
{
    UiHelpers::highlightTableRow(patientTable, row, selected, 1, 3);
}

void EmergencyQueue::setSelectedPatient(int patientId)
{
    if (!priorityQueue || !priorityQueue->findPatientRecord(patientId))
        patientId = -1;

    isUpdatingSelection = true;
    selectedPatientId = patientId;

    for (int row = 0; row < patientTable->rowCount(); ++row)
    {
        QTableWidgetItem *idItem = patientTable->item(row, 1);
        const bool selected = idItem && idItem->text().toInt() == selectedPatientId;
        QWidget *container = patientTable->cellWidget(row, 0);
        QCheckBox *checkbox = container ? container->findChild<QCheckBox *>() : nullptr;
        if (checkbox)
            checkbox->setChecked(selected);
        highlightRow(row, selected);
    }

    isUpdatingSelection = false;
    updateActionButtons();
}

void EmergencyQueue::selectPatientFromRow(int row, int column)
{
    Q_UNUSED(column);
    if (row < 0 || row >= patientTable->rowCount())
        return;

    QTableWidgetItem *idItem = patientTable->item(row, 1);
    if (idItem)
        setSelectedPatient(idItem->text().toInt());
}

void EmergencyQueue::updateActionButtons()
{
    bool hasSelection = (selectedPatientId >= 0);
    if (treatButton)
        treatButton->setEnabled(hasSelection);
    if (updateStatusButton)
        updateStatusButton->setEnabled(hasSelection);
    if (removeButton)
        removeButton->setEnabled(hasSelection);
}

void EmergencyQueue::onPatientCheckboxToggled(int patientId, bool checked, QCheckBox *senderCheckBox)
{
    if (isUpdatingSelection)
        return;

    isUpdatingSelection = true;

    if (checked)
    {
        selectedPatientId = patientId;
        for (int r = 0; r < patientTable->rowCount(); ++r)
        {
            QWidget *cellWidget = patientTable->cellWidget(r, 0);
            if (!cellWidget)
                continue;
            QCheckBox *cb = cellWidget->findChild<QCheckBox *>();
            if (cb && cb != senderCheckBox)
            {
                if (cb->isChecked())
                    cb->setChecked(false);
                highlightRow(r, false);
            }
            else if (cb == senderCheckBox)
            {
                highlightRow(r, true);
            }
        }
    }
    else
    {
        if (selectedPatientId == patientId)
            selectedPatientId = -1;

        for (int r = 0; r < patientTable->rowCount(); ++r)
        {
            QWidget *cellWidget = patientTable->cellWidget(r, 0);
            if (!cellWidget)
                continue;
            QCheckBox *cb = cellWidget->findChild<QCheckBox *>();
            if (cb == senderCheckBox)
                highlightRow(r, false);
        }
    }

    updateActionButtons();
    isUpdatingSelection = false;
}

void EmergencyQueue::updatePriorityCounts()
{
    if (!priorityQueue)
        return;

    std::array<int, 5> counts = priorityQueue->getPriorityCounts();
    int total = priorityQueue->getQueueCount();

    if (resuscitationCount)
        resuscitationCount->setText(QString::number(counts[0]));
    if (emergentCount)
        emergentCount->setText(QString::number(counts[1]));
    if (urgentCount)
        urgentCount->setText(QString::number(counts[2]));
    if (lessUrgentCount)
        lessUrgentCount->setText(QString::number(counts[3]));
    if (nonUrgentCount)
        nonUrgentCount->setText(QString::number(counts[4]));

    if (totalHeaderLabel)
        totalHeaderLabel->setText("Total Emergency: " + QString::number(total));
    if (totalFilterLabel)
        totalFilterLabel->setText("Total Emergency: " + QString::number(total));

    const QString labels[6] = {
        QString("All Patients (%1)").arg(total),
        QString("Resuscitation (%1)").arg(counts[0]),
        QString("Emergent (%1)").arg(counts[1]),
        QString("Urgent (%1)").arg(counts[2]),
        QString("Less Urgent (%1)").arg(counts[3]),
        QString("Non-Urgent (%1)").arg(counts[4])};
    for (int i = 0; i < 6; ++i)
    {
        if (filterButtons[i])
            filterButtons[i]->setText(labels[i]);
    }
}

void EmergencyQueue::displayPatients()
{
    int savedVScroll = patientTable->verticalScrollBar() ? patientTable->verticalScrollBar()->value() : 0;
    int savedHScroll = patientTable->horizontalScrollBar() ? patientTable->horizontalScrollBar()->value() : 0;

    patientTable->setRowCount(0);

    if (!priorityQueue || !patientManager)
    {
        selectedPatientId = -1;
        updateActionButtons();
        return;
    }

    QString search = searchInput ? searchInput->text().trimmed().toLower() : "";
    int totalQueue = priorityQueue->getQueueCount();
    bool selectedVisible = false;

    isUpdatingSelection = true;

    for (int i = 0; i < totalQueue; i++)
    {
        TriageRecord *triage = priorityQueue->getQueueRecordAt(i);
        if (!triage)
            continue;

        if (selectedPriorityFilter > 0 && static_cast<int>(triage->priority) != selectedPriorityFilter)
            continue;

        Patient *patient = patientManager->findPatientInfo(triage->patientID);
        QString pidStr = QString::number(triage->patientID);
        QString nameStr = patient ? QString::fromStdString(patient->name) : "Unknown";

        if (!search.isEmpty())
        {
            if (!pidStr.contains(search) && !nameStr.toLower().contains(search))
                continue;
        }

        int row = patientTable->rowCount();
        patientTable->insertRow(row);

        // Col 0: Select Checkbox
        QWidget *cbContainer = new QWidget();
        cbContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *cbLayout = new QHBoxLayout(cbContainer);
        cbLayout->setContentsMargins(0, 0, 0, 0);
        cbLayout->setAlignment(Qt::AlignCenter);

        QCheckBox *cb = new QCheckBox(cbContainer);
        cb->setCursor(Qt::PointingHandCursor);
        bool isChecked = (triage->patientID == selectedPatientId);
        if (isChecked)
        {
            cb->setChecked(true);
            selectedVisible = true;
        }

        connect(cb, &QCheckBox::toggled, this, [this, pId = triage->patientID, cb](bool checked)
                {
            if (isUpdatingSelection) return;
            onPatientCheckboxToggled(pId, checked, cb); });

        cbLayout->addWidget(cb);
        patientTable->setCellWidget(row, 0, cbContainer);

        // Col 1: Patient ID
        QTableWidgetItem *idItem = new QTableWidgetItem(pidStr);
        idItem->setTextAlignment(Qt::AlignCenter);
        idItem->setFlags(Qt::ItemIsEnabled);
        patientTable->setItem(row, 1, idItem);

        // Col 2: Patient Name
        QTableWidgetItem *nameItem = new QTableWidgetItem(nameStr);
        nameItem->setFlags(Qt::ItemIsEnabled);
        patientTable->setItem(row, 2, nameItem);

        // Col 3: Age
        QString ageStr = patient ? QString::number(patient->age) : "-";
        QTableWidgetItem *ageItem = new QTableWidgetItem(ageStr);
        ageItem->setTextAlignment(Qt::AlignCenter);
        ageItem->setFlags(Qt::ItemIsEnabled);
        patientTable->setItem(row, 3, ageItem);

        // Col 4: Status (Colored Triage Priority Label)
        QWidget *statusContainer = new QWidget();
        statusContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *statusLayout = new QHBoxLayout(statusContainer);
        statusLayout->setContentsMargins(6, 4, 6, 4);
        statusLayout->setAlignment(Qt::AlignCenter);

        QLabel *statusBadge = new QLabel(UiHelpers::triagePriorityName(triage->priority));
        statusBadge->setAlignment(Qt::AlignCenter);
        statusBadge->setStyleSheet(
            QString(
                "background-color: %1;"
                "color: %2;"
                "font-size: 12px;"
                "font-weight: bold;"
                "padding: 4px 12px;"
                "border-radius: 10px;"
                "border: none;")
                .arg(UiHelpers::triagePriorityBadgeBg(triage->priority),
                     UiHelpers::triagePriorityColor(triage->priority)));
        statusLayout->addWidget(statusBadge);
        patientTable->setCellWidget(row, 4, statusContainer);

        // Col 5: Detail (View Button)
        QWidget *btnContainer = new QWidget();
        btnContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *btnLayout = new QHBoxLayout(btnContainer);
        btnLayout->setContentsMargins(6, 4, 6, 4);
        btnLayout->setAlignment(Qt::AlignCenter);

        QPushButton *viewBtn = new QPushButton("View");
        viewBtn->setCursor(Qt::PointingHandCursor);
        viewBtn->setMinimumHeight(28);
        viewBtn->setStyleSheet(
            "QPushButton {"
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "background-color: #151D2B;"
            "color: #FFFFFF;"
            "font-size: 12px;"
            "font-weight: bold;"
            "padding: 4px 14px;"
            "border-radius: 6px;"
            "border: none;"
            "}"
            "QPushButton:hover { background-color: #2563EB; }");
        connect(viewBtn, &QPushButton::clicked, this, [this, pId = triage->patientID]()
                { viewPatientDetails(pId); });
        btnLayout->addWidget(viewBtn);
        patientTable->setCellWidget(row, 5, btnContainer);

        highlightRow(row, isChecked);
    }

    isUpdatingSelection = false;

    if (!selectedVisible)
        selectedPatientId = -1;

    updateActionButtons();
    adjustTableColumns();

    if (patientTable->verticalScrollBar())
        patientTable->verticalScrollBar()->setValue(savedVScroll);
    if (patientTable->horizontalScrollBar())
        patientTable->horizontalScrollBar()->setValue(savedHScroll);
}

void EmergencyQueue::addPatient()
{
    if (!patientManager || !priorityQueue)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Add Emergency Patient");
    dialog.setModal(true);
    dialog.setMinimumWidth(580);
    dialog.resize(620, 680);
    dialog.setStyleSheet(
        "QDialog { background-color: #F4F7FB; }"
        "QLabel { color: #1E293B; font-family: 'Gotham', 'Montserrat', sans-serif; }");

    // Center modal dialog relative to parent window
    if (window())
    {
        dialog.move(window()->frameGeometry().center() - QPoint(dialog.width() / 2, dialog.height() / 2));
    }

    QVBoxLayout *dlgLayout = new QVBoxLayout(&dialog);
    dlgLayout->setContentsMargins(20, 20, 20, 20);
    dlgLayout->setSpacing(14);

    // Dark-blue title bar banner
    QFrame *titleBar = new QFrame();
    titleBar->setStyleSheet(
        "QFrame {"
        "background-color: #151D2B;"
        "border-radius: 10px;"
        "border: 1px solid #243247;"
        "}");
    QHBoxLayout *titleBarLayout = new QHBoxLayout(titleBar);
    titleBarLayout->setContentsMargins(18, 14, 18, 14);
    titleBarLayout->setSpacing(12);

    QLabel *titleIcon = new QLabel("+");
    titleIcon->setFixedSize(36, 36);
    titleIcon->setAlignment(Qt::AlignCenter);
    titleIcon->setStyleSheet(
        "background-color: #2563EB;"
        "color: #FFFFFF;"
        "font-size: 20px;"
        "font-weight: bold;"
        "border-radius: 8px;"
        "border: none;");

    QVBoxLayout *titleTextCol = new QVBoxLayout();
    titleTextCol->setSpacing(2);

    QLabel *dlgTitle = new QLabel("Add Emergency Patient");
    dlgTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 18px; font-weight: bold; color: #FFFFFF; background: transparent; border: none;");
    QLabel *dlgSubtitle = new QLabel("Select a registered patient and assign triage priority & symptoms");
    dlgSubtitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 12px; color: #CBD5E1; background: transparent; border: none;");
    titleTextCol->addWidget(dlgTitle);
    titleTextCol->addWidget(dlgSubtitle);

    titleBarLayout->addWidget(titleIcon);
    titleBarLayout->addLayout(titleTextCol);
    titleBarLayout->addStretch();
    dlgLayout->addWidget(titleBar);

    // Section 1: Select Patient from Registered List
    QFrame *selectCard = new QFrame();
    selectCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 10px;"
        "}");
    QVBoxLayout *selectLayout = new QVBoxLayout(selectCard);
    selectLayout->setContentsMargins(16, 14, 16, 14);
    selectLayout->setSpacing(8);

    QLabel *selectLabel = new QLabel("Select Patient from Registered List");
    selectLabel->setStyleSheet(
        "font-size: 13px; font-weight: bold; color: #151D2B; background: transparent; border: none;");
    selectLayout->addWidget(selectLabel);

    QComboBox *patientCombo = new QComboBox();
    patientCombo->setEditable(true);
    patientCombo->setInsertPolicy(QComboBox::NoInsert);
    patientCombo->setMinimumHeight(40);
    patientCombo->setStyleSheet(
        "QComboBox {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC;"
        "color: #0F172A;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 4px 12px;"
        "font-size: 13px;"
        "}"
        "QComboBox:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }"
        "QComboBox QAbstractItemView {"
        "background-color: #FFFFFF;"
        "color: #0F172A;"
        "selection-background-color: #DBEAFE;"
        "selection-color: #1E3A8A;"
        "border: 1px solid #CBD5E1;"
        "}");

    int totalPatients = patientManager->getPatientCount();
    for (int i = 0; i < totalPatients; ++i)
    {
        Patient *p = patientManager->getPatientAt(i);
        if (!p)
            continue;
        // Exclude patients already in the Emergency Queue
        if (priorityQueue->findPatientRecord(p->id) != nullptr)
            continue;

        QString displayText = QString("%1 - %2")
                                  .arg(p->id)
                                  .arg(QString::fromStdString(p->name));
        patientCombo->addItem(displayText, p->id);
    }

    if (patientCombo->lineEdit())
    {
        patientCombo->lineEdit()->setPlaceholderText(
            patientCombo->count() > 0
                ? "Search by Patient ID or Full Name..."
                : "No registered patients available (all are in queue or none registered)");
        patientCombo->lineEdit()->setStyleSheet("color: #0F172A; background: transparent; border: none;");
    }

    QCompleter *completer = new QCompleter(patientCombo->model(), &dialog);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    patientCombo->setCompleter(completer);
    patientCombo->setCurrentIndex(-1);

    selectLayout->addWidget(patientCombo);
    dlgLayout->addWidget(selectCard);

    // Section 2: Light-blue Read-Only Patient Information Panel
    QFrame *infoCard = new QFrame();
    infoCard->setStyleSheet(
        "QFrame {"
        "background-color: #EFF6FF;"
        "border: 1px solid #BFDBFE;"
        "border-radius: 10px;"
        "}");
    QVBoxLayout *infoOuter = new QVBoxLayout(infoCard);
    infoOuter->setContentsMargins(16, 14, 16, 14);
    infoOuter->setSpacing(10);

    QLabel *infoHeading = new QLabel("Registered Patient Information");
    infoHeading->setStyleSheet(
        "font-size: 13px; font-weight: bold; color: #1E3A8A; background: transparent; border: none;");
    infoOuter->addWidget(infoHeading);

    QGridLayout *infoGrid = new QGridLayout();
    infoGrid->setHorizontalSpacing(18);
    infoGrid->setVerticalSpacing(6);

    auto makeFieldValue = [&](const QString &labelStr, int row, int col) -> QLabel *
    {
        QLabel *lbl = new QLabel(labelStr);
        lbl->setStyleSheet("font-size: 12px; font-weight: bold; color: #334155; background: transparent; border: none;");
        QLabel *val = new QLabel("—");
        val->setWordWrap(true);
        val->setStyleSheet("font-size: 12px; color: #0F172A; background: transparent; border: none;");
        infoGrid->addWidget(lbl, row, col * 2);
        infoGrid->addWidget(val, row, col * 2 + 1);
        return val;
    };

    QLabel *valId = makeFieldValue("Patient ID:", 0, 0);
    QLabel *valName = makeFieldValue("Full Name:", 0, 1);
    QLabel *valAge = makeFieldValue("Age:", 1, 0);
    QLabel *valGender = makeFieldValue("Gender:", 1, 1);
    QLabel *valPhone = makeFieldValue("Phone:", 2, 0);
    QLabel *valAddress = makeFieldValue("Address:", 2, 1);

    infoGrid->setColumnStretch(1, 1);
    infoGrid->setColumnStretch(3, 1);
    infoOuter->addLayout(infoGrid);
    dlgLayout->addWidget(infoCard);

    // Helper to resolve selected patient ID from combo box
    auto resolveSelectedPatientId = [&]() -> int
    {
        int idx = patientCombo->currentIndex();
        if (idx >= 0 && idx < patientCombo->count() &&
            patientCombo->itemText(idx).compare(patientCombo->currentText().trimmed(), Qt::CaseInsensitive) == 0)
        {
            return patientCombo->itemData(idx).toInt();
        }
        QString typed = patientCombo->currentText().trimmed();
        if (typed.isEmpty())
            return -1;

        bool isNum = false;
        const int typedId = typed.toInt(&isNum);
        for (int i = 0; i < patientCombo->count(); ++i)
        {
            if (patientCombo->itemText(i).compare(typed, Qt::CaseInsensitive) == 0 ||
                (isNum && patientCombo->itemData(i).toInt() == typedId))
                return patientCombo->itemData(i).toInt();
        }
        return -1;
    };

    auto populatePatientPanel = [&]()
    {
        int pid = resolveSelectedPatientId();
        Patient *p = (pid > 0) ? patientManager->findPatientInfo(pid) : nullptr;
        if (!p)
        {
            valId->setText("—");
            valName->setText("—");
            valAge->setText("—");
            valGender->setText("—");
            valPhone->setText("—");
            valAddress->setText("—");
            return;
        }
        valId->setText(QString::number(p->id));
        valName->setText(!p->name.empty() ? QString::fromStdString(p->name) : "Not Available");
        valAge->setText(QString::number(p->age));
        valGender->setText(!p->gender.empty() ? QString::fromStdString(p->gender) : "Not Available");
        valPhone->setText(!p->phone.empty() ? QString::fromStdString(p->phone) : "Not Available");
        valAddress->setText(!p->address.empty() ? QString::fromStdString(p->address) : "Not Available");
    };

    connect(patientCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog, [&](int)
            { populatePatientPanel(); });
    connect(patientCombo, &QComboBox::currentTextChanged, &dialog, [&](const QString &)
            { populatePatientPanel(); });

    // Section 3: Emergency Details Card
    QFrame *emergencyCard = new QFrame();
    emergencyCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 10px;"
        "}");
    QVBoxLayout *emgOuter = new QVBoxLayout(emergencyCard);
    emgOuter->setContentsMargins(16, 14, 16, 14);
    emgOuter->setSpacing(10);

    QLabel *emgHeading = new QLabel("Emergency Details");
    emgHeading->setStyleSheet(
        "font-size: 13px; font-weight: bold; color: #151D2B; background: transparent; border: none;");
    emgOuter->addWidget(emgHeading);

    QFormLayout *emgForm = new QFormLayout();
    emgForm->setSpacing(10);

    QComboBox *priorityCombo = new QComboBox();
    priorityCombo->setMinimumHeight(36);
    priorityCombo->setStyleSheet(
        "QComboBox {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 4px 10px;"
        "}"
        "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #0F172A; }");
    const TriagePriority priorities[5] = {RESUSCITATION, EMERGENT, URGENT, LESS_URGENT, NON_URGENT};
    for (int i = 0; i < 5; ++i)
    {
        priorityCombo->addItem(UiHelpers::triagePriorityName(priorities[i]), static_cast<int>(priorities[i]));
        priorityCombo->setItemData(i, QColor(UiHelpers::triagePriorityColor(priorities[i])), Qt::ForegroundRole);
    }
    priorityCombo->setCurrentIndex(2); // Default: Urgent

    QTextEdit *symptomsEdit = new QTextEdit();
    symptomsEdit->setPlaceholderText("Enter emergency symptoms or chief complaint...");
    symptomsEdit->setMinimumHeight(70);
    symptomsEdit->setMaximumHeight(90);
    symptomsEdit->setStyleSheet(
        "QTextEdit {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 8px;"
        "}"
        "QTextEdit:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }");

    // Vital Signs (supported by TriageRecord)
    QGridLayout *vitalsGrid = new QGridLayout();
    vitalsGrid->setHorizontalSpacing(10);
    vitalsGrid->setVerticalSpacing(6);

    const QString spinStyle =
        "QSpinBox, QDoubleSpinBox {"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 6px; padding: 4px 6px;"
        "}";

    QDoubleSpinBox *tempSpin = new QDoubleSpinBox();
    tempSpin->setRange(30.0, 45.0);
    tempSpin->setSingleStep(0.1);
    tempSpin->setValue(37.0);
    tempSpin->setSuffix(" °C");
    tempSpin->setStyleSheet(spinStyle);

    QSpinBox *hrSpin = new QSpinBox();
    hrSpin->setRange(30, 250);
    hrSpin->setValue(85);
    hrSpin->setSuffix(" bpm");
    hrSpin->setStyleSheet(spinStyle);

    QSpinBox *sysSpin = new QSpinBox();
    sysSpin->setRange(50, 250);
    sysSpin->setValue(120);
    sysSpin->setStyleSheet(spinStyle);

    QSpinBox *diaSpin = new QSpinBox();
    diaSpin->setRange(30, 160);
    diaSpin->setValue(80);
    diaSpin->setStyleSheet(spinStyle);

    QSpinBox *rrSpin = new QSpinBox();
    rrSpin->setRange(5, 60);
    rrSpin->setValue(18);
    rrSpin->setSuffix(" /min");
    rrSpin->setStyleSheet(spinStyle);

    QSpinBox *o2Spin = new QSpinBox();
    o2Spin->setRange(50, 100);
    o2Spin->setValue(98);
    o2Spin->setSuffix(" %");
    o2Spin->setStyleSheet(spinStyle);

    auto makeSmallLabel = [](const QString &txt)
    {
        QLabel *l = new QLabel(txt);
        l->setStyleSheet("font-size: 11px; font-weight: bold; color: #475569; background: transparent; border: none;");
        return l;
    };

    vitalsGrid->addWidget(makeSmallLabel("Temperature:"), 0, 0);
    vitalsGrid->addWidget(tempSpin, 0, 1);
    vitalsGrid->addWidget(makeSmallLabel("Heart Rate:"), 0, 2);
    vitalsGrid->addWidget(hrSpin, 0, 3);
    vitalsGrid->addWidget(makeSmallLabel("BP Systolic:"), 1, 0);
    vitalsGrid->addWidget(sysSpin, 1, 1);
    vitalsGrid->addWidget(makeSmallLabel("BP Diastolic:"), 1, 2);
    vitalsGrid->addWidget(diaSpin, 1, 3);
    vitalsGrid->addWidget(makeSmallLabel("Resp. Rate:"), 2, 0);
    vitalsGrid->addWidget(rrSpin, 2, 1);
    vitalsGrid->addWidget(makeSmallLabel("SpO2:"), 2, 2);
    vitalsGrid->addWidget(o2Spin, 2, 3);

    auto makeFormLabel = [](const QString &txt)
    {
        QLabel *l = new QLabel(txt);
        l->setStyleSheet("font-size: 12px; font-weight: bold; color: #334155; background: transparent; border: none;");
        return l;
    };

    emgForm->addRow(makeFormLabel("Triage Priority *:"), priorityCombo);
    emgForm->addRow(makeFormLabel("Symptoms *:"), symptomsEdit);
    emgForm->addRow(makeFormLabel("Vital Signs:"), vitalsGrid);

    emgOuter->addLayout(emgForm);
    dlgLayout->addWidget(emergencyCard);

    // Bottom Dialog Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);

    QPushButton *cancelBtn = new QPushButton("Cancel");
    cancelBtn->setMinimumHeight(40);
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setStyleSheet(
        "QPushButton {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #FFFFFF;"
        "color: #334155;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 0 20px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #F1F5F9; }");

    QPushButton *enqueueBtn = new QPushButton("Enqueue Emergency Patient");
    enqueueBtn->setMinimumHeight(40);
    enqueueBtn->setCursor(Qt::PointingHandCursor);
    enqueueBtn->setStyleSheet(
        "QPushButton {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #2563EB;"
        "color: #FFFFFF;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 0 22px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #1D4ED8; }");

    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(enqueueBtn);
    dlgLayout->addLayout(btnLayout);

    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(enqueueBtn, &QPushButton::clicked, [&]()
            {
        int pid = resolveSelectedPatientId();
        if (pid <= 0)
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please select a registered patient from the list.");
            return;
        }

        Patient *existingPatient = patientManager->findPatientInfo(pid);
        if (!existingPatient)
        {
            QMessageBox::critical(&dialog, "Patient Not Found", "The selected patient no longer exists in Patient Management.");
            return;
        }

        if (priorityQueue->findPatientRecord(pid) != nullptr)
        {
            QMessageBox::warning(&dialog, "Already in Queue", "This patient is already in the Emergency Queue.");
            return;
        }

        int prioVal = priorityCombo->currentData().toInt();
        if (prioVal < RESUSCITATION || prioVal > NON_URGENT)
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please select a valid triage priority.");
            return;
        }

        QString symptoms = symptomsEdit->toPlainText().trimmed();
        if (symptoms.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please enter the patient's emergency symptoms.");
            return;
        }

        TriagePriority prio = static_cast<TriagePriority>(prioVal);
        TriageRecord *tr = new TriageRecord{
            pid,
            symptoms.toStdString(),
            tempSpin->value(),
            hrSpin->value(),
            sysSpin->value(),
            diaSpin->value(),
            rrSpin->value(),
            o2Spin->value(),
            prio
        };

        if (!priorityQueue->enqueuePatient(tr))
        {
            delete tr;
            QMessageBox::warning(&dialog, "Unable to Add",
                                 "The patient could not be added to the emergency queue.");
            return;
        }

        dialog.accept();
        refreshQueue();
        emit dataChanged(); });

    dialog.exec();
}

void EmergencyQueue::treatSelectedPatient()
{
    if (!priorityQueue || !patientManager || selectedPatientId < 0)
    {
        QMessageBox::warning(this, "Select Patient",
                             "Please select an emergency patient first.");
        return;
    }

    TriageRecord *currentRecord = priorityQueue->findPatientRecord(selectedPatientId);
    Patient *patient = patientManager->findPatientInfo(selectedPatientId);
    if (!currentRecord || !patient)
    {
        QMessageBox::warning(this, "Patient Not Found",
                             "The selected patient or triage record no longer exists.");
        selectedPatientId = -1;
        refreshQueue();
        return;
    }

    if (!roomManager)
    {
        QMessageBox::warning(this, "Room Service Unavailable",
                             "Room management is not connected. The patient remains in the emergency queue.");
        return;
    }

    // If the patient already occupies a room, keep that assignment.
    Room *assignedRoom = nullptr;
    bool assignedDuringThisAction = false;
    for (int i = 0; i < roomManager->getRoomCount(); ++i)
    {
        Room *room = roomManager->getRoomAt(i);
        if (room && room->status == OCCUPIED && room->patientID == selectedPatientId)
        {
            assignedRoom = room;
            break;
        }
    }

    // Otherwise assign the first available room before removing the triage record.
    if (!assignedRoom)
    {
        for (int i = 0; i < roomManager->getRoomCount(); ++i)
        {
            Room *room = roomManager->getRoomAt(i);
            if (room && room->status == AVAILABLE)
            {
                if (roomManager->assignRoom(room->roomID, selectedPatientId, *patientManager))
                {
                    assignedRoom = room;
                    assignedDuringThisAction = true;
                }
                break;
            }
        }
    }

    if (!assignedRoom)
    {
        QMessageBox::warning(this, "No Available Room",
                             "No available emergency room was found. The patient remains in the emergency queue.");
        return;
    }

    // Also assign an available doctor if DoctorManager is connected.
    Doctor *assignedDoctor = nullptr;
    bool doctorAssignedNow = false;
    if (doctorManager)
    {
        assignedDoctor = doctorManager->findByPatientId(selectedPatientId);
        if (!assignedDoctor)
        {
            Doctor *candidate = doctorManager->getAvailableBySpeciality("Emergency Medicine");
            if (!candidate)
                candidate = doctorManager->getFirstAvailable();
            if (candidate && doctorManager->assignPatient(candidate->Doc_id, selectedPatientId))
            {
                assignedDoctor = candidate;
                doctorAssignedNow = true;
            }
        }
    }

    TriageRecord *completedRecord = priorityQueue->removePatient(selectedPatientId);
    if (!completedRecord)
    {
        // Roll back assignments if queue removal unexpectedly fails.
        if (assignedDuringThisAction)
            roomManager->releasePatient(selectedPatientId);
        if (doctorAssignedNow && assignedDoctor)
            doctorManager->releaseDoctor(assignedDoctor->Doc_id);
        QMessageBox::warning(this, "Treatment Failed",
                             "The emergency queue could not be updated. Please try again.");
        return;
    }

    const QString patientName = QString::fromStdString(patient->name);
    const QString priorityName = UiHelpers::triagePriorityName(completedRecord->priority);
    const QString roomNumber = QString::fromStdString(assignedRoom->roomNumber);
    const QString doctorLine = assignedDoctor
                                   ? QString("%1 (D%2)").arg(QString::fromStdString(assignedDoctor->Doc_name)).arg(assignedDoctor->Doc_id, 3, 10, QChar('0'))
                                   : QString("Pending Assignment");
    const int patientId = completedRecord->patientID;
    const QString message = QString(
                                "Patient admitted to emergency treatment.\n\n"
                                "Patient ID: %1\n"
                                "Name: %2\n"
                                "Age: %3\n"
                                "Priority: %4\n"
                                "Assigned room: %5\n"
                                "Assigned doctor: %6")
                                .arg(patientId)
                                .arg(patientName)
                                .arg(patient->age)
                                .arg(priorityName)
                                .arg(roomNumber)
                                .arg(doctorLine);

    delete completedRecord;
    selectedPatientId = -1;
    refreshQueue();
    emit patientTreated(patientId, patientName, priorityName, roomNumber,
                        assignedDoctor ? QString::fromStdString(assignedDoctor->Doc_name) : QString("Pending Assignment"));
    emit dataChanged();
    QMessageBox::information(this, "Patient Admitted", message);
}

void EmergencyQueue::updateSelectedStatus()
{
    if (!priorityQueue || selectedPatientId < 0)
    {
        QMessageBox::warning(this, "Select Patient", "Please select an emergency patient by clicking its row or checkbox first.");
        return;
    }

    TriageRecord *triage = priorityQueue->findPatientRecord(selectedPatientId);
    if (!triage)
    {
        QMessageBox::warning(this, "Error", "Selected patient is no longer in the emergency queue.");
        selectedPatientId = -1;
        refreshQueue();
        return;
    }

    Patient *p = patientManager ? patientManager->findPatientInfo(selectedPatientId) : nullptr;
    const QString pName = p ? QString::fromStdString(p->name) : QString("Patient #%1").arg(selectedPatientId);

    QDialog dialog(this);
    dialog.setWindowTitle("Update Emergency Status - " + pName);
    dialog.setModal(true);
    dialog.setMinimumWidth(520);
    dialog.setStyleSheet(
        "QDialog { background-color: #F4F7FB; }"
        "QLabel { color: #1E293B; }");
    if (window())
    {
        dialog.move(window()->frameGeometry().center() - QPoint(dialog.width() / 2, dialog.height() / 2));
    }

    QVBoxLayout *dlgLayout = new QVBoxLayout(&dialog);
    dlgLayout->setContentsMargins(20, 20, 20, 20);
    dlgLayout->setSpacing(14);

    // Header banner matching Add Emergency Patient dialog
    QFrame *titleBar = new QFrame();
    titleBar->setStyleSheet(
        "QFrame { background-color: #151D2B; border-radius: 10px; border: 1px solid #243247; }");
    QHBoxLayout *titleBarLayout = new QHBoxLayout(titleBar);
    titleBarLayout->setContentsMargins(18, 14, 18, 14);
    titleBarLayout->setSpacing(12);

    QVBoxLayout *titleTextCol = new QVBoxLayout();
    titleTextCol->setSpacing(2);

    QLabel *dlgTitle = new QLabel("Update Emergency Status");
    dlgTitle->setStyleSheet("font-size: 18px; font-weight: bold; color: #FFFFFF; background: transparent; border: none;");
    QLabel *dlgSubtitle = new QLabel(QString("Patient #%1 — %2").arg(selectedPatientId).arg(pName));
    dlgSubtitle->setStyleSheet("font-size: 12px; color: #CBD5E1; background: transparent; border: none;");
    titleTextCol->addWidget(dlgTitle);
    titleTextCol->addWidget(dlgSubtitle);
    titleBarLayout->addLayout(titleTextCol);
    titleBarLayout->addStretch();
    dlgLayout->addWidget(titleBar);

    QFrame *card = new QFrame();
    card->setStyleSheet(
        "QFrame { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 10px; }");
    QFormLayout *form = new QFormLayout(card);
    form->setContentsMargins(16, 16, 16, 16);
    form->setSpacing(10);

    QComboBox priorityCombo;
    priorityCombo.setMinimumHeight(36);
    priorityCombo.setStyleSheet(
        "QComboBox {"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 4px 10px;"
        "}"
        "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #0F172A; }");
    const TriagePriority priorities[5] = {RESUSCITATION, EMERGENT, URGENT, LESS_URGENT, NON_URGENT};
    for (int i = 0; i < 5; ++i)
    {
        priorityCombo.addItem(UiHelpers::triagePriorityName(priorities[i]), static_cast<int>(priorities[i]));
        priorityCombo.setItemData(i, QColor(UiHelpers::triagePriorityColor(priorities[i])), Qt::ForegroundRole);
    }
    priorityCombo.setCurrentIndex(static_cast<int>(triage->priority) - 1);

    QTextEdit symptomsEdit;
    symptomsEdit.setPlainText(QString::fromStdString(triage->symptoms));
    symptomsEdit.setPlaceholderText("Enter emergency symptoms or chief complaint...");
    symptomsEdit.setMinimumHeight(70);
    symptomsEdit.setMaximumHeight(90);
    symptomsEdit.setStyleSheet(
        "QTextEdit { background-color: #F8FAFC; color: #0F172A; border: 1px solid #CBD5E1; border-radius: 8px; padding: 8px; }"
        "QTextEdit:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }");

    const QString spinStyle =
        "QSpinBox, QDoubleSpinBox {"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 6px; padding: 4px 6px;"
        "}";

    QDoubleSpinBox tempSpin;
    tempSpin.setRange(30.0, 45.0);
    tempSpin.setSingleStep(0.1);
    tempSpin.setValue(triage->temperature);
    tempSpin.setSuffix(" °C");
    tempSpin.setStyleSheet(spinStyle);

    QSpinBox hrSpin;
    hrSpin.setRange(30, 250);
    hrSpin.setValue(triage->heartRate);
    hrSpin.setSuffix(" bpm");
    hrSpin.setStyleSheet(spinStyle);

    QSpinBox sysSpin;
    sysSpin.setRange(50, 250);
    sysSpin.setValue(triage->bloodPressureSystolic);
    sysSpin.setStyleSheet(spinStyle);

    QSpinBox diaSpin;
    diaSpin.setRange(30, 160);
    diaSpin.setValue(triage->bloodPressureDiastolic);
    diaSpin.setStyleSheet(spinStyle);

    QSpinBox rrSpin;
    rrSpin.setRange(5, 60);
    rrSpin.setValue(triage->respiratoryRate);
    rrSpin.setSuffix(" /min");
    rrSpin.setStyleSheet(spinStyle);

    QSpinBox o2Spin;
    o2Spin.setRange(50, 100);
    o2Spin.setValue(triage->oxygenSaturation);
    o2Spin.setSuffix(" %");
    o2Spin.setStyleSheet(spinStyle);

    auto makeLabel = [](const QString &txt)
    {
        QLabel *l = new QLabel(txt);
        l->setStyleSheet("font-size: 12px; font-weight: bold; color: #334155; background: transparent; border: none;");
        return l;
    };

    QGridLayout *vitalsGrid = new QGridLayout();
    vitalsGrid->setHorizontalSpacing(10);
    vitalsGrid->setVerticalSpacing(6);
    vitalsGrid->addWidget(makeLabel("Temperature:"), 0, 0);
    vitalsGrid->addWidget(&tempSpin, 0, 1);
    vitalsGrid->addWidget(makeLabel("Heart Rate:"), 0, 2);
    vitalsGrid->addWidget(&hrSpin, 0, 3);
    vitalsGrid->addWidget(makeLabel("BP Systolic:"), 1, 0);
    vitalsGrid->addWidget(&sysSpin, 1, 1);
    vitalsGrid->addWidget(makeLabel("BP Diastolic:"), 1, 2);
    vitalsGrid->addWidget(&diaSpin, 1, 3);
    vitalsGrid->addWidget(makeLabel("Resp. Rate:"), 2, 0);
    vitalsGrid->addWidget(&rrSpin, 2, 1);
    vitalsGrid->addWidget(makeLabel("SpO2:"), 2, 2);
    vitalsGrid->addWidget(&o2Spin, 2, 3);

    form->addRow(makeLabel("Triage Priority *:"), &priorityCombo);
    form->addRow(makeLabel("Symptoms *:"), &symptomsEdit);
    form->addRow(makeLabel("Vital Signs:"), vitalsGrid);
    dlgLayout->addWidget(card);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    QPushButton cancelBtn("Cancel");
    cancelBtn.setMinimumHeight(38);
    cancelBtn.setCursor(Qt::PointingHandCursor);
    cancelBtn.setStyleSheet(
        "QPushButton { background-color: #FFFFFF; color: #334155; border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 20px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F1F5F9; }");

    QPushButton saveBtn("Update Status");
    saveBtn.setMinimumHeight(38);
    saveBtn.setCursor(Qt::PointingHandCursor);
    saveBtn.setStyleSheet(UiHelpers::buttonStyle("#B45309", "#92400E"));

    btnLayout->addStretch();
    btnLayout->addWidget(&cancelBtn);
    btnLayout->addWidget(&saveBtn);
    dlgLayout->addLayout(btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]()
            {
        const QString symptoms = symptomsEdit.toPlainText().trimmed();
        if (symptoms.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please enter the patient's emergency symptoms.");
            return;
        }

        const TriagePriority newPrio = static_cast<TriagePriority>(priorityCombo.currentData().toInt());
        if (!priorityQueue->updatePriority(selectedPatientId, newPrio))
        {
            QMessageBox::warning(&dialog, "Update Failed", "Could not update triage priority.");
            return;
        }

        triage->symptoms = symptoms.toStdString();
        triage->heartRate = hrSpin.value();
        triage->bloodPressureSystolic = sysSpin.value();
        triage->bloodPressureDiastolic = diaSpin.value();
        triage->respiratoryRate = rrSpin.value();
        triage->temperature = tempSpin.value();
        triage->oxygenSaturation = o2Spin.value();

        dialog.accept();
        refreshQueue();
        emit dataChanged();
        QMessageBox::information(this, "Status Updated", "Emergency status and triage priority updated."); });

    dialog.exec();
}

void EmergencyQueue::removeSelectedPatient()
{
    if (!priorityQueue || selectedPatientId < 0)
    {
        QMessageBox::warning(this, "Select Patient", "Please select a patient by clicking its row or checkbox to remove.");
        return;
    }

    int pid = selectedPatientId;
    Patient *p = patientManager ? patientManager->findPatientInfo(pid) : nullptr;
    QString name = p ? QString::fromStdString(p->name) : ("#" + QString::number(pid));

    auto reply = QMessageBox::question(
        this, "Remove Patient",
        QString("Are you sure you want to remove patient #%1 (%2) from the emergency queue?").arg(pid).arg(name),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes)
    {
        TriageRecord *removed = priorityQueue->removePatient(pid);
        if (removed)
        {
            delete removed;
            // A patient removed from the waiting queue no longer reserves resources.
            if (roomManager)
                roomManager->releasePatient(pid);
            if (doctorManager)
                doctorManager->releasePatient(pid);
            QMessageBox::information(this, "Removed", "Patient removed from the emergency queue. Assigned room and doctor are now available.");
            selectedPatientId = -1;
            refreshQueue();
            emit dataChanged();
        }
        else
        {
            QMessageBox::warning(this, "Error", "Failed to remove patient from the emergency queue.");
        }
    }
}

void EmergencyQueue::viewPatientDetails(int patientID)
{
    if (!priorityQueue || !patientManager)
        return;

    Patient *p = patientManager->findPatientInfo(patientID);

    // Find triage record and 1-based queue position in PriorityQueue
    TriageRecord *triage = nullptr;
    int queuePosition = -1;
    int totalInQueue = priorityQueue->getQueueCount();
    for (int i = 0; i < totalInQueue; ++i)
    {
        TriageRecord *r = priorityQueue->getQueueRecordAt(i);
        if (r && r->patientID == patientID)
        {
            triage = r;
            queuePosition = i + 1;
            break;
        }
    }

    if (!p && !triage)
    {
        QMessageBox::warning(this, "Not Found", "Patient record could not be found.");
        return;
    }

    // Look up assigned room from RoomManager (if available)
    QString assignedRoomStr = "Not Available";
    if (roomManager)
    {
        int rc = roomManager->getRoomCount();
        for (int i = 0; i < rc; ++i)
        {
            Room *rm = roomManager->getRoomAt(i);
            if (rm && rm->status == OCCUPIED && rm->patientID == patientID)
            {
                assignedRoomStr = QString("%1 (Room ID: %2)")
                                      .arg(QString::fromStdString(rm->roomNumber))
                                      .arg(rm->roomID);
                break;
            }
        }
    }

    const QString na = "Not Available";

    QDialog dialog(this);
    dialog.setWindowTitle("Complete Patient Details - ID #" + QString::number(patientID));
    dialog.setMinimumSize(620, 640);
    dialog.resize(660, 700);
    dialog.setStyleSheet("QDialog { background-color: #F7F8FA; }");

    QVBoxLayout *dlgLayout = new QVBoxLayout(&dialog);
    dlgLayout->setSpacing(14);
    dlgLayout->setContentsMargins(18, 18, 18, 18);

    // Prominent Top Header Card (Name, ID, Priority Badge)
    QFrame *topCard = new QFrame();
    topCard->setStyleSheet(
        "QFrame {"
        "background-color: #151D2B;"
        "border-radius: 12px;"
        "border: 1px solid #243247;"
        "}");
    QHBoxLayout *topLayout = new QHBoxLayout(topCard);
    topLayout->setContentsMargins(20, 16, 20, 16);
    topLayout->setSpacing(12);

    QString pName = (p && !p->name.empty()) ? QString::fromStdString(p->name) : na;

    QVBoxLayout *nameCol = new QVBoxLayout();
    nameCol->setSpacing(4);

    QLabel *nameLabel = new QLabel(pName);
    nameLabel->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 20px; font-weight: bold; color: #FFFFFF; border: none; background: transparent;");

    QLabel *idLabel = new QLabel("Patient ID: #" + QString::number(patientID));
    idLabel->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 13px; font-weight: bold; color: #CBD5E1; border: none; background: transparent;");

    nameCol->addWidget(nameLabel);
    nameCol->addWidget(idLabel);
    topLayout->addLayout(nameCol);
    topLayout->addStretch();

    if (triage)
    {
        QLabel *prioBadge = new QLabel(UiHelpers::triagePriorityName(triage->priority));
        prioBadge->setStyleSheet(
            QString(
                "background-color: %1; color: %2; font-weight: bold;"
                "font-size: 13px; padding: 6px 14px; border-radius: 10px; border: none;")
                .arg(UiHelpers::triagePriorityBadgeBg(triage->priority),
                     UiHelpers::triagePriorityColor(triage->priority)));
        topLayout->addWidget(prioBadge);
    }

    dlgLayout->addWidget(topCard);

    // Scrollable Container for the 5 Sections
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setStyleSheet("QScrollArea { background: transparent; border: none; }");

    QWidget *scrollContent = new QWidget();
    scrollContent->setStyleSheet("background: transparent;");
    QVBoxLayout *sectionsLayout = new QVBoxLayout(scrollContent);
    sectionsLayout->setSpacing(12);
    sectionsLayout->setContentsMargins(0, 0, 6, 0);

    auto createSection = [&](const QString &icon, const QString &heading) -> QFormLayout *
    {
        QFrame *card = new QFrame();
        card->setStyleSheet(
            "QFrame {"
            "background-color: #FFFFFF;"
            "border: 1px solid #E2E8F0;"
            "border-radius: 10px;"
            "}");
        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->setSpacing(10);

        QLabel *titleLbl = new QLabel(icon + "  " + heading);
        titleLbl->setStyleSheet(
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "font-size: 14px; font-weight: bold; color: #151D2B;"
            "border: none; background: transparent;");
        cardLayout->addWidget(titleLbl);

        QFrame *sep = new QFrame();
        sep->setFrameShape(QFrame::HLine);
        sep->setStyleSheet("background-color: #E2E8F0; max-height: 1px; border: none;");
        cardLayout->addWidget(sep);

        QFormLayout *form = new QFormLayout();
        form->setSpacing(7);
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        cardLayout->addLayout(form);

        sectionsLayout->addWidget(card);
        return form;
    };

    auto addRowItem = [&](QFormLayout *form, const QString &labelText, const QString &valText,
                          const QString &customColor = QString())
    {
        QLabel *k = new QLabel(labelText);
        k->setStyleSheet(
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "font-size: 12px; font-weight: bold; color: #475569; border: none; background: transparent;");

        bool isNA = (valText == na);
        QString valColor = !customColor.isEmpty() ? customColor : (isNA ? "#94A3B8" : "#0F172A");
        QLabel *v = new QLabel(valText);
        v->setWordWrap(true);
        v->setStyleSheet(
            QString(
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "font-size: 12px; font-weight: %1; color: %2; border: none; background: transparent;")
                .arg(customColor.isEmpty() ? "normal" : "bold", valColor));
        form->addRow(k, v);
    };

    // 1. Patient Information
    QFormLayout *personalForm = createSection("", "1. Patient Information");
    addRowItem(personalForm, "Patient ID:", QString::number(patientID));
    addRowItem(personalForm, "Full Name:", pName);
    addRowItem(personalForm, "Age:", p ? QString::number(p->age) : na);
    addRowItem(personalForm, "Gender:", (p && !p->gender.empty()) ? QString::fromStdString(p->gender) : na);
    addRowItem(personalForm, "Phone Number:", (p && !p->phone.empty()) ? QString::fromStdString(p->phone) : na);
    addRowItem(personalForm, "Address:", (p && !p->address.empty()) ? QString::fromStdString(p->address) : na);

    // 2. Emergency Details
    QFormLayout *emergencyForm = createSection("", "2. Emergency Details");
    addRowItem(emergencyForm, "Emergency Case ID:", na);
    addRowItem(
        emergencyForm, "Triage Priority:",
        triage ? UiHelpers::triagePriorityName(triage->priority) : na,
        triage ? UiHelpers::triagePriorityColor(triage->priority) : QString());
    addRowItem(
        emergencyForm, "Symptoms / Chief Complaint:",
        (triage && !triage->symptoms.empty()) ? QString::fromStdString(triage->symptoms) : na);
    addRowItem(
        emergencyForm, "Emergency Status:",
        triage ? "Waiting in Emergency Queue" : na);
    addRowItem(
        emergencyForm, "Queue Position:",
        (queuePosition > 0) ? QString("#%1 of %2").arg(queuePosition).arg(totalInQueue) : na);
    addRowItem(emergencyForm, "Registration Date & Time:", na);

    // 3. Medical Information
    QFormLayout *medicalForm = createSection("", "3. Medical Information");
    addRowItem(medicalForm, "Medical History:", na);
    addRowItem(medicalForm, "Existing Conditions:", na);
    addRowItem(medicalForm, "Allergies:", na);
    addRowItem(medicalForm, "Current Medication:", na);
    addRowItem(
        medicalForm, "Blood Pressure:",
        triage ? QString("%1/%2 mmHg").arg(triage->bloodPressureSystolic).arg(triage->bloodPressureDiastolic) : na);
    addRowItem(
        medicalForm, "Heart Rate:",
        triage ? QString("%1 bpm").arg(triage->heartRate) : na);
    addRowItem(
        medicalForm, "Body Temperature:",
        triage ? QString("%1 °C").arg(triage->temperature, 0, 'f', 1) : na);
    addRowItem(
        medicalForm, "Respiratory Rate:",
        triage ? QString("%1 breaths/min").arg(triage->respiratoryRate) : na);
    addRowItem(
        medicalForm, "Oxygen Saturation:",
        triage ? QString("%1%").arg(triage->oxygenSaturation) : na);

    // 4. Doctor and Room Assignment
    Doctor *assignedDoc = doctorManager ? doctorManager->findByPatientId(patientID) : nullptr;
    const QString docNameStr = assignedDoc ? QString::fromStdString(assignedDoc->Doc_name) : na;
    const QString docIdStr = assignedDoc ? QString("D%1").arg(assignedDoc->Doc_id, 3, 10, QChar('0')) : na;

    QFormLayout *assignForm = createSection("", "4. Doctor and Room Assignment");
    addRowItem(assignForm, "Assigned Doctor:", docNameStr);
    addRowItem(assignForm, "Doctor ID:", docIdStr);
    addRowItem(assignForm, "Assigned Room:", assignedRoomStr);

    // 5. Treatment Information
    QFormLayout *treatmentForm = createSection("", "5. Treatment Information");
    addRowItem(treatmentForm, "Treatment Information:", na);
    addRowItem(treatmentForm, "Treatment Status:", triage ? "Waiting for Emergency Treatment" : na);

    sectionsLayout->addStretch();
    scrollArea->setWidget(scrollContent);
    dlgLayout->addWidget(scrollArea, 1);

    // Bottom Close button
    QHBoxLayout *footerLayout = new QHBoxLayout();
    footerLayout->addStretch();
    QPushButton *closeBtn = new QPushButton("Close");
    closeBtn->setMinimumHeight(38);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(
        "QPushButton {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #151D2B;"
        "color: #FFFFFF;"
        "font-weight: bold;"
        "padding: 0 24px;"
        "border-radius: 8px;"
        "border: none;"
        "}"
        "QPushButton:hover { background-color: #2563EB; }");
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    footerLayout->addWidget(closeBtn);
    dlgLayout->addLayout(footerLayout);

    dialog.exec();
}

void EmergencyQueue::loadSamplePatients()
{
    Patient *p1 = new Patient{0, "Vannak Kim", 58, "Male", "012888999", "Phnom Penh"};
    int id1 = patientManager->addPatient(p1);
    TriageRecord *r1 = new TriageRecord{id1, "Acute chest pain", 36.8, 138, 90, 55, 22, 85, RESUSCITATION};
    if (!priorityQueue->enqueuePatient(r1))
    {
        delete r1;
        return;
    }

    Patient *p2 = new Patient{0, "Dara Pich", 45, "Male", "011223344", "Kandal"};
    int id2 = patientManager->addPatient(p2);
    TriageRecord *r2 = new TriageRecord{id2, "High fever and shortness of breath", 39.2, 118, 150, 95, 22, 89, EMERGENT};
    if (!priorityQueue->enqueuePatient(r2))
    {
        delete r2;
    }
}
