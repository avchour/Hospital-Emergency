#include "../include/mainwindow.h"
#include "../include/dashboard.h"
#include "../include/patient.h"
#include "../include/emergency.h"
#include "../include/doctor.h"
#include "../include/room.h"
#include "../include/treatment.h"
#include "../include/DatabaseManager.h"

#include <QWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStringList>
#include <QDate>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      dashboardPage(nullptr),
      patientPage(nullptr),
      emergencyQueuePage(nullptr),
      doctorPage(nullptr),
      roomPage(nullptr),
      treatmentPage(nullptr),
      pages(nullptr)
{
    setWindowTitle("Hospital Emergency Management System");
    resize(1400, 850);

    initSampleData();
    setupUI();
}

void MainWindow::initSampleData()
{
    // Register initial core patients
    Patient *p1 = new Patient{0, "Vannak Kim", 58, "Male", "012888999", "Phnom Penh"};
    int id1 = patientManager.addPatient(p1);
    priorityQueue.enqueuePatient(new TriageRecord{
        id1, "Acute myocardial infarction with cardiac arrest", 36.8, 142, 85, 50, 24, 84, RESUSCITATION});

    Patient *p2 = new Patient{0, "Dara Pich", 45, "Male", "011223344", "Kandal"};
    int id2 = patientManager.addPatient(p2);
    priorityQueue.enqueuePatient(new TriageRecord{
        id2, "Severe respiratory distress and cyanosis", 38.5, 118, 155, 95, 22, 89, EMERGENT});

    Patient *p3 = new Patient{0, "Bopha Chann", 29, "Female", "077889900", "Siem Reap"};
    int id3 = patientManager.addPatient(p3);
    priorityQueue.enqueuePatient(new TriageRecord{
        id3, "Uncontrolled bleeding from forearm laceration", 37.2, 98, 110, 72, 18, 97, URGENT});

    Patient *p4 = new Patient{0, "SreyLeak Meas", 62, "Female", "092112233", "Battambang"};
    int id4 = patientManager.addPatient(p4);
    priorityQueue.enqueuePatient(new TriageRecord{
        id4, "Persistent severe abdominal pain with guarding", 37.6, 84, 130, 85, 18, 98, LESS_URGENT});

    Patient *p5 = new Patient{0, "Rathana Heng", 24, "Male", "099445566", "Kampot"};
    int id5 = patientManager.addPatient(p5);
    priorityQueue.enqueuePatient(new TriageRecord{
        id5, "Minor ankle sprain and superficial abrasion", 36.9, 72, 120, 80, 16, 99, NON_URGENT});

    // Initialize Emergency Rooms using RoomManager
    for (int i = 0; i < 10; ++i)
    {
        roomManager.addRoom();
    }

    // Assign existing sample emergency patients to rooms using actual IDs
    roomManager.assignRoom(1, id1, patientManager);
    roomManager.assignRoom(3, id3, patientManager);

    // Seed initial hospital doctors
    doctorManager.seedDefaultDoctors();
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Sidebar
    QWidget *sidebar = new QWidget();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 25, 18, 20);
    sidebarLayout->setSpacing(10);

    // Brand Header
    QWidget *brandWidget = new QWidget();
    QHBoxLayout *brandLayout = new QHBoxLayout(brandWidget);
    brandLayout->setContentsMargins(2, 0, 2, 10);
    brandLayout->setSpacing(12);

    QLabel *logoIcon = new QLabel("+");
    logoIcon->setObjectName("brandIcon");
    logoIcon->setFixedSize(36, 36);
    logoIcon->setAlignment(Qt::AlignCenter);

    QVBoxLayout *brandTextLayout = new QVBoxLayout();
    brandTextLayout->setSpacing(2);

    QLabel *brandTitle = new QLabel("HOSPITAL-EMERGENCY");
    brandTitle->setObjectName("brandTitle");

    QLabel *brandSubtitle = new QLabel("Emergency & Queue System");
    brandSubtitle->setObjectName("brandSubtitle");

    brandTextLayout->addWidget(brandTitle);
    brandTextLayout->addWidget(brandSubtitle);

    brandLayout->addWidget(logoIcon);
    brandLayout->addLayout(brandTextLayout);
    brandLayout->addStretch();

    sidebarLayout->addWidget(brandWidget);

    QLabel *menuLabel = new QLabel("MAIN MENU");
    menuLabel->setObjectName("menuHeading");
    sidebarLayout->addWidget(menuLabel);

    // Pages stack
    pages = new QStackedWidget();

    // 0: Dashboard
    dashboardPage = new Dashboard(
        &patientManager,
        &priorityQueue,
        &roomManager,
        &doctorManager,
        &paymentManager);
    pages->addWidget(dashboardPage);

    // 1: Patient Management
    patientPage = new PatientPage(&patientManager);
    pages->addWidget(patientPage);

    // 2: Emergency Management (Unified Triage + Emergency Queue)
    emergencyQueuePage = new EmergencyQueue(&patientManager, &priorityQueue);
    emergencyQueuePage->setRoomManager(&roomManager);
    emergencyQueuePage->setDoctorManager(&doctorManager);
    emergencyQueuePage->setPaymentManager(&paymentManager);
    pages->addWidget(emergencyQueuePage);

    // 3: Doctor Management
    doctorPage = new DoctorPage(&doctorManager, &patientManager);
    pages->addWidget(doctorPage);

    // 4: Room Management
    roomPage = new RoomPage(&roomManager, &patientManager);
    pages->addWidget(roomPage);

    // 5: Treatment management and treatment history
    treatmentPage = new TreatmentPage(
        &patientManager,
        &priorityQueue,
        &roomManager,
        &doctorManager);
    treatmentPage->setPaymentManager(&paymentManager);
    pages->addWidget(treatmentPage);

    // Dashboard reads the same treatment-history collection as the Treatment page.
    dashboardPage->setTreatmentPage(treatmentPage);

    // Remove related active records before refreshing the other pages.
    connect(patientPage, &PatientPage::patientRemoved, this, [this](int patientId)
            {
        TriageRecord *triage = priorityQueue.removePatient(patientId);
        delete triage;
        roomManager.releasePatient(patientId);
        doctorManager.releasePatient(patientId); });

    // Connect cross-page synchronization so every view stays linked
    connect(patientPage, &PatientPage::dataChanged, this, [this]()
            { refreshAllPages(patientPage); });

    connect(emergencyQueuePage, &EmergencyQueue::dataChanged, this, [this]()
            { refreshAllPages(emergencyQueuePage); });

    connect(emergencyQueuePage, &EmergencyQueue::patientTreated, this,
            [this](int patientId, const QString &patientName, const QString &priorityName,
                   const QString &roomNumber, const QString &doctorName)
            {
                // Admission starts an active operation. History is added only after confirmation.
                if (treatmentPage)
                {
                    treatmentPage->addEmergencyOperation(
                        patientId, patientName, priorityName, roomNumber, doctorName);
                }
            });

    connect(doctorPage, &DoctorPage::dataChanged, this, [this]()
            { refreshAllPages(doctorPage); });

    connect(roomPage, &RoomPage::dataChanged, this, [this]()
            { refreshAllPages(roomPage); });

    connect(treatmentPage, &TreatmentPage::dataChanged, this, [this]()
            { refreshAllPages(treatmentPage); });
    connect(treatmentPage, &TreatmentPage::historyChanged, this, [this]()
            {
        if (dashboardPage)
            dashboardPage->refreshStats(); });

    // Navigation buttons
    QStringList menuItems = {
        "Dashboard",
        "Patient Management",
        "Emergency Management",
        "Doctor Management",
        "Room Management",
        "Treatment Management"};

    navButtons.clear();

    for (int i = 0; i < menuItems.size(); i++)
    {
        QPushButton *button = new QPushButton(menuItems[i]);
        button->setObjectName("navButton");
        button->setCheckable(true);
        button->setMinimumHeight(48);
        button->setCursor(Qt::PointingHandCursor);

        sidebarLayout->addWidget(button);
        navButtons.append(button);

        connect(button, &QPushButton::clicked, this, [this, i]()
                {
            changePage(i);
            setActiveButton(i); });
    }

    sidebarLayout->addStretch();

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(pages);

    pages->setCurrentIndex(0);
    setActiveButton(0);

    DatabaseManager::saveAll(patientManager, doctorManager, roomManager, paymentManager);
}

void MainWindow::refreshAllPages(QWidget *source)
{
    if (dashboardPage && source != dashboardPage)
        dashboardPage->refreshStats();
    if (patientPage && source != patientPage)
        patientPage->refreshTable();
    if (emergencyQueuePage && source != emergencyQueuePage)
        emergencyQueuePage->refreshQueue();
    if (doctorPage && source != doctorPage)
        doctorPage->refreshDoctors();
    if (roomPage && source != roomPage)
        roomPage->refreshAll();
    if (treatmentPage && source != treatmentPage)
        treatmentPage->refreshQueue();

    DatabaseManager::saveAll(patientManager, doctorManager, roomManager, paymentManager);
}

void MainWindow::changePage(int index)
{
    if (!pages || index < 0 || index >= pages->count())
        return;

    pages->setCurrentIndex(index);

    // Dynamic data refresh on page arrival
    switch (index)
    {
    case 0:
        if (dashboardPage)
            dashboardPage->refreshStats();
        break;
    case 1:
        if (patientPage)
            patientPage->refreshTable();
        break;
    case 2:
        if (emergencyQueuePage)
            emergencyQueuePage->refreshQueue();
        break;
    case 3:
        if (doctorPage)
            doctorPage->refreshDoctors();
        break;
    case 4:
        if (roomPage)
            roomPage->refreshAll();
        break;
    case 5:
        if (treatmentPage)
            treatmentPage->refreshQueue();
        break;
    }
}

void MainWindow::setActiveButton(int activeIndex)
{
    for (int i = 0; i < navButtons.size(); i++)
    {
        navButtons[i]->setChecked(i == activeIndex);
    }
}
