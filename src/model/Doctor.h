#ifndef DOCTOR_H
#define DOCTOR_H

#include <string>

// Doctor status is derived by DoctorManager from shift + currentPatientId.
// This model stores only the underlying doctor data and current assignment.
class Doctor
{
public:
    int Doc_id = 0;
    std::string Doc_name;
    std::string speciality;
    std::string gender;
    int age = 0;
    std::string Doc_phone;
    std::string shift;
    int currentPatientId = -1;

    Doctor() = default;

    Doctor(int id,
           const std::string &name,
           const std::string &speciality,
           const std::string &gender,
           int age,
           const std::string &phone,
           const std::string &shift,
           int currentPatientId = -1)
        : Doc_id(id),
          Doc_name(name),
          speciality(speciality),
          gender(gender),
          age(age),
          Doc_phone(phone),
          shift(shift),
          currentPatientId(currentPatientId > 0 ? currentPatientId : -1)
    {
    }

    // Getters
    int getDocId() const { return Doc_id; }
    std::string getDocName() const { return Doc_name; }
    std::string getSpeciality() const { return speciality; }
    std::string getGender() const { return gender; }
    int getAge() const { return age; }
    std::string getDocPhone() const { return Doc_phone; }
    std::string getShift() const { return shift; }
    int getCurrentPatientId() const { return currentPatientId; }

    // Setters
    void setDocId(int id) { Doc_id = id; }
    void setDocName(const std::string &name) { Doc_name = name; }
    void setSpeciality(const std::string &spec) { speciality = spec; }
    void setGender(const std::string &gen) { gender = gen; }
    void setAge(int value) { age = value; }
    void setDocPhone(const std::string &phone) { Doc_phone = phone; }
    void setShift(const std::string &value) { shift = value; }
    void setCurrentPatientId(int patientId)
    {
        currentPatientId = patientId > 0 ? patientId : -1;
    }
};

#endif // DOCTOR_H
