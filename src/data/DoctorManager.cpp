#include "../include/DoctorManager.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <ctime>
#include <stdexcept>
using namespace std;

DoctorManager::DoctorManager()
{
    head = NULL;
    tail = NULL;
    doctorCount = 0;
}
DoctorManager::~DoctorManager()
{
    DoctorNode *current = head;
    while (current != NULL)
    {
        DoctorNode *nextNode = current->next;
        delete current;
        current = nextNode;
    }
}

void DoctorManager::addDoctor(const Doctor &d)
{
    DoctorNode *newNode = new DoctorNode;
    newNode->data = d;
    if (newNode->data.currentPatientId <= 0)
        newNode->data.currentPatientId = -1;

    if (head == NULL)
    {
        head = newNode;
        tail = newNode;
    }
    else
    {
        newNode->pre = tail;
        tail->next = newNode;
        tail = newNode;
    }
    doctorCount++;
}
bool DoctorManager::removeDoctor(int id)
{
    DoctorNode *current = head;

    while (current != NULL)
    {
        if (current->data.Doc_id == id)
        {
            // Do not delete a doctor while that doctor is assigned to a patient.
            if (current->data.currentPatientId > 0)
                return false;

            if (current->pre != NULL)
            {
                current->pre->next = current->next; // remove the current and let the pre point to next
            }
            else
            {
                head = current->next;
            }
            if (current->next != NULL)
            {
                current->next->pre = current->pre;
            }
            else
            {
                tail = current->pre;
            }
            delete current;
            doctorCount--;
            return true;
        }
        current = current->next;
    }
    return false;
}

Doctor *DoctorManager::findById(int id)
{
    DoctorNode *t = head;
    while (t != nullptr)
    {
        if (t->data.Doc_id == id)
        {
            return &t->data;
        }
        t = t->next;
    }
    return nullptr;
}

Doctor *DoctorManager::findByPatientId(int patientId)
{
    if (patientId <= 0)
        return nullptr;

    DoctorNode *t = head;
    while (t != nullptr)
    {
        if (t->data.currentPatientId == patientId)
        {
            return &t->data;
        }
        t = t->next;
    }
    return nullptr;
}

Doctor *DoctorManager::getFirstAvailable()
{
    DoctorNode *t = head;
    while (t != nullptr)
    {
        if (isAvailableNow(t->data))
        {
            return &t->data;
        }
        t = t->next;
    }
    return nullptr;
}

Doctor *DoctorManager::getAvailableBySpeciality(const std::string &speciality)
{
    DoctorNode *t = head;
    while (t != nullptr)
    {
        if (t->data.speciality == speciality && isAvailableNow(t->data))
        {
            return &t->data;
        }
        t = t->next;
    }
    return nullptr;
}

bool DoctorManager::assignPatient(int doctorId, int patientId)
{
    Doctor *d = findById(doctorId);
    if (d == nullptr || patientId <= 0 || !isAvailableNow(*d) ||
        findByPatientId(patientId) != nullptr)
    {
        return false;
    }
    d->currentPatientId = patientId;
    return true;
}

bool DoctorManager::releaseDoctor(int doctorId)
{
    Doctor *d = findById(doctorId);
    if (d == nullptr)
    {
        return false;
    }
    d->currentPatientId = -1;
    return true;
}

bool DoctorManager::releasePatient(int patientId)
{
    if (patientId <= 0)
        return false;

    bool released = false;
    DoctorNode *t = head;
    while (t != nullptr)
    {
        if (t->data.currentPatientId == patientId)
        {
            t->data.currentPatientId = -1;
            released = true;
        }
        t = t->next;
    }
    return released;
}

Doctor *DoctorManager::getAt(int index)
{
    if (index < 0 || index >= doctorCount)
    {
        return nullptr;
    }
    if (index < doctorCount / 2)
    {
        // closer to the front: walk forward from head
        DoctorNode *cur = head;
        for (int i = 0; i < index; i++)
            cur = cur->next;
        return &cur->data;
    }
    else
    {
        // closer to the back: walk backward from tail
        DoctorNode *cur = tail;
        for (int i = doctorCount - 1; i > index; i--)
            cur = cur->pre;
        return &cur->data;
    }
}

int DoctorManager::getNextId() const
{
    int maxId = 0;
    DoctorNode *cur = head;
    while (cur != NULL)
    {
        if (cur->data.Doc_id > maxId)
            maxId = cur->data.Doc_id;
        cur = cur->next;
    }
    return maxId + 1;
}

void DoctorManager::seedDefaultDoctors()
{
    addDoctor(Doctor(1, "Dr. Sok Vanna", "Cardiology", "Male", 44, "012 345 678", "Morning (08:00 - 16:00)", -1));
    addDoctor(Doctor(2, "Dr. Chan Dara", "Emergency Medicine", "Male", 39, "011 234 567", "Day (07:00 - 19:00)", -1));
    addDoctor(Doctor(3, "Dr. Keo Sophany", "Pediatrics", "Female", 36, "093 456 789", "Morning (08:00 - 16:00)", -1));
    addDoctor(Doctor(4, "Dr. Heng Sovan", "Surgery", "Male", 48, "010 987 654", "Night (19:00 - 07:00)", -1));
    addDoctor(Doctor(5, "Dr. Mey Sreyleak", "Internal Medicine", "Female", 41, "092 876 543", "Afternoon (13:00 - 21:00)", -1));
    addDoctor(Doctor(6, "Dr. Lim Piseth", "Radiology", "Male", 37, "015 123 456", "Morning (08:00 - 16:00)", -1));
}

bool DoctorManager::loadFromFile(const std::string &filePath)
{
    std::ifstream in(filePath);
    if (!in.is_open())
        return false;

    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string idText, name, spec, gender, ageText, phone, shift;
        std::string eighthField, ninthField;

        if (!std::getline(ss, idText, '|') ||
            !std::getline(ss, name, '|') ||
            !std::getline(ss, spec, '|') ||
            !std::getline(ss, gender, '|') ||
            !std::getline(ss, ageText, '|') ||
            !std::getline(ss, phone, '|') ||
            !std::getline(ss, shift, '|'))
        {
            continue;
        }

        // Older files used: ...|shift|status|currentPatientId.
        // New files use:    ...|shift|currentPatientId.
        std::getline(ss, eighthField, '|');
        std::getline(ss, ninthField, '|');

        int patientId = -1;
        try
        {
            const bool legacyStatus = eighthField == "Available" ||
                                      eighthField == "On Duty" ||
                                      eighthField == "Off Duty";
            if (legacyStatus)
                patientId = ninthField.empty() ? -1 : std::stoi(ninthField);
            else if (!eighthField.empty())
                patientId = std::stoi(eighthField);

            Doctor doctor(
                std::stoi(idText), name, spec, gender,
                std::stoi(ageText), phone, shift, patientId);
            addDoctor(doctor);
        }
        catch (const std::exception &)
        {
            // Skip malformed records instead of terminating the application.
            continue;
        }
    }

    return true;
}

bool DoctorManager::saveToFile(const std::string &filePath) const
{
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open())
        return false;

    for (DoctorNode *cur = head; cur != nullptr; cur = cur->next)
    {
        const Doctor &d = cur->data;
        out << d.Doc_id << "|"
            << d.Doc_name << "|"
            << d.speciality << "|"
            << d.gender << "|"
            << d.age << "|"
            << d.Doc_phone << "|"
            << d.shift << "|"
            << d.currentPatientId << "\n";
    }

    return static_cast<bool>(out);
}

bool DoctorManager::isWithinShift(const std::string &shift)
{
    static const std::regex timeRange(R"((\d{1,2}):(\d{2})\s*-\s*(\d{1,2}):(\d{2}))");
    std::smatch match;
    if (!std::regex_search(shift, match, timeRange))
        return true; // Preserve support for free-form shifts without a time range.

    const int startHour = std::stoi(match[1].str());
    const int startMinute = std::stoi(match[2].str());
    const int endHour = std::stoi(match[3].str());
    const int endMinute = std::stoi(match[4].str());

    if (startHour > 23 || endHour > 23 ||
        startMinute > 59 || endMinute > 59)
        return false;

    const int start = startHour * 60 + startMinute;
    const int end = endHour * 60 + endMinute;
    if (start == end)
        return false;

    const std::time_t now = std::time(nullptr);
    const std::tm *local = std::localtime(&now);
    if (!local)
        return false;
    const int current = local->tm_hour * 60 + local->tm_min;

    if (start < end)
        return current >= start && current < end;
    return current >= start || current < end; // Overnight shift, e.g. 19:00-07:00.
}

bool DoctorManager::isAvailableNow(const Doctor &doctor) const
{
    return doctor.currentPatientId <= 0 && isWithinShift(doctor.shift);
}

std::string DoctorManager::getStatus(const Doctor &doctor) const
{
    if (doctor.currentPatientId > 0)
        return "On Duty";
    return isWithinShift(doctor.shift) ? "Available" : "Off Duty";
}
