#ifndef PATIENTMANAGER_H
#define PATIENTMANAGER_H

#include <string>
#include "../model/Patient.h"

enum PatientField
{
    NAME,
    AGE,
    GENDER,
    PHONE,
    ADDRESS
};

class PatientManager
{
private:
    class PatientNode
    {
    public:
        Patient *patient;
        PatientNode *next;

        PatientNode(Patient *patientData)
        {
            patient = patientData;
            next = nullptr;
        }
    };

    PatientNode *head = nullptr;
    PatientNode *tail = nullptr;

    int count = 0;
    int nextPatientID = 1;

public:
    PatientManager();
    ~PatientManager();

    int addPatient(Patient *patient);
    int getPatientCount() const;
    Patient *findPatientInfo(int id) const;
    Patient *getPatientAt(int index) const;
    bool removePatient(int id);
    bool updatePatient(int id, PatientField field, const std::string &newValue);

    // File handling
    bool saveToFile(const std::string &filename = "patients.txt") const;
    bool loadFromFile(const std::string &filename = "patients.txt");
};

#endif