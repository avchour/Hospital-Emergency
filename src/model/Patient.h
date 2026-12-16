#ifndef PATIENT_H
#define PATIENT_H

#include <string>
using namespace std;

class Patient
{
public:
    int id;
    string name;
    int age;
    string gender;
    string phone;
    string address;

    Patient(int id, const string &name, int age, const string &gender,
            const string &phone = "", const string &address = "") {
        this->id = id;
        this->name = name;
        this->age = age;
        this->gender = gender;
        this->phone = phone;
        this->address = address;
    }
};

#endif
