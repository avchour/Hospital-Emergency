#include "DatabaseManager.h"
#include "PatientManager.h"
#include "DoctorManager.h"
#include "RoomManager.h"
#include "PaymentManager.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDate>
#include <QDebug>

namespace DatabaseManager
{

bool connect()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");
    db.setHostName("127.0.0.1");
    db.setPort(8889); // your MAMP MySQL port
    db.setDatabaseName("hospital");
    db.setUserName("root");
    db.setPassword("root");

    if (!db.open())
    {
        qDebug() << "Database connection FAILED:" << db.lastError().text();
        qDebug() << "Available SQL drivers:" << QSqlDatabase::drivers();
        return false;
    }
    qDebug() << "Database connected.";
    return true;
}
static void exec(const QString &sql, const QVariantList &values = {})
{
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &v : values)
        q.addBindValue(v);
    if (!q.exec())
        qDebug() << "SQL error:" << q.lastError().text();
}
static QVariant idOrNull(int id)
{
    return id > 0 ? QVariant(id) : QVariant();
}

bool saveAll(PatientManager &patientManager, DoctorManager &doctorManager,
             RoomManager &roomManager, PaymentManager &paymentManager)
{
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen())
        return false;

    db.transaction();

    exec("SET FOREIGN_KEY_CHECKS=0");
    exec("DELETE FROM payments");
    exec("DELETE FROM rooms");
    exec("DELETE FROM doctors");
    exec("DELETE FROM patients");

    for (int i = 0; i < patientManager.getPatientCount(); ++i)
    {
        Patient *p = patientManager.getPatientAt(i);
        if (!p)
            continue;
        exec("INSERT INTO patients (patient_id,name,age,gender,phone,addr) VALUES (?,?,?,?,?,?)",
             {p->id, QString::fromStdString(p->name), p->age,
              QString::fromStdString(p->gender), QString::fromStdString(p->phone),
              QString::fromStdString(p->address)});
    }

    for (int i = 0; i < doctorManager.count(); ++i)
    {
        Doctor *d = doctorManager.getAt(i);
        if (!d)
            continue;
        exec("INSERT INTO doctors (doctor_id,name,speciality,phone,shift,current_patient_id) VALUES (?,?,?,?,?,?)",
             {d->Doc_id, QString::fromStdString(d->Doc_name),
              QString::fromStdString(d->speciality), QString::fromStdString(d->Doc_phone),
              QString::fromStdString(d->shift), idOrNull(d->currentPatientId)});
    }

    for (int i = 0; i < roomManager.getRoomCount(); ++i)
    {
        Room *r = roomManager.getRoomAt(i);
        if (!r)
            continue;
        exec("INSERT INTO rooms (room_id,room_number,patient_id) VALUES (?,?,?)",
             {r->roomID, QString::fromStdString(r->roomNumber), idOrNull(r->patientID)});
    }

    for (int i = 0; i < paymentManager.count(); ++i)
    {
        Payment *p = paymentManager.getAt(i);
        if (!p)
            continue;
        QDate date = QDate::fromString(QString::fromStdString(p->date), "yyyy-MM-dd");
        exec("INSERT INTO payments (pay_id,patient_id,doctor_id,amount,method,paid_date) VALUES (?,?,?,?,?,?)",
             {p->pay_id, p->patientId, idOrNull(p->doctorId), p->amount,
              QString::fromStdString(p->method),
              date.isValid() ? QVariant(date) : QVariant()});
    }

    exec("SET FOREIGN_KEY_CHECKS=1");

    // 3. Save
    return db.commit();
}

}