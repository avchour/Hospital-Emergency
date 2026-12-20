#include "../include/mainwindow.h"
#include "../include/dashboard.h"
#include "../include/patient.h"
#include "../include/emergency.h"
#include "../include/doctor.h"
#include "../include/room.h"
#include "../include/treatment.h"
#include "../include/DatabaseManager.h"

#include <QPixmap>
#include <QWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStringList>
#include <QDate>
#include <QIcon>
#include <QSize>
#include <QFile>
#include <QMessageBox>
#include <cstdlib>

using namespace std;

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
    // Load emergency data
    if (QFile::exists("emergency.txt"))
    {
        if (!priorityQueue.loadFromFile(patientManager))
        {
            QMessageBox::critical(this, "Error",
                                  "Cannot load emergency data!");

            std::exit(EXIT_FAILURE);
        }
    }
    else
    {
        if (!priorityQueue.saveToFile())
        {
            QMessageBox::warning(this, "Error",
                                 "Cannot save emergency data!");
        }
    }

    // Save initial room data
    if (!QFile::exists("rooms.txt"))
    {
        if (!roomManager.saveToFile())
        {
            QMessageBox::warning(this, "Error",
                                 "Cannot save room data!");
        }
    }

    // Load doctor data
    if (QFile::exists("doctors.txt"))
    {
        if (!doctorManager.loadFromFile("doctors.txt"))
        {
            QMessageBox::critical(this, "Error",
                                  "Cannot load doctor data!");

            std::exit(EXIT_FAILURE);
        }
    }
    else
    {
        doctorManager.seedDefaultDoctors();

        if (!doctorManager.saveToFile("doctors.txt"))
        {
            QMessageBox::warning(this, "Error",
                                 "Cannot save doctor data!");
        }
    }

    setupUI();
}

void MainWindow::initSampleData()
{
    // Load room data
    bool hasRoomFile = QFile::exists("rooms.txt");

    if (hasRoomFile)
    {
        if (!roomManager.loadFromFile())
        {
            QMessageBox::critical(this, "Error",
                                  "Cannot load room data!");

            std::exit(EXIT_FAILURE);
        }
    }
    else
    {
        for (int i = 0; i < 10; ++i)
        {
            roomManager.addRoom();
        }
    }

    // Load patient data
    if (QFile::exists("patients.txt"))
    {
        if (!patientManager.loadFromFile())
        {
            QMessageBox::critical(this, "Error",
                                  "Cannot load patient data!");

            std::exit(EXIT_FAILURE);
        }

        return;
    }

    // Register initial core patients
    Patient *p1 = new Patient{
        0, "Vannak Kim", 58, "Male",
        "012888999", "Phnom Penh"};

    int id1 = patientManager.addPatient(p1);

    priorityQueue.enqueuePatient(new TriageRecord{
        id1, "Acute myocardial infarction with cardiac arrest",
        36.8, 142, 85, 50, 24, 84, RESUSCITATION});

    Patient *p2 = new Patient{
        0, "Dara Pich", 45, "Male",
        "011223344", "Kandal"};

    int id2 = patientManager.addPatient(p2);

    priorityQueue.enqueuePatient(new TriageRecord{
        id2, "Severe respiratory distress and cyanosis",
        38.5, 118, 155, 95, 22, 89, EMERGENT});

    Patient *p3 = new Patient{
        0, "Bopha Chann", 29, "Female",
        "077889900", "Siem Reap"};

    int id3 = patientManager.addPatient(p3);

    priorityQueue.enqueuePatient(new TriageRecord{
        id3, "Uncontrolled bleeding from forearm laceration",
        37.2, 98, 110, 72, 18, 97, URGENT});

    Patient *p4 = new Patient{
        0, "SreyLeak Meas", 62, "Female",
        "092112233", "Battambang"};

    int id4 = patientManager.addPatient(p4);

    priorityQueue.enqueuePatient(new TriageRecord{
        id4, "Persistent severe abdominal pain with guarding",
        37.6, 84, 130, 85, 18, 98, LESS_URGENT});

    Patient *p5 = new Patient{
        0, "Rathana Heng", 24, "Male",
        "099445566", "Kampot"};

    int id5 = patientManager.addPatient(p5);

    priorityQueue.enqueuePatient(new TriageRecord{
        id5, "Minor ankle sprain and superficial abrasion",
        36.9, 72, 120, 80, 16, 99, NON_URGENT});

    // Assign existing sample emergency patients to rooms
    if (!hasRoomFile)
    {
        roomManager.assignRoom(1, id1, patientManager);
        roomManager.assignRoom(3, id3, patientManager);
    }
}

void MainWindow::setupUI()
{
    // =====================================================
    // CENTRAL WIDGET
    // =====================================================

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");

    setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // =====================================================
    // SIDEBAR
    // =====================================================

    QWidget *sidebar = new QWidget();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);

    sidebarLayout->setContentsMargins(18, 25, 18, 20);
    sidebarLayout->setSpacing(10);

    // Sidebar Header Image
    QLabel *sidebarHeader = new QLabel();

    sidebarHeader->setFixedSize(224, 110);
    sidebarHeader->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QPixmap headerImage(":/images/emergency.png");

    sidebarHeader->setPixmap(
        headerImage.scaled(
            sidebarHeader->size(),
            Qt::IgnoreAspectRatio,
            Qt::SmoothTransformation));

    sidebarLayout->addWidget(sidebarHeader);

    // =====================================================
    // STACKED PAGES
    // =====================================================

    pages = new QStackedWidget();
    pages->setObjectName("mainPages");

    // Dashboard
    dashboardPage = new Dashboard(
        &patientManager,
        &priorityQueue,
        &roomManager,
        &doctorManager,
        &paymentManager);

    pages->addWidget(dashboardPage);

    // Patient Management
    patientPage = new PatientPage(&patientManager);

    pages->addWidget(patientPage);

    // Emergency Management
    emergencyQueuePage = new EmergencyQueue(
        &patientManager,
        &priorityQueue);

    emergencyQueuePage->setRoomManager(&roomManager);
    emergencyQueuePage->setDoctorManager(&doctorManager);
    emergencyQueuePage->setPaymentManager(&paymentManager);

    pages->addWidget(emergencyQueuePage);

    // Doctor Management
    doctorPage = new DoctorPage(
        &doctorManager,
        &patientManager);

    pages->addWidget(doctorPage);

    // Room Management
    roomPage = new RoomPage(
        &roomManager,
        &patientManager);

    pages->addWidget(roomPage);

    // Treatment Management
    treatmentPage = new TreatmentPage(
        &patientManager,
        &priorityQueue,
        &roomManager,
        &doctorManager);

    treatmentPage->setPaymentManager(&paymentManager);

    pages->addWidget(treatmentPage);

    // =====================================================
    // APPLY BACKGROUND TO ALL PAGE WIDGETS
    // =====================================================

    const QString pageBackground = "#F7F8FA";

    const QList<QWidget *> allPages = {
        dashboardPage,
        patientPage,
        emergencyQueuePage,
        doctorPage,
        roomPage,
        treatmentPage};

    for (QWidget *page : allPages)
    {
        if (!page)
            continue;

        // Allow Qt stylesheet background painting
        page->setAttribute(Qt::WA_StyledBackground, true);

        // Ensure the page has the correct background
        page->setStyleSheet(
            QString(
                "background-color: %1;")
                .arg(pageBackground));
    }

    // Also configure the stacked widget background
    pages->setAttribute(Qt::WA_StyledBackground, true);

    pages->setStyleSheet(
        "QStackedWidget#mainPages {"
        "    background-color: #F7F8FA;"
        "    border: none;"
        "}");

    // Dashboard reads the same treatment-history collection
    dashboardPage->setTreatmentPage(treatmentPage);

    // =====================================================
    // CROSS-PAGE SYNCHRONIZATION
    // =====================================================

    connect(
        patientPage,
        &PatientPage::patientRemoved,
        this,
        [this](int patientId)
        {
            TriageRecord *triage =
                priorityQueue.removePatient(patientId);

            delete triage;

            roomManager.releasePatient(patientId);
            doctorManager.releasePatient(patientId);
        });

    connect(
        patientPage,
        &PatientPage::dataChanged,
        this,
        [this]()
        {
            refreshAllPages(patientPage);
        });

    connect(
        emergencyQueuePage,
        &EmergencyQueue::dataChanged,
        this,
        [this]()
        {
            refreshAllPages(emergencyQueuePage);
        });

    connect(
        emergencyQueuePage,
        &EmergencyQueue::patientTreated,
        this,
        [this](
            int patientId,
            const QString &patientName,
            const QString &priorityName,
            const QString &roomNumber,
            const QString &doctorName)
        {
            // Admission starts an active operation.
            // History is added only after confirmation.
            if (treatmentPage)
            {
                treatmentPage->addEmergencyOperation(
                    patientId,
                    patientName,
                    priorityName,
                    roomNumber,
                    doctorName);
            }
        });

    connect(
        doctorPage,
        &DoctorPage::dataChanged,
        this,
        [this]()
        {
            refreshAllPages(doctorPage);
        });

    connect(
        roomPage,
        &RoomPage::dataChanged,
        this,
        [this]()
        {
            refreshAllPages(roomPage);
        });

    connect(
        treatmentPage,
        &TreatmentPage::dataChanged,
        this,
        [this]()
        {
            refreshAllPages(treatmentPage);
        });

    connect(
        treatmentPage,
        &TreatmentPage::historyChanged,
        this,
        [this]()
        {
            if (dashboardPage)
            {
                dashboardPage->refreshStats();
            }
        });

    // =====================================================
    // NAVIGATION BUTTONS
    // =====================================================

    QStringList menuItems = {
        "Dashboard",
        "Patient Management",
        "Emergency Management",
        "Doctor Management",
        "Room Management",
        "Treatment Management"};

    QStringList iconPaths = {
        ":/images/sidedashboard.png",
        ":/images/sidepatient.png",
        ":/images/sideemergency.png",
        ":/images/sidedoctor.png",
        ":/images/sideroom.png",
        ":/images/sidetreatment.png"};

    navButtons.clear();

    for (int i = 0; i < menuItems.size(); i++)
    {
        QPushButton *button = new QPushButton(menuItems[i]);

        button->setIcon(QIcon(iconPaths[i]));
        button->setIconSize(QSize(20, 20));

        button->setObjectName("navButton");
        button->setCheckable(true);
        button->setMinimumHeight(48);
        button->setCursor(Qt::PointingHandCursor);

        sidebarLayout->addWidget(button);

        navButtons.append(button);

        connect(
            button,
            &QPushButton::clicked,
            this,
            [this, i]()
            {
                changePage(i);
                setActiveButton(i);
            });
    }

    sidebarLayout->addStretch();

    // =====================================================
    // ADD WIDGETS TO MAIN LAYOUT
    // =====================================================

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(pages);

    pages->setCurrentIndex(0);

    setActiveButton(0);

    // =====================================================
    // SAVE INITIAL DATA
    // =====================================================

    DatabaseManager::saveAll(
        patientManager,
        doctorManager,
        roomManager,
        paymentManager);
}

void MainWindow::refreshAllPages(QWidget *source)
{
    // Save doctor data
    if (!doctorManager.saveToFile("doctors.txt"))
    {
        QMessageBox::warning(this, "Error",
                             "Cannot save doctor data!");
    }

    // Save room data
    if (!roomManager.saveToFile())
    {
        QMessageBox::warning(this, "Error",
                             "Cannot save room data!");
    }

    // Save emergency data
    if (!priorityQueue.saveToFile())
    {
        QMessageBox::warning(this, "Error",
                             "Cannot save emergency data!");
    }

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

    DatabaseManager::saveAll(
        patientManager,
        doctorManager,
        roomManager,
        paymentManager);
}

void MainWindow::changePage(int index)
{
    if (!pages || index < 0 || index >= pages->count())
        return;

    pages->setCurrentIndex(index);

    // Refresh page data when navigating to a page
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

    default:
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

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (treatmentPage && !treatmentPage->saveTreatmentData())
    {
        QMessageBox::warning(this, "Error",
                             "Cannot save treatment data!");

        event->ignore();
        return;
    }

    event->accept();
}