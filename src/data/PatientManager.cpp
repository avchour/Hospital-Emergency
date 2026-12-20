#include "../include/PatientManager.h"
#include "../include/utils.h"
#include <string>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

PatientManager::PatientManager() = default;

PatientManager::~PatientManager()
{

    PatientNode *current = head;

    while (current != nullptr)
    {
        PatientNode *temp = current;
        current = current->next;

        delete temp->patient;
        delete temp;
    }

    head = nullptr;
    tail = nullptr;
    count = 0;
}

int PatientManager::addPatient(Patient *patient)
{
    if (patient == nullptr)
        return 0;

    patient->id = nextPatientID++;
    PatientNode *patientNode = new PatientNode(patient);

    if (head == nullptr)
    {
        head = patientNode;
        tail = patientNode;
    }
    else
    {
        tail->next = patientNode;
        tail = patientNode;
    }

    count++;

    saveToFile();

    return patient->id;
}

int PatientManager::getPatientCount() const
{
    return count;
}

Patient *PatientManager::findPatientInfo(int id) const
{
    PatientNode *current = head;

    while (current != nullptr)
    {
        if (current->patient->id == id)
            return current->patient;

        current = current->next;
    }

    return nullptr;
}

Patient *PatientManager::getPatientAt(int index) const
{
    PatientNode *cur = head;

    for (int i = 0; i < index && cur != nullptr; i++)
    {
        cur = cur->next;
    }

    return cur != nullptr ? cur->patient : nullptr;
}

bool PatientManager::removePatient(int id)
{
    PatientNode *cur = head;
    PatientNode *prev = nullptr;

    while (cur != nullptr)
    {
        if (cur->patient->id == id)
        {
            if (cur == head)
            {
                head = cur->next;
                if (head == nullptr)
                    tail = nullptr;
            }
            else
            {
                prev->next = cur->next;
            }

            if (cur == tail)
            {
                tail = prev;
            }

            delete cur->patient;
            delete cur;
            count--;

            saveToFile();

            return true;
        }

        prev = cur;
        cur = cur->next;
    }

    return false;
}

bool PatientManager::updatePatient(int id, PatientField field, const string &newValue)
{
    Patient *patient = findPatientInfo(id);

    if (patient == nullptr)
        return false;

    switch (field)
    {
    case NAME:
        if (newValue.empty())
            return false;

        patient->name = newValue;
        break;

    case AGE:
        if (!Utils::isValidNonNegativeInteger(newValue))
            return false;

        patient->age = stoi(newValue);
        break;

    case GENDER:
        if (newValue.empty())
            return false;

        patient->gender = newValue;
        break;

    case PHONE:
        if (!Utils::isValidPhone(newValue))
            return false;

        patient->phone = newValue;
        break;

    case ADDRESS:
        patient->address = newValue;
        break;

    default:
        return false;
    }

    saveToFile(); // Save data

    return true;
}

// Save data to file
bool PatientManager::saveToFile(const string &filename) const
{
    ofstream file(filename);

    if (!file.is_open())
    {
        cerr << "Cannot open patient file!" << endl;
        return false;
    }

    file << nextPatientID << endl;

    PatientNode *cur = head;

    while (cur != nullptr)
    {
        Patient *p = cur->patient;

        file << p->id << " "
             << quoted(p->name) << " "
             << p->age << " "
             << quoted(p->gender) << " "
             << quoted(p->phone) << " "
             << quoted(p->address) << endl;

        cur = cur->next;
    }

    file.close();

    return !file.fail();
}

// Load data from file
bool PatientManager::loadFromFile(const string &filename)
{
    ifstream file(filename);

    if (!file.is_open() || head != nullptr)
        return false;

    if (!(file >> nextPatientID) || nextPatientID <= 0)
        return false;

    Patient p;

    while (file >> ws && !file.eof())
    {
        if (!(file >> p.id >> quoted(p.name) >> p.age >> quoted(p.gender) >> quoted(p.phone) >> quoted(p.address)))
        {
            return false;
        }

        Patient *patient = new Patient(p);
        PatientNode *patientNode = new PatientNode(patient);

        if (head == nullptr)
        {
            head = patientNode;
            tail = patientNode;
        }
        else
        {
            tail->next = patientNode;
            tail = patientNode;
        }

        if (patient->id >= nextPatientID)
            nextPatientID = patient->id + 1;

        count++;
    }

    return file.eof() && !file.bad();
}