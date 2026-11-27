# AUREON — Object Management Module

Desktop application for electronics repair shops, built as a 6-student academic
project at ESPRIT (2nd year, 2025). The application digitises the full workflow
of a repair shop: clients, employees, devices, faults, spare parts and suppliers.

**This repository contains the Object Management module, which I designed and
developed.**

## Features

- **CRUD** on repair devices (id, type, model) with input validation
- **Search and sorting** by device type and by first letter
- **Statistics** per device type, including a pie chart drawn directly with
  `QGraphicsScene` rather than a charting library
- **PDF export** of device lists and statistics (`QPdfWriter`)
- **Device history** generation
- **QR code generation** — encoder written from scratch (data encoding,
  finder patterns, module layout) instead of using an external library

## Technologies

Qt 6.7 · C++17 · Oracle Database (ODBC / `QODBC`) · `QGraphicsScene` · `QPdfWriter`

## Setup

The database connection reads its credentials from environment variables, so no
secret is stored in the source:

| Variable      | Description                          |
|---------------|--------------------------------------|
| `DB_USER`     | Oracle user                          |
| `DB_PASSWORD` | Oracle password                      |
| `DB_DSN`      | ODBC data source (default `Source_Projet2A`) |

An ODBC data source must be configured on the machine and point to the Oracle
instance.

Build with Qt Creator (open `interface.pro`) or:

```bash
qmake interface.pro
make
```

## Context

Team project — AUREON, 6 members, each responsible for one module (clients,
employees, objects, faults, spare parts, suppliers). This repository contains
only the module I developed.
