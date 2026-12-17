cmake_minimum_required(VERSION 3.16)

project(HospitalEmergency LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

set(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

add_executable(HospitalSystem
    "${PROJECT_ROOT}/src/main.cpp"
    "${PROJECT_ROOT}/src/data/DatabaseManager.cpp"
    "${PROJECT_ROOT}/src/data/DoctorManager.cpp"
    "${PROJECT_ROOT}/src/data/PatientManager.cpp"
    "${PROJECT_ROOT}/src/data/PaymentManager.cpp"
    "${PROJECT_ROOT}/src/data/PriorityQueue.cpp"
    "${PROJECT_ROOT}/src/data/RoomManager.cpp"
    "${PROJECT_ROOT}/src/data/utils.cpp"
    "${PROJECT_ROOT}/src/gui/data/mainwindow.cpp"
    "${PROJECT_ROOT}/src/gui/data/patient.cpp"
    "${PROJECT_ROOT}/src/gui/data/dashboard.cpp"
    "${PROJECT_ROOT}/src/gui/data/emergency.cpp"
    "${PROJECT_ROOT}/src/gui/data/doctor.cpp"
    "${PROJECT_ROOT}/src/gui/data/treatment.cpp"
    "${PROJECT_ROOT}/src/gui/data/room.cpp"
    "${PROJECT_ROOT}/src/include/DatabaseManager.h"
    "${PROJECT_ROOT}/src/include/DoctorManager.h"
    "${PROJECT_ROOT}/src/include/PatientManager.h"
    "${PROJECT_ROOT}/src/include/PaymentManager.h"
    "${PROJECT_ROOT}/src/include/PriorityQueue.h"
    "${PROJECT_ROOT}/src/include/RoomManager.h"
    "${PROJECT_ROOT}/src/include/utils.h"
    "${PROJECT_ROOT}/src/model/Doctor.h"
    "${PROJECT_ROOT}/src/model/Patient.h"
    "${PROJECT_ROOT}/src/model/Payment.h"
    "${PROJECT_ROOT}/src/model/room.h"
    "${PROJECT_ROOT}/src/model/triage.h"
    "${PROJECT_ROOT}/src/gui/include/mainwindow.h"
    "${PROJECT_ROOT}/src/gui/include/dashboard.h"
    "${PROJECT_ROOT}/src/gui/include/patient.h"
    "${PROJECT_ROOT}/src/gui/include/emergency.h"
    "${PROJECT_ROOT}/src/gui/include/doctor.h"
    "${PROJECT_ROOT}/src/gui/include/treatment.h"
    "${PROJECT_ROOT}/src/gui/include/room.h"
    "${PROJECT_ROOT}/src/gui/include/UiHelpers.h"
    "${PROJECT_ROOT}/resources/resources.qrc"
)

target_include_directories(HospitalSystem PRIVATE
    "${PROJECT_ROOT}/src/include"
    "${PROJECT_ROOT}/src/model"
    "${PROJECT_ROOT}/src/gui/include"
)

target_link_libraries(HospitalSystem PRIVATE Qt6::Widgets Qt6::Sql)
