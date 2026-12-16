#include "../include/PatientManager.h"
#include "../include/utils.h"
#include <string>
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

int PatientManager::addPatient( Patient *patient)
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
    return patient->id;
}

int PatientManager::getPatientCount() const
{
    return count;
}

Patient *PatientManager::findPatientInfo(int id)const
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
            return true;
        }
        prev = cur;
        cur = cur->next;
    }

    return false;
}

bool PatientManager::updatePatient(int id, PatientField field, const string &newValue)
{
    Patient *patient  = findPatientInfo(id);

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

    return true;
}
