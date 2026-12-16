#ifndef TRIAGERECORD_H
#define TRIAGERECORD_H

#include <string>

enum TriagePriority
{
    RESUSCITATION = 1,
    EMERGENT = 2,
    URGENT = 3,
    LESS_URGENT = 4,
    NON_URGENT = 5
};

class TriageRecord
{
public:
    int patientID;
    std::string symptoms;

    double temperature;
    int heartRate;
    int bloodPressureSystolic;
    int bloodPressureDiastolic;
    int respiratoryRate;
    int oxygenSaturation;

    TriagePriority priority;
    TriageRecord(int patientID, const std::string &symptoms, double temperature,
                 int heartRate, int bloodPressureSystolic, int bloodPressureDiastolic,
                 int respiratoryRate, int oxygenSaturation, TriagePriority priority) {
        this->patientID = patientID;
        this->symptoms = symptoms;
        this->temperature = temperature;
        this->heartRate = heartRate;
        this->bloodPressureSystolic = bloodPressureSystolic;
        this->bloodPressureDiastolic = bloodPressureDiastolic;
        this->respiratoryRate = respiratoryRate;
        this->oxygenSaturation = oxygenSaturation;
        this->priority = priority;
    }

};

#endif
