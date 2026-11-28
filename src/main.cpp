// CAP455 - Minor Project - CA3 (Reuse & Delete)
// Project : Earthquake Shelter Occupancy Manager
// Scope   : CA1 + CA2 plus
//           - inheritance: base class Shelter, derived SchoolShelter and TentCamp
//           - operator overloading: <<  >>  ==  <  +=  -=  and one type conversion
//           - dynamic memory (new / delete), virtual functions, virtual destructor
//           - safe Update and safe Delete (both ask for confirmation)
// Run this program from the project root so that data/shelters.dat is found.

#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdio>
#include <limits>
using namespace std;

const int MAX_SHELTERS = 50;
const char* DATA_FILE = "data/shelters.dat";
const char* TEMP_FILE = "data/shelters.tmp";
const int NAME_LEN = 30;                // fixed sizes so every record has equal size
const int AREA_LEN = 30;

enum ShelterType { GENERAL = 1, SCHOOL = 2, TENT = 3 };

// ---------------------------------------------------------------
// Fixed-size record written to / read from the binary file (80 bytes)
// ---------------------------------------------------------------
struct ShelterRecord {
    int  typeCode;                      // 1 General, 2 School, 3 Tent camp
    int  id;
    char name[NAME_LEN];
    char area[AREA_LEN];
    int  capacity;
    int  occupied;
    int  extra;                         // classrooms (School) or tents (Tent)
};

// ---------------------------------------------------------------
// Input helpers (they keep asking until the value is valid)
// If the keyboard input ends (Ctrl+Z / Ctrl+D or end of a file) they set
// inputEnded and return a harmless value; callers check inputEnded before
// they act, free what they created and return to main().
// ---------------------------------------------------------------
bool inputEnded = false;

int readInt(istream& in, const string& prompt, int lo, int hi) {
    int value;
    while (!inputEnded) {
        cout << prompt;
        if (in >> value) {
            in.ignore(numeric_limits<streamsize>::max(), '\n');
            if (value >= lo && value <= hi) return value;
            cout << "Please enter a number from " << lo << " to " << hi << ".\n";
        } else if (in.eof()) {
            inputEnded = true;
        } else {
            in.clear();
            in.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number.\n";
        }
    }
    return lo;
}

string readText(istream& in, const string& prompt, size_t maxLen) {
    string text;
    while (!inputEnded) {
        cout << prompt;
        if (!getline(in, text)) {
            inputEnded = true;
        } else if (text.empty()) {
            cout << "Text cannot be empty.\n";
        } else if (text.length() > maxLen) {
            cout << "Too long. Maximum " << maxLen << " characters.\n";
        } else {
            return text;
        }
    }
    return "";
}

bool readYesNo(const string& prompt) {
    string text;
    while (!inputEnded) {
        cout << prompt << " (y/n): ";
        if (!getline(cin, text)) {
            inputEnded = true;
        } else if (text == "y" || text == "Y") {
            return true;
        } else if (text == "n" || text == "N") {
            return false;
        } else {
            cout << "Please type y or n.\n";
        }
    }
    return false;
}

// ---------------------------------------------------------------
// Base class: Shelter
// ---------------------------------------------------------------
class Shelter {
private:
    int    shelterId;                   // unique key
    string name;
    string area;
    int    capacity;
    int    occupied;

    static int totalShelters;           // number of shelters stored

public:
    // Constructors
    Shelter() : shelterId(0), name(""), area(""), capacity(0), occupied(0) {}

    Shelter(int id, const string& n, const string& a, int c, int o)
        : shelterId(id), name(n), area(a), capacity(c), occupied(o) {}

    Shelter(const Shelter& other)       // copy constructor (used by clone())
        : shelterId(other.shelterId), name(other.name), area(other.area),
          capacity(other.capacity), occupied(other.occupied) {}

    // Virtual destructor: deleting a derived object through a Shelter*
    // runs the derived destructor first and then this one.
    virtual ~Shelter() {}

    // setters (use 'this', return reference so calls can be chained)
    Shelter& setId(int id)            { this->shelterId = id;  return *this; }
    Shelter& setName(const string& n) { this->name = n;        return *this; }
    Shelter& setArea(const string& a) { this->area = a;        return *this; }
    Shelter& setCapacity(int c)       { this->capacity = c;    return *this; }
    Shelter& setOccupied(int o)       { this->occupied = o;    return *this; }

    // inline getters (text is returned by reference: no copy is made)
    inline int           getId() const       { return shelterId; }
    inline const string& getName() const     { return name; }
    inline const string& getArea() const     { return area; }
    inline int           getCapacity() const { return capacity; }
    inline int           getOccupied() const { return occupied; }
    inline int           getVacancy() const  { return capacity - occupied; }

    const char* getStatus() const {
        if (capacity <= 0 || occupied >= capacity) return "FULL";
        if (occupied * 100 >= capacity * 80)       return "ALMOST FULL";
        return "AVAILABLE";
    }

    // ----- virtual functions: derived classes override them -----
    virtual int         getTypeCode() const   { return GENERAL; }
    virtual const char* getTypeName() const   { return "General"; }
    virtual const char* getExtraLabel() const { return ""; }    // "" = no extra field
    virtual int         getExtra() const      { return 0; }
    virtual void        setExtra(int)         {}
    virtual void        readExtra(istream&)   {}

    bool hasExtra() const { return getExtraLabel()[0] != '\0'; }

    virtual void print(ostream& os) const {
        os << "ID: " << shelterId
           << " | " << name
           << " | Type: " << getTypeName()
           << " | Area: " << area
           << " | Capacity: " << capacity
           << " | Occupied: " << occupied
           << " | Vacancy: " << getVacancy()
           << " | " << getStatus();
    }

    // Dynamic copy: each class returns a copy of its own kind
    virtual Shelter* clone() const { return new Shelter(*this); }

    // Object <-> file record
    ShelterRecord toRecord() const {
        ShelterRecord r;
        memset(&r, 0, sizeof(r));
        r.typeCode = getTypeCode();     // virtual call
        r.id = shelterId;
        strncpy(r.name, name.c_str(), NAME_LEN - 1);
        strncpy(r.area, area.c_str(), AREA_LEN - 1);
        r.capacity = capacity;
        r.occupied = occupied;
        r.extra = getExtra();           // virtual call
        return r;
    }

    void fromRecord(const ShelterRecord& r) {
        shelterId = r.id;
        name      = r.name;
        area      = r.area;
        capacity  = r.capacity;
        occupied  = r.occupied;
        setExtra(r.extra);              // virtual call
    }

    // ----- operator overloading -----
    bool operator==(const Shelter& other) const { return shelterId == other.shelterId; }
    bool operator<(const Shelter& other) const  { return getVacancy() < other.getVacancy(); }

    Shelter& operator+=(int people) {   // check in
        if (people > 0 && occupied + people <= capacity) occupied += people;
        return *this;
    }
    Shelter& operator-=(int people) {   // check out
        if (people > 0 && people <= occupied) occupied -= people;
        return *this;
    }

    // type conversion: class type -> basic type (gives the free places)
    explicit operator int() const { return getVacancy(); }

    friend ostream& operator<<(ostream& os, const Shelter& s);
    friend istream& operator>>(istream& is, Shelter& s);
    friend void printOccupancyReport(const Shelter& s);

    static void increaseCount()    { totalShelters++; }
    static void decreaseCount()    { totalShelters--; }
    static int  getTotalShelters() { return totalShelters; }
};

int Shelter::totalShelters = 0;

// ---------------------------------------------------------------
// Derived class 1: SchoolShelter
// ---------------------------------------------------------------
class SchoolShelter : public Shelter {
private:
    int classrooms;                     // classrooms used for sheltering

public:
    SchoolShelter() : Shelter(), classrooms(0) {}
    SchoolShelter(int id, const string& n, const string& a, int c, int o, int rooms)
        : Shelter(id, n, a, c, o), classrooms(rooms) {}

    int         getTypeCode() const override   { return SCHOOL; }
    const char* getTypeName() const override   { return "School"; }
    const char* getExtraLabel() const override { return "classrooms"; }
    int         getExtra() const override      { return classrooms; }
    void        setExtra(int value) override   { classrooms = value; }
    void        readExtra(istream& is) override {
        classrooms = readInt(is, "Enter number of classrooms in use (1 - 200): ", 1, 200);
    }
    void print(ostream& os) const override {
        Shelter::print(os);             // base part first
        os << " | Classrooms: " << classrooms;
    }
    Shelter* clone() const override { return new SchoolShelter(*this); }
};

// ---------------------------------------------------------------
// Derived class 2: TentCamp
// ---------------------------------------------------------------
class TentCamp : public Shelter {
private:
    int tents;                          // number of tents in the camp

public:
    TentCamp() : Shelter(), tents(0) {}
    TentCamp(int id, const string& n, const string& a, int c, int o, int t)
        : Shelter(id, n, a, c, o), tents(t) {}

    int         getTypeCode() const override   { return TENT; }
    const char* getTypeName() const override   { return "Tent camp"; }
    const char* getExtraLabel() const override { return "tents"; }
    int         getExtra() const override      { return tents; }
    void        setExtra(int value) override   { tents = value; }
    void        readExtra(istream& is) override {
        tents = readInt(is, "Enter number of tents (1 - 500): ", 1, 500);
    }
    void print(ostream& os) const override {
        Shelter::print(os);
        os << " | Tents: " << tents;
    }
    Shelter* clone() const override { return new TentCamp(*this); }
};

// ---------------------------------------------------------------
// Overloaded << and >> (friends of Shelter)
// ---------------------------------------------------------------
ostream& operator<<(ostream& os, const Shelter& s) {
    s.print(os);                        // virtual: prints the right kind of shelter
    return os;
}

// Reads name, area, capacity, occupied and the type-specific field.
// (The ID is read before, because it must be checked for duplicates.)
istream& operator>>(istream& is, Shelter& s) {
    s.name     = readText(is, "Enter shelter name: ", NAME_LEN - 1);
    s.area     = readText(is, "Enter area/location: ", AREA_LEN - 1);
    s.capacity = readInt(is, "Enter capacity (1 - 5000): ", 1, 5000);
    s.occupied = readInt(is, "Enter people currently inside: ", 0, s.capacity);
    s.readExtra(is);                    // virtual
    return is;
}

// Friend function: detailed report
void printOccupancyReport(const Shelter& s) {
    double percent = (s.capacity > 0) ? (s.occupied * 100.0 / s.capacity) : 0.0;
    cout << "\n--- Occupancy Report ---\n";
    cout << "Shelter  : " << s.name << " (" << s.area << ")\n";
    cout << "Type     : " << s.getTypeName() << "\n";
    if (s.hasExtra())
        cout << "Extra    : " << s.getExtra() << " " << s.getExtraLabel() << "\n";
    cout << "Occupied : " << s.occupied << " / " << s.capacity
         << "  (" << fixed << setprecision(1) << percent << "%)\n";
    cout.unsetf(ios::floatfield);       // back to the normal number format
    cout << "Status   : " << s.getStatus() << "\n";
}

// ---------------------------------------------------------------
// Dynamic storage: array of base-class pointers (polymorphism)
// ---------------------------------------------------------------
Shelter* shelters[MAX_SHELTERS] = {};   // every element is created with new

// Creates a new object of the chosen type (nullptr for an unknown type)
Shelter* createShelter(int typeCode) {
    switch (typeCode) {
        case GENERAL: return new Shelter();
        case SCHOOL:  return new SchoolShelter();
        case TENT:    return new TentCamp();
    }
    return nullptr;
}

void freeAll() {                        // delete every object (no memory leak)
    for (int i = 0; i < MAX_SHELTERS; i++) {
        delete shelters[i];             // virtual destructor
        shelters[i] = nullptr;
    }
}

// Position of a shelter in the array (same as its record number - 1), or -1
int findArrayIndex(int id) {
    for (int i = 0; i < Shelter::getTotalShelters(); i++) {
        if (shelters[i]->getId() == id)
            return i;
    }
    return -1;
}

// Uses operator== : does a shelter with the same ID already exist?
bool idExists(const Shelter& s) {
    for (int i = 0; i < Shelter::getTotalShelters(); i++) {
        if (*shelters[i] == s)
            return true;
    }
    return false;
}

// Asks for an ID and returns its position in the array.
// Returns -1 (and prints a message) if there is no such shelter.
int askForShelter(const string& prompt) {
    int id = readInt(cin, prompt, 1, 999999);
    if (inputEnded) return -1;
    int index = findArrayIndex(id);
    if (index == -1)
        cout << "Shelter not found.\n";
    return index;
}

// ---------------------------------------------------------------
// File helper functions
// ---------------------------------------------------------------
bool appendRecord(const Shelter& s) {
    ShelterRecord rec = s.toRecord();
    ofstream file(DATA_FILE, ios::binary | ios::app);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(&rec), sizeof(rec));
    file.close();                       // close() flushes, so errors show up here
    return !file.fail();
}

// Overwrites one record in place with seekp
bool writeRecordAt(int index, const Shelter& s) {
    ShelterRecord rec = s.toRecord();
    fstream file(DATA_FILE, ios::in | ios::out | ios::binary);
    if (!file) return false;
    file.seekp(static_cast<streamoff>(index) * sizeof(ShelterRecord), ios::beg);
    file.write(reinterpret_cast<const char*>(&rec), sizeof(rec));
    file.close();
    return !file.fail();
}

// Safe delete: write every record except one into a temporary file,
// then replace the data file. The old file is untouched if anything fails.
bool rewriteFileSkipping(int skipIndex) {
    ofstream out(TEMP_FILE, ios::binary | ios::trunc);
    if (!out) return false;
    for (int i = 0; i < Shelter::getTotalShelters(); i++) {
        if (i == skipIndex) continue;
        ShelterRecord rec = shelters[i]->toRecord();
        out.write(reinterpret_cast<const char*>(&rec), sizeof(rec));
    }
    out.close();
    if (out.fail()) {
        remove(TEMP_FILE);
        return false;
    }
    if (rename(TEMP_FILE, DATA_FILE) != 0) {    // Windows cannot overwrite
        remove(DATA_FILE);
        if (rename(TEMP_FILE, DATA_FILE) != 0) return false;
    }
    return true;
}

// Are the values in a record from the file sensible?
bool recordIsValid(const ShelterRecord& r) {
    if (r.id < 1 || r.id > 999999) return false;
    if (r.capacity < 1 || r.capacity > 5000) return false;
    if (r.occupied < 0 || r.occupied > r.capacity) return false;
    if (r.extra < 0) return false;
    if (r.name[0] == '\0' || r.area[0] == '\0') return false;
    return true;
}

// Reads the whole file into the array at start-up.
// Returns false if the file cannot be trusted (it is then never changed).
bool loadShelters() {
    ifstream file(DATA_FILE, ios::binary);
    if (!file) return true;                     // no file yet: start empty

    file.seekg(0, ios::end);
    streamoff size = file.tellg();
    streamoff recSize = static_cast<streamoff>(sizeof(ShelterRecord));
    if (size < 0 || size % recSize != 0) {
        cout << "The data file does not match the current record size ("
             << sizeof(ShelterRecord) << " bytes). It may be from an older version.\n";
        return false;
    }
    if (size / recSize > MAX_SHELTERS) {
        cout << "The data file has more than " << MAX_SHELTERS << " records.\n";
        return false;
    }

    file.seekg(0, ios::beg);
    ShelterRecord rec;
    while (file.read(reinterpret_cast<char*>(&rec), sizeof(rec))) {
        rec.name[NAME_LEN - 1] = '\0';          // text always ends, even in a damaged file
        rec.area[AREA_LEN - 1] = '\0';
        if (!recordIsValid(rec)) {
            cout << "The data file contains a record with invalid values.\n";
            return false;
        }
        Shelter* p = createShelter(rec.typeCode);
        if (p == nullptr) {
            cout << "The data file has a record with an unknown shelter type.\n";
            return false;
        }
        p->fromRecord(rec);
        if (idExists(*p)) {
            cout << "The data file contains the shelter ID " << rec.id << " twice.\n";
            delete p;
            return false;
        }
        shelters[Shelter::getTotalShelters()] = p;
        Shelter::increaseCount();
    }
    return file.eof();                          // false if a read failed half-way
}

// ---------------------------------------------------------------
// CREATE
// ---------------------------------------------------------------
void addShelter() {
    if (Shelter::getTotalShelters() >= MAX_SHELTERS) {
        cout << "Storage full. Cannot add more shelters.\n";
        return;
    }

    cout << "Shelter types: 1 General, 2 School, 3 Tent camp\n";
    int type = readInt(cin, "Choose type: ", 1, 3);
    int id   = readInt(cin, "Enter Shelter ID (1 - 999999): ", 1, 999999);
    if (inputEnded) return;

    Shelter key;                                // temporary object on the stack
    key.setId(id);
    if (idExists(key)) {                        // operator==
        cout << "A shelter with this ID already exists.\n";
        return;                                 // nothing was allocated yet
    }

    Shelter* p = createShelter(type);           // new
    p->setId(id);
    cin >> *p;                                  // operator>>
    if (inputEnded) {
        delete p;
        return;
    }

    if (!appendRecord(*p)) {
        cout << "Could not open data file. Run the program from the project root (data/ folder needed).\n";
        delete p;
        return;
    }
    shelters[Shelter::getTotalShelters()] = p;
    Shelter::increaseCount();
    cout << "Shelter saved to file.\n";
}

// ---------------------------------------------------------------
// READ
// ---------------------------------------------------------------
void viewAllShelters() {
    int n = Shelter::getTotalShelters();
    if (n == 0) {
        cout << "No shelters recorded yet.\n";
        return;
    }

    cout << "\n--- All Shelters ---\n";
    int totalVacancy = 0;
    for (int i = 0; i < n; i++) {
        cout << *shelters[i] << '\n';                       // operator<<
        totalVacancy += static_cast<int>(*shelters[i]);     // type conversion
    }
    cout << "Total shelters: " << n << '\n';
    cout << "Total free places: " << totalVacancy << '\n';
}

// Insertion sort with operator< on a copy of the pointer list (most vacancy first).
// Shelters with the same number of free places keep their file order.
void viewSortedByVacancy() {
    int n = Shelter::getTotalShelters();
    if (n == 0) {
        cout << "No shelters recorded yet.\n";
        return;
    }

    Shelter* sorted[MAX_SHELTERS];
    for (int i = 0; i < n; i++) sorted[i] = shelters[i];

    for (int i = 1; i < n; i++) {
        Shelter* current = sorted[i];
        int j = i - 1;
        while (j >= 0 && *sorted[j] < *current) {           // operator<
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = current;
    }

    cout << "\n--- Shelters sorted by free places (most first) ---\n";
    for (int i = 0; i < n; i++)
        cout << *sorted[i] << '\n';
}

// Search by ID in the array (no disk access needed: the array mirrors the file)
void searchShelterById() {
    int index = askForShelter("Enter Shelter ID to search: ");
    if (index == -1) return;

    cout << "Found at record number " << (index + 1) << ":\n";
    cout << *shelters[index] << '\n';
    printOccupancyReport(*shelters[index]);
}

// Random access: jump straight to record N in the file with seekg
void viewByRecordNumber() {
    int total = Shelter::getTotalShelters();
    if (total == 0) {
        cout << "No shelters recorded yet.\n";
        return;
    }
    int n = readInt(cin, "Enter record number (1 to " + to_string(total) + "): ", 1, total);
    if (inputEnded) return;

    ifstream file(DATA_FILE, ios::binary);
    if (!file) {
        cout << "Could not open the data file.\n";
        return;
    }
    file.seekg(static_cast<streamoff>(n - 1) * sizeof(ShelterRecord), ios::beg);
    ShelterRecord rec;
    if (!file.read(reinterpret_cast<char*>(&rec), sizeof(rec))) {
        cout << "Could not read record " << n << " from the data file.\n";
        return;
    }
    rec.name[NAME_LEN - 1] = '\0';
    rec.area[AREA_LEN - 1] = '\0';

    Shelter* p = createShelter(rec.typeCode);   // new
    if (p == nullptr) {
        cout << "Record has an unknown shelter type.\n";
        return;
    }
    p->fromRecord(rec);
    cout << *p << '\n';
    delete p;                                   // delete
}

// ---------------------------------------------------------------
// SAFE UPDATE helper
// The caller changes a draft (a clone of the real object). The real object is
// replaced only after the user confirms AND the record was written to the file,
// so a "no" or a write error leaves everything exactly as it was.
// ---------------------------------------------------------------
void finishChange(int index, Shelter* draft) {
    cout << "New record:\n" << *draft << '\n';
    if (!readYesNo("Save this change?")) {
        delete draft;
        cout << "Cancelled. Nothing was changed.\n";
        return;
    }
    if (!writeRecordAt(index, *draft)) {
        delete draft;
        cout << "Could not write to the data file. Nothing was changed.\n";
        return;
    }
    delete shelters[index];                     // old object
    shelters[index] = draft;                    // the draft becomes the real object
    cout << "Record updated.\n";
}

// ---------------------------------------------------------------
// UPDATE (safe, with confirmation)
// ---------------------------------------------------------------
void updateShelter() {
    int index = askForShelter("Enter Shelter ID to update: ");
    if (index == -1) return;

    Shelter* p = shelters[index];
    cout << "Current record:\n" << *p << '\n';

    cout << "What do you want to change?\n";
    cout << "1. Name\n2. Area\n3. Capacity\n4. People inside\n";
    if (p->hasExtra())
        cout << "5. Number of " << p->getExtraLabel() << "\n";
    cout << "0. Cancel\n";

    int maxChoice = p->hasExtra() ? 5 : 4;      // option 5 only exists for School and Tent camp
    int field = readInt(cin, "Enter choice: ", 0, maxChoice);
    if (inputEnded) return;
    if (field == 0) {
        cout << "Update cancelled.\n";
        return;
    }

    Shelter* draft = p->clone();                // new: copy of the same kind
    switch (field) {
        case 1: draft->setName(readText(cin, "Enter new name: ", NAME_LEN - 1)); break;
        case 2: draft->setArea(readText(cin, "Enter new area: ", AREA_LEN - 1)); break;
        case 3: {
            int lowest = (draft->getOccupied() > 1) ? draft->getOccupied() : 1;
            string prompt = "Enter new capacity (" + to_string(lowest) + " - 5000): ";
            draft->setCapacity(readInt(cin, prompt, lowest, 5000));
            break;
        }
        case 4: {
            string prompt = "Enter new number of people inside (0 - "
                            + to_string(draft->getCapacity()) + "): ";
            draft->setOccupied(readInt(cin, prompt, 0, draft->getCapacity()));
            break;
        }
        case 5: draft->readExtra(cin); break;   // virtual
    }
    if (inputEnded) {
        delete draft;
        return;
    }
    finishChange(index, draft);
}

// ---------------------------------------------------------------
// CHECK IN / CHECK OUT (uses operator+= and operator-=)
// ---------------------------------------------------------------
void checkInOut() {
    int index = askForShelter("Enter Shelter ID: ");
    if (index == -1) return;

    Shelter* p = shelters[index];
    cout << "Current record:\n" << *p << '\n';

    int change = readInt(cin, "People to check in (+) or check out (-): ", -5000, 5000);
    if (inputEnded) return;
    if (change == 0) {
        cout << "No change.\n";
        return;
    }
    if (change > 0 && change > p->getVacancy()) {
        cout << "Not enough space: only " << p->getVacancy() << " places are free.\n";
        return;
    }
    if (change < 0 && -change > p->getOccupied()) {
        cout << "Only " << p->getOccupied() << " people are inside. Cannot check out that many.\n";
        return;
    }

    Shelter* draft = p->clone();
    if (change > 0) *draft += change;           // operator+=
    else            *draft -= -change;          // operator-=
    finishChange(index, draft);
}

// ---------------------------------------------------------------
// DELETE (safe, with confirmation)
// ---------------------------------------------------------------
void deleteShelter() {
    int index = askForShelter("Enter Shelter ID to delete: ");
    if (index == -1) return;

    Shelter* p = shelters[index];
    cout << "Shelter to delete:\n" << *p << '\n';

    if (p->getOccupied() > 0)
        cout << "WARNING: " << p->getOccupied() << " people are still staying here.\n";

    if (!readYesNo("Delete this shelter permanently?")) {
        cout << "Delete cancelled.\n";
        return;
    }
    if (p->getOccupied() > 0 && !readYesNo("The shelter is not empty. Are you really sure?")) {
        cout << "Delete cancelled.\n";
        return;
    }

    if (!rewriteFileSkipping(index)) {          // file first, memory second
        cout << "Could not update the data file. Shelter was not deleted.\n";
        return;
    }

    delete shelters[index];                     // delete: frees the object
    for (int i = index; i < Shelter::getTotalShelters() - 1; i++)
        shelters[i] = shelters[i + 1];
    shelters[Shelter::getTotalShelters() - 1] = nullptr;
    Shelter::decreaseCount();
    cout << "Shelter deleted.\n";
}

// ---------------------------------------------------------------
// MAIN MENU
// ---------------------------------------------------------------
int main() {
    if (!loadShelters()) {
        freeAll();
        cout << "Fix or move data/shelters.dat and run the program again.\n";
        return 1;
    }

    int choice;
    do {
        cout << "\n===== Earthquake Shelter Occupancy Manager =====\n";
        cout << "1. Add new shelter\n";
        cout << "2. View all shelters\n";
        cout << "3. Search shelter by ID\n";
        cout << "4. View shelter by record number\n";
        cout << "5. Update shelter details\n";
        cout << "6. Check in / check out people\n";
        cout << "7. Delete shelter\n";
        cout << "8. View shelters sorted by free places\n";
        cout << "0. Exit\n";
        choice = readInt(cin, "Enter choice: ", 0, 8);
        if (inputEnded) break;

        switch (choice) {
            case 1: addShelter();           break;
            case 2: viewAllShelters();      break;
            case 3: searchShelterById();    break;
            case 4: viewByRecordNumber();   break;
            case 5: updateShelter();        break;
            case 6: checkInOut();           break;
            case 7: deleteShelter();        break;
            case 8: viewSortedByVacancy();  break;
            case 0: cout << "Goodbye!\n";   break;
        }
    } while (choice != 0 && !inputEnded);

    if (inputEnded)
        cout << "\nInput ended. Exiting.\n";

    freeAll();                                  // release all memory
    return 0;
}
