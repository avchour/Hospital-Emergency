# Emergency Workflow Bug Fixes

## Updated workflow

1. In Emergency Management, **Treat Patient** assigns a room and an available doctor, removes the patient from the emergency waiting queue, and immediately creates an entry in Treatment Management's **ON OPERATION** table.
2. The patient is added to **TREATMENT HISTORY** only after **Confirm** is clicked for the active operation.
3. Confirming an operation records the emergency payment, releases the patient's room, releases the doctor's assignment, and refreshes the related pages.
4. Removing a patient from the emergency waiting queue releases any room and doctor assignment held for that patient.
5. A room and doctor remain occupied while a patient is actively in **ON OPERATION**, even if the waiting queue is empty. Releasing them merely because the waiting queue is empty would free resources while treatment is still in progress.

## Files changed

- `src/gui/data/emergency.cpp`
- `src/gui/include/emergency.h`
- `src/gui/data/mainwindow.cpp`
- `src/gui/data/treatment.cpp`
- `src/gui/include/treatment.h`
- `config/CMakeLists.txt` (includes the existing database manager and Qt SQL dependency)

`PatientManager` and `PriorityQueue` headers and implementation files were left unchanged.

## Verification

Static workflow checks passed. A Qt build was not run in this environment because the project's Qt 6 / MinGW toolchain is not installed here. Rebuild with the Qt kit configured on the development machine before submission.
