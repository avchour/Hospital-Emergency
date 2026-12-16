# Hospital Emergency Management System

## Windows build (Qt 6.12 / MinGW 15.1)

The project file `hospital.pro` is in the project root. Confirm these paths match your Qt installation:

- Qt: `C:\Qt\6.12.0\mingw_64`
- MinGW: `C:\Qt\Tools\mingw1510_64`

Then double-click `build_windows.bat`. It removes stale QMake output, regenerates the Makefiles, builds the Release target, deploys Qt runtime libraries, and launches `release\HospitalSystem.exe`.

You can also run the commands from PowerShell in the project root:

```powershell
C:\Qt\6.12.0\mingw_64\bin\qmake.exe hospital.pro CONFIG+=release
C:\Qt\Tools\mingw1510_64\bin\mingw32-make.exe -f Makefile.Release -j4
C:\Qt\6.12.0\mingw_64\bin\windeployqt.exe --compiler-runtime release\HospitalSystem.exe
```

Use qmake, windeployqt, and MinGW from the same Qt kit. Do not mix Qt's MinGW compiler with MSYS2 MinGW.

## CMake alternative

Run from the project root:

```powershell
cmake -S config -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/mingw_64"
cmake --build build --config Release
```

## Implemented project behavior

- Patient and emergency tables support row-click and checkbox selection.
- Action buttons enable/disable based on the current selection.
- Removing a patient also removes their active triage record, normal-queue entry, and room assignment.
- Emergency treatment assigns an available room before removing the patient from the emergency queue. If no room is available, the patient remains queued.
- Emergency triage keeps all five priority levels.
- The dashboard shows registered patients, available doctors, available rooms, and emergency cases processed.
- The dashboard displays recent emergency treatment history from the same in-memory history used by Treatment Management.
- Treatment Management displays emergency patients in triage-priority order, followed by outpatient patients in FIFO order.
- “Call Next Patient” processes the highest-priority emergency patient first, assigns an available room and doctor when possible, removes the patient from the Emergency Queue, and records the case in Clinical Treatment History. If no room is available, the patient remains in the emergency queue.
- Room deletion correctly updates the linked list, including when deleting the first room.
- Duplicate emergency triage records and duplicate normal-queue entries are rejected.

## Current limitations

- Patient data and treatment history are stored in memory and are lost when the application closes.
- MySQL persistence and payment workflows are not integrated into the current GUI workflow.
- The Qt GUI must be compiled and tested on a machine with the specified Qt/MinGW kit.

## Doctor status model

Doctor status is calculated centrally by `DoctorManager` from the doctor's shift and current patient assignment. The model no longer stores duplicate `isAvailable` and `status` fields. Use **Manage Schedule** to change shift hours; assigning or releasing a patient determines whether the doctor is On Duty.
