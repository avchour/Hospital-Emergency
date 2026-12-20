#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

#include "./PatientManager.h"
#include "../model/triage.h"
#include <array>
#include <string>
using namespace std;

class PriorityQueue
{
private:
    class QueueNode
    {
    public:
        TriageRecord *triage;
        QueueNode *next;

        QueueNode(TriageRecord *record)
        {
            triage = record;
            next = nullptr;
        }
    };

    QueueNode *head = nullptr;
    QueueNode *tail = nullptr;
    int count = 0;

public:
    PriorityQueue();
    ~PriorityQueue();
    bool enqueuePatient(TriageRecord *triage);
    TriageRecord *treatNextPatient();
    TriageRecord *removePatient(int patientID);
    TriageRecord *findPatientRecord(int patientID) const;

    bool updatePriority(int patientID, TriagePriority newPriority);
    int getQueueCount() const;
    TriageRecord *getQueueRecordAt(int index) const;
    array<int, 5> getPriorityCounts() const;

    bool saveToFile(const string &filename = "emergency.txt") const;

    bool loadFromFile(const PatientManager &patientManager,
                      const string &filename = "emergency.txt");
};

#endif