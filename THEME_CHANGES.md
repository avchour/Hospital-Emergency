# GUI text/background contrast updates

This update keeps the existing Hospital EMS layout and navy/blue hospital theme, while correcting weak foreground/background contrast in the GUI.

## Updated files
- `resources/styles/main.qss`: added readable defaults for labels, form inputs, disabled controls, tables, dialogs, and tooltips.
- `src/gui/include/UiHelpers.h`: updated the five triage foreground colors, table selection colors, and disabled button contrast.
- `src/gui/data/doctor.cpp`: fixed low-contrast doctor status badges, statistic values, and the amber edit button.
- `src/gui/data/emergency.cpp`: darkened triage summary-card foreground colors and adjusted primary green/amber button fills.
- `src/gui/data/triage.cpp`: improved critical, urgent, and normal category button and table text contrast.
- `src/gui/data/dashboard.cpp`: improved green revenue text contrast.
- `src/gui/data/room.cpp`: improved available-room statistic and status text contrast.
- `src/gui/data/patient.cpp`, `src/gui/data/treatment.cpp`: darkened green action button fills and treatment form action button.

The five clinical priority categories and their distinct red/orange/amber/green/blue meanings remain unchanged. Only foreground shades were darkened where needed; priority badge backgrounds remain pale for readability.

## Build
Use the same Qt 6.12.0 + MinGW 15.1.0 build process documented in `BUILDING.md`.
