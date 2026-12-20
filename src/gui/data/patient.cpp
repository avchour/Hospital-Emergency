#include "../include/patient.h"
#include "../include/UiHelpers.h"
#include "../../include/PatientManager.h"
#include "../../include/utils.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

PatientPage::PatientPage(PatientManager *manager, QWidget *parent)
    : QWidget(parent),
      patientManager(manager),
      searchInput(nullptr),
      patientTable(nullptr),
      addButton(nullptr),
      editButton(nullptr),
      removeButton(nullptr),
      totalLabel(nullptr),
      selectedPatientId(-1),
      isUpdatingSelection(false)
{
    setupUI();
    refreshTable();
}

void PatientPage::setupUI()
{
    setObjectName("patientPage");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Title & Subtitle
    QLabel *title = new QLabel("Patient Management");
    title->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 26px; font-weight: bold; color: #172554;");

    QLabel *subtitle = new QLabel("View, register, and update patient records");
    subtitle->setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; font-size: 15px; color: #64748B;");

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    // Controls: Search & Add
    QHBoxLayout *controls = new QHBoxLayout();
//add padding
    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search by Patient ID or Name...");
    searchInput->setMinimumHeight(40);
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
    connect(searchInput, &QLineEdit::textChanged, this, &PatientPage::refreshTable);

    addButton = new QPushButton("+ Register New Patient");
    addButton->setMinimumHeight(40);
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setStyleSheet(UiHelpers::buttonStyle("#15803D", "#166534", QString(), 6, "0 16px"));
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);

    controls->addWidget(searchInput);
    controls->addWidget(addButton);
    mainLayout->addLayout(controls);

    // Table with Select checkbox column
    patientTable = new QTableWidget();
    patientTable->setColumnCount(7);
    patientTable->setHorizontalHeaderLabels({"Select", "Patient ID", "Full Name", "Age", "Gender", "Phone", "Address"});
    patientTable->horizontalHeader()->setMinimumSectionSize(65);
    UiHelpers::configureSmoothTable(patientTable, false);
    connect(patientTable, &QTableWidget::cellClicked, this, &PatientPage::selectPatientFromRow);
    patientTable->setStyleSheet(UiHelpers::tableStyle(8, true));
    mainLayout->addWidget(patientTable, 1);

    // Bottom action bar
    QHBoxLayout *bottomLayout = new QHBoxLayout();

    totalLabel = new QLabel("Total Registered: 0");
    totalLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #475569;");

    editButton = new QPushButton("Edit Patient Details");
    editButton->setMinimumHeight(38);
    editButton->setEnabled(false);
    editButton->setCursor(Qt::PointingHandCursor);
    editButton->setStyleSheet(UiHelpers::buttonStyle("#2563EB", "#1D4ED8", QString(), 6, "8px 16px"));
    connect(editButton, &QPushButton::clicked, this, &PatientPage::editPatient);

    removeButton = new QPushButton("Remove Selected Patient");
    removeButton->setMinimumHeight(38);
    removeButton->setEnabled(false);
    removeButton->setCursor(Qt::PointingHandCursor);
    removeButton->setStyleSheet(UiHelpers::buttonStyle("#DC2626", "#B91C1C", QString(), 6, "8px 16px"));
    connect(removeButton, &QPushButton::clicked, this, &PatientPage::removeSelectedPatient);

    bottomLayout->addWidget(totalLabel);
    bottomLayout->addStretch();
    bottomLayout->addWidget(editButton);
    bottomLayout->addWidget(removeButton);

    mainLayout->addLayout(bottomLayout);
    adjustTableColumns();
}

void PatientPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    adjustTableColumns();
}

void PatientPage::adjustTableColumns()
{
    const int minW[7] = {65, 90, 150, 60, 80, 110, 150};
    UiHelpers::adjustTableColumns(patientTable, minW, 7, 0);
}

void PatientPage::highlightRow(int row, bool selected)
{
    UiHelpers::highlightTableRow(patientTable, row, selected, 1, patientTable->columnCount() - 1);
}

void PatientPage::setSelectedPatient(int patientId)
{
    if (!patientManager || !patientManager->findPatientInfo(patientId))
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

void PatientPage::selectPatientFromRow(int row, int column)
{
    Q_UNUSED(column);
    if (row < 0 || row >= patientTable->rowCount())
        return;

    QTableWidgetItem *idItem = patientTable->item(row, 1);
    if (idItem)
        setSelectedPatient(idItem->text().toInt());
}

void PatientPage::updateActionButtons()
{
    bool hasSelection = (selectedPatientId >= 0);
    if (editButton)
        editButton->setEnabled(hasSelection);
    if (removeButton)
        removeButton->setEnabled(hasSelection);
}

void PatientPage::onPatientCheckboxToggled(int patientId, bool checked, QCheckBox *senderCheckBox)
{
    if (isUpdatingSelection)
        return;

    isUpdatingSelection = true;

    if (checked)
    {
        selectedPatientId = patientId;

        // Uncheck all other checkboxes in the table
        for (int r = 0; r < patientTable->rowCount(); ++r)
        {
            QWidget *cellWidget = patientTable->cellWidget(r, 0);
            if (cellWidget)
            {
                QCheckBox *cb = cellWidget->findChild<QCheckBox *>();
                if (cb && cb != senderCheckBox)
                {
                    if (cb->isChecked())
                    {
                        cb->setChecked(false);
                    }
                    highlightRow(r, false);
                }
                else if (cb == senderCheckBox)
                {
                    highlightRow(r, true);
                }
            }
        }
    }
    else
    {
        if (selectedPatientId == patientId)
        {
            selectedPatientId = -1;
        }

        for (int r = 0; r < patientTable->rowCount(); ++r)
        {
            QWidget *cellWidget = patientTable->cellWidget(r, 0);
            if (cellWidget)
            {
                QCheckBox *cb = cellWidget->findChild<QCheckBox *>();
                if (cb == senderCheckBox)
                {
                    highlightRow(r, false);
                }
            }
        }
    }

    updateActionButtons();
    isUpdatingSelection = false;
}

void PatientPage::refreshTable()
{
    int savedVScroll = patientTable->verticalScrollBar() ? patientTable->verticalScrollBar()->value() : 0;
    int savedHScroll = patientTable->horizontalScrollBar() ? patientTable->horizontalScrollBar()->value() : 0;

    patientTable->setRowCount(0);

    if (!patientManager)
    {
        selectedPatientId = -1;
        updateActionButtons();
        return;
    }

    const QString query = searchInput ? searchInput->text().trimmed() : QString();
    const int count = patientManager->getPatientCount();
    int matchCount = 0;
    bool selectedStillVisible = false;
    isUpdatingSelection = true;

    for (int i = 0; i < count; i++)
    {
        Patient *p = patientManager->getPatientAt(i);
        if (!p)
            continue;

        const QString idStr = QString::number(p->id);
        const QString nameStr = QString::fromStdString(p->name);

        if (!query.isEmpty() &&
            !idStr.contains(query, Qt::CaseInsensitive) &&
            !nameStr.contains(query, Qt::CaseInsensitive))
        {
            continue;
        }

        const int row = patientTable->rowCount();
        patientTable->insertRow(row);

        // Column 0: Checkbox
        QWidget *cellWidget = new QWidget();
        cellWidget->setStyleSheet("background: transparent;");
        QHBoxLayout *cellLayout = new QHBoxLayout(cellWidget);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        cellLayout->setAlignment(Qt::AlignCenter);

        QCheckBox *cb = new QCheckBox(cellWidget);
        cb->setCursor(Qt::PointingHandCursor);
        const bool isChecked = (p->id == selectedPatientId);
        if (isChecked)
        {
            cb->setChecked(true);
            selectedStillVisible = true;
        }

        connect(cb, &QCheckBox::toggled, this, [this, pId = p->id, cb](bool checked)
                {
            if (isUpdatingSelection) return;
            onPatientCheckboxToggled(pId, checked, cb); });

        cellLayout->addWidget(cb);
        patientTable->setCellWidget(row, 0, cellWidget);

        // Columns 1-6: Patient data items (non-selectable to prevent row-click selection)
        QTableWidgetItem *item0 = new QTableWidgetItem(idStr);
        QTableWidgetItem *item1 = new QTableWidgetItem(nameStr);
        QTableWidgetItem *item2 = new QTableWidgetItem(QString::number(p->age));
        QTableWidgetItem *item3 = new QTableWidgetItem(QString::fromStdString(p->gender));
        QTableWidgetItem *item4 = new QTableWidgetItem(QString::fromStdString(p->phone));
        QTableWidgetItem *item5 = new QTableWidgetItem(QString::fromStdString(p->address));

        item0->setTextAlignment(Qt::AlignCenter);
        item2->setTextAlignment(Qt::AlignCenter);
        item3->setTextAlignment(Qt::AlignCenter);

        QList<QTableWidgetItem *> items = {item0, item1, item2, item3, item4, item5};
        for (int col = 0; col < items.size(); ++col)
        {
            items[col]->setFlags(Qt::ItemIsEnabled);
            patientTable->setItem(row, col + 1, items[col]);
        }

        highlightRow(row, isChecked);
        matchCount++;
    }

    isUpdatingSelection = false;

    totalLabel->setText(query.isEmpty()
                            ? "Total Registered: " + QString::number(count)
                            : "Matches found: " + QString::number(matchCount));

    if (!selectedStillVisible)
    {
        selectedPatientId = -1;
    }
    updateActionButtons();
    adjustTableColumns();

    if (patientTable->verticalScrollBar())
    {
        patientTable->verticalScrollBar()->setValue(savedVScroll);
    }
    if (patientTable->horizontalScrollBar())
    {
        patientTable->horizontalScrollBar()->setValue(savedHScroll);
    }
}

void PatientPage::addPatient()
{
    if (!patientManager)
    {
        QMessageBox::warning(this, "Unavailable", "Patient manager is not connected.");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Register New Patient");
    dialog.setMinimumWidth(420);

    QFormLayout form(&dialog);

    QLineEdit nameEdit;
    nameEdit.setPlaceholderText("e.g. John Doe");

    QSpinBox ageSpin;
    ageSpin.setRange(0, 130);
    ageSpin.setValue(30);

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});

    QLineEdit phoneEdit;
    phoneEdit.setPlaceholderText("e.g. 012345678");

    QLineEdit addressEdit;
    addressEdit.setPlaceholderText("e.g. Phnom Penh");

    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Age *:", &ageSpin);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Phone Number:", &phoneEdit);
    form.addRow("Home Address:", &addressEdit);

    QHBoxLayout btnLayout;
    QPushButton saveBtn("Register Patient");
    QPushButton cancelBtn("Cancel");
    saveBtn.setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; background-color: #15803D; color: #FFFFFF; font-weight: bold; padding: 6px 14px;");
    cancelBtn.setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; padding: 6px 14px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]()
            {
        const std::string nameVal = nameEdit.text().trimmed().toStdString();
        if (nameVal.empty())
        {
            QMessageBox::warning(&dialog, "Input Error", "Patient name cannot be empty.");
            return;
        }

        const std::string phoneVal = phoneEdit.text().trimmed().toStdString();
        if (!phoneVal.empty() && !Utils::isValidPhone(phoneVal))
        {
            QMessageBox::warning(&dialog, "Input Error", "Phone number may contain only digits, spaces, '+', or '-'.");
            return;
        }

        Patient *newPatient = new Patient{
            0,
            nameVal,
            ageSpin.value(),
            genderCombo.currentText().toStdString(),
            phoneVal,
            addressEdit.text().trimmed().toStdString()
        };

        int newId = patientManager->addPatient(newPatient);
        QMessageBox::information(this, "Success", "Registered patient successfully with ID: " + QString::number(newId));
        dialog.accept();
        refreshTable();
        emit dataChanged(); });

    dialog.exec();
}

void PatientPage::editPatient()
{
    if (!patientManager)
        return;
    if (selectedPatientId < 0)
    {
        QMessageBox::warning(this, "Select Patient", "Please select a patient by clicking its row or checkbox to edit.");
        return;
    }

    int patientId = selectedPatientId;
    Patient *p = patientManager ? patientManager->findPatientInfo(patientId) : nullptr;
    if (!p)
    {
        QMessageBox::critical(this, "Error", "Could not find patient with ID: " + QString::number(patientId));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Patient Details - ID: " + QString::number(patientId));
    dialog.setMinimumWidth(420);

    QFormLayout form(&dialog);

    QLineEdit nameEdit(QString::fromStdString(p->name));
    QSpinBox ageSpin;
    ageSpin.setRange(0, 130);
    ageSpin.setValue(p->age);

    QComboBox genderCombo;
    genderCombo.addItems({"Male", "Female", "Other"});
    const QString currentGender = QString::fromStdString(p->gender);
    if (!currentGender.isEmpty() && genderCombo.findText(currentGender) < 0)
        genderCombo.addItem(currentGender);
    genderCombo.setCurrentText(currentGender);

    QLineEdit phoneEdit(QString::fromStdString(p->phone));
    QLineEdit addressEdit(QString::fromStdString(p->address));

    form.addRow("Full Name *:", &nameEdit);
    form.addRow("Age *:", &ageSpin);
    form.addRow("Gender:", &genderCombo);
    form.addRow("Phone Number:", &phoneEdit);
    form.addRow("Home Address:", &addressEdit);

    QHBoxLayout btnLayout;
    QPushButton saveBtn("Save Changes");
    QPushButton cancelBtn("Cancel");
    saveBtn.setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; background-color: #2563EB; color: white; font-weight: bold; padding: 6px 14px;");
    cancelBtn.setStyleSheet("font-family: 'Gotham', 'Montserrat', sans-serif; padding: 6px 14px;");
    btnLayout.addStretch();
    btnLayout.addWidget(&cancelBtn);
    btnLayout.addWidget(&saveBtn);
    form.addRow(&btnLayout);

    connect(&cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(&saveBtn, &QPushButton::clicked, [&]()
            {
        const std::string nameVal = nameEdit.text().trimmed().toStdString();
        if (nameVal.empty())
        {
            QMessageBox::warning(&dialog, "Input Error", "Patient name cannot be empty.");
            return;
        }

        const std::string phoneVal = phoneEdit.text().trimmed().toStdString();
        if (!phoneVal.empty() && !Utils::isValidPhone(phoneVal))
        {
            QMessageBox::warning(&dialog, "Input Error",
                                 "Phone number may contain only digits, spaces, '+', or '-'.");
            return;
        }

        const bool ok =
            patientManager->updatePatient(patientId, NAME, nameVal) &&
            patientManager->updatePatient(patientId, AGE, std::to_string(ageSpin.value())) &&
            patientManager->updatePatient(patientId, GENDER, genderCombo.currentText().toStdString()) &&
            patientManager->updatePatient(patientId, PHONE, phoneVal) &&
            patientManager->updatePatient(patientId, ADDRESS, addressEdit.text().trimmed().toStdString());

        if (!ok)
        {
            QMessageBox::warning(&dialog, "Update Failed", "Could not update one or more patient fields.");
            return;
        }

        QMessageBox::information(this, "Success", "Patient information updated.");
        dialog.accept();
        refreshTable();
        emit dataChanged(); });

    dialog.exec();
}

void PatientPage::removeSelectedPatient()
{
    if (!patientManager)
        return;
    if (selectedPatientId < 0)
    {
        QMessageBox::warning(this, "Select Patient", "Please select a patient by clicking its row or checkbox to remove.");
        return;
    }

    int patientId = selectedPatientId;
    Patient *p = patientManager ? patientManager->findPatientInfo(patientId) : nullptr;
    QString name = p ? QString::fromStdString(p->name) : ("#" + QString::number(patientId));

    auto reply = QMessageBox::question(
        this,
        "Confirm Deletion",
        "Are you sure you want to remove patient #" + QString::number(patientId) + " (" + name + ")?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes)
    {
        if (patientManager->removePatient(patientId))
        {
            emit patientRemoved(patientId);
            QMessageBox::information(this, "Removed", "Patient record successfully removed.");
            selectedPatientId = -1;
            refreshTable();
            emit dataChanged();
        }
        else
        {
            QMessageBox::warning(this, "Error", "Failed to remove patient.");
        }
    }
}
