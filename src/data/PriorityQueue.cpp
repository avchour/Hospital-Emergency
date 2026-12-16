#include "../include/PriorityQueue.h"
#include "../model/Patient.h"
#include <iostream>

PriorityQueue::PriorityQueue() = default;

PriorityQueue::~PriorityQueue()
{
    QueueNode *current = head;

    while (current != nullptr)
    {
        QueueNode *temp = current;
        current = current->next;
        delete temp;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
};

bool PriorityQueue::checkEmpty()const 
{
    return head == nullptr;
};

int PriorityQueue::getQueueCount() const
{
    return count;
}

bool PriorityQueue::enqueuePatient(TriageRecord *triage) 
{ 
    if (triage == nullptr) 
        return false; 
 
    QueueNode *queueNode = new QueueNode(triage); 
    QueueNode *cur = head; 
    QueueNode *prev = nullptr; 
 
    if (checkEmpty()) 
    { 
        head = queueNode; 
        tail = queueNode; 
    } 
    else 
    {
        while (cur != nullptr && cur->triage->priority <= triage->priority)
        {
            prev = cur;
            cur = cur->next;
        }
        if (prev == nullptr) 
        { 
            queueNode->next = head; 
            head = queueNode; 
        } 
        else 
        { 
            prev->next = queueNode; 
            queueNode->next = cur; 
 
            if (cur == nullptr) 
            { 
                tail = queueNode; 
            } 
        }  
 
    }
    count++;
    return true;
}

TriageRecord *PriorityQueue::treatNextPatient()
{
    if (checkEmpty())
    {
        return nullptr;
    }

    QueueNode *temp = head;
    TriageRecord *triage = temp->triage;

    head = head->next;

    if (head == nullptr)
    {
        tail = nullptr;
    }

    delete temp;
    count--;

    return triage;
}

TriageRecord *PriorityQueue::removePatient(int patientID)
{
    QueueNode *cur = head;
    QueueNode *prev = nullptr;

    while (cur != nullptr && (cur->triage == nullptr || cur->triage->patientID != patientID))
    {
        prev = cur;
        cur = cur->next;
    }

    if (cur == nullptr)
        return nullptr;

    if (prev == nullptr)
        head = cur->next;
    else
        prev->next = cur->next;

    if (cur == tail)
        tail = prev;

    TriageRecord *triage = cur->triage;
    delete cur;
    count--;
    return triage;
}

TriageRecord *PriorityQueue::findPatientRecord(int patientID) const
{
    QueueNode *cur = head;
    while (cur != nullptr)
    {
        if (cur->triage != nullptr && cur->triage->patientID == patientID)
            return cur->triage;
        cur = cur->next;
    }
    return nullptr;
}

bool PriorityQueue::updatePriority(int patientID,TriagePriority newPriority)
{
    if (newPriority < RESUSCITATION ||
        newPriority > NON_URGENT)
        return false;

    QueueNode *cur = head;
    QueueNode *prev = nullptr;

    while (cur != nullptr &&
           cur->triage->patientID != patientID)
    {
        prev = cur;
        cur = cur->next;
    }

    if (cur == nullptr)
        return false;

    if (cur->triage->priority == newPriority)
        return true;

    if (prev == nullptr)
        head = cur->next;
    else
        prev->next = cur->next;

    if (cur == tail)
        tail = prev;

    cur->triage->priority = newPriority;
    cur->next = nullptr;

    prev = nullptr;
    QueueNode *position = head;

    while (position != nullptr &&
           position->triage->priority <= newPriority)
    {
        prev = position;
        position = position->next;
    }

    if (prev == nullptr)
    {
        cur->next = head;
        head = cur;

        if (tail == nullptr)
            tail = cur;
    }
    else
    {
        prev->next = cur;
        cur->next = position;

        if (position == nullptr)
            tail = cur;
    }

    return true;
}
 TriageRecord *PriorityQueue::getQueueRecordAt(int index) const

{

    if (index < 0 || index >= count)

        return nullptr;

    QueueNode *cur = head;

    for (int i = 0; i < index; i++)

    {

        cur = cur->next;

    }

    return cur->triage;

}

std::array<int, 5> PriorityQueue::getPriorityCounts() const
{
    std::array<int, 5> priorityCounts = {0, 0, 0, 0, 0};

    QueueNode *current = head;

    while (current != nullptr)
    {
        if (current->triage != nullptr)
        {
            int priorityIndex =
                static_cast<int>(current->triage->priority) - 1;

            if (priorityIndex >= 0 && priorityIndex < 5)
            {
                priorityCounts[priorityIndex]++;
            }
        }

        current = current->next;
    }

    return priorityCounts;
}
