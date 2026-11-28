# Earthquake Shelter Occupancy Manager

CAP455 - Object-Oriented Programming using C++ (MCA, Session 2026-27) - Minor Project

A simple C++ console program that records earthquake relief shelters (name, area,
capacity, people inside) and shows vacancy and status (AVAILABLE / ALMOST FULL / FULL).
There are three kinds of shelter: General, School (with classrooms) and Tent camp (with tents).

## Build and run
Run everything from the project root (the folder that contains `src/` and `data/`).

    g++ -std=c++11 -Wall -o shelter src/main.cpp
    ./shelter            (Windows: shelter.exe)

## Features by phase
| Phase | Features |
|---|---|
| CA1 | Shelter class (static, inline, friend), array of objects, pointers, this, std::string, validation, no duplicate IDs (in memory) |
| CA2 | Default, parameterised and copy constructors, destructor, binary file `data/shelters.dat` with fixed-size records, search by ID with seekg, view by record number, basic update with seekp, data survives restart |
| CA3 | Inheritance (base `Shelter`, derived `SchoolShelter` and `TentCamp`), operators `<<` `>>` `==` `<` `+=` `-=`, type conversion to int, `new`/`delete`, virtual functions, virtual destructor, safe update (works on a draft copy) and safe delete (both ask for confirmation), check in / check out, sorted view, damaged data files are refused |
| CA4 | planned: full CRUD menu, exceptions, templates, STL, advanced feature |

## Menu (CA3)
1. Add new shelter  2. View all  3. Search by ID  4. View by record number
5. Update shelter details  6. Check in / check out people  7. Delete shelter
8. View sorted by free places  0. Exit

Update, check in / out and delete show the result first and ask `y/n` before anything is saved.
Deleting a shelter that still has people inside asks a second time.

## Data file
`data/shelters.dat` is a binary file. Every record is 80 bytes:
type (4) + id (4) + name (30) + area (30) + capacity (4) + occupied (4) + extra (4).
`extra` is the number of classrooms (School) or tents (Tent camp); it is 0 for General.
A sample file with 6 shelters is included. Delete the file to start with an empty database.

Important: the CA2 data file used 72-byte records and cannot be read by CA3. At start-up the program
checks the file (record size, number of records, sensible values, unknown types, duplicate IDs). If
anything is wrong it refuses to start and tells you so; it never changes a file it cannot trust.
The file is meant for the same compiler/computer; do not edit it by hand.

## Tests
    bash tests/run_tests.sh
rebuilds the program, resets the data file, runs the edge-case tests (T1 to T18b, including an
AddressSanitizer memory check and a new/delete balance check) and writes `tests/CA3_test_evidence.txt`
(note: it leaves the sample data in `data/`). On Windows without bash, run the program by hand
with the inputs listed in the test table of the CA3 report.

## Repository layout
    /docs    reports (CA1, CA2, CA3), proposal, data dictionary, UML, flowcharts
    /src     main.cpp
    /data    shelters.dat (sample data)
    /tests   run_tests.sh, alloc_counter.cpp, CA3_test_evidence.txt
    README.md
