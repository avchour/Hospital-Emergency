#include "../include/DoctorManager.h"
#include <fstream>
#include <sstream>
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

void DoctorManager::addDoctor(const Doctor& d){
    DoctorNode *newNode = new DoctorNode;
    newNode->data = d;

    if(head == NULL){
        head = newNode;
        tail = newNode;
    }else{
        newNode->pre = tail;
        tail->next = newNode;
        tail = newNode;
    }
    doctorCount++;
}
bool DoctorManager::removeDoctor(int id){
    DoctorNode *current = head;

    while(current != NULL){
        if(current->data.Doc_id == id){
            if(current->pre != NULL){
                current->pre->next = current->next; // remove the current and let the pre point to next
            }else{
                head = current->next;
            }
            if(current->next != NULL){
                current->next->pre = current->pre;
            }else{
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

Doctor* DoctorManager::findById(int id) {
    DoctorNode *t = head;
    for (int i = 0; i < doctorCount; i++)
    {
        if(t->data.Doc_id == id){
            return &t->data;
        }
        t = t->next;
    }
    return NULL;
}

Doctor* DoctorManager::getFirstAvailable(){
    DoctorNode *t = head;
    for (int i = 0; i < doctorCount; i++){
        if(t->data.isAvailable){
            return &t->data;
        }
        t = t->next;
    }
    return NULL;
}

Doctor* DoctorManager::getAvailableBySpeciality(const string & speciality){
    DoctorNode *t = head;
    for (int i = 0; i < doctorCount; i++){
        if(t->data.isAvailable && t->data.speciality == speciality){
            return &t->data;
        }
        t = t->next;
    }
    return NULL;
}

bool DoctorManager::assignPatient(int doctorId, int patientId){
    Doctor *d = findById(doctorId);
    if ( d == NULL || !d->isAvailable){
        return false;
    }
    d->isAvailable = false;
    d->currentPatientId = patientId;
    return true;
}

bool DoctorManager::releaseDoctor(int doctorId){
    Doctor *d = findById(doctorId);
    if(d == NULL){
        return false;
    }
    d->isAvailable = true;
    d->currentPatientId = -1;
    return true;
}

Doctor* DoctorManager::getAt(int index){
    if(index < 0 || index >= doctorCount){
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
    addDoctor(Doctor(1, "Dr. Sok Vanna", "Cardiology", "Male", 44, "012 345 678", "Morning (08:00 - 16:00)", true, -1, "Available"));
    addDoctor(Doctor(2, "Dr. Chan Dara", "Emergency Medicine", "Male", 39, "011 234 567", "Day (07:00 - 19:00)", false, -1, "On Duty"));
    addDoctor(Doctor(3, "Dr. Keo Sophany", "Pediatrics", "Female", 36, "093 456 789", "Morning (08:00 - 16:00)", true, -1, "Available"));
    addDoctor(Doctor(4, "Dr. Heng Sovan", "Surgery", "Male", 48, "010 987 654", "Night (19:00 - 07:00)", false, -1, "On Duty"));
    addDoctor(Doctor(5, "Dr. Mey Sreyleak", "Internal Medicine", "Female", 41, "092 876 543", "Afternoon (13:00 - 21:00)", true, -1, "Available"));
    addDoctor(Doctor(6, "Dr. Lim Piseth", "Radiology", "Male", 37, "015 123 456", "Morning (08:00 - 16:00)", true, -1, "Available"));
}

bool DoctorManager::loadFromFile(const std::string &filePath)
{
    ifstream in(filePath);
    if (!in.is_open())
        return false;

    string line;
    while (getline(in, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, name, spec, gender, ageStr, phone, shift, status, patIdStr;
        if (!getline(ss, idStr, '|')) continue;
        if (!getline(ss, name, '|')) continue;
        if (!getline(ss, spec, '|')) continue;
        if (!getline(ss, gender, '|')) continue;
        if (!getline(ss, ageStr, '|')) continue;
        if (!getline(ss, phone, '|')) continue;
        if (!getline(ss, shift, '|')) continue;
        if (!getline(ss, status, '|')) status = "Available";
        if (!getline(ss, patIdStr, '|')) patIdStr = "-1";

        int id = stoi(idStr);
        int age = stoi(ageStr);
        int pid = stoi(patIdStr);
        bool avail = (status == "Available");
        addDoctor(Doctor(id, name, spec, gender, age, phone, shift, avail, pid, status));
    }
    return true;
}

bool DoctorManager::saveToFile(const std::string &filePath) const
{
    ofstream out(filePath, ios::trunc);
    if (!out.is_open())
        return false;

    DoctorNode *cur = head;
    while (cur != NULL)
    {
        const Doctor &d = cur->data;
        string st = d.status.empty() ? (d.isAvailable ? "Available" : "On Duty") : d.status;
        out << d.Doc_id << "|"
            << d.Doc_name << "|"
            << d.speciality << "|"
            << d.gender << "|"
            << d.age << "|"
            << d.Doc_phone << "|"
            << d.shift << "|"
            << st << "|"
            << d.currentPatientId << "\n";
        cur = cur->next;
    }
    return true;
}