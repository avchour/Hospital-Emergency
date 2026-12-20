#ifndef DOCTORMANAGER_H
#define DOCTORMANAGER_H

#include <string>
#include "../model/Doctor.h"
using namespace std;

struct DoctorNode
{
    Doctor data;
    DoctorNode *next = nullptr;
    DoctorNode *pre = nullptr;
};

class DoctorManager
{
private:
    DoctorNode *head;
    DoctorNode *tail;
    int doctorCount;

    DoctorManager(const DoctorManager &) = delete;
    DoctorManager &operator=(const DoctorManager &) = delete;

    static bool isWithinShift(const std::string &shift);

public:
    DoctorManager();
    ~DoctorManager();

    void addDoctor(const Doctor &doctor);
    bool removeDoctor(int id);
    Doctor *findById(int id);
    Doctor *findByPatientId(int patientId);

    // Availability and display status are derived from the schedule and assignment.
    bool isAvailableNow(const Doctor &doctor) const;
    std::string getStatus(const Doctor &doctor) const;
    Doctor *getFirstAvailable();
    Doctor *getAvailableBySpeciality(const std::string &speciality);

    bool assignPatient(int doctorId, int patientId);
    bool releaseDoctor(int doctorId);
    bool releasePatient(int patientId);

    Doctor *getAt(int index);
    int count() const { return doctorCount; }
    int getNextId() const;

    bool loadFromFile(const std::string &filePath);
    bool saveToFile(const std::string &filePath) const;
    void seedDefaultDoctors();
};

#endif // DOCTORMANAGER_H
