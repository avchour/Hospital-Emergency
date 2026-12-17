#include "../include/doctor.h"
#include "../include/UiHelpers.h"
#include "../../include/DoctorManager.h"
#include "../../include/PatientManager.h"
#include "../../include/utils.h"
#include "../../model/Doctor.h"
#include "../../model/Patient.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPoint>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSet>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace
{

class PulseSparklineWidget : public QWidget
{
public:
    explicit PulseSparklineWidget(const QColor &lineColor, QWidget *parent = nullptr)
        : QWidget(parent), color(lineColor)
    {
        setFixedSize(92, 42);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QColor stroke = color;
        stroke.setAlpha(95);
        painter.setPen(QPen(stroke, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

        const qreal midY = height() * 0.58;
        QPainterPath path;
        path.moveTo(2, midY);
        path.lineTo(width() * 0.24, midY);
        path.lineTo(width() * 0.34, midY - 7);
        path.lineTo(width() * 0.44, midY + 4);
        path.lineTo(width() * 0.56, 6);
        path.lineTo(width() * 0.68, height() - 5);
        path.lineTo(width() * 0.78, midY);
        path.lineTo(width() - 2, midY);
        painter.drawPath(path);
    }

private:
    QColor color;
};

class DoctorIllustrationWidget : public QWidget
{
public:
    explicit DoctorIllustrationWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(130);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        QRectF bgRect(0, 0, width(), height());
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#F1F5FD"));
        p.drawRoundedRect(bgRect, 10, 10);

        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0 + 10.0;

        // Coat / shoulders
        p.setPen(QPen(QColor("#1E293B"), 2));
        p.setBrush(QColor("#FFFFFF"));
        p.drawRoundedRect(QRectF(cx - 28, cy + 8, 56, 36), 14, 14);

        // Teal medical shirt V-neck
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#93C5FD"));
        QPolygonF shirt;
        shirt << QPointF(cx - 10, cy + 9)
              << QPointF(cx + 10, cy + 9)
              << QPointF(cx, cy + 28);
        p.drawPolygon(shirt);

        // Stethoscope loop
        p.setPen(QPen(QColor("#334155"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(cx - 15, cy + 5, 30, 26), 190 * 16, 160 * 16);

        // Head
        p.setPen(QPen(QColor("#1E293B"), 2));
        p.setBrush(QColor("#FDE68A"));
        p.drawEllipse(QPointF(cx, cy - 12), 16, 16);

        // Hair cap
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#1E293B"));
        p.drawChord(QRectF(cx - 16, cy - 28, 32, 22), 0, 180 * 16);

        // Floating plus badge
        const QPointF badgeCenter(cx + 30, cy - 24);
        p.setBrush(QColor("#2563EB"));
        p.drawEllipse(badgeCenter, 13, 13);
        p.setPen(QPen(Qt::white, 2.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(badgeCenter.x() - 5, badgeCenter.y()),
                   QPointF(badgeCenter.x() + 5, badgeCenter.y()));
        p.drawLine(QPointF(badgeCenter.x(), badgeCenter.y() - 5),
                   QPointF(badgeCenter.x(), badgeCenter.y() + 5));
    }
};

QString statusBadgeBg(const QString &status)
{
    if (status == "Available")
        return "#DCFCE7";
    if (status == "On Duty")
        return "#DBEAFE";
    if (status == "Off Duty")
        return "#475569";
    return "#F1F5F9";
}

QString statusBadgeFg(const QString &status)
{
    if (status == "Available")
        return "#166534";
    if (status == "On Duty")
        return "#1D4ED8";
    if (status == "Off Duty")
        return "#FFFFFF";
    return "#334155";
}

} // namespace

DoctorPage::DoctorPage(DoctorManager *dMgr, PatientManager *pMgr, QWidget *parent)
    : QWidget(parent),
      doctorManager(dMgr),
      patientManager(pMgr),
      dateTimeLabel(nullptr),
      clockTimer(nullptr),
      totalDoctorsValue(nullptr),
      availableValue(nullptr),
      onDutyValue(nullptr),
      specializationsValue(nullptr),
      specializationFilter(nullptr),
      statusFilter(nullptr),
      searchInput(nullptr),
      doctorTable(nullptr),
      addButton(nullptr),
      scheduleButton(nullptr),
      removeButton(nullptr),
      selectionHintLabel(nullptr),
      selectedDoctorId(-1),
      isUpdatingSelection(false)
{
    setupUI();
    refreshDoctors();
}

QString DoctorPage::formatDoctorId(int id)
{
    return QString("D%1").arg(id, 3, 10, QChar('0'));
}

void DoctorPage::setupUI()
{
    setStyleSheet("background-color: #F7F8FA;");

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 18, 20, 18);
    rootLayout->setSpacing(14);

    setupHeader(rootLayout);
    setupSummaryCards(rootLayout);

    QHBoxLayout *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(14);
    setupFilterPanel(contentLayout);
    setupTablePanel(contentLayout);
    rootLayout->addLayout(contentLayout, 1);

    setupQuickActions(rootLayout);

    clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, &DoctorPage::updateDateTime);
    clockTimer->start(1000);
    updateDateTime();

    adjustTableColumns();
}

void DoctorPage::setupHeader(QVBoxLayout *rootLayout)
{
    QFrame *headerCard = new QFrame();
    headerCard->setStyleSheet(
        "QFrame {"
        "background-color: #151D2B;"
        "border-radius: 12px;"
        "border: 1px solid #243247;"
        "}"
    );

    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(22, 16, 22, 16);
    headerLayout->setSpacing(14);

    QLabel *iconBadge = new QLabel("🩺");
    iconBadge->setFixedSize(44, 44);
    iconBadge->setAlignment(Qt::AlignCenter);
    iconBadge->setStyleSheet(
        "background-color: #1D4ED8;"
        "color: #FFFFFF;"
        "font-size: 20px;"
        "font-weight: bold;"
        "border-radius: 10px;"
        "border: none;"
    );

    QVBoxLayout *titleBlock = new QVBoxLayout();
    titleBlock->setSpacing(2);

    QLabel *title = new QLabel("Doctor Management");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #FFFFFF; background: transparent; border: none;");

    QLabel *subtitle = new QLabel("Manage Hospital Doctors and Their Information");
    subtitle->setStyleSheet("font-size: 13px; color: #CBD5E1; background: transparent; border: none;");

    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    dateTimeLabel = new QLabel();
    dateTimeLabel->setStyleSheet(
        "background-color: #202C3D;"
        "color: #E2E8F0;"
        "font-size: 12px;"
        "font-weight: 600;"
        "padding: 8px 14px;"
        "border-radius: 8px;"
        "border: 1px solid #334155;"
    );

    QLabel *onlineBadge = new QLabel("● Online");
    onlineBadge->setStyleSheet(
        "background-color: #064E3B;"
        "color: #4ADE80;"
        "font-size: 12px;"
        "font-weight: bold;"
        "padding: 8px 14px;"
        "border-radius: 8px;"
        "border: 1px solid #15803D;"
    );

    headerLayout->addWidget(iconBadge);
    headerLayout->addLayout(titleBlock);
    headerLayout->addStretch();
    headerLayout->addWidget(dateTimeLabel);
    headerLayout->addWidget(onlineBadge);

    rootLayout->addWidget(headerCard);
}

void DoctorPage::setupSummaryCards(QVBoxLayout *rootLayout)
{
    QHBoxLayout *cardLayout = new QHBoxLayout();
    cardLayout->setSpacing(12);

    auto makeStatCard = [](const QString &titleStr,
                           const QString &iconStr,
                           const QString &cardBg,
                           const QString &borderCol,
                           const QString &iconBg,
                           const QString &accentCol,
                           QLabel *&valueRef) -> QFrame *
    {
        QFrame *card = new QFrame();
        card->setMinimumHeight(88);
        card->setStyleSheet(
            QString(
                "QFrame {"
                "background-color: %1;"
                "border: 1px solid %2;"
                "border-radius: 10px;"
                "}"
            ).arg(cardBg, borderCol)
        );

        QHBoxLayout *layout = new QHBoxLayout(card);
        layout->setContentsMargins(14, 12, 14, 12);
        layout->setSpacing(12);

        QLabel *iconLabel = new QLabel(iconStr);
        iconLabel->setFixedSize(40, 40);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(
            QString(
                "background-color: %1;"
                "color: %2;"
                "font-size: 17px;"
                "font-weight: bold;"
                "border-radius: 10px;"
                "border: none;"
            ).arg(iconBg, accentCol)
        );

        QVBoxLayout *textCol = new QVBoxLayout();
        textCol->setSpacing(2);

        QLabel *titleLbl = new QLabel(titleStr);
        titleLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #334155; background: transparent; border: none;");

        valueRef = new QLabel("0");
        valueRef->setStyleSheet(
            QString("font-size: 24px; font-weight: bold; color: %1; background: transparent; border: none;")
                .arg(accentCol)
        );

        textCol->addWidget(titleLbl);
        textCol->addWidget(valueRef);

        layout->addWidget(iconLabel);
        layout->addLayout(textCol);
        layout->addStretch();
        layout->addWidget(new PulseSparklineWidget(QColor(accentCol)));

        return card;
    };

    cardLayout->addWidget(makeStatCard("Total Doctors", "👤", "#EFF6FF", "#BFDBFE", "#FFFFFF", "#1D4ED8", totalDoctorsValue));
    cardLayout->addWidget(makeStatCard("Available", "✔", "#ECFDF5", "#A7F3D0", "#FFFFFF", "#166534", availableValue));
    cardLayout->addWidget(makeStatCard("On Duty", "⏱", "#FEFCE8", "#FDE68A", "#FFFFFF", "#92400E", onDutyValue));
    cardLayout->addWidget(makeStatCard("Specializations", "💼", "#F5F3FF", "#DDD6FE", "#FFFFFF", "#7C3AED", specializationsValue));

    rootLayout->addLayout(cardLayout);
}

void DoctorPage::setupFilterPanel(QHBoxLayout *contentLayout)
{
    QFrame *filterPanel = new QFrame();
    filterPanel->setFixedWidth(250);
    filterPanel->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QVBoxLayout *panelLayout = new QVBoxLayout(filterPanel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QLabel *filterTitle = new QLabel("▾  Filter Doctors");
    filterTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #151D2B; background: transparent; border: none;");
    panelLayout->addWidget(filterTitle);

    const QString comboStyle =
        "QComboBox {"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 6px 10px;"
        "font-size: 13px;"
        "}"
        "QComboBox:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }"
        "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #0F172A; selection-background-color: #DBEAFE; selection-color: #1E3A8A; }";

    QLabel *specLbl = new QLabel("Specialization");
    specLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #475569; background: transparent; border: none;");
    specializationFilter = new QComboBox();
    specializationFilter->setMinimumHeight(38);
    specializationFilter->setStyleSheet(comboStyle);
    specializationFilter->addItem("All Specializations", "");

    QLabel *statusLbl = new QLabel("Status");
    statusLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #475569; background: transparent; border: none; margin-top: 4px;");
    statusFilter = new QComboBox();
    statusFilter->setMinimumHeight(38);
    statusFilter->setStyleSheet(comboStyle);
    statusFilter->addItem("All Status", "");
    statusFilter->addItem("Available", "Available");
    statusFilter->addItem("On Duty", "On Duty");
    statusFilter->addItem("Off Duty", "Off Duty");

    QHBoxLayout *filterBtns = new QHBoxLayout();
    filterBtns->setSpacing(8);

    QPushButton *applyBtn = new QPushButton("Search");
    applyBtn->setMinimumHeight(36);
    applyBtn->setCursor(Qt::PointingHandCursor);
    applyBtn->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 8, "0 12px"));

    QPushButton *resetBtn = new QPushButton("Reset");
    resetBtn->setMinimumHeight(36);
    resetBtn->setCursor(Qt::PointingHandCursor);
    resetBtn->setStyleSheet(
        "QPushButton {"
        "background-color: #FFFFFF; color: #334155;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 12px; font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: #F1F5F9; }"
    );

    filterBtns->addWidget(applyBtn, 1);
    filterBtns->addWidget(resetBtn, 1);

    connect(applyBtn, &QPushButton::clicked, this, &DoctorPage::displayDoctors);
    connect(resetBtn, &QPushButton::clicked, this, &DoctorPage::resetFilters);
    connect(specializationFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        displayDoctors();
    });
    connect(statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        displayDoctors();
    });

    panelLayout->addWidget(specLbl);
    panelLayout->addWidget(specializationFilter);
    panelLayout->addWidget(statusLbl);
    panelLayout->addWidget(statusFilter);
    panelLayout->addSpacing(4);
    panelLayout->addLayout(filterBtns);
    panelLayout->addStretch();
    panelLayout->addWidget(new DoctorIllustrationWidget());

    contentLayout->addWidget(filterPanel);
}

void DoctorPage::setupTablePanel(QHBoxLayout *contentLayout)
{
    QFrame *tableCard = new QFrame();
    tableCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QVBoxLayout *cardLayout = new QVBoxLayout(tableCard);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(12);

    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->setSpacing(12);

    QLabel *tableTitle = new QLabel("👥  Doctors List");
    tableTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #151D2B; background: transparent; border: none;");

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search doctor...");
    searchInput->setMinimumHeight(36);
    searchInput->setMaximumWidth(280);
    searchInput->setStyleSheet(
        "QLineEdit {"
        "background-color: #F8FAFC; border: 1px solid #CBD5E1; border-radius: 18px;"
        "padding: 0 14px; color: #0F172A;"
        "}"
        "QLineEdit:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }"
    );
    connect(searchInput, &QLineEdit::textChanged, this, &DoctorPage::displayDoctors);

    topBar->addWidget(tableTitle);
    topBar->addStretch();
    topBar->addWidget(searchInput);
    cardLayout->addLayout(topBar);

    doctorTable = new QTableWidget();
    doctorTable->setColumnCount(7);
    doctorTable->setHorizontalHeaderLabels({
        "☐", "Doctor ID", "Full Name", "Specialization", "Phone", "Status", "Action"
    });
    doctorTable->horizontalHeader()->setMinimumSectionSize(50);
    UiHelpers::configureSmoothTable(doctorTable, false);
    connect(doctorTable, &QTableWidget::cellClicked, this, &DoctorPage::selectDoctorFromRow);
    doctorTable->verticalHeader()->setDefaultSectionSize(48);
    doctorTable->setStyleSheet(
        "QTableWidget {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 8px;"
        "gridline-color: #F1F5F9;"
        "color: #1E293B;"
        "}"
        "QHeaderView::section {"
        "background-color: #151D2B;"
        "color: #FFFFFF;"
        "font-weight: bold;"
        "padding: 10px 8px;"
        "border: none;"
        "}"
    );

    cardLayout->addWidget(doctorTable, 1);
    contentLayout->addWidget(tableCard, 1);
}

void DoctorPage::setupQuickActions(QVBoxLayout *rootLayout)
{
    QFrame *actionBar = new QFrame();
    actionBar->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QHBoxLayout *barLayout = new QHBoxLayout(actionBar);
    barLayout->setContentsMargins(16, 12, 16, 12);
    barLayout->setSpacing(10);

    QLabel *actionTitle = new QLabel("Quick Actions:");
    actionTitle->setStyleSheet("font-size: 13px; font-weight: bold; color: #334155; background: transparent; border: none;");

    addButton = new QPushButton("+ Add New Doctor");
    addButton->setMinimumHeight(38);
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 8, "0 16px"));
    connect(addButton, &QPushButton::clicked, this, &DoctorPage::addDoctor);

    scheduleButton = new QPushButton("Manage Schedule");
    scheduleButton->setMinimumHeight(38);
    scheduleButton->setEnabled(false);
    scheduleButton->setCursor(Qt::PointingHandCursor);
    scheduleButton->setStyleSheet(UiHelpers::buttonStyle("#7C3AED", "#6D28D9", "#5B21B6", 8, "0 16px"));
    connect(scheduleButton, &QPushButton::clicked, this, &DoctorPage::manageSchedule);

    removeButton = new QPushButton("Remove Selected");
    removeButton->setMinimumHeight(38);
    removeButton->setEnabled(false);
    removeButton->setCursor(Qt::PointingHandCursor);
    removeButton->setStyleSheet(UiHelpers::buttonStyle("#DC2626", "#B91C1C", "#991B1B", 8, "0 16px"));
    connect(removeButton, &QPushButton::clicked, this, &DoctorPage::removeSelectedDoctor);

    selectionHintLabel = new QLabel("ℹ  Select a doctor to view or edit details.");
    selectionHintLabel->setStyleSheet("font-size: 12px; color: #64748B; background: transparent; border: none;");

    barLayout->addWidget(actionTitle);
    barLayout->addWidget(addButton);
    barLayout->addWidget(scheduleButton);
    barLayout->addWidget(removeButton);
    barLayout->addStretch();
    barLayout->addWidget(selectionHintLabel);

    rootLayout->addWidget(actionBar);
}

void DoctorPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    adjustTableColumns();
}

void DoctorPage::adjustTableColumns()
{
    // Checkbox, Doctor ID, Full Name, Specialization, Phone, Status, Action
    const int minW[7] = {52, 90, 175, 165, 120, 115, 165};
    UiHelpers::adjustTableColumns(doctorTable, minW, 7, 1);
}

void DoctorPage::highlightRow(int row, bool selected)
{
    UiHelpers::highlightTableRow(doctorTable, row, selected, 1, 4);
}

void DoctorPage::updateDateTime()
{
    if (dateTimeLabel)
    {
        const QDateTime now = QDateTime::currentDateTime();
        dateTimeLabel->setText(now.toString("ddd, dd MMM yyyy | hh:mm:ss AP"));
        // Shift-based doctor availability changes at minute boundaries.
        if (now.time().second() == 0)
            refreshDoctors();
    }
}

void DoctorPage::refreshDoctors()
{
    populateSpecializationFilter();
    updateSummaryCards();
    displayDoctors();
}

void DoctorPage::populateSpecializationFilter()
{
    if (!specializationFilter || !doctorManager)
        return;

    const QString currentSpec = specializationFilter->currentData().toString();

    QSet<QString> specs;
    for (int i = 0; i < doctorManager->count(); ++i)
    {
        Doctor *d = doctorManager->getAt(i);
        if (d && !d->speciality.empty())
            specs.insert(QString::fromStdString(d->speciality));
    }

    QStringList sortedSpecs = specs.values();
    std::sort(sortedSpecs.begin(), sortedSpecs.end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });

    specializationFilter->blockSignals(true);
    specializationFilter->clear();
    specializationFilter->addItem("All Specializations", "");

    int matchIndex = 0;
    for (const QString &spec : sortedSpecs)
    {
        specializationFilter->addItem(spec, spec);
        if (spec == currentSpec)
            matchIndex = specializationFilter->count() - 1;
    }
    specializationFilter->setCurrentIndex(matchIndex);
    specializationFilter->blockSignals(false);
}

void DoctorPage::updateSummaryCards()
{
    int total = 0;
    int available = 0;
    int onDuty = 0;
    QSet<QString> specs;

    if (doctorManager)
    {
        total = doctorManager->count();
        for (int i = 0; i < total; ++i)
        {
            Doctor *d = doctorManager->getAt(i);
            if (!d)
                continue;

            const QString st = QString::fromStdString(doctorManager->getStatus(*d));
            if (st == "Available")
                available++;
            else if (st == "On Duty")
                onDuty++;

            if (!d->speciality.empty())
                specs.insert(QString::fromStdString(d->speciality));
        }
    }

    if (totalDoctorsValue)
        totalDoctorsValue->setText(QString::number(total));
    if (availableValue)
        availableValue->setText(QString::number(available));
    if (onDutyValue)
        onDutyValue->setText(QString::number(onDuty));
    if (specializationsValue)
        specializationsValue->setText(QString::number(specs.size()));
}

void DoctorPage::resetFilters()
{
    if (specializationFilter)
        specializationFilter->setCurrentIndex(0);
    if (statusFilter)
        statusFilter->setCurrentIndex(0);
    if (searchInput)
        searchInput->clear();
    displayDoctors();
}

void DoctorPage::displayDoctors()
{
    if (!doctorTable)
        return;
    const int savedVScroll = doctorTable->verticalScrollBar() ? doctorTable->verticalScrollBar()->value() : 0;
    const int savedHScroll = doctorTable->horizontalScrollBar() ? doctorTable->horizontalScrollBar()->value() : 0;

    doctorTable->setRowCount(0);

    if (!doctorManager)
    {
        selectedDoctorId = -1;
        updateActionButtons();
        return;
    }

    const QString selectedSpec = specializationFilter ? specializationFilter->currentData().toString() : "";
    const QString selectedStatus = statusFilter ? statusFilter->currentData().toString() : "";
    const QString query = searchInput ? searchInput->text().trimmed() : "";

    bool selectedVisible = false;
    isUpdatingSelection = true;

    for (int i = 0; i < doctorManager->count(); ++i)
    {
        Doctor *d = doctorManager->getAt(i);
        if (!d)
            continue;

        const QString formattedId = formatDoctorId(d->Doc_id);
        const QString rawId = QString::number(d->Doc_id);
        const QString nameStr = QString::fromStdString(d->Doc_name);
        const QString specStr = QString::fromStdString(d->speciality);
        const QString phoneStr = QString::fromStdString(d->Doc_phone);
        const QString statusStr = QString::fromStdString(doctorManager->getStatus(*d));

        if (!selectedSpec.isEmpty() && specStr.compare(selectedSpec, Qt::CaseInsensitive) != 0)
            continue;
        if (!selectedStatus.isEmpty() && statusStr.compare(selectedStatus, Qt::CaseInsensitive) != 0)
            continue;
        if (!query.isEmpty() &&
            !formattedId.contains(query, Qt::CaseInsensitive) &&
            !rawId.contains(query, Qt::CaseInsensitive) &&
            !nameStr.contains(query, Qt::CaseInsensitive) &&
            !specStr.contains(query, Qt::CaseInsensitive) &&
            !phoneStr.contains(query, Qt::CaseInsensitive))
        {
            continue;
        }

        const int row = doctorTable->rowCount();
        doctorTable->insertRow(row);

        // Col 0: Checkbox
        QWidget *cbContainer = new QWidget();
        cbContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *cbLayout = new QHBoxLayout(cbContainer);
        cbLayout->setContentsMargins(0, 0, 0, 0);
        cbLayout->setAlignment(Qt::AlignCenter);

        QCheckBox *cb = new QCheckBox(cbContainer);
        cb->setCursor(Qt::PointingHandCursor);
        const bool isChecked = (d->Doc_id == selectedDoctorId);
        if (isChecked)
        {
            cb->setChecked(true);
            selectedVisible = true;
        }

        connect(cb, &QCheckBox::toggled, this, [this, docId = d->Doc_id, cb](bool checked) {
            if (isUpdatingSelection)
                return;
            onDoctorCheckboxToggled(docId, checked, cb);
        });

        cbLayout->addWidget(cb);
        doctorTable->setCellWidget(row, 0, cbContainer);

        // Cols 1-4: ID, Full Name, Specialization, Phone
        QTableWidgetItem *idItem = new QTableWidgetItem(formattedId);
        idItem->setData(Qt::UserRole, d->Doc_id);
        idItem->setTextAlignment(Qt::AlignCenter);
        idItem->setFlags(Qt::ItemIsEnabled);
        doctorTable->setItem(row, 1, idItem);

        QTableWidgetItem *nameItem = new QTableWidgetItem(nameStr);
        nameItem->setFlags(Qt::ItemIsEnabled);
        doctorTable->setItem(row, 2, nameItem);

        QTableWidgetItem *specItem = new QTableWidgetItem(specStr);
        specItem->setFlags(Qt::ItemIsEnabled);
        doctorTable->setItem(row, 3, specItem);

        QTableWidgetItem *phoneItem = new QTableWidgetItem(phoneStr);
        phoneItem->setTextAlignment(Qt::AlignCenter);
        phoneItem->setFlags(Qt::ItemIsEnabled);
        doctorTable->setItem(row, 4, phoneItem);

        // Col 5: Status Pill Badge
        QWidget *statusContainer = new QWidget();
        statusContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *statusLayout = new QHBoxLayout(statusContainer);
        statusLayout->setContentsMargins(6, 4, 6, 4);
        statusLayout->setAlignment(Qt::AlignCenter);

        QLabel *statusBadge = new QLabel(statusStr);
        statusBadge->setAlignment(Qt::AlignCenter);
        statusBadge->setStyleSheet(
            QString(
                "background-color: %1;"
                "color: %2;"
                "font-size: 12px;"
                "font-weight: bold;"
                "padding: 4px 12px;"
                "border-radius: 10px;"
                "border: none;"
            ).arg(statusBadgeBg(statusStr), statusBadgeFg(statusStr))
        );
        statusLayout->addWidget(statusBadge);
        doctorTable->setCellWidget(row, 5, statusContainer);

        // Col 6: Inline Action Buttons (View + Edit)
        QWidget *actionContainer = new QWidget();
        actionContainer->setStyleSheet("background: transparent;");
        QHBoxLayout *actionLayout = new QHBoxLayout(actionContainer);
        actionLayout->setContentsMargins(6, 4, 6, 4);
        actionLayout->setSpacing(6);
        actionLayout->setAlignment(Qt::AlignCenter);

        QPushButton *viewBtn = new QPushButton("👁 View");
        viewBtn->setCursor(Qt::PointingHandCursor);
        viewBtn->setMinimumHeight(28);
        viewBtn->setStyleSheet(
            "QPushButton {"
            "background-color: #EFF6FF; color: #1D4ED8;"
            "border: 1px solid #BFDBFE; border-radius: 6px;"
            "font-size: 12px; font-weight: bold; padding: 3px 10px;"
            "}"
            "QPushButton:hover { background-color: #DBEAFE; }"
        );
        connect(viewBtn, &QPushButton::clicked, this, [this, docId = d->Doc_id]() {
            viewDoctorDetails(docId);
        });

        QPushButton *editBtn = new QPushButton("✏ Edit");
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setMinimumHeight(28);
        editBtn->setStyleSheet(
            "QPushButton {"
            "background-color: #FEF3C7; color: #92400E;"
            "border: 1px solid #FDE68A; border-radius: 6px;"
            "font-size: 12px; font-weight: bold; padding: 3px 10px;"
            "}"
            "QPushButton:hover { background-color: #FDE68A; }"
        );
        connect(editBtn, &QPushButton::clicked, this, [this, docId = d->Doc_id]() {
            editDoctor(docId);
        });

        actionLayout->addWidget(viewBtn);
        actionLayout->addWidget(editBtn);
        doctorTable->setCellWidget(row, 6, actionContainer);

        highlightRow(row, isChecked);
    }

    isUpdatingSelection = false;

    if (!selectedVisible)
        selectedDoctorId = -1;

    updateActionButtons();
    adjustTableColumns();

    if (doctorTable->verticalScrollBar())
        doctorTable->verticalScrollBar()->setValue(savedVScroll);
    if (doctorTable->horizontalScrollBar())
        doctorTable->horizontalScrollBar()->setValue(savedHScroll);
}

void DoctorPage::setSelectedDoctor(int doctorId)
{
    if (!doctorManager || !doctorManager->findById(doctorId))
        doctorId = -1;

    isUpdatingSelection = true;
    selectedDoctorId = doctorId;

    for (int row = 0; row < doctorTable->rowCount(); ++row)
    {
        QTableWidgetItem *idItem = doctorTable->item(row, 1);
        const bool selected = idItem && idItem->data(Qt::UserRole).toInt() == selectedDoctorId;
        QWidget *container = doctorTable->cellWidget(row, 0);
        QCheckBox *checkbox = container ? container->findChild<QCheckBox *>() : nullptr;
        if (checkbox)
            checkbox->setChecked(selected);
        highlightRow(row, selected);
    }

    isUpdatingSelection = false;
    updateActionButtons();
}

void DoctorPage::selectDoctorFromRow(int row, int column)
{
    Q_UNUSED(column);
    if (row < 0 || row >= doctorTable->rowCount())
        return;

    QTableWidgetItem *idItem = doctorTable->item(row, 1);
    if (idItem)
        setSelectedDoctor(idItem->data(Qt::UserRole).toInt());
}

void DoctorPage::onDoctorCheckboxToggled(int doctorId, bool checked, QCheckBox *senderCheckBox)
{
    if (isUpdatingSelection)
        return;

    isUpdatingSelection = true;

    if (checked)
    {
        selectedDoctorId = doctorId;
        for (int r = 0; r < doctorTable->rowCount(); ++r)
        {
            QWidget *cellWidget = doctorTable->cellWidget(r, 0);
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
        if (selectedDoctorId == doctorId)
            selectedDoctorId = -1;

        for (int r = 0; r < doctorTable->rowCount(); ++r)
        {
            QWidget *cellWidget = doctorTable->cellWidget(r, 0);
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

void DoctorPage::updateActionButtons()
{
    const bool hasSelection = (selectedDoctorId > 0);
    if (scheduleButton)
        scheduleButton->setEnabled(hasSelection);
    if (removeButton)
        removeButton->setEnabled(hasSelection);

    if (selectionHintLabel)
    {
        Doctor *d = (hasSelection && doctorManager) ? doctorManager->findById(selectedDoctorId) : nullptr;
        if (d)
        {
            selectionHintLabel->setText(
                QString("ℹ  Selected: %1 — %2").arg(formatDoctorId(d->Doc_id), QString::fromStdString(d->Doc_name)));
        }
        else
        {
            selectionHintLabel->setText("ℹ  Select a doctor to view or edit details.");
        }
    }
}

void DoctorPage::addDoctor()
{
    if (!doctorManager)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Add New Doctor");
    dialog.setModal(true);
    dialog.setMinimumWidth(460);

    QFormLayout form(&dialog);
    form.setSpacing(10);

    QLineEdit nameEdit;
    nameEdit.setPlaceholderText("e.g. Dr. Sokha Vann");

    QComboBox specCombo;
    specCombo.setEditable(true);
    specCombo.addItems({
        "Cardiology", "Emergency Medicine", "Pediatrics",
        "Surgery", "Internal Medicine", "Radiology", "Neurology", "Orthopedics"
    });

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});

    QSpinBox ageSpin;
    ageSpin.setRange(22, 85);
    ageSpin.setValue(35);

    QLineEdit phoneEdit;
    phoneEdit.setPlaceholderText("e.g. 012 345 678");

    QComboBox shiftCombo;
    shiftCombo.setEditable(true);
    shiftCombo.addItems({
        "Morning (08:00 - 16:00)",
        "Afternoon (13:00 - 21:00)",
        "Day (07:00 - 19:00)",
        "Night (19:00 - 07:00)"
    });

    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Specialization *:", &specCombo);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Age:", &ageSpin);
    form.addRow("Phone *:", &phoneEdit);
    form.addRow("Shift / Schedule:", &shiftCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Add Doctor");
    saveBtn.setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 6, "6px 16px"));
    cancelBtn.setStyleSheet("padding: 6px 16px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        const QString nameVal = nameEdit.text().trimmed();
        const QString specVal = specCombo.currentText().trimmed();
        const QString phoneVal = phoneEdit.text().trimmed();
        const QString shiftVal = shiftCombo.currentText().trimmed();

        if (nameVal.isEmpty() || specVal.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Doctor name and specialization are required.");
            return;
        }
        if (phoneVal.isEmpty() || !Utils::isValidPhone(phoneVal.toStdString()))
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please enter a valid phone number.");
            return;
        }

        const int newId = doctorManager->getNextId();
        Doctor d(
            newId,
            nameVal.toStdString(),
            specVal.toStdString(),
            genderCombo.currentText().toStdString(),
            ageSpin.value(),
            phoneVal.toStdString(),
            shiftVal.toStdString()
        );
        doctorManager->addDoctor(d);

        dialog.accept();
        refreshDoctors();
        emit dataChanged();
        QMessageBox::information(
            this, "Doctor Added",
            QString("Added %1 (%2) successfully.").arg(nameVal, formatDoctorId(newId)));
    });

    dialog.exec();
}

void DoctorPage::viewDoctorDetails(int doctorId)
{
    if (!doctorManager)
        return;

    Doctor *d = doctorManager->findById(doctorId);
    if (!d)
    {
        QMessageBox::warning(this, "Not Found", "Doctor record could not be found.");
        return;
    }

    const QString statusStr = QString::fromStdString(doctorManager->getStatus(*d));
    QString patientAssignedStr = "None";
    if (d->currentPatientId > 0)
    {
        Patient *p = patientManager ? patientManager->findPatientInfo(d->currentPatientId) : nullptr;
        patientAssignedStr = p
            ? QString("#%1 — %2").arg(d->currentPatientId).arg(QString::fromStdString(p->name))
            : QString("Patient #%1").arg(d->currentPatientId);
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Doctor Details - " + formatDoctorId(d->Doc_id));
    dialog.setModal(true);
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet("QDialog { background-color: #F7F8FA; }");

    QVBoxLayout *dlgLayout = new QVBoxLayout(&dialog);
    dlgLayout->setContentsMargins(18, 18, 18, 18);
    dlgLayout->setSpacing(12);

    QFrame *topBanner = new QFrame();
    topBanner->setStyleSheet("QFrame { background-color: #151D2B; border-radius: 10px; border: 1px solid #243247; }");
    QHBoxLayout *topLayout = new QHBoxLayout(topBanner);
    topLayout->setContentsMargins(18, 14, 18, 14);

    QVBoxLayout *nameCol = new QVBoxLayout();
    QLabel *nameLbl = new QLabel(QString::fromStdString(d->Doc_name));
    nameLbl->setStyleSheet("font-size: 18px; font-weight: bold; color: #FFFFFF; background: transparent; border: none;");
    QLabel *idLbl = new QLabel(QString("%1  ·  %2").arg(formatDoctorId(d->Doc_id), QString::fromStdString(d->speciality)));
    idLbl->setStyleSheet("font-size: 12px; color: #CBD5E1; background: transparent; border: none;");
    nameCol->addWidget(nameLbl);
    nameCol->addWidget(idLbl);

    QLabel *badge = new QLabel(statusStr);
    badge->setStyleSheet(
        QString("background-color: %1; color: %2; font-weight: bold; font-size: 12px; padding: 6px 12px; border-radius: 10px; border: none;")
            .arg(statusBadgeBg(statusStr), statusBadgeFg(statusStr))
    );

    topLayout->addLayout(nameCol);
    topLayout->addStretch();
    topLayout->addWidget(badge);
    dlgLayout->addWidget(topBanner);

    QFrame *infoCard = new QFrame();
    infoCard->setStyleSheet("QFrame { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 10px; }");
    QFormLayout *form = new QFormLayout(infoCard);
    form->setContentsMargins(16, 14, 16, 14);
    form->setSpacing(8);

    auto addRow = [&](const QString &k, const QString &v) {
        QLabel *kl = new QLabel(k);
        kl->setStyleSheet("font-size: 12px; font-weight: bold; color: #475569; border: none;");
        QLabel *vl = new QLabel(v.isEmpty() ? "Not Available" : v);
        vl->setWordWrap(true);
        vl->setStyleSheet("font-size: 12px; color: #0F172A; border: none;");
        form->addRow(kl, vl);
    };

    addRow("Doctor ID:", formatDoctorId(d->Doc_id));
    addRow("Full Name:", QString::fromStdString(d->Doc_name));
    addRow("Specialization:", QString::fromStdString(d->speciality));
    addRow("Gender:", QString::fromStdString(d->gender));
    addRow("Age:", QString::number(d->age));
    addRow("Phone:", QString::fromStdString(d->Doc_phone));
    addRow("Work Shift:", QString::fromStdString(d->shift));
    addRow("Status:", statusStr);
    addRow("Current Patient:", patientAssignedStr);

    dlgLayout->addWidget(infoCard);

    QHBoxLayout *footer = new QHBoxLayout();
    footer->addStretch();
    QPushButton *closeBtn = new QPushButton("Close");
    closeBtn->setMinimumHeight(36);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(UiHelpers::buttonStyle("#151D2B", "#2563EB", "#1D4ED8", 8, "0 20px"));
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    footer->addWidget(closeBtn);
    dlgLayout->addLayout(footer);

    dialog.exec();
}

void DoctorPage::editDoctor(int doctorId)
{
    if (!doctorManager)
        return;

    Doctor *d = doctorManager->findById(doctorId);
    if (!d)
    {
        QMessageBox::warning(this, "Not Found", "Doctor record could not be found.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Doctor - " + formatDoctorId(d->Doc_id));
    dialog.setModal(true);
    dialog.setMinimumWidth(460);

    QFormLayout form(&dialog);
    form.setSpacing(10);

    QLineEdit nameEdit(QString::fromStdString(d->Doc_name));
    QComboBox specCombo;
    specCombo.setEditable(true);
    specCombo.addItems({
        "Cardiology", "Emergency Medicine", "Pediatrics",
        "Surgery", "Internal Medicine", "Radiology", "Neurology", "Orthopedics"
    });
    specCombo.setCurrentText(QString::fromStdString(d->speciality));

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});
    const QString curGender = QString::fromStdString(d->gender);
    if (!curGender.isEmpty() && genderCombo.findText(curGender) < 0)
        genderCombo.addItem(curGender);
    genderCombo.setCurrentText(curGender);

    QSpinBox ageSpin;
    ageSpin.setRange(22, 85);
    ageSpin.setValue(d->age);

    QLineEdit phoneEdit(QString::fromStdString(d->Doc_phone));

    QComboBox shiftCombo;
    shiftCombo.setEditable(true);
    shiftCombo.addItems({
        "Morning (08:00 - 16:00)",
        "Afternoon (13:00 - 21:00)",
        "Day (07:00 - 19:00)",
        "Night (19:00 - 07:00)"
    });
    shiftCombo.setCurrentText(QString::fromStdString(d->shift));

    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Specialization *:", &specCombo);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Age:", &ageSpin);
    form.addRow("Phone *:", &phoneEdit);
    form.addRow("Shift / Schedule:", &shiftCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Save Changes");
    saveBtn.setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", "#1E40AF", 6, "6px 16px"));
    cancelBtn.setStyleSheet("padding: 6px 16px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        const QString nameVal = nameEdit.text().trimmed();
        const QString specVal = specCombo.currentText().trimmed();
        const QString phoneVal = phoneEdit.text().trimmed();
        const QString shiftVal = shiftCombo.currentText().trimmed();

        if (nameVal.isEmpty() || specVal.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Doctor name and specialization are required.");
            return;
        }
        if (phoneVal.isEmpty() || !Utils::isValidPhone(phoneVal.toStdString()))
        {
            QMessageBox::warning(&dialog, "Validation Error", "Please enter a valid phone number.");
            return;
        }

        d->Doc_name = nameVal.toStdString();
        d->speciality = specVal.toStdString();
        d->gender = genderCombo.currentText().toStdString();
        d->age = ageSpin.value();
        d->Doc_phone = phoneVal.toStdString();
        d->shift = shiftVal.toStdString();
        dialog.accept();
        refreshDoctors();
        emit dataChanged();
        QMessageBox::information(this, "Updated", "Doctor information updated.");
    });

    dialog.exec();
}

void DoctorPage::manageSchedule()
{
    if (!doctorManager || selectedDoctorId <= 0)
        return;

    Doctor *d = doctorManager->findById(selectedDoctorId);
    if (!d)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Manage Schedule - " + QString::fromStdString(d->Doc_name));
    dialog.setModal(true);
    dialog.setMinimumWidth(420);

    QFormLayout form(&dialog);
    form.setSpacing(10);

    QComboBox shiftCombo;
    shiftCombo.setEditable(true);
    shiftCombo.addItems({
        "Morning (08:00 - 16:00)",
        "Afternoon (13:00 - 21:00)",
        "Day (07:00 - 19:00)",
        "Night (19:00 - 07:00)"
    });
    shiftCombo.setCurrentText(QString::fromStdString(d->shift));

    form.addRow("Doctor:", new QLabel(QString("%1 (%2)").arg(QString::fromStdString(d->Doc_name), formatDoctorId(d->Doc_id))));
    form.addRow("Work Shift:", &shiftCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Save Schedule");
    saveBtn.setStyleSheet(UiHelpers::buttonStyle("#7C3AED", "#6D28D9", "#5B21B6", 6, "6px 16px"));
    cancelBtn.setStyleSheet("padding: 6px 16px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        const QString newShift = shiftCombo.currentText().trimmed();
        if (newShift.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Schedule cannot be empty.");
            return;
        }
        d->shift = newShift.toStdString();
        dialog.accept();
        refreshDoctors();
        emit dataChanged();
        QMessageBox::information(this, "Schedule Updated", "Doctor shift schedule updated.");
    });

    dialog.exec();
}

void DoctorPage::removeSelectedDoctor()
{
    if (!doctorManager || selectedDoctorId <= 0)
        return;

    Doctor *d = doctorManager->findById(selectedDoctorId);
    const QString docName = d ? QString::fromStdString(d->Doc_name) : formatDoctorId(selectedDoctorId);

    const auto reply = QMessageBox::question(
        this,
        "Confirm Removal",
        QString("Are you sure you want to remove %1 (%2)?")
            .arg(docName, formatDoctorId(selectedDoctorId)),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes)
    {
        if (doctorManager->removeDoctor(selectedDoctorId))
        {
            selectedDoctorId = -1;
            refreshDoctors();
            emit dataChanged();
            QMessageBox::information(this, "Removed", "Doctor removed successfully.");
        }
        else
        {
            QMessageBox::warning(this, "Error", "Failed to remove selected doctor.");
        }
    }
}
