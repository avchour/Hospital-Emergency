#include "../include/PaymentManager.h"
#include <fstream>
#include <sstream>

PaymentManager::PaymentManager()
{
    head = nullptr;
    tail = nullptr;
    paymentCount = 0;
    storageFile = "payments_history.txt";
    isLoading = false;
    loadFromFile(storageFile);
}

PaymentManager::~PaymentManager()
{
    PaymentNode *t = head;
    while (t != nullptr)
    {
        PaymentNode *nextNode = t->next; // save before deleting
        delete t;
        t = nextNode;
    }
}

bool PaymentManager::addPayment(const Payment &p)
{
    if (p.amount <= 0)
    {
        return false; // invalid amount
    }

    Payment record = p;
    if (record.pay_id <= 0)
    {
        record.pay_id = getNextPaymentId();
    }
    else if (findById(record.pay_id) != nullptr)
    {
        if (isLoading)
        {
            return false; // skip duplicate ID while loading from file
        }
        record.pay_id = getNextPaymentId(); // auto-assign unique ID so treated patients are never dropped
    }

    if (record.patientName.empty())
    {
        record.patientName = "Unknown";
    }

    PaymentNode *newNode = new PaymentNode(record);

    if (head == nullptr)
    {
        head = newNode;
        tail = newNode;
    }
    else
    {
        newNode->prev = tail;
        tail->next = newNode;
        tail = newNode;
    }
    paymentCount++;
    if (!isLoading)
    {
        saveToFile(storageFile);
    }
    return true;
}

Payment *PaymentManager::findById(int id)
{
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.pay_id == id)
        {
            return &t->data;
        }
    }
    return nullptr;
}

Payment *PaymentManager::getAt(int index)
{
    PaymentNode *t;
    if (index < 0 || index >= paymentCount)
    {
        return nullptr;
    }

    if (index < paymentCount / 2)
    {
        t = head; // closer to the front
        for (int i = 0; i < index; i++)
        {
            t = t->next;
        }
        return &t->data;
    }
    else
    {
        t = tail; // closer to the back
        for (int i = paymentCount - 1; i > index; i--)
        {
            t = t->prev;
        }
        return &t->data;
    }
}

bool PaymentManager::markPaid(int id)
{
    Payment *p = findById(id);
    if (p == nullptr)
    {
        return false;
    }
    p->isPaid = true;
    if (!isLoading)
    {
        saveToFile(storageFile);
    }
    return true;
}

bool PaymentManager::updatePayment(int id, const Payment &newData)
{
    Payment *p = findById(id);
    if (p == nullptr)
    {
        return false; // no payment with this ID
    }
    if (newData.amount <= 0)
    {
        return false; // reject invalid amount
    }
    p->patientId = newData.patientId;
    p->doctorId = newData.doctorId;
    p->amount = newData.amount;
    p->method = newData.method;
    p->service = newData.service;
    p->date = newData.date;
    p->isPaid = newData.isPaid;
    p->patientName = newData.patientName;
    if (!isLoading)
    {
        saveToFile(storageFile);
    }
    return true;
}

bool PaymentManager::removePayment(int id)
{
    PaymentNode *t = head;
    while (t != nullptr)
    {
        if (t->data.pay_id == id)
        {
            if (t->prev != nullptr)
            {
                t->prev->next = t->next;
            }
            else
            {
                head = t->next; // removing the first node
            }
            if (t->next != nullptr)
            {
                t->next->prev = t->prev;
            }
            else
            {
                tail = t->prev; // removing the last node
            }

            delete t;
            paymentCount--;
            if (!isLoading)
            {
                saveToFile(storageFile);
            }
            return true;
        }
        t = t->next;
    }
    return false;
}

// ---------- REVENUE (paid payments only) ----------
double PaymentManager::getTotalRevenue() const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getPendingAmount() const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (!t->data.isPaid)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getRevenueByDate(const std::string &date) const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid && t->data.date == date)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getRevenueByMethod(const std::string &method) const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid && t->data.method == method)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getRevenueByService(const std::string &service) const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid && t->data.service == service)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getRevenueByDoctor(int doctorId) const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid && t->data.doctorId == doctorId)
            total += t->data.amount;
    }
    return total;
}

double PaymentManager::getRevenueByPatient(int patientId) const
{
    double total = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.isPaid && t->data.patientId == patientId)
            total += t->data.amount;
    }
    return total;
}

int PaymentManager::getNextPaymentId() const
{
    int maxId = 0;
    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        if (t->data.pay_id > maxId)
            maxId = t->data.pay_id;
    }
    return maxId + 1;
}

static std::string sanitizeField(const std::string &value)
{
    std::string out = value;
    for (char &ch : out)
    {
        if (ch == '|' || ch == '\n' || ch == '\r')
            ch = '/';
    }
    return out;
}

bool PaymentManager::saveToFile(const std::string &filename) const
{
    std::ofstream out(filename, std::ios::trunc);
    if (!out.is_open())
        return false;

    for (PaymentNode *t = head; t != nullptr; t = t->next)
    {
        const Payment &p = t->data;
        out << p.pay_id << '|'
            << p.patientId << '|'
            << p.doctorId << '|'
            << p.amount << '|'
            << (p.isPaid ? 1 : 0) << '|'
            << sanitizeField(p.method) << '|'
            << sanitizeField(p.service) << '|'
            << sanitizeField(p.date) << '|'
            << sanitizeField(p.patientName) << '\n';
    }
    out.flush();
    return out.good();
}

bool PaymentManager::loadFromFile(const std::string &filename)
{
    std::ifstream in(filename);
    if (!in.is_open())
        return false;

    // Clear existing in-memory list before reloading from file
    PaymentNode *curr = head;
    while (curr != nullptr)
    {
        PaymentNode *nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    head = nullptr;
    tail = nullptr;
    paymentCount = 0;

    isLoading = true;
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string fields[9];
        int idx = 0;
        while (idx < 9 && std::getline(ss, fields[idx], '|'))
            ++idx;

        if (idx < 8)
            continue;

        try
        {
            int payId = std::stoi(fields[0]);
            int patId = std::stoi(fields[1]);
            int docId = std::stoi(fields[2]);
            double amt = std::stod(fields[3]);
            bool paid = (std::stoi(fields[4]) != 0);
            std::string method = fields[5];
            std::string service = fields[6];
            std::string date = fields[7];
            std::string patName = (idx >= 9 && !fields[8].empty()) ? fields[8] : "Unknown";

            addPayment(Payment(payId, patId, docId, amt, method, service, date, paid, patName));
        }
        catch (...)
        {
            continue;
        }
    }
    isLoading = false;
    return true;
}