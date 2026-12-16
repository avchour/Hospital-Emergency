#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

#include "./PatientManager.h"
#include "../model/triage.h"
#include <array>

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
    bool checkEmpty() const;
    int getQueueCount() const;
    TriageRecord *getQueueRecordAt(int index) const;
    std::array<int, 5> getPriorityCounts() const;
};

#endif