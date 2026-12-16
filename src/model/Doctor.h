#ifndef DOCTOR_H
#define DOCTOR_H

#include <string>
using namespace std;

class Doctor
{
public:
    int Doc_id;
    string Doc_name;
    string speciality;
    string gender;
    int age;
    string Doc_phone;
    string shift; // working time 
    bool isAvailable;
    string status; // "Available", "On Duty", "Off Duty"
    int currentPatientId; // check current patient that Doctor is handling

    Doctor() {
        Doc_id = 0;
        Doc_name = "";
        speciality = "";
        gender = "";
        age = 0;
        Doc_phone = "";
        shift = "";
        isAvailable = true;
        status = "Available";
        currentPatientId = -1;
    }

    Doctor(int id, const string &name, const string &speciality,
           const string &gender, int age, const string &phone,
           const string &shift, bool isAvailable = true, int currentPatientId = -1,
           const string &status = "") {
        this->Doc_id = id;
        this->Doc_name = name;
        this->speciality = speciality;
        this->gender = gender;
        this->age = age;
        this->Doc_phone = phone;
        this->shift = shift;
        this->isAvailable = isAvailable;
        this->status = status.empty() ? (isAvailable ? "Available" : "On Duty") : status;
        this->currentPatientId = currentPatientId;
    }

    // Getters
    int getDocId() const { return Doc_id; }
    string getDocName() const { return Doc_name; }
    string getSpeciality() const { return speciality; }
    string getGender() const { return gender; }
    int getAge() const { return age; }
    string getDocPhone() const { return Doc_phone; }
    string getShift() const { return shift; }
    bool getIsAvailable() const { return isAvailable; }
    int getCurrentPatientId() const { return currentPatientId; }

    // Setters
    void setDocId(int id) { this->Doc_id = id; }
    void setDocName(const string &name) { this->Doc_name = name; }
    void setSpeciality(const string &spec) { this->speciality = spec; }
    void setGender(const string &gen) { this->gender = gen; }
    void setAge(int a) { this->age = a; }
    void setDocPhone(const string &phone) { this->Doc_phone = phone; }
    void setShift(const string &s) { this->shift = s; }
    void setIsAvailable(bool avail) { this->isAvailable = avail; }
    void setCurrentPatientId(int pid) { this->currentPatientId = pid; }
};

#endif
