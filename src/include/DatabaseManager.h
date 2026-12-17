#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

class PatientManager;
class DoctorManager;
class RoomManager;
class PaymentManager;

namespace DatabaseManager
{
    bool connect();
    bool saveAll(PatientManager &patientManager, DoctorManager &doctorManager,
                 RoomManager &roomManager, PaymentManager &paymentManager);

}

#endif