#include "../include/dashboard.h"
#include "../include/UiHelpers.h"
#include "../../include/PatientManager.h"
#include "../../include/PriorityQueue.h"
#include "../../include/RoomManager.h"
#include "../../include/DoctorManager.h"
#include "../../include/PaymentManager.h"
#include "../../model/triage.h"
#include "../include/treatment.h"

#include <QAbstractItemView>
#include <QColor>
#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVector>

namespace
{
    constexpr int EMERGENCY_PRICE_PER_CASE = 1000;
}

// ==========================================================
// 📊 CUSTOM DONUT CHART - FIVE TRIAGE PRIORITIES
// ==========================================================

class PriorityDonutChart : public QWidget
{
public:
    explicit PriorityDonutChart(
        const QVector<int> &counts,
        QWidget *parent = nullptr)
        : QWidget(parent), priorityCounts(counts)
    {
        setMinimumSize(190, 190);
        setMaximumSize(240, 240);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setCounts(const QVector<int> &counts)
    {
        priorityCounts = counts;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const TriagePriority priorities[5] = {
            RESUSCITATION, EMERGENT, URGENT, LESS_URGENT, NON_URGENT};

        int total = 0;
        int lastNonZero = -1;
        for (int i = 0; i < priorityCounts.size(); i++)
        {
            total += priorityCounts[i];
            if (priorityCounts[i] > 0)
                lastNonZero = i;
        }

        // Use almost the full widget canvas; keep only a small anti-clipping inset.
        const qreal diameter = qMax(0.0, qMin(width(), height()) - 8.0);
        QRectF chartRect(
            (width() - diameter) / 2.0,
            (height() - diameter) / 2.0,
            diameter,
            diameter);

        if (total == 0)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor("#E2E8F0"));
            painter.drawEllipse(chartRect);

            const qreal holeDiameter = chartRect.width() * 0.50;
            QRectF holeRect(
                chartRect.center().x() - holeDiameter / 2.0,
                chartRect.center().y() - holeDiameter / 2.0,
                holeDiameter,
                holeDiameter);
            painter.setBrush(Qt::white);
            painter.drawEllipse(holeRect);

            painter.setPen(QColor("#64748B"));
            QFont emptyFont = painter.font();
            emptyFont.setPointSize(10);
            emptyFont.setBold(true);
            painter.setFont(emptyFont);
            painter.drawText(holeRect, Qt::AlignCenter, "0 Patients");
            return;
        }

        const int fullCircle = 360 * 16;
        int startAngle = 90 * 16;
        int accumulatedSpan = 0;
        for (int i = 0; i < priorityCounts.size(); i++)
        {
            if (priorityCounts[i] == 0)
                continue;

            const int spanAngle = (i == lastNonZero)
                                      ? (fullCircle - accumulatedSpan)
                                      : (priorityCounts[i] * fullCircle) / total;

            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(UiHelpers::triagePriorityColor(priorities[i % 5])));
            painter.drawPie(chartRect, startAngle, spanAngle);

            startAngle += spanAngle;
            accumulatedSpan += spanAngle;
        }

        const qreal holeDiameter = chartRect.width() * 0.50;
        QRectF holeRect(
            chartRect.center().x() - holeDiameter / 2.0,
            chartRect.center().y() - holeDiameter / 2.0,
            holeDiameter,
            holeDiameter);

        painter.setBrush(Qt::white);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(holeRect);

        painter.setPen(QColor("#0F172A"));
        QFont centerValFont = painter.font();
        centerValFont.setPointSize(16);
        centerValFont.setBold(true);
        painter.setFont(centerValFont);

        QRectF textRect(holeRect.left(), holeRect.top() - 8, holeRect.width(), holeRect.height() / 2);
        painter.drawText(textRect, Qt::AlignBottom | Qt::AlignHCenter, QString::number(total));

        painter.setPen(QColor("#64748B"));
        QFont centerSubFont = painter.font();
        centerSubFont.setPointSize(9);
        centerSubFont.setBold(false);
        painter.setFont(centerSubFont);
        QRectF subRect(holeRect.left(), holeRect.center().y(), holeRect.width(), holeRect.height() / 2);
        painter.drawText(subRect, Qt::AlignTop | Qt::AlignHCenter, "In Queue");
    }

private:
    QVector<int> priorityCounts;
};

static QFrame *createPanel(const QString &title, QVBoxLayout *&contentLayout)
{
    QFrame *panel = new QFrame();
    panel->setObjectName("contentPanel");

    contentLayout = new QVBoxLayout(panel);
    contentLayout->setContentsMargins(20, 18, 20, 18);
    contentLayout->setSpacing(14);

    QLabel *heading = new QLabel(title);
    heading->setObjectName("sectionTitle");
    heading->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 18px; font-weight: bold; color: #172554;");
    contentLayout->addWidget(heading);

    return panel;
}

static QFrame *createStatCard(
    const QString &title,
    const QString &description,
    QLabel *&valRef,
    QLabel **descRef = nullptr)
{
    QFrame *card = new QFrame();
    card->setObjectName("dashboardCard");
    card->setMinimumHeight(136);
    card->setStyleSheet(
        "QFrame {"
        "background-color: white;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 8px;"
        "padding: 12px;"
        "}");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 15, 18, 15);
    layout->setSpacing(7);

    QLabel *titleLabel = new QLabel(title);
    titleLabel->setObjectName("dashboardStatTitle");
    titleLabel->setWordWrap(true);
    titleLabel->setStyleSheet(
        "QLabel { background: transparent; border: none; padding: 0px;"
        "font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 14px;"
        "color: #64748B; font-weight: bold; }");

    valRef = new QLabel("0");
    valRef->setObjectName("dashboardStatValue");
    valRef->setStyleSheet(
        "QLabel { background: transparent; border: none; padding: 0px;"
        "font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 28px;"
        "font-weight: bold; color: #172554; }");

    QLabel *descriptionLabel = new QLabel(description);
    descriptionLabel->setObjectName("dashboardStatDescription");
    descriptionLabel->setWordWrap(true);
    descriptionLabel->setStyleSheet(
        "QLabel { background: transparent; border: none; padding: 0px;"
        "font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 12px;"
        "color: #64748B; }");
    if (descRef)
        *descRef = descriptionLabel;

    layout->addWidget(titleLabel);
    layout->addWidget(valRef);
    layout->addWidget(descriptionLabel);
    layout->addStretch();

    return card;
}

Dashboard::Dashboard(
    PatientManager *mgr,
    PriorityQueue *pq,
    RoomManager *roomMgr,
    DoctorManager *doctorMgr,
    PaymentManager *paymentMgr,
    QWidget *parent)
    : QWidget(parent),
      patientManager(mgr),
      priorityQueue(pq),
      roomManager(roomMgr),
      doctorManager(doctorMgr),
      paymentManager(paymentMgr),
      treatmentPage(nullptr),
      totalPatientsVal(nullptr),
      availableDoctorsVal(nullptr),
      availableRoomsVal(nullptr),
      completedEmergencyVal(nullptr),
      availableRoomsDesc(nullptr),
      completedEmergencyDesc(nullptr),
      donutChart(nullptr),
      queueTable(nullptr),
      treatmentHistoryTable(nullptr),
      revenuePriceVal(nullptr),
      revenueTotalVal(nullptr),
      revenueCaseCountVal(nullptr),
      revenueTable(nullptr),
      viewRevenueReportBtn(nullptr)
{
    for (int i = 0; i < 5; i++)
        priorityCountLabels[i] = nullptr;

    setupUI();
    refreshStats();
}

void Dashboard::setupUI()
{
    setObjectName("dashboardPage");

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setObjectName("dashboardScroll");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setLayoutDirection(Qt::LeftToRight);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->viewport()->setAutoFillBackground(false);

    if (scrollArea->verticalScrollBar())
    {
        scrollArea->verticalScrollBar()->setSingleStep(20);
    }

    QWidget *container = new QWidget();
    container->setObjectName("dashboardContainer");
    container->setMinimumHeight(1020);
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(24, 20, 24, 24);
    mainLayout->setSpacing(20);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QVBoxLayout *headingLayout = new QVBoxLayout();

    QLabel *welcome = new QLabel("Welcome, Hospital Administrator");
    welcome->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 24px; font-weight: bold; color: #172554;");

    QLabel *subtitle = new QLabel("Emergency Management System  |  Real-Time Overview");
    subtitle->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 14px; color: #64748B;");

    headingLayout->addWidget(welcome);
    headingLayout->addWidget(subtitle);
    headerLayout->addLayout(headingLayout);
    headerLayout->addStretch();

    mainLayout->addLayout(headerLayout);

    // 4 Stat Cards
    QGridLayout *cardLayout = new QGridLayout();
    cardLayout->setSpacing(14);

    cardLayout->addWidget(createStatCard(
                              "Registered Patients", "Total patient records", totalPatientsVal),
                          0, 0);
    cardLayout->addWidget(createStatCard(
                              "Available Doctors", "Doctors ready to receive a patient", availableDoctorsVal),
                          0, 1);
    cardLayout->addWidget(createStatCard(
                              "Available Rooms", "Available / total rooms", availableRoomsVal, &availableRoomsDesc),
                          0, 2);
    cardLayout->addWidget(createStatCard(
                              "Emergency Cases Processed", "Cases moved to clinical history",
                              completedEmergencyVal, &completedEmergencyDesc),
                          0, 3);

    for (int col = 0; col < 4; col++)
        cardLayout->setColumnStretch(col, 1);

    mainLayout->addLayout(cardLayout);

    // Middle Section: Donut chart & legend
    QHBoxLayout *middleLayout = new QHBoxLayout();
    middleLayout->setSpacing(14);
//fix margin
    QVBoxLayout *emergencyLayout = nullptr;
    QFrame *emergencyPanel = createPanel( "Emergency Priority Distribution", emergencyLayout);

    emergencyLayout->setSpacing(10);
    // Chart and legend layout
    QHBoxLayout *chartLayout = new QHBoxLayout();
    chartLayout->setContentsMargins(40, 40, 0, 0);
    chartLayout->setSpacing(20);

    donutChart = new PriorityDonutChart({0, 0, 0, 0, 0});
    donutChart->setFixedSize(180, 180);

    QVBoxLayout *legendLayout = new QVBoxLayout();
    legendLayout->setContentsMargins(40, 0, 0, 0);
    legendLayout->setSpacing(12);

    // Keep your existing priorities array and for loop here.
    const TriagePriority priorities[5] = {
        RESUSCITATION, EMERGENT, URGENT, LESS_URGENT, NON_URGENT};

    for (int i = 0; i < 5; i++)
    {
        QHBoxLayout *row = new QHBoxLayout();

        QLabel *dot = new QLabel();
        dot->setFixedSize(12, 12);
        dot->setStyleSheet(
            QString("background-color: %1; border-radius: 6px;")
                .arg(UiHelpers::triagePriorityColor(priorities[i])));

        QLabel *lbl = new QLabel(
            QString("%1 (Level %2)")
                .arg(UiHelpers::triagePriorityName(priorities[i]))
                .arg(i + 1));
        lbl->setStyleSheet(
            "font-size: 13px; color: #334155; font-weight: 500;");

        priorityCountLabels[i] = new QLabel("0");
        priorityCountLabels[i]->setStyleSheet(
            "font-size: 14px; font-weight: bold; color: #0F172A;");

        row->addWidget(dot);
        row->addWidget(lbl, 1);
        row->addWidget(priorityCountLabels[i]);

        legendLayout->addLayout(row);
    }
    // Add chart and legend ONCE.
    chartLayout->addWidget(donutChart, 0, Qt::AlignCenter);
    chartLayout->addLayout(legendLayout, 1);
    chartLayout->addStretch(1);

    emergencyLayout->addLayout(chartLayout);
    emergencyLayout->addStretch(1);
    middleLayout->setContentsMargins(0, 0, 0, 0);
    middleLayout->setSpacing(14);

    middleLayout->addWidget(emergencyPanel, 3);
    // Emergency Revenue Panel
    QVBoxLayout *revenueLayout = nullptr;
    QFrame *revenuePanel = createPanel("Emergency Revenue", revenueLayout);

    QHBoxLayout *revMetricsLayout = new QHBoxLayout();
    revMetricsLayout->setSpacing(10);

    // Fixed Service Price Card
    QFrame *priceCard = new QFrame();
    priceCard->setStyleSheet(
        "QFrame {"
        "background-color: #F8FAFC;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 6px;"
        "padding: 6px;"
        "}");
    QVBoxLayout *priceCardLayout = new QVBoxLayout(priceCard);
    priceCardLayout->setContentsMargins(10, 8, 10, 8);
    priceCardLayout->setSpacing(2);

    QLabel *priceTitle = new QLabel("Service Price");
    priceTitle->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 11px; font-weight: bold; color: #64748B; border: none;");

    revenuePriceVal = new QLabel("$1,000");
    revenuePriceVal->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 18px; font-weight: bold; color: #172554; border: none;");

    QLabel *priceSub = new QLabel("Fixed per emergency case");
    priceSub->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 10px; color: #94A3B8; border: none;");

    priceCardLayout->addWidget(priceTitle);
    priceCardLayout->addWidget(revenuePriceVal);
    priceCardLayout->addWidget(priceSub);

    // Total Emergency Revenue Card
    QFrame *totalCard = new QFrame();
    totalCard->setStyleSheet(
        "QFrame {"
        "background-color: #F0FDF4;"
        "border: 1px solid #BBF7D0;"
        "border-radius: 6px;"
        "padding: 6px;"
        "}");
    QVBoxLayout *totalCardLayout = new QVBoxLayout(totalCard);
    totalCardLayout->setContentsMargins(10, 8, 10, 8);
    totalCardLayout->setSpacing(2);

    QLabel *totalTitle = new QLabel("Total Emergency Revenue");
    totalTitle->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 11px; font-weight: bold; color: #15803D; border: none;");

    revenueTotalVal = new QLabel("$0");
    revenueTotalVal->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 18px; font-weight: bold; color: #166534; border: none;");

    revenueCaseCountVal = new QLabel("0 cases at $1,000");
    revenueCaseCountVal->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 10px; color: #15803D; border: none;");

    totalCardLayout->addWidget(totalTitle);
    totalCardLayout->addWidget(revenueTotalVal);
    totalCardLayout->addWidget(revenueCaseCountVal);

    revMetricsLayout->addWidget(priceCard);
    revMetricsLayout->addWidget(totalCard);
    revenueLayout->addLayout(revMetricsLayout);

    // Emergency Cases & Revenue Table
    revenueTable = new QTableWidget();
    revenueTable->setColumnCount(3);
    revenueTable->setHorizontalHeaderLabels({"Case ID", "Patient Name", "Price"});
    revenueTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    revenueTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    revenueTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    revenueTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    revenueTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    revenueTable->verticalHeader()->setVisible(false);
    revenueTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    revenueTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    revenueTable->setMinimumHeight(170);
    revenueTable->setMaximumHeight(220);
    revenueTable->setStyleSheet(
        "QTableWidget {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: white; border: 1px solid #E2E8F0; border-radius: 6px;"
        "}"
        "QHeaderView::section {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #475569; font-weight: bold; padding: 5px;"
        "border: none; border-bottom: 1px solid #E2E8F0;"
        "}");
    revenueLayout->addWidget(revenueTable);

    // View Revenue Report Button
    viewRevenueReportBtn = new QPushButton("View Revenue Report");
    viewRevenueReportBtn->setMinimumHeight(38);
    viewRevenueReportBtn->setCursor(Qt::PointingHandCursor);
    viewRevenueReportBtn->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 6, "6px 14px"));

    connect(viewRevenueReportBtn, &QPushButton::clicked, this, [this]()
            {
        QLocale loc(QLocale::English);

        QDialog dialog(this);
        dialog.setWindowTitle("Revenue & Payment History Report");
        dialog.resize(820, 480);

        QVBoxLayout *dlgLayout = new QVBoxLayout(&dialog);
        dlgLayout->setContentsMargins(18, 18, 18, 18);
        dlgLayout->setSpacing(12);

        QLabel *titleLbl = new QLabel("Completed Payment History Report");
        QFont titleFont = titleLbl->font();
        titleFont.setPointSize(14);
        titleFont.setBold(true);
        titleLbl->setFont(titleFont);
        titleLbl->setStyleSheet("color: #0F172A;");
        dlgLayout->addWidget(titleLbl);

        QTableWidget *reportTable = new QTableWidget();
        reportTable->setColumnCount(8);
        reportTable->setHorizontalHeaderLabels({
            "Payment ID", "Patient ID", "Patient Name", "Service", "Method", "Date", "Amount", "Status"
        });
        UiHelpers::configureSmoothTable(reportTable, true);
        reportTable->setStyleSheet(UiHelpers::tableStyle(8, true));
        reportTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        reportTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        reportTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        reportTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
        reportTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        reportTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
        reportTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
        reportTable->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);

        int paidCount = 0;
        double totalPaidRevenue = 0.0;

        if (paymentManager)
        {
            paymentManager->loadFromFile();
            const int totalRecords = paymentManager->count();
            for (int i = 0; i < totalRecords; ++i)
            {
                Payment *p = paymentManager->getAt(i);
                if (!p || !p->isPaid)
                    continue;

                ++paidCount;
                totalPaidRevenue += p->amount;

                QString patientName;
                if (!p->patientName.empty() && p->patientName != "Unknown")
                {
                    patientName = QString::fromStdString(p->patientName);
                }
                else
                {
                    Patient *activePatient = patientManager ? patientManager->findPatientInfo(p->patientId) : nullptr;
                    patientName = activePatient
                        ? QString::fromStdString(activePatient->name)
                        : QString("Patient #%1 (Discharged/Removed)").arg(p->patientId);
                }

                const int row = reportTable->rowCount();
                reportTable->insertRow(row);

                QTableWidgetItem *payIdItem = new QTableWidgetItem(QString("#%1").arg(p->pay_id));
                payIdItem->setTextAlignment(Qt::AlignCenter);
                reportTable->setItem(row, 0, payIdItem);

                QTableWidgetItem *patIdItem = new QTableWidgetItem(QString::number(p->patientId));
                patIdItem->setTextAlignment(Qt::AlignCenter);
                reportTable->setItem(row, 1, patIdItem);

                reportTable->setItem(row, 2, new QTableWidgetItem(patientName));
                reportTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(p->service)));
                reportTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(p->method)));
                reportTable->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(p->date)));

                QTableWidgetItem *amtItem = new QTableWidgetItem(QString("$%1").arg(loc.toString(p->amount, 'f', 2)));
                amtItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                amtItem->setForeground(QColor("#166534"));
                QFont amtFont = amtItem->font();
                amtFont.setBold(true);
                amtItem->setFont(amtFont);
                reportTable->setItem(row, 6, amtItem);

                QTableWidgetItem *statusItem = new QTableWidgetItem("Paid");
                statusItem->setTextAlignment(Qt::AlignCenter);
                statusItem->setForeground(QColor("#15803D"));
                reportTable->setItem(row, 7, statusItem);
            }
        }

        QLabel *summaryLbl = new QLabel(
            QString("<b>Completed Transactions:</b> %1 &nbsp;&nbsp;|&nbsp;&nbsp; "
                    "<b>Total Paid Revenue:</b> <span style='color: #166534;'>$%2</span>"
                    "<br><span style='color: #64748B; font-size: 11px;'>"
                    "Source: PaymentManager completed payment records (persists even when 0 active patients exist).</span>")
                .arg(paidCount)
                .arg(loc.toString(totalPaidRevenue, 'f', 2))
        );
        summaryLbl->setTextFormat(Qt::RichText);
        dlgLayout->addWidget(summaryLbl);
        dlgLayout->addWidget(reportTable, 1);

        QHBoxLayout *btnLayout = new QHBoxLayout();
        btnLayout->addStretch();
        QPushButton *closeBtn = new QPushButton("Close");
        closeBtn->setMinimumHeight(34);
        closeBtn->setCursor(Qt::PointingHandCursor);
        closeBtn->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 6, "6px 18px"));
        connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
        btnLayout->addWidget(closeBtn);
        dlgLayout->addLayout(btnLayout);

        dialog.exec(); });

    revenueLayout->addWidget(viewRevenueReportBtn);
    revenueLayout->addStretch();
    middleLayout->addWidget(revenuePanel, 2);

    mainLayout->addLayout(middleLayout);

    // Bottom Section: Priority Emergency Queue preview table
    QVBoxLayout *queueLayout = nullptr;
    QFrame *queuePanel = createPanel("High-Priority Emergency Queue (Live)", queueLayout);

    queueTable = new QTableWidget();
    queueTable->setColumnCount(5);
    queueTable->setHorizontalHeaderLabels({"Priority", "Patient ID", "Name", "Age", "Symptoms"});
    queueTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    queueTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    queueTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    queueTable->verticalHeader()->setVisible(false);
    queueTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    queueTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    queueTable->setMinimumHeight(220);
    queueTable->setMaximumHeight(320);
    queueTable->setStyleSheet(
        "QTableWidget {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: white; border: 1px solid #E2E8F0; border-radius: 8px;"
        "}"
        "QHeaderView::section {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #475569; font-weight: bold; padding: 6px;"
        "border: none; border-bottom: 1px solid #E2E8F0;"
        "}");

    queueLayout->addWidget(queueTable);
    mainLayout->addWidget(queuePanel);

    // Completed emergency cases, shared with the Treatment Management history.
    QVBoxLayout *historyLayout = nullptr;
    QFrame *historyPanel = createPanel("Emergency Treatment History", historyLayout);

    treatmentHistoryTable = new QTableWidget();
    treatmentHistoryTable->setColumnCount(5);
    treatmentHistoryTable->setHorizontalHeaderLabels({"Time", "Patient ID", "Patient Name", "Priority / Type", "Clinical Outcome"});
    treatmentHistoryTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    treatmentHistoryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    treatmentHistoryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    treatmentHistoryTable->verticalHeader()->setVisible(false);
    treatmentHistoryTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    treatmentHistoryTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    treatmentHistoryTable->setMinimumHeight(150);
    treatmentHistoryTable->setMaximumHeight(220);
    treatmentHistoryTable->setStyleSheet(UiHelpers::tableStyle(8, true));
    historyLayout->addWidget(treatmentHistoryTable);
    mainLayout->addWidget(historyPanel);
    mainLayout->addStretch();

    scrollArea->setWidget(container);
    rootLayout->addWidget(scrollArea);
}

void Dashboard::setTreatmentPage(TreatmentPage *page)
{
    treatmentPage = page;
    refreshStats();
}

void Dashboard::setPaymentManager(PaymentManager *mgr)
{
    paymentManager = mgr;
    refreshStats();
}

void Dashboard::refreshStats()
{
    const int totalRegistered = patientManager ? patientManager->getPatientCount() : 0;

    int availableDoctors = 0;
    if (doctorManager)
    {
        for (int i = 0; i < doctorManager->count(); ++i)
        {
            Doctor *doctor = doctorManager->getAt(i);
            if (doctor && doctorManager->isAvailableNow(*doctor))
                ++availableDoctors;
        }
    }

    const int totalRooms = roomManager ? roomManager->getRoomCount() : 0;
    const int availableRooms = roomManager ? roomManager->getAvailableCount() : 0;

    int completedEmergencyCount = 0;
    if (treatmentPage)
    {
        const QVector<TreatmentLog> &history = treatmentPage->getTreatmentHistory();
        for (const TreatmentLog &log : history)
        {
            if (log.serviceType.startsWith("Emergency", Qt::CaseInsensitive))
                ++completedEmergencyCount;
        }
    }

    if (totalPatientsVal)
        totalPatientsVal->setText(QString::number(totalRegistered));

    if (availableDoctorsVal)
        availableDoctorsVal->setText(QString::number(availableDoctors));

    if (availableRoomsVal)
        availableRoomsVal->setText(QString("%1 / %2").arg(availableRooms).arg(totalRooms));

    if (availableRoomsDesc)
        availableRoomsDesc->setText(QString("%1 rooms currently occupied")
                                        .arg(roomManager ? roomManager->getOccupiedCount() : 0));

    if (completedEmergencyVal)
        completedEmergencyVal->setText(QString::number(completedEmergencyCount));

    if (completedEmergencyDesc)
        completedEmergencyDesc->setText("Emergency cases moved to clinical history");

    if (treatmentHistoryTable)
    {
        treatmentHistoryTable->setRowCount(0);
        if (treatmentPage)
        {
            const QVector<TreatmentLog> &history = treatmentPage->getTreatmentHistory();
            int shown = 0;
            for (int i = history.size() - 1; i >= 0 && shown < 8; --i)
            {
                const TreatmentLog &log = history[i];
                if (!log.serviceType.startsWith("Emergency", Qt::CaseInsensitive))
                    continue;

                const int row = treatmentHistoryTable->rowCount();
                treatmentHistoryTable->insertRow(row);
                treatmentHistoryTable->setItem(row, 0, new QTableWidgetItem(log.timestamp));
                treatmentHistoryTable->setItem(row, 1, new QTableWidgetItem(QString::number(log.patientId)));
                treatmentHistoryTable->setItem(row, 2, new QTableWidgetItem(log.patientName));
                treatmentHistoryTable->setItem(row, 3, new QTableWidgetItem(log.serviceType));
                treatmentHistoryTable->setItem(row, 4, new QTableWidgetItem(log.outcome));
                ++shown;
            }
        }
    }

    // Donut chart & legend
    std::array<int, 5> pCounts = {0, 0, 0, 0, 0};
    if (priorityQueue)
        pCounts = priorityQueue->getPriorityCounts();

    QVector<int> countsVec = {pCounts[0], pCounts[1], pCounts[2], pCounts[3], pCounts[4]};

    if (donutChart)
        donutChart->setCounts(countsVec);

    for (int i = 0; i < 5; i++)
    {
        if (priorityCountLabels[i])
            priorityCountLabels[i]->setText(QString::number(pCounts[i]));
    }

    // Queue preview table
    if (queueTable && priorityQueue && patientManager)
    {
        queueTable->setRowCount(0);
        int previewCount = priorityQueue->getQueueCount();

        for (int i = 0; i < previewCount; i++)
        {
            TriageRecord *tr = priorityQueue->getQueueRecordAt(i);
            if (!tr)
                continue;

            Patient *p = patientManager->findPatientInfo(tr->patientID);
            int row = queueTable->rowCount();
            queueTable->insertRow(row);

            const QString pName = QString("%1 (%2)")
                                      .arg(UiHelpers::triagePriorityName(tr->priority))
                                      .arg(static_cast<int>(tr->priority));

            QTableWidgetItem *pItem = new QTableWidgetItem(pName);
            QFont f = pItem->font();
            f.setBold(true);
            pItem->setFont(f);
            pItem->setForeground(QColor(UiHelpers::triagePriorityColor(tr->priority)));

            queueTable->setItem(row, 0, pItem);
            queueTable->setItem(row, 1, new QTableWidgetItem(QString::number(tr->patientID)));
            queueTable->setItem(row, 2, new QTableWidgetItem(p ? QString::fromStdString(p->name) : "Unknown"));
            queueTable->setItem(row, 3, new QTableWidgetItem(p ? QString::number(p->age) : "-"));
            queueTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(tr->symptoms)));
        }
    }

    // Total Emergency Revenue strictly from treated/paid emergency patients in PaymentManager
    int completedCases = 0;
    double totalRevenue = 0.0;
    if (paymentManager)
    {
        paymentManager->loadFromFile();
        for (int i = 0; i < paymentManager->count(); ++i)
        {
            Payment *p = paymentManager->getAt(i);
            if (p && p->isPaid && (p->service == "Emergency" || p->service.rfind("Emergency", 0) == 0))
            {
                ++completedCases;
                totalRevenue += p->amount;
            }
        }
    }

    QLocale locale(QLocale::English);
    if (revenuePriceVal)
    {
        revenuePriceVal->setText(QString("$%1").arg(locale.toString(EMERGENCY_PRICE_PER_CASE)));
    }
    if (revenueTotalVal)
    {
        revenueTotalVal->setText(QString("$%1").arg(locale.toString(static_cast<long long>(qRound64(totalRevenue)))));
    }
    if (revenueCaseCountVal)
    {
        revenueCaseCountVal->setText(QString("%1 %2 at $%3 fixed")
                                         .arg(completedCases)
                                         .arg(completedCases == 1 ? "case" : "cases")
                                         .arg(locale.toString(EMERGENCY_PRICE_PER_CASE)));
    }

    // Mini table below Total Emergency Revenue: currently waiting emergency patients (not treated yet)
    if (revenueTable)
    {
        revenueTable->setRowCount(0);
        const int waitingEmergency = priorityQueue ? priorityQueue->getQueueCount() : 0;
        for (int i = 0; i < waitingEmergency; ++i)
        {
            TriageRecord *tr = priorityQueue ? priorityQueue->getQueueRecordAt(i) : nullptr;
            if (!tr)
                continue;

            Patient *p = patientManager ? patientManager->findPatientInfo(tr->patientID) : nullptr;
            const int row = revenueTable->rowCount();
            revenueTable->insertRow(row);

            // Case ID (waiting patient's ID)
            QTableWidgetItem *caseItem = new QTableWidgetItem(QString::number(tr->patientID));
            caseItem->setTextAlignment(Qt::AlignCenter);

            // Patient Name
            const QString patName = p ? QString::fromStdString(p->name) : QString("Patient #%1").arg(tr->patientID);
            QTableWidgetItem *nameItem = new QTableWidgetItem(patName);

            // Price: Fixed $1,000 per case
            QTableWidgetItem *priceItem = new QTableWidgetItem(QString("$%1").arg(locale.toString(EMERGENCY_PRICE_PER_CASE)));
            priceItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            priceItem->setForeground(QColor("#166534"));
            QFont priceFont = priceItem->font();
            priceFont.setBold(true);
            priceItem->setFont(priceFont);

            revenueTable->setItem(row, 0, caseItem);
            revenueTable->setItem(row, 1, nameItem);
            revenueTable->setItem(row, 2, priceItem);
        }
    }
}
