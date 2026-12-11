#include "../include/doctor.h"
#include "../../include/DoctorManager.h"
#include "../../model/Doctor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QCheckBox>
#include <QSpinBox>
#include <QDialog>
#include <QMessageBox>
#include <QScrollBar>
#include <QResizeEvent>
#include <QTimer>
#include <QDateTime>
#include <QPainter>
#include <QPainterPath>
#include <QSet>
#include <QAbstractItemView>

namespace
{
class EcgKpiCard : public QFrame
{
public:
    EcgKpiCard(const QColor &waveColor, QWidget *parent = nullptr)
        : QFrame(parent), m_waveColor(waveColor)
    {
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QFrame::paintEvent(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QColor lineColor = m_waveColor;
        lineColor.setAlpha(45);
        QPen pen(lineColor, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);

        const int w = width();
        const int h = height();
        const int baseY = static_cast<int>(h * 0.68);
        const int startX = static_cast<int>(w * 0.48);

        QPainterPath path;
        path.moveTo(startX, baseY);
        path.lineTo(startX + 18, baseY);
        path.lineTo(startX + 26, baseY - 10);
        path.lineTo(startX + 34, baseY + 14);
        path.lineTo(startX + 44, baseY - 26);
        path.lineTo(startX + 54, baseY + 18);
        path.lineTo(startX + 64, baseY - 8);
        path.lineTo(startX + 74, baseY);
        path.lineTo(w - 14, baseY);

        painter.drawPath(path);
    }

private:
    QColor m_waveColor;
};

class DoctorIllustrationWidget : public QWidget
{
public:
    explicit DoctorIllustrationWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(135);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        int cx = width() / 2;
        int cy = height() / 2 + 6;

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#EFF6FF"));
        p.drawEllipse(QPoint(cx, cy), 56, 56);

        p.setBrush(QColor("#DBEAFE"));
        p.drawEllipse(QPoint(cx, cy), 42, 42);

        p.setBrush(QColor("#FFFFFF"));
        p.setPen(QPen(QColor("#1E3A8A"), 2));
        QPainterPath coat;
        coat.moveTo(cx - 28, cy + 44);
        coat.quadTo(cx - 26, cy + 14, cx, cy + 14);
        coat.quadTo(cx + 26, cy + 14, cx + 28, cy + 44);
        coat.closeSubpath();
        p.drawPath(coat);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#2563EB"));
        QPolygon tie;
        tie << QPoint(cx - 4, cy + 16) << QPoint(cx + 4, cy + 16)
            << QPoint(cx + 5, cy + 36) << QPoint(cx, cy + 42) << QPoint(cx - 5, cy + 36);
        p.drawPolygon(tie);

        p.setBrush(QColor("#FDE68A"));
        p.setPen(QPen(QColor("#1E3A8A"), 2));
        p.drawEllipse(QPoint(cx, cy - 8), 16, 17);

        p.setBrush(QColor("#0F2942"));
        p.setPen(Qt::NoPen);
        p.drawChord(cx - 16, cy - 26, 32, 22, 0, 180 * 16);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#0D9488"), 2.5, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(cx - 16, cy + 8, 32, 24, 180 * 16, 180 * 16);

        p.setBrush(QColor("#2563EB"));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPoint(cx + 36, cy - 26), 13, 13);
        p.setBrush(QColor("#FFFFFF"));
        p.drawRect(cx + 34, cy - 33, 4, 14);
        p.drawRect(cx + 29, cy - 28, 14, 4);
    }
};

QString doctorDialogStyle()
{
    return "QDialog { background-color: #FFFFFF; }"
           "QLabel { color: #000000; background: transparent; }"
           "QLineEdit, QSpinBox, QComboBox {"
           "color: #000000; background-color: #F8FAFC; border: 1px solid #CBD5E1;"
           "border-radius: 6px; padding: 5px 8px;"
           "}"
           "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #000000; selection-background-color: #DBEAFE; selection-color: #000000; }";
}
} // namespace

DoctorPage::DoctorPage(DoctorManager *manager, const QString &storageFilePath, QWidget *parent)
    : QWidget(parent),
      doctorManager(manager),
      storagePath(storageFilePath),
      clockLabel(nullptr),
      clockTimer(nullptr),
      totalDoctorsVal(nullptr),
      availableVal(nullptr),
      onDutyVal(nullptr),
      specializationsVal(nullptr),
      specFilterCombo(nullptr),
      statusFilterCombo(nullptr),
      filterSearchBtn(nullptr),
      filterResetBtn(nullptr),
      searchInput(nullptr),
      doctorTable(nullptr),
      selectAllCheckbox(nullptr),
      isUpdatingChecks(false),
      addDoctorBtn(nullptr),
      manageScheduleBtn(nullptr),
      updateStatusBtn(nullptr),
      removeSelectedBtn(nullptr)
{
    setupUI();
    refreshAll();
}

QString DoctorPage::formatDoctorId(int docId)
{
    return QString("D%1").arg(docId, 3, 10, QChar('0'));
}

QString DoctorPage::effectiveStatus(const Doctor *d)
{
    if (!d) return "Available";
    if (!d->status.empty())
        return QString::fromStdString(d->status);
    return d->isAvailable ? "Available" : "On Duty";
}

void DoctorPage::setupUI()
{
    setStyleSheet("background-color: #F4F7FB;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(20, 18, 20, 18);

    setupHeader(mainLayout);
    setupKpiCards(mainLayout);

    QHBoxLayout *middleLayout = new QHBoxLayout();
    middleLayout->setSpacing(14);

    setupFilterCard(middleLayout);
    setupDoctorsListCard(middleLayout);

    mainLayout->addLayout(middleLayout, 1);
    setupQuickActions(mainLayout);

    adjustTableColumns();
}

void DoctorPage::setupHeader(QVBoxLayout *mainLayout)
{
    QFrame *headerCard = new QFrame();
    headerCard->setStyleSheet(
        "QFrame {"
        "background-color: #0F2942;"
        "border-radius: 12px;"
        "border: 1px solid #1E3A5F;"
        "}"
    );

    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(22, 16, 22, 16);
    headerLayout->setSpacing(14);

    QLabel *iconBadge = new QLabel("🩺");
    iconBadge->setFixedSize(46, 46);
    iconBadge->setAlignment(Qt::AlignCenter);
    iconBadge->setStyleSheet(
        "background-color: #1E40AF;"
        "color: #FFFFFF;"
        "font-size: 22px;"
        "border-radius: 10px;"
        "border: none;"
    );

    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(3);

    QLabel *title = new QLabel("Doctor Management");
    title->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 23px; font-weight: bold; color: #FFFFFF; background: transparent; border: none;"
    );

    QLabel *subtitle = new QLabel("Manage Hospital Doctors and Their Information");
    subtitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 13px; color: #CBD5E1; background: transparent; border: none;"
    );

    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    clockLabel = new QLabel();
    clockLabel->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 12px; font-weight: bold; color: #E2E8F0;"
        "background-color: #1A365D; padding: 7px 14px; border-radius: 8px; border: 1px solid #2B4C7E;"
    );

    QLabel *onlineBadge = new QLabel("● Online");
    onlineBadge->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 12px; font-weight: bold; color: #4ADE80;"
        "background-color: #14332A; padding: 7px 14px; border-radius: 8px; border: 1px solid #1E4D3B;"
    );

    headerLayout->addWidget(iconBadge);
    headerLayout->addLayout(titleCol);
    headerLayout->addStretch();
    headerLayout->addWidget(clockLabel);
    headerLayout->addWidget(onlineBadge);

    mainLayout->addWidget(headerCard);

    clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, &DoctorPage::updateClock);
    clockTimer->start(1000);
    updateClock();
}

void DoctorPage::updateClock()
{
    if (clockLabel)
    {
        clockLabel->setText(QDateTime::currentDateTime().toString("ddd, dd MMM yyyy  |  hh:mm:ss AP"));
    }
}

void DoctorPage::setupKpiCards(QVBoxLayout *mainLayout)
{
    QHBoxLayout *kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(12);

    auto createKpi = [](const QString &labelText, const QString &iconText,
                        const QString &gradStart, const QString &gradEnd,
                        const QString &borderCol, const QString &accentCol,
                        const QString &iconBg, QLabel *&valOut) -> QFrame *
    {
        EcgKpiCard *card = new EcgKpiCard(QColor(accentCol));
        card->setMinimumHeight(96);
        card->setStyleSheet(
            QString(
                "QFrame {"
                "background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 %1, stop:1 %2);"
                "border: 1px solid %3;"
                "border-radius: 12px;"
                "}"
            ).arg(gradStart, gradEnd, borderCol)
        );

        QHBoxLayout *row = new QHBoxLayout(card);
        row->setContentsMargins(16, 14, 16, 14);
        row->setSpacing(12);

        QLabel *iconLbl = new QLabel(iconText);
        iconLbl->setFixedSize(44, 44);
        iconLbl->setAlignment(Qt::AlignCenter);
        iconLbl->setStyleSheet(
            QString(
                "background-color: %1; color: %2; font-size: 20px; font-weight: bold;"
                "border-radius: 10px; border: none;"
            ).arg(iconBg, accentCol)
        );

        QVBoxLayout *textCol = new QVBoxLayout();
        textCol->setSpacing(2);

        QLabel *titleLbl = new QLabel(labelText);
        titleLbl->setStyleSheet(
            "font-family: 'Gotham', 'Montserrat', sans-serif;"
            "font-size: 12px; font-weight: bold; color: #334155; background: transparent; border: none;"
        );

        valOut = new QLabel("0");
        valOut->setStyleSheet(
            QString(
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "font-size: 26px; font-weight: bold; color: %1; background: transparent; border: none;"
            ).arg(accentCol)
        );

        textCol->addWidget(titleLbl);
        textCol->addWidget(valOut);

        row->addWidget(iconLbl);
        row->addLayout(textCol);
        row->addStretch();

        return card;
    };

    kpiLayout->addWidget(createKpi("Total Doctors", "👤", "#EFF6FF", "#DBEAFE", "#BFDBFE", "#1D4ED8", "#FFFFFF", totalDoctorsVal));
    kpiLayout->addWidget(createKpi("Available", "✓", "#ECFDF5", "#D1FAE5", "#A7F3D0", "#059669", "#FFFFFF", availableVal));
    kpiLayout->addWidget(createKpi("On Duty", "⏱", "#FFFBEB", "#FEF3C7", "#FDE68A", "#D97706", "#FFFFFF", onDutyVal));
    kpiLayout->addWidget(createKpi("Specializations", "💼", "#F5F3FF", "#EDE9FE", "#DDD6FE", "#7C3AED", "#FFFFFF", specializationsVal));

    mainLayout->addLayout(kpiLayout);
}

void DoctorPage::setupFilterCard(QHBoxLayout *middleLayout)
{
    QFrame *filterCard = new QFrame();
    filterCard->setFixedWidth(255);
    filterCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QVBoxLayout *layout = new QVBoxLayout(filterCard);
    layout->setContentsMargins(16, 16, 16, 14);
    layout->setSpacing(10);

    QLabel *title = new QLabel("⏷  Filter Doctors");
    title->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 15px; font-weight: bold; color: #0F2942; background: transparent; border: none;"
    );
    layout->addWidget(title);

    QFrame *sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("background-color: #E2E8F0; max-height: 1px; border: none;");
    layout->addWidget(sep);

    QLabel *specLbl = new QLabel("Specialization");
    specLbl->setStyleSheet("font-size: 12px; font-weight: bold; color: #475569; background: transparent; border: none;");
    layout->addWidget(specLbl);

    specFilterCombo = new QComboBox();
    specFilterCombo->setMinimumHeight(36);
    specFilterCombo->setStyleSheet(
        "QComboBox {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 4px 10px;"
        "}"
        "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #0F172A; }"
    );
    specFilterCombo->addItem("All Specializations");
    layout->addWidget(specFilterCombo);

    QLabel *statusLbl = new QLabel("Status");
    statusLbl->setStyleSheet("font-size: 12px; font-weight: bold; color: #475569; background: transparent; border: none;");
    layout->addWidget(statusLbl);

    statusFilterCombo = new QComboBox();
    statusFilterCombo->setMinimumHeight(36);
    statusFilterCombo->setStyleSheet(specFilterCombo->styleSheet());
    statusFilterCombo->addItems({"All Status", "Available", "On Duty", "Off Duty"});
    layout->addWidget(statusFilterCombo);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);

    filterSearchBtn = new QPushButton("Search");
    filterSearchBtn->setMinimumHeight(36);
    filterSearchBtn->setCursor(Qt::PointingHandCursor);
    filterSearchBtn->setStyleSheet(
        "QPushButton {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #2563EB; color: #FFFFFF; font-weight: bold;"
        "border: none; border-radius: 8px; padding: 0 14px;"
        "}"
        "QPushButton:hover { background-color: #1D4ED8; }"
    );

    filterResetBtn = new QPushButton("Reset");
    filterResetBtn->setMinimumHeight(36);
    filterResetBtn->setCursor(Qt::PointingHandCursor);
    filterResetBtn->setStyleSheet(
        "QPushButton {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #FFFFFF; color: #334155; font-weight: bold;"
        "border: 1px solid #CBD5E1; border-radius: 8px; padding: 0 14px;"
        "}"
        "QPushButton:hover { background-color: #F1F5F9; }"
    );

    btnRow->addWidget(filterSearchBtn, 1);
    btnRow->addWidget(filterResetBtn, 1);
    layout->addLayout(btnRow);

    connect(filterSearchBtn, &QPushButton::clicked, this, &DoctorPage::refreshTable);
    connect(filterResetBtn, &QPushButton::clicked, this, &DoctorPage::resetFilters);

    layout->addStretch();
    layout->addWidget(new DoctorIllustrationWidget());

    middleLayout->addWidget(filterCard);
}

void DoctorPage::setupDoctorsListCard(QHBoxLayout *middleLayout)
{
    QFrame *listCard = new QFrame();
    listCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QVBoxLayout *cardLayout = new QVBoxLayout(listCard);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(12);

    QHBoxLayout *topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    QLabel *listTitle = new QLabel("👥  Doctors List");
    listTitle->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 16px; font-weight: bold; color: #0F2942; background: transparent; border: none;"
    );

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search doctor...");
    searchInput->setMinimumHeight(36);
    searchInput->setMaximumWidth(280);
    searchInput->setStyleSheet(
        "QLineEdit {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #F8FAFC; color: #0F172A;"
        "border: 1px solid #CBD5E1; border-radius: 18px; padding: 0 14px;"
        "}"
        "QLineEdit:focus { border: 1px solid #2563EB; background-color: #FFFFFF; }"
    );
    connect(searchInput, &QLineEdit::textChanged, this, &DoctorPage::refreshTable);

    topRow->addWidget(listTitle);
    topRow->addStretch();
    topRow->addWidget(searchInput);
    cardLayout->addLayout(topRow);

    doctorTable = new QTableWidget();
    doctorTable->setColumnCount(7);
    doctorTable->setHorizontalHeaderLabels({
        "", "Doctor ID", "Full Name", "Specialization", "Phone", "Status", "Action"
    });

    doctorTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    doctorTable->setColumnWidth(0, 48);
    doctorTable->horizontalHeader()->setMinimumSectionSize(44);
    doctorTable->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    doctorTable->setSelectionMode(QAbstractItemView::NoSelection);
    doctorTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    doctorTable->verticalHeader()->setVisible(false);
    doctorTable->verticalHeader()->setDefaultSectionSize(48);

    doctorTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    doctorTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    doctorTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    doctorTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

    doctorTable->setStyleSheet(
        "QTableWidget {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 8px;"
        "gridline-color: #F1F5F9;"
        "color: #0F172A;"
        "}"
        "QHeaderView::section {"
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "background-color: #0F2942;"
        "color: #FFFFFF;"
        "font-weight: bold;"
        "padding: 10px 8px;"
        "border: none;"
        "}"
    );

    selectAllCheckbox = new QCheckBox(doctorTable->horizontalHeader()->viewport());
    selectAllCheckbox->setCursor(Qt::PointingHandCursor);
    selectAllCheckbox->setToolTip("Select / Deselect All");
    selectAllCheckbox->setStyleSheet("background: transparent;");
    connect(selectAllCheckbox, &QCheckBox::toggled, this, &DoctorPage::onSelectAllToggled);

    cardLayout->addWidget(doctorTable, 1);
    middleLayout->addWidget(listCard, 1);
}

void DoctorPage::setupQuickActions(QVBoxLayout *mainLayout)
{
    QFrame *actionCard = new QFrame();
    actionCard->setStyleSheet(
        "QFrame {"
        "background-color: #FFFFFF;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 12px;"
        "}"
    );

    QHBoxLayout *barLayout = new QHBoxLayout(actionCard);
    barLayout->setContentsMargins(16, 12, 16, 12);
    barLayout->setSpacing(10);

    QLabel *qaLbl = new QLabel("Quick Actions:");
    qaLbl->setStyleSheet(
        "font-family: 'Gotham', 'Montserrat', sans-serif;"
        "font-size: 13px; font-weight: bold; color: #334155; background: transparent; border: none;"
    );

    auto makeBtn = [](const QString &text, const QString &bg, const QString &hover) {
        QPushButton *b = new QPushButton(text);
        b->setMinimumHeight(38);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(
            QString(
                "QPushButton {"
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "background-color: %1; color: #FFFFFF; font-weight: bold;"
                "border: none; border-radius: 8px; padding: 0 15px; font-size: 12px;"
                "}"
                "QPushButton:hover { background-color: %2; }"
            ).arg(bg, hover)
        );
        return b;
    };

    addDoctorBtn = makeBtn("+ Add New Doctor", "#2563EB", "#1D4ED8");
    manageScheduleBtn = makeBtn("Manage Schedule", "#7C3AED", "#6D28D9");
    updateStatusBtn = makeBtn("Update Status", "#0D9488", "#0F766E");
    removeSelectedBtn = makeBtn("Remove Selected", "#DC2626", "#B91C1C");

    connect(addDoctorBtn, &QPushButton::clicked, this, &DoctorPage::addDoctor);
    connect(manageScheduleBtn, &QPushButton::clicked, this, &DoctorPage::manageSchedule);
    connect(updateStatusBtn, &QPushButton::clicked, this, &DoctorPage::updateStatus);
    connect(removeSelectedBtn, &QPushButton::clicked, this, &DoctorPage::removeSelectedDoctors);

    QLabel *infoIcon = new QLabel("i");
    infoIcon->setFixedSize(20, 20);
    infoIcon->setAlignment(Qt::AlignCenter);
    infoIcon->setStyleSheet(
        "background-color: #DBEAFE; color: #1D4ED8; font-weight: bold; font-size: 11px;"
        "border-radius: 10px; border: none;"
    );

    QLabel *hintLbl = new QLabel("Select a doctor to view or edit details.");
    hintLbl->setStyleSheet("font-size: 12px; color: #64748B; background: transparent; border: none;");

    barLayout->addWidget(qaLbl);
    barLayout->addWidget(addDoctorBtn);
    barLayout->addWidget(manageScheduleBtn);
    barLayout->addWidget(updateStatusBtn);
    barLayout->addWidget(removeSelectedBtn);
    barLayout->addStretch();
    barLayout->addWidget(infoIcon);
    barLayout->addWidget(hintLbl);

    mainLayout->addWidget(actionCard);
}

void DoctorPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    adjustTableColumns();
    positionSelectAllCheckbox();
}

void DoctorPage::positionSelectAllCheckbox()
{
    if (!doctorTable || !selectAllCheckbox)
        return;

    QHeaderView *h = doctorTable->horizontalHeader();
    int secX = h->sectionPosition(0);
    int secW = h->sectionSize(0);
    int hHeight = h->height() > 0 ? h->height() : 38;
    int cbW = selectAllCheckbox->sizeHint().width();
    int cbH = selectAllCheckbox->sizeHint().height();
    selectAllCheckbox->setGeometry(secX + (secW - cbW) / 2, (hHeight - cbH) / 2, cbW, cbH);
    selectAllCheckbox->raise();
}

void DoctorPage::adjustTableColumns()
{
    if (!doctorTable || doctorTable->columnCount() < 7)
        return;

    const int minW[7] = {48, 85, 165, 150, 115, 115, 145};
    int totalMin = 0;
    for (int i = 0; i < 7; ++i)
        totalMin += minW[i];

    int availWidth = doctorTable->viewport()->width();
    if (availWidth <= 0)
        availWidth = doctorTable->width();

    if (availWidth >= totalMin)
    {
        doctorTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
        doctorTable->setColumnWidth(0, minW[0]);
        doctorTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
        doctorTable->setColumnWidth(6, minW[6]);

        int remaining = availWidth - minW[0] - minW[6];
        int sumMinFlex = totalMin - minW[0] - minW[6];
        int allocated = 0;
        for (int i = 1; i < 5; ++i)
        {
            doctorTable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::Fixed);
            int w = (minW[i] * remaining) / sumMinFlex;
            doctorTable->setColumnWidth(i, w);
            allocated += w;
        }
        doctorTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
        doctorTable->setColumnWidth(5, remaining - allocated);
    }
    else
    {
        for (int i = 0; i < 7; ++i)
        {
            doctorTable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::Fixed);
            doctorTable->setColumnWidth(i, minW[i]);
        }
    }
    positionSelectAllCheckbox();
}

void DoctorPage::refreshAll()
{
    updateKpiCards();
    refreshSpecializationFilter();
    refreshTable();
}

void DoctorPage::updateKpiCards()
{
    if (!doctorManager)
        return;

    int total = doctorManager->count();
    int availCount = 0;
    int onDutyCount = 0;
    QSet<QString> specs;

    for (int i = 0; i < total; ++i)
    {
        Doctor *d = doctorManager->getAt(i);
        if (!d) continue;

        QString st = effectiveStatus(d);
        if (st == "Available")
            availCount++;
        else if (st == "On Duty")
            onDutyCount++;

        if (!d->speciality.empty())
            specs.insert(QString::fromStdString(d->speciality));
    }

    if (totalDoctorsVal) totalDoctorsVal->setText(QString::number(total));
    if (availableVal) availableVal->setText(QString::number(availCount));
    if (onDutyVal) onDutyVal->setText(QString::number(onDutyCount));
    if (specializationsVal) specializationsVal->setText(QString::number(specs.size()));
}

void DoctorPage::refreshSpecializationFilter()
{
    if (!doctorManager || !specFilterCombo)
        return;

    QString current = specFilterCombo->currentText();
    specFilterCombo->blockSignals(true);
    specFilterCombo->clear();
    specFilterCombo->addItem("All Specializations");

    QSet<QString> specs;
    for (int i = 0; i < doctorManager->count(); ++i)
    {
        Doctor *d = doctorManager->getAt(i);
        if (d && !d->speciality.empty())
            specs.insert(QString::fromStdString(d->speciality));
    }
    QStringList sorted = specs.values();
    sorted.sort(Qt::CaseInsensitive);
    specFilterCombo->addItems(sorted);

    int idx = specFilterCombo->findText(current);
    specFilterCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    specFilterCombo->blockSignals(false);
}

void DoctorPage::resetFilters()
{
    if (specFilterCombo) specFilterCombo->setCurrentIndex(0);
    if (statusFilterCombo) statusFilterCombo->setCurrentIndex(0);
    if (searchInput) searchInput->clear();
    refreshTable();
}

void DoctorPage::persistDoctors()
{
    if (doctorManager && !storagePath.isEmpty())
    {
        doctorManager->saveToFile(storagePath.toStdString());
    }
}

void DoctorPage::refreshTable()
{
    if (!doctorTable)
        return;

    int savedVScroll = doctorTable->verticalScrollBar() ? doctorTable->verticalScrollBar()->value() : 0;
    doctorTable->setRowCount(0);

    if (!doctorManager)
        return;

    QString specFilter = specFilterCombo ? specFilterCombo->currentText() : "All Specializations";
    QString statusFilter = statusFilterCombo ? statusFilterCombo->currentText() : "All Status";
    QString query = searchInput ? searchInput->text().trimmed().toLower() : "";

    isUpdatingChecks = true;
    if (selectAllCheckbox)
        selectAllCheckbox->setChecked(false);

    for (int i = 0; i < doctorManager->count(); ++i)
    {
        Doctor *d = doctorManager->getAt(i);
        if (!d) continue;

        QString idStr = formatDoctorId(d->Doc_id);
        QString nameStr = QString::fromStdString(d->Doc_name);
        QString specStr = QString::fromStdString(d->speciality);
        QString phoneStr = QString::fromStdString(d->Doc_phone);
        QString stStr = effectiveStatus(d);

        if (specFilter != "All Specializations" && specStr != specFilter)
            continue;
        if (statusFilter != "All Status" && stStr != statusFilter)
            continue;
        if (!query.isEmpty())
        {
            if (!idStr.toLower().contains(query) &&
                !nameStr.toLower().contains(query) &&
                !specStr.toLower().contains(query) &&
                !phoneStr.toLower().contains(query))
            {
                continue;
            }
        }

        int row = doctorTable->rowCount();
        doctorTable->insertRow(row);

        QWidget *cbWrap = new QWidget();
        cbWrap->setStyleSheet("background: transparent;");
        QHBoxLayout *cbLay = new QHBoxLayout(cbWrap);
        cbLay->setContentsMargins(0, 0, 0, 0);
        cbLay->setAlignment(Qt::AlignCenter);

        QCheckBox *cb = new QCheckBox(cbWrap);
        cb->setProperty("docId", d->Doc_id);
        cb->setCursor(Qt::PointingHandCursor);
        connect(cb, &QCheckBox::toggled, this, [this](bool) {
            if (!isUpdatingChecks)
                onRowCheckboxToggled();
        });
        cbLay->addWidget(cb);
        doctorTable->setCellWidget(row, 0, cbWrap);

        auto makeItem = [&](const QString &txt, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
            QTableWidgetItem *it = new QTableWidgetItem(txt);
            it->setTextAlignment(align);
            it->setFlags(Qt::ItemIsEnabled);
            return it;
        };

        doctorTable->setItem(row, 1, makeItem(idStr, Qt::AlignCenter));
        doctorTable->setItem(row, 2, makeItem(nameStr));
        doctorTable->setItem(row, 3, makeItem(specStr));
        doctorTable->setItem(row, 4, makeItem(phoneStr));

        QWidget *stWrap = new QWidget();
        stWrap->setStyleSheet("background: transparent;");
        QHBoxLayout *stLay = new QHBoxLayout(stWrap);
        stLay->setContentsMargins(6, 4, 6, 4);
        stLay->setAlignment(Qt::AlignCenter);

        QString bg = "#F1F5F9";
        QString fg = "#475569";
        if (stStr == "Available")
        {
            bg = "#DCFCE7";
            fg = "#15803D";
        }
        else if (stStr == "On Duty")
        {
            bg = "#DBEAFE";
            fg = "#1D4ED8";
        }

        QLabel *badge = new QLabel(stStr);
        badge->setAlignment(Qt::AlignCenter);
        badge->setStyleSheet(
            QString(
                "font-family: 'Gotham', 'Montserrat', sans-serif;"
                "background-color: %1; color: %2; font-size: 11px; font-weight: bold;"
                "padding: 4px 12px; border-radius: 10px; border: none;"
            ).arg(bg, fg)
        );
        stLay->addWidget(badge);
        doctorTable->setCellWidget(row, 5, stWrap);

        QWidget *actWrap = new QWidget();
        actWrap->setStyleSheet("background: transparent;");
        QHBoxLayout *actLay = new QHBoxLayout(actWrap);
        actLay->setContentsMargins(4, 4, 4, 4);
        actLay->setSpacing(6);
        actLay->setAlignment(Qt::AlignCenter);

        QPushButton *viewBtn = new QPushButton("👁 View");
        viewBtn->setCursor(Qt::PointingHandCursor);
        viewBtn->setMinimumHeight(28);
        viewBtn->setStyleSheet(
            "QPushButton {"
            "background-color: #EFF6FF; color: #1D4ED8; font-size: 11px; font-weight: bold;"
            "border: 1px solid #BFDBFE; border-radius: 6px; padding: 2px 9px;"
            "}"
            "QPushButton:hover { background-color: #DBEAFE; }"
        );
        connect(viewBtn, &QPushButton::clicked, this, [this, docId = d->Doc_id]() {
            viewDoctorDetails(docId);
        });

        QPushButton *editBtn = new QPushButton("✎ Edit");
        editBtn->setCursor(Qt::PointingHandCursor);
        editBtn->setMinimumHeight(28);
        editBtn->setStyleSheet(
            "QPushButton {"
            "background-color: #FFFBEB; color: #B45309; font-size: 11px; font-weight: bold;"
            "border: 1px solid #FDE68A; border-radius: 6px; padding: 2px 9px;"
            "}"
            "QPushButton:hover { background-color: #FEF3C7; }"
        );
        connect(editBtn, &QPushButton::clicked, this, [this, docId = d->Doc_id]() {
            editDoctor(docId);
        });

        actLay->addWidget(viewBtn);
        actLay->addWidget(editBtn);
        doctorTable->setCellWidget(row, 6, actWrap);
    }

    isUpdatingChecks = false;
    adjustTableColumns();

    if (doctorTable->verticalScrollBar())
        doctorTable->verticalScrollBar()->setValue(savedVScroll);
}

QList<int> DoctorPage::getCheckedDoctorIds() const
{
    QList<int> ids;
    if (!doctorTable)
        return ids;

    for (int r = 0; r < doctorTable->rowCount(); ++r)
    {
        QWidget *w = doctorTable->cellWidget(r, 0);
        if (!w) continue;
        QCheckBox *cb = w->findChild<QCheckBox *>();
        if (cb && cb->isChecked())
        {
            ids.append(cb->property("docId").toInt());
        }
    }
    return ids;
}

void DoctorPage::onSelectAllToggled(bool checked)
{
    if (!doctorTable)
        return;

    isUpdatingChecks = true;
    for (int r = 0; r < doctorTable->rowCount(); ++r)
    {
        QWidget *w = doctorTable->cellWidget(r, 0);
        if (!w) continue;
        QCheckBox *cb = w->findChild<QCheckBox *>();
        if (cb)
            cb->setChecked(checked);
    }
    isUpdatingChecks = false;
}

void DoctorPage::onRowCheckboxToggled()
{
    if (!doctorTable || !selectAllCheckbox)
        return;

    int total = doctorTable->rowCount();
    int checkedCount = getCheckedDoctorIds().size();
    isUpdatingChecks = true;
    selectAllCheckbox->setChecked(total > 0 && checkedCount == total);
    isUpdatingChecks = false;
}

void DoctorPage::addDoctor()
{
    if (!doctorManager)
        return;

    int nextId = doctorManager->getNextId();

    QDialog dialog(this);
    dialog.setWindowTitle("Add New Doctor");
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet(doctorDialogStyle());

    QFormLayout form(&dialog);
    form.setContentsMargins(20, 20, 20, 20);
    form.setSpacing(10);

    QLabel *idLbl = new QLabel(formatDoctorId(nextId));
    idLbl->setStyleSheet("font-weight: bold; color: #1D4ED8;");

    QLineEdit nameEdit;
    nameEdit.setPlaceholderText("e.g. Dr. Rithy Chea");

    QLineEdit specEdit;
    specEdit.setPlaceholderText("e.g. Cardiology");

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});

    QSpinBox ageSpin;
    ageSpin.setRange(22, 90);
    ageSpin.setValue(35);

    QLineEdit phoneEdit;
    phoneEdit.setPlaceholderText("e.g. 012 345 678");

    QLineEdit shiftEdit;
    shiftEdit.setText("Morning (08:00 - 16:00)");

    QComboBox statusCombo;
    statusCombo.addItems({"Available", "On Duty", "Off Duty"});

    form.addRow("Doctor ID:", idLbl);
    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Specialization *:", &specEdit);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Age:", &ageSpin);
    form.addRow("Phone *:", &phoneEdit);
    form.addRow("Shift Schedule:", &shiftEdit);
    form.addRow("Status:", &statusCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Save Doctor");
    saveBtn.setStyleSheet("background-color: #2563EB; color: white; font-weight: bold; padding: 8px 18px; border-radius: 6px;");
    cancelBtn.setStyleSheet("color: #000000; background-color: #F1F5F9; border: 1px solid #CBD5E1; font-weight: bold; padding: 8px 16px; border-radius: 6px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        QString name = nameEdit.text().trimmed();
        QString spec = specEdit.text().trimmed();
        QString phone = phoneEdit.text().trimmed();
        if (name.isEmpty() || spec.isEmpty() || phone.isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Full Name, Specialization, and Phone are required.");
            return;
        }

        QString st = statusCombo.currentText();
        Doctor newDoc(
            nextId,
            name.toStdString(),
            spec.toStdString(),
            genderCombo.currentText().toStdString(),
            ageSpin.value(),
            phone.toStdString(),
            shiftEdit.text().trimmed().toStdString(),
            (st == "Available"),
            -1,
            st.toStdString()
        );
        doctorManager->addDoctor(newDoc);
        persistDoctors();

        dialog.accept();
        refreshAll();
        emit dataChanged();
    });

    dialog.exec();
}

void DoctorPage::viewDoctorDetails(int docId)
{
    Doctor *d = doctorManager ? doctorManager->findById(docId) : nullptr;
    if (!d)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Doctor Details - " + formatDoctorId(d->Doc_id));
    dialog.setMinimumWidth(440);
    dialog.setStyleSheet(doctorDialogStyle());

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    QLabel *header = new QLabel(QString("%1 (%2)").arg(QString::fromStdString(d->Doc_name), formatDoctorId(d->Doc_id)));
    header->setStyleSheet("font-size: 18px; font-weight: bold; color: #0F2942;");
    layout->addWidget(header);

    QFormLayout *form = new QFormLayout();
    form->setSpacing(8);
    form->addRow("Doctor ID:", new QLabel(formatDoctorId(d->Doc_id)));
    form->addRow("Full Name:", new QLabel(QString::fromStdString(d->Doc_name)));
    form->addRow("Specialization:", new QLabel(QString::fromStdString(d->speciality)));
    form->addRow("Gender:", new QLabel(d->gender.empty() ? "Not Available" : QString::fromStdString(d->gender)));
    form->addRow("Age:", new QLabel(d->age > 0 ? QString::number(d->age) : "Not Available"));
    form->addRow("Phone:", new QLabel(QString::fromStdString(d->Doc_phone)));
    form->addRow("Shift Schedule:", new QLabel(d->shift.empty() ? "Not Assigned" : QString::fromStdString(d->shift)));
    form->addRow("Status:", new QLabel(effectiveStatus(d)));
    form->addRow("Current Patient ID:", new QLabel(d->currentPatientId > 0 ? QString::number(d->currentPatientId) : "None"));
    layout->addLayout(form);

    QPushButton *closeBtn = new QPushButton("Close");
    closeBtn->setStyleSheet("background-color: #0F2942; color: white; font-weight: bold; padding: 8px 20px; border-radius: 6px;");
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);

    dialog.exec();
}

void DoctorPage::editDoctor(int docId)
{
    Doctor *d = doctorManager ? doctorManager->findById(docId) : nullptr;
    if (!d)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Doctor - " + formatDoctorId(d->Doc_id));
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet(doctorDialogStyle());

    QFormLayout form(&dialog);
    form.setContentsMargins(20, 20, 20, 20);
    form.setSpacing(10);

    QLineEdit nameEdit(QString::fromStdString(d->Doc_name));
    QLineEdit specEdit(QString::fromStdString(d->speciality));

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});
    genderCombo.setCurrentText(QString::fromStdString(d->gender));

    QSpinBox ageSpin;
    ageSpin.setRange(22, 90);
    ageSpin.setValue(d->age > 0 ? d->age : 35);

    QLineEdit phoneEdit(QString::fromStdString(d->Doc_phone));
    QLineEdit shiftEdit(QString::fromStdString(d->shift));

    QComboBox statusCombo;
    statusCombo.addItems({"Available", "On Duty", "Off Duty"});
    statusCombo.setCurrentText(effectiveStatus(d));

    form.addRow("Doctor ID:", new QLabel(formatDoctorId(d->Doc_id)));
    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Specialization *:", &specEdit);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Age:", &ageSpin);
    form.addRow("Phone *:", &phoneEdit);
    form.addRow("Shift Schedule:", &shiftEdit);
    form.addRow("Status:", &statusCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Save Changes");
    saveBtn.setStyleSheet("background-color: #2563EB; color: white; font-weight: bold; padding: 8px 18px; border-radius: 6px;");
    cancelBtn.setStyleSheet("color: #000000; background-color: #F1F5F9; border: 1px solid #CBD5E1; font-weight: bold; padding: 8px 16px; border-radius: 6px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        if (nameEdit.text().trimmed().isEmpty() || specEdit.text().trimmed().isEmpty() || phoneEdit.text().trimmed().isEmpty())
        {
            QMessageBox::warning(&dialog, "Validation Error", "Full Name, Specialization, and Phone are required.");
            return;
        }

        QString st = statusCombo.currentText();
        d->Doc_name = nameEdit.text().trimmed().toStdString();
        d->speciality = specEdit.text().trimmed().toStdString();
        d->gender = genderCombo.currentText().toStdString();
        d->age = ageSpin.value();
        d->Doc_phone = phoneEdit.text().trimmed().toStdString();
        d->shift = shiftEdit.text().trimmed().toStdString();
        d->status = st.toStdString();
        d->isAvailable = (st == "Available");

        persistDoctors();
        dialog.accept();
        refreshAll();
        emit dataChanged();
    });

    dialog.exec();
}

void DoctorPage::manageSchedule()
{
    QList<int> ids = getCheckedDoctorIds();
    if (ids.isEmpty())
    {
        QMessageBox::information(this, "Select Doctor", "Please check at least one doctor to manage their shift schedule.");
        return;
    }

    Doctor *first = doctorManager->findById(ids.first());
    QString currentShift = first ? QString::fromStdString(first->shift) : "Morning (08:00 - 16:00)";

    QDialog dialog(this);
    dialog.setWindowTitle("Manage Doctor Schedule");
    dialog.setMinimumWidth(420);
    dialog.setStyleSheet(doctorDialogStyle());

    QFormLayout form(&dialog);
    form.setContentsMargins(20, 20, 20, 20);
    form.setSpacing(12);

    QComboBox presetCombo;
    presetCombo.setEditable(true);
    presetCombo.addItems({
        "Morning (08:00 - 16:00)",
        "Afternoon (13:00 - 21:00)",
        "Day (07:00 - 19:00)",
        "Night (19:00 - 07:00)",
        "On-Call (24 Hours)"
    });
    presetCombo.setCurrentText(currentShift);

    form.addRow("Selected Doctors:", new QLabel(QString::number(ids.size()) + " doctor(s)"));
    form.addRow("Shift Schedule:", &presetCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Save Schedule");
    saveBtn.setStyleSheet("background-color: #7C3AED; color: white; font-weight: bold; padding: 8px 18px; border-radius: 6px;");
    cancelBtn.setStyleSheet("color: #000000; background-color: #F1F5F9; border: 1px solid #CBD5E1; font-weight: bold; padding: 8px 16px; border-radius: 6px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        QString newShift = presetCombo.currentText().trimmed();
        if (newShift.isEmpty())
        {
            QMessageBox::warning(&dialog, "Input Error", "Shift schedule cannot be empty.");
            return;
        }
        for (int id : ids)
        {
            Doctor *d = doctorManager->findById(id);
            if (d)
                d->shift = newShift.toStdString();
        }
        persistDoctors();
        dialog.accept();
        refreshAll();
        emit dataChanged();
    });

    dialog.exec();
}

void DoctorPage::updateStatus()
{
    QList<int> ids = getCheckedDoctorIds();
    if (ids.isEmpty())
    {
        QMessageBox::information(this, "Select Doctor", "Please check at least one doctor to update status.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Update Doctor Status");
    dialog.setMinimumWidth(380);
    dialog.setStyleSheet(doctorDialogStyle());

    QFormLayout form(&dialog);
    form.setContentsMargins(20, 20, 20, 20);
    form.setSpacing(12);

    QComboBox statusCombo;
    statusCombo.addItems({"Available", "On Duty", "Off Duty"});

    form.addRow("Selected Doctors:", new QLabel(QString::number(ids.size()) + " doctor(s)"));
    form.addRow("New Status:", &statusCombo);

    QHBoxLayout btnLayout;
    QPushButton cancelBtn("Cancel");
    QPushButton saveBtn("Apply Status");
    saveBtn.setStyleSheet("background-color: #0D9488; color: white; font-weight: bold; padding: 8px 18px; border-radius: 6px;");
    cancelBtn.setStyleSheet("color: #000000; background-color: #F1F5F9; border: 1px solid #CBD5E1; font-weight: bold; padding: 8px 16px; border-radius: 6px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]() {
        QString st = statusCombo.currentText();
        for (int id : ids)
        {
            Doctor *d = doctorManager->findById(id);
            if (d)
            {
                d->status = st.toStdString();
                d->isAvailable = (st == "Available");
            }
        }
        persistDoctors();
        dialog.accept();
        refreshAll();
        emit dataChanged();
    });

    dialog.exec();
}

void DoctorPage::removeSelectedDoctors()
{
    QList<int> ids = getCheckedDoctorIds();
    if (ids.isEmpty())
    {
        QMessageBox::information(this, "Select Doctor", "Please check at least one doctor to remove.");
        return;
    }

    auto reply = QMessageBox::question(
        this,
        "Confirm Removal",
        QString("Are you sure you want to remove %1 selected doctor(s)?").arg(ids.size()),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes)
    {
        for (int id : ids)
        {
            doctorManager->removeDoctor(id);
        }
        persistDoctors();
        refreshAll();
        emit dataChanged();
    }
}
