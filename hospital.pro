QT += widgets sql

CONFIG += c++17
TEMPLATE = app
TARGET = HospitalSystem

INCLUDEPATH += \
    src/include \
    src/model \
    src/gui/include

SOURCES += \
    src/main.cpp \
    src/data/DatabaseManager.cpp \
    src/data/DoctorManager.cpp \
    src/data/PatientManager.cpp \
    src/data/PaymentManager.cpp \
    src/data/PriorityQueue.cpp \
    src/data/RoomManager.cpp \
    src/data/utils.cpp \
    src/gui/data/mainwindow.cpp \
    src/gui/data/patient.cpp \
    src/gui/data/dashboard.cpp \
    src/gui/data/emergency.cpp \
    src/gui/data/doctor.cpp \
    src/gui/data/treatment.cpp \
    src/gui/data/room.cpp

HEADERS += \
    src/include/DatabaseManager.h \
    src/include/DoctorManager.h \
    src/include/PatientManager.h \
    src/include/PaymentManager.h \
    src/include/PriorityQueue.h \
    src/include/RoomManager.h \
    src/include/utils.h \
    src/model/Doctor.h \
    src/model/Patient.h \
    src/model/Payment.h \
    src/model/room.h \
    src/model/triage.h \
    src/gui/include/mainwindow.h \
    src/gui/include/dashboard.h \
    src/gui/include/patient.h \
    src/gui/include/emergency.h \
    src/gui/include/doctor.h \
    src/gui/include/treatment.h \
    src/gui/include/room.h \
    src/gui/include/UiHelpers.h

RESOURCES += resources/resources.qrc