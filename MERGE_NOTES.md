# Integrated Hospital EMS Source - Merge Notes

## Integration Summary
This integrated codebase combines all features from both archives:
- **`project-hospital.zip` (v1):** Full `PaymentManager` persistence (`payments_history.txt`), `Completed Payment History Report` dialog on the Dashboard, `EmergencyQueue` payment recording, and the three-section `TreatmentPage` workflow (`Waiting List for Surgery Room`, `ON OPERATION` with live per-row operation timers & confirmation, and `TREATMENT HISTORY`).
- **`project-hospital-latest-version.zip` (v2):** Shift-based centralized `DoctorManager` availability & status calculation (`Available`, `On Duty`, `Off Duty`), accessible high-contrast UI/QSS styling (`main.qss` & `UiHelpers.h`), `RoomPage` `+ Add New Room` capability, and cross-platform Windows/macOS/CMake build scripts.

## Key Reconciliations
1. **Doctor Status & Availability (`Doctor.h`, `DoctorManager.h/.cpp`, `doctor.h/.cpp`, `dashboard.cpp`):**
   - Retained `DoctorManager::isAvailableNow()` and `DoctorManager::getStatus()` as the single source of truth derived from `shift` and `currentPatientId` (with backward-compatible file loading for both 8-column and 9-column doctor files).
   - Updated `Dashboard::refreshStats()` to query `doctorManager->isAvailableNow(*doctor)` instead of a legacy `isAvailable` field.
2. **Billing & Payment Persistence (`Payment.h`, `PaymentManager.h/.cpp`, `payments_history.txt`, `mainwindow.h/.cpp`, `dashboard.h/.cpp`, `emergency.h/.cpp`, `treatment.h/.cpp`):**
   - Restored `PaymentManager` across `MainWindow`, `Dashboard`, `EmergencyQueue`, and `TreatmentPage`.
   - Completed emergency treatments (both via `EmergencyQueue` and via `TreatmentPage` operation confirmation) record persistent paid transactions in `payments_history.txt` and update Dashboard revenue metrics and the `Completed Payment History Report` dialog.
3. **Treatment Workflow (`treatment.h/.cpp`):**
   - Preserved the live `ON OPERATION` timer table (`Operation (mm:ss)` + `Confirm` action) and `Time Spent` column in `TREATMENT HISTORY`, paired with the updated light-surface high-contrast title and button colors.
4. **Room Management & Accessible Theme (`room.h/.cpp`, `main.qss`, `UiHelpers.h`, `patient.cpp`, `triage.cpp`):**
   - Retained `RoomPage::addRoom()` and all high-contrast foreground/background improvements across every view.
5. **Clean Deliverable & Build Support:**
   - Removed stale build artifacts (`*.o`, `moc_*`, `qrc_*`, `Makefile*`, `release/`, `debug/`, `.app/`) and unused `src/emergency_main.cpp`.
   - Updated both `hospital.pro` and `config/CMakeLists.txt` to include `PaymentManager` and `Payment` alongside all GUI modules.
