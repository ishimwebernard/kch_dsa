#include <iostream>
#include <string>
#include "../include/module1_staff.h"
#include "../include/module2_triage.h"
#include "../include/module3_appointments.h"
#include "../include/module4_records.h"

static const int ID_MAX = 1000000000;

static bool g_eof = false;     // input stream ended
static bool g_cancel = false;  // user typed /c at a prompt

static std::string trim(const std::string &s) {
    const char *ws = " \t\r\n";
    std::string::size_type b = s.find_first_not_of(ws);
    if (b == std::string::npos) {
        return "";
    }
    std::string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// Pads or shortens text to exactly w characters (for table columns).
static std::string fit(const std::string &s, std::string::size_type w) {
    if (s.size() > w) {
        return s.substr(0, w - 1) + ".";
    }
    return s + std::string(w - s.size(), ' ');
}

// Reads a whole line. Returns false on EOF or when the user types /c.
static bool readLine(const std::string &label, std::string &out) {
    std::cout << label << " " << std::flush;
    if (!std::getline(std::cin, out)) {
        g_eof = true;
        return false;
    }
    out = trim(out);
    if (out == "/c" || out == "/C") {
        g_cancel = true;
        return false;
    }
    return true;
}

// Whole-number parser: optional sign, then digits only.
static bool parseInt(const std::string &s, long long &out) {
    std::string::size_type i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) {
        neg = (s[i] == '-');
        ++i;
    }
    if (i == s.size()) {
        return false;
    }
    long long v = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        v = v * 10 + (s[i] - '0');
        if (v > 100000000000LL) {
            return false;
        }
    }
    out = neg ? -v : v;
    return true;
}

// Keeps asking until the answer is a whole number in [lo, hi].
static bool readInt(const std::string &label, int &value, int lo, int hi) {
    std::string line;
    while (true) {
        if (!readLine(label, line)) {
            return false;
        }
        long long v = 0;
        if (line.empty()) {
            std::cout << "Error: please type something.\n";
        } else if (!parseInt(line, v)) {
            std::cout << "Error: '" << line << "' is not a whole number.\n";
        } else if (v < lo || v > hi) {
            std::cout << "Error: value must be between " << lo << " and " << hi << ".\n";
        } else {
            value = static_cast<int>(v);
            return true;
        }
    }
}

// Keeps asking until the answer is non-empty. Spaces are allowed.
static bool readText(const std::string &label, std::string &out) {
    while (true) {
        if (!readLine(label, out)) {
            return false;
        }
        if (!out.empty()) {
            return true;
        }
        std::cout << "Error: please type something.\n";
    }
}

// Accepts day / night in any letter case and normalises it.
static bool readShift(std::string &shift) {
    std::string line;
    while (true) {
        if (!readLine("Shift (Day/Night):", line)) {
            return false;
        }
        std::string low;
        for (std::string::size_type i = 0; i < line.size(); ++i) {
            char c = line[i];
            low += static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
        }
        if (low == "day" || low == "d") {
            shift = "Day";
            return true;
        }
        if (low == "night" || low == "n") {
            shift = "Night";
            return true;
        }
        std::cout << "Error: please type Day or Night.\n";
    }
}

// Yes/no question. Returns false on EOF/cancel; answer goes into `yes`.
static bool readYesNo(const std::string &label, bool &yes) {
    std::string line;
    while (true) {
        if (!readLine(label + " (y/n):", line)) {
            return false;
        }
        if (line == "y" || line == "Y" || line == "yes" || line == "YES") {
            yes = true;
            return true;
        }
        if (line == "n" || line == "N" || line == "no" || line == "NO") {
            yes = false;
            return true;
        }
        std::cout << "Error: please answer y or n.\n";
    }
}

static void pauseForMenu() {
    std::cout << "\nPress Enter to return to the main menu..." << std::flush;
    std::string dummy;
    if (!std::getline(std::cin, dummy)) {
        g_eof = true;
    }
}

static void screenTitle(const std::string &title, bool showCancelHint) {
    std::cout << "\n+==========================================================+\n";
    std::cout << "| " << fit(title, 56) << " |\n";
    if (showCancelHint) {
        std::cout << ": " << fit("(type /c at any prompt to cancel)", 56) << " :\n";
    }
    std::cout << "+==========================================================+\n\n";
}

// ===================================================================
//  Display helpers
// ===================================================================
static std::string levelLabel(int acuity) {
    if (acuity >= 70) return "CRITICAL";
    if (acuity >= 40) return "MODERATE";
    return "LOW";
}

static void printPatient(const std::string &heading, const Patient &p) {
    std::string acuityStr = std::to_string(p.acuityScore) + " (" + levelLabel(p.acuityScore) + ")";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << "| " << fit(heading, 56) << " |\n";
    std::cout << "+==========================================================+\n";
    std::cout << "| Patient ID : " << fit(std::to_string(p.patientID), 43) << " |\n";
    std::cout << "| Name       : " << fit(p.name, 43) << " |\n";
    std::cout << "| Acuity     : " << fit(acuityStr, 43) << " |\n";
    std::cout << "+----------------------------------------------------------+\n";
}

static void showRoster(const Doctor roster[], int count) {
    if (count == 0) {
        std::cout << "+-----------------------------------------------------------------+\n";
        std::cout << "| The doctor roster is empty.                                     |\n";
        std::cout << "+-----------------------------------------------------------------+\n";
        return;
    }
    std::cout << "+----------+--------------------+----------------------+----------+\n";
    std::cout << "| " << fit("ID", 8) << " | " << fit("Name", 18) << " | " << fit("Specialization", 20) << " | " << fit("Nurses", 8) << " |\n";
    std::cout << "+==========+====================+======================+==========+\n";
    for (int i = 0; i < count; ++i) {
        std::cout << "| " << fit(std::to_string(roster[i].doctorID), 8) << " | "
                  << fit(roster[i].name, 18) << " | "
                  << fit(roster[i].specialization, 20) << " | "
                  << fit(std::to_string(roster[i].nurseCount), 8) << " |\n";
        for (const Nurse *n = roster[i].nurseHead; n != nullptr; n = n->next) {
            std::cout << ":  +-- Nurse ID: " << fit(std::to_string(n->nurseID), 6)
                      << " | Name: " << fit(n->name, 16)
                      << " | Shift: " << fit(n->shift, 6) << "  :\n";
        }
        if (i < count - 1) {
            std::cout << "+----------+--------------------+----------------------+----------+\n";
        }
    }
    std::cout << "+==========+====================+======================+==========+\n";
    std::string statusStr = std::to_string(count) + " of " + std::to_string(MAX_DOCTORS) + " doctor slots used";
    std::cout << "| Status: " << fit(statusStr, 54) << " |\n";
    std::cout << "+-----------------------------------------------------------------+\n";
}

static void showQueue(const PriorityQueue *pq) {
    if (is_empty(pq)) {
        std::cout << "+-------------------------------------------------------------+\n";
        std::cout << "| The triage queue is empty.                                  |\n";
        std::cout << "+-------------------------------------------------------------+\n";
        return;
    }
    std::cout << "+-------+----------+------------------+----------+------------+\n";
    std::cout << "| " << fit("Idx", 5) << " | " << fit("ID", 8) << " | " << fit("Name", 16) << " | " << fit("Acuity", 8) << " | " << fit("Level", 10) << " |\n";
    std::cout << "+=======+==========+==================+==========+============+\n";
    for (int i = 0; i < pq->patientCount; ++i) {
        const Patient &p = pq->patientHeap[i];
        std::cout << "| " << fit(std::to_string(i), 5) << " | "
                  << fit(std::to_string(p.patientID), 8) << " | "
                  << fit(p.name, 16) << " | "
                  << fit(std::to_string(p.acuityScore), 8) << " | "
                  << fit(levelLabel(p.acuityScore), 10) << " |\n";
        if (i < pq->patientCount - 1) {
            std::cout << "+-------+----------+------------------+----------+------------+\n";
        }
    }
    std::cout << "+=======+==========+==================+==========+============+\n";
    std::string statusStr = std::to_string(pq->patientCount) + " of " + std::to_string(MAX_PATIENTS) + " patients waiting";
    std::cout << "| Status: " << fit(statusStr, 50) << " |\n";
    std::cout << "+-------------------------------------------------------------+\n";
}

// ===================================================================
//  Linear probing helpers
// ===================================================================
static int countProbeKeys(const int table[]) {
    int n = 0;
    for (int i = 0; i < TABLE_SIZE; ++i) {
        if (table[i] != EMPTY_SLOT) ++n;
    }
    return n;
}

// Accepts either a valid citizen ID (converted with generate_key) or a plain
// non-negative integer key (handy for the spec example keys 15, 28, 19, ...).
static bool readProbeKey(int &key) {
    std::string s;
    while (true) {
        if (!readText("Citizen ID (8 digits + letter) or integer key:", s)) {
            return false;
        }
        if (is_valid_citizen_id(s)) {
            key = generate_key(s);
            std::cout << "generate_key(\"" << s << "\") = " << key << "\n";
            return true;
        }
        long long v = 0;
        if (parseInt(s, v) && v >= 0 && v <= ID_MAX) {
            key = static_cast<int>(v);
            return true;
        }
        std::cout << "Error: enter a valid citizen ID (e.g. 11998801A) or a non-negative whole number.\n";
    }
}

// Prints every probe made while inserting `key` (same walk as insert_patient_record).
static void traceInsert(const int table[], int key) {
    int h = hash_function(key, TABLE_SIZE);
    std::cout << "\nk = " << key << ", h(k) = " << key << " mod " << TABLE_SIZE << " = " << h << "\n";
    for (int i = 0; i < TABLE_SIZE; ++i) {
        int slot = (h + i) % TABLE_SIZE;
        std::cout << "  probe i=" << i << ": slot (" << h << " + " << i << ") mod " << TABLE_SIZE
                  << " = " << slot;
        if (table[slot] == EMPTY_SLOT) {
            std::cout << " -> empty, key placed here";
            if (i == 0) std::cout << " (direct placement)";
            else std::cout << " (after " << i << " collision(s))";
            std::cout << "\n";
            return;
        }
        std::cout << " -> occupied by key " << table[slot] << ", collision\n";
    }
    std::cout << "  every slot is occupied\n";
}

// Prints every probe made while searching for `key` (same walk as search_patient_key).
static void traceSearch(const int table[], int key) {
    int h = hash_function(key, TABLE_SIZE);
    std::cout << "\nk = " << key << ", h(k) = " << key << " mod " << TABLE_SIZE << " = " << h << "\n";
    for (int i = 0; i < TABLE_SIZE; ++i) {
        int slot = (h + i) % TABLE_SIZE;
        std::cout << "  probe i=" << i << ": slot " << slot;
        if (table[slot] == key) {
            std::cout << " -> FOUND after " << (i + 1) << " probe(s)\n";
            return;
        }
        if (table[slot] == EMPTY_SLOT) {
            std::cout << " -> empty, key is not in the table\n";
            return;
        }
        std::cout << " -> holds key " << table[slot] << ", keep probing\n";
    }
    std::cout << "  table fully probed, key is not in the table\n";
}

static void showProbeTable(const int table[]) {
    std::cout << "+------+----------+-----------+--------------------------+\n";
    std::cout << "| " << fit("Slot", 4) << " | " << fit("Key", 8) << " | " << fit("Home h(k)", 9)
              << " | " << fit("Note", 24) << " |\n";
    std::cout << "+======+==========+===========+==========================+\n";
    for (int i = 0; i < TABLE_SIZE; ++i) {
        if (table[i] == EMPTY_SLOT) {
            std::cout << "| " << fit(std::to_string(i), 4) << " | " << fit("-1", 8) << " | "
                      << fit("-", 9) << " | " << fit("(empty)", 24) << " |\n";
        } else {
            int home = hash_function(table[i], TABLE_SIZE);
            int shift = (i - home + TABLE_SIZE) % TABLE_SIZE;
            std::string note = (shift == 0) ? "home slot"
                                            : "displaced by " + std::to_string(shift) + " probe(s)";
            std::cout << "| " << fit(std::to_string(i), 4) << " | " << fit(std::to_string(table[i]), 8)
                      << " | " << fit(std::to_string(home), 9) << " | " << fit(note, 24) << " |\n";
        }
    }
    std::cout << "+------+----------+-----------+--------------------------+\n";
    std::cout << "Keys stored: " << countProbeKeys(table) << " of " << TABLE_SIZE << "\n";
}

void displayMenu(int doctorCount, const PriorityQueue *pq) {
    std::string statusStr = "Doctors: " + std::to_string(doctorCount) + "/" + std::to_string(MAX_DOCTORS) +
                            " | Patients waiting: " + std::to_string(pq->patientCount) + "/" + std::to_string(MAX_PATIENTS);

    std::cout << "\n+==========================================================+\n";
    std::cout << "| Kigali Central Hospital - PMTS (Integrated System)       |\n";
    std::cout << ": " << fit(statusStr, 56) << " :\n";
    std::cout << "+==========================================================+\n";
    std::cout << ": -- Staff Management --                                   :\n";
    std::cout << "|  1. Add Doctor                                           |\n";
    std::cout << "|  2. Remove Doctor                                        |\n";
    std::cout << "|  3. Add Nurse to Doctor                                  |\n";
    std::cout << "|  4. Remove Nurse from Doctor                             |\n";
    std::cout << "|  5. Display Doctor Roster                                |\n";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << ": -- Emergency Room Triage --                              :\n";
    std::cout << "|  6. Insert Triage Patient                                |\n";
    std::cout << "|  7. Extract Most Urgent Patient                          |\n";
    std::cout << "|  8. Peek Highest Acuity Patient                          |\n";
    std::cout << "|  9. Display Triage Priority Queue                        |\n";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << ": -- Outpatient Appointments --                            :\n";
    std::cout << "| 10. Book Appointment                                     |\n";
    std::cout << "| 11. Search Appointment Slot                              |\n";
    std::cout << "| 12. Display Daily Schedule                               |\n";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << ": -- Patient Records (Hash Table) --                       :\n";
    std::cout << "| 13. Register Patient Record                              |\n";
    std::cout << "| 14. Look Up Patient Record                               |\n";
    std::cout << "| 15. Delete Patient Record                                |\n";
    std::cout << "| 16. Display Hash Table                                   |\n";
    std::cout << "|" << fit(" 17. Linear Probing Table (Insert/Search/Show)", 58) << "|\n";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << "|" << fit(" 18. Exit System", 58) << "|\n";
    std::cout << "+==========================================================+\n\n";
}

// ===================================================================
//  main
// ===================================================================
int main() {
    std::cout << "+==========================================================+\n";
    std::cout << "| Kigali Central Hospital - PMTS (Integrated Driver)       |\n";
    std::cout << "+==========================================================+\n\n";

    // --- Module 1: Staff Management Demo ---
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << ": 1. STAFF MANAGEMENT MODULE DEMO                          :\n";
    std::cout << "+----------------------------------------------------------+\n";
    Doctor demoRoster[MAX_DOCTORS];
    int demoDoctorCount = 0;

    addDoctor(demoRoster, demoDoctorCount, 101, "Alex", "Cardiology");
    addDoctor(demoRoster, demoDoctorCount, 102, "Beatrice", "Neurology");
    addDoctor(demoRoster, demoDoctorCount, 103, "Charles", "Orthopedics");

    addNurse(demoRoster[0], 501, "N1_Grace", "Day");
    addNurse(demoRoster[0], 502, "N2_David", "Night");
    addNurse(demoRoster[1], 503, "N3_Claire", "Day");

    printDoctorRoster(demoRoster, demoDoctorCount);

    std::cout << "\nRemoving Nurse 501 from Dr. Alex...\n";
    removeNurse(demoRoster[0], 501);

    std::cout << "Removing Doctor 102 (Dr. Beatrice)...\n";
    removeDoctor(demoRoster, demoDoctorCount, 102);

    printDoctorRoster(demoRoster, demoDoctorCount);

    clearRoster(demoRoster, demoDoctorCount);

    // --- Module 2: Emergency Room Triage Engine Demo ---
    std::cout << "\n+----------------------------------------------------------+\n";
    std::cout << ": 2. EMERGENCY ROOM TRIAGE ENGINE DEMO                     :\n";
    std::cout << "+----------------------------------------------------------+\n";
    PriorityQueue demoPQ;
    demoPQ.patientCount = 0;

    int acuities[] = {14, 22, 45, 10, 8, 30, 95};
    int numPatients = 7;

    std::cout << "Inserting patients with acuities: [14, 22, 45, 10, 8, 30, 95]...\n";
    for (int i = 0; i < numPatients; ++i) {
        Patient p{i + 1, acuities[i], "Patient_" + std::to_string(i + 1)};
        pq_insert(&demoPQ, p);
    }

    print_priority_queue(&demoPQ);

    std::cout << "\nExtracting highest acuity patient (extract_max)...\n";
    Patient urgent = extract_max(&demoPQ);
    std::cout << "Extracted Patient ID: " << urgent.patientID
              << ", Name: " << urgent.name
              << ", Acuity: " << urgent.acuityScore << "\n\n";

    print_priority_queue(&demoPQ);

    // --- Module 3: Appointment BST Demo ---
    std::cout << "\n+----------------------------------------------------------+\n";
    std::cout << ": 3. OUTPATIENT APPOINTMENT BST DEMO                       :\n";
    std::cout << "+----------------------------------------------------------+\n";
    AppointmentNode* demoTree = nullptr;
    int times[] = {1030, 815, 1400, 900, 1130, 745, 1530};
    int pids[]  = {101, 102, 103, 104, 105, 106, 107};
    for (int i = 0; i < 7; ++i) demoTree = insert_appointment(demoTree, times[i], pids[i]);
    print_schedule_inorder(demoTree);
    std::cout << "Slot 0900 booked? " << (search_appointment(demoTree, 900) ? "yes" : "no") << "\n";
    free_appointments(demoTree);

    // --- Module 4: Hash Table Demo ---
    std::cout << "\n+----------------------------------------------------------+\n";
    std::cout << ": 4. PATIENT RECORD HASH TABLE DEMO                        :\n";
    std::cout << "+----------------------------------------------------------+\n";
    std::cout << "generate_key(\"11998801A\") = " << generate_key("11998801A") << " (expected 486)\n";
    int demoKeys[] = {15, 28, 19, 20, 33, 12, 10};
    int keyTable[TABLE_SIZE];
    init_key_table(keyTable, TABLE_SIZE);
    for (int k : demoKeys) insert_patient_record(keyTable, TABLE_SIZE, k);
    std::cout << "Linear probing table for keys [15, 28, 19, 20, 33, 12, 10]:\n";
    print_key_table(keyTable, TABLE_SIZE);

    std::cout << "\nAutomated demo completed.\n";
    std::cout << "Press Enter to continue to the main menu..." << std::flush;
    {
        std::string dummy;
        if (!std::getline(std::cin, dummy)) {
            g_eof = true;
        }
    }

    // --- Interactive System ---
    Doctor doctorRoster[MAX_DOCTORS];
    int doctorCount = 0;
    PriorityQueue triageQueue;
    triageQueue.patientCount = 0;
    AppointmentNode* appointmentRoot = nullptr;
    RecordTable recordTable;
    int probeTable[TABLE_SIZE];
    init_key_table(probeTable, TABLE_SIZE);

    int choice = -1;
    while (choice != 18 && !g_eof) {
        displayMenu(doctorCount, &triageQueue);

        if (!readInt("Enter choice (1-18):", choice, 1, 18)) {
            if (g_cancel) {  // /c on the main menu simply redraws it
                g_cancel = false;
                choice = -1;
            }
            continue;
        }

        switch (choice) {
            case 1: {
                screenTitle("ADD DOCTOR", true);
                if (doctorCount >= MAX_DOCTORS) {
                    std::cout << "Error: the roster is full (" << MAX_DOCTORS << " doctors). Remove a doctor first.\n";
                    break;
                }
                int id;
                std::string name, spec;
                if (!readInt("Doctor ID:", id, 1, ID_MAX)) break;
                if (findDoctorIndex(doctorRoster, doctorCount, id) != -1) {
                    std::cout << "Error: Doctor ID " << id << " already exists.\n";
                    break;
                }
                if (!readText("Doctor name:", name)) break;
                if (!readText("Specialization:", spec)) break;
                if (addDoctor(doctorRoster, doctorCount, id, name, spec)) {
                    std::cout << "Dr. " << name << " (ID " << id << ") added to the roster.\n";
                }
                break;
            }
            case 2: {
                screenTitle("REMOVE DOCTOR", true);
                if (doctorCount == 0) {
                    std::cout << "The roster is empty. Nothing to remove.\n";
                    break;
                }
                showRoster(doctorRoster, doctorCount);
                std::cout << "\n";
                int id;
                if (!readInt("Doctor ID to remove:", id, 1, ID_MAX)) break;
                int idx = findDoctorIndex(doctorRoster, doctorCount, id);
                if (idx == -1) {
                    std::cout << "Error: no doctor with ID " << id << ".\n";
                    break;
                }
                bool yes = false;
                if (!readYesNo("Remove Dr. " + doctorRoster[idx].name + " and their " +
                               std::to_string(doctorRoster[idx].nurseCount) + " nurse(s)?", yes)) break;
                if (!yes) {
                    std::cout << "Removal cancelled. Nothing was changed.\n";
                    break;
                }
                std::string removedName = doctorRoster[idx].name;
                if (removeDoctor(doctorRoster, doctorCount, id)) {
                    std::cout << "Dr. " << removedName << " removed and associated nurses freed.\n";
                }
                break;
            }
            case 3: {
                screenTitle("ADD NURSE TO DOCTOR", true);
                if (doctorCount == 0) {
                    std::cout << "There are no doctors yet. Add a doctor first (option 1).\n";
                    break;
                }
                showRoster(doctorRoster, doctorCount);
                std::cout << "\n";
                int docID, nurseID;
                std::string name, shift;
                if (!readInt("Supervising Doctor ID:", docID, 1, ID_MAX)) break;
                int docIdx = findDoctorIndex(doctorRoster, doctorCount, docID);
                if (docIdx == -1) {
                    std::cout << "Error: no doctor with ID " << docID << ".\n";
                    break;
                }
                if (!readInt("Nurse ID:", nurseID, 1, ID_MAX)) break;
                if (!readText("Nurse name:", name)) break;
                if (!readShift(shift)) break;
                if (addNurse(doctorRoster[docIdx], nurseID, name, shift)) {
                    std::cout << "Nurse " << name << " (" << shift << " shift) assigned to Dr. "
                              << doctorRoster[docIdx].name << ".\n";
                }
                break;
            }
            case 4: {
                screenTitle("REMOVE NURSE FROM DOCTOR", true);
                if (doctorCount == 0) {
                    std::cout << "There are no doctors yet.\n";
                    break;
                }
                showRoster(doctorRoster, doctorCount);
                std::cout << "\n";
                int docID, nurseID;
                if (!readInt("Supervising Doctor ID:", docID, 1, ID_MAX)) break;
                int docIdx = findDoctorIndex(doctorRoster, doctorCount, docID);
                if (docIdx == -1) {
                    std::cout << "Error: no doctor with ID " << docID << ".\n";
                    break;
                }
                if (doctorRoster[docIdx].nurseHead == nullptr) {
                    std::cout << "Dr. " << doctorRoster[docIdx].name << " has no nurses assigned.\n";
                    break;
                }
                if (!readInt("Nurse ID to remove:", nurseID, 1, ID_MAX)) break;
                if (removeNurse(doctorRoster[docIdx], nurseID)) {
                    std::cout << "Nurse " << nurseID << " removed from Dr. " << doctorRoster[docIdx].name << ".\n";
                } else {
                    std::cout << "Error: nurse ID " << nurseID << " not found for this doctor.\n";
                }
                break;
            }
            case 5:
                screenTitle("DOCTOR ROSTER", false);
                showRoster(doctorRoster, doctorCount);
                break;

            case 6: {
                screenTitle("INSERT TRIAGE PATIENT", true);
                if (is_full(&triageQueue)) {
                    std::cout << "Error: the triage queue is full (" << MAX_PATIENTS << "). Treat a patient first.\n";
                    break;
                }
                int pid, acuity;
                std::string name;
                if (!readInt("Patient ID:", pid, 1, ID_MAX)) break;
                if (!readText("Patient name:", name)) break;
                std::cout << "1-39 low, 40-69 moderate, 70-100 critical\n";
                if (!readInt("Acuity score (1-100):", acuity, 1, 100)) break;
                Patient p{pid, acuity, name};
                pq_insert(&triageQueue, p);
                std::cout << name << " added to the triage queue.\n\n";
                printPatient("Admitted patient", p);
                std::cout << "\nMost urgent right now: " << triageQueue.patientHeap[0].name
                          << " (acuity " << triageQueue.patientHeap[0].acuityScore << ")\n";
                break;
            }
            case 7: {
                screenTitle("EXTRACT MOST URGENT PATIENT", false);
                if (is_empty(&triageQueue)) {
                    std::cout << "The triage queue is empty.\n";
                } else {
                    Patient p = extract_max(&triageQueue);
                    printPatient("Now treating", p);
                    if (is_empty(&triageQueue)) {
                        std::cout << "\nThe queue is now empty.\n";
                    } else {
                        std::cout << "\nNext in line: " << triageQueue.patientHeap[0].name
                                  << " (acuity " << triageQueue.patientHeap[0].acuityScore << "), "
                                  << triageQueue.patientCount << " waiting.\n";
                    }
                }
                break;
            }
            case 8: {
                screenTitle("PEEK HIGHEST ACUITY PATIENT", false);
                if (is_empty(&triageQueue)) {
                    std::cout << "The triage queue is empty.\n";
                } else {
                    Patient p = peek_max(&triageQueue);
                    printPatient("Highest urgency (not removed)", p);
                }
                break;
            }
            case 9:
                screenTitle("TRIAGE PRIORITY QUEUE", false);
                showQueue(&triageQueue);
                break;

            case 10: {
                screenTitle("BOOK APPOINTMENT", true);
                int time, pid;
                if (!readInt("Appointment time (HHMM, e.g. 0915):", time, 0, 2359)) break;
                if (!readInt("Patient ID:", pid, 1, ID_MAX)) break;
                appointmentRoot = insert_appointment(appointmentRoot, time, pid);
                break;
            }
            case 11: {
                screenTitle("SEARCH APPOINTMENT SLOT", true);
                int time;
                if (!readInt("Appointment time (HHMM):", time, 0, 2359)) break;
                if (search_appointment(appointmentRoot, time)) {
                    std::cout << "Slot " << time << " is booked.\n";
                } else {
                    std::cout << "Slot " << time << " is free.\n";
                }
                break;
            }
            case 12:
                screenTitle("DAILY SCHEDULE", false);
                if (appointmentRoot == nullptr) {
                    std::cout << "No appointments booked.\n";
                } else {
                    print_schedule_inorder(appointmentRoot);
                }
                break;

            case 13: {
                screenTitle("REGISTER PATIENT RECORD", true);
                std::string cid, name, hist;
                while (true) {
                    if (!readText("Citizen ID (8 digits + letter, e.g. 11998801A):", cid)) break;
                    if (is_valid_citizen_id(cid)) break;
                    std::cout << "Error: the ID must be 8 digits followed by one letter.\n";
                }
                if (g_cancel || g_eof) break;
                if (!readText("Patient name:", name)) break;
                if (!readText("Medical history note:", hist)) break;
                if (record_insert(recordTable, cid, name, hist)) {
                    int k = generate_key(cid);
                    std::cout << "Record stored. key k = " << k << ", slot h(k) = "
                              << hash_function(k, TABLE_SIZE) << ".\n";
                }
                break;
            }
            case 14: {
                screenTitle("LOOK UP PATIENT RECORD", true);
                std::string cid;
                if (!readText("Citizen ID:", cid)) break;
                int cmp = 0;
                const PatientRecord* r = record_find(recordTable, cid, &cmp);
                if (r == nullptr) {
                    std::cout << "No record found for " << cid << " (" << cmp << " comparison(s)).\n";
                } else {
                    std::cout << "Name:    " << r->name << "\nID:      " << r->citizenID
                              << "\nHistory: " << r->history << "\nFound after " << cmp
                              << " comparison(s) in slot " << hash_function(r->key, TABLE_SIZE) << ".\n";
                }
                break;
            }
            case 15: {
                screenTitle("DELETE PATIENT RECORD", true);
                std::string cid;
                if (!readText("Citizen ID:", cid)) break;
                if (record_remove(recordTable, cid)) std::cout << "Record " << cid << " deleted.\n";
                else std::cout << "Error: no record for " << cid << ".\n";
                break;
            }
            case 16:
                screenTitle("PATIENT RECORD HASH TABLE (m = 9)", false);
                std::cout << "Records stored: " << recordTable.recordCount << "\n\n";
                record_table_print(recordTable);
                break;

            case 17: {
                screenTitle("LINEAR PROBING HASH TABLE (m = 9)", true);
                int sub = -1;
                while (sub != 0 && !g_eof) {
                    std::cout << "  1. Insert key / citizen ID\n"
                              << "  2. Search key / citizen ID\n"
                              << "  3. Display table\n"
                              << "  4. Clear table\n"
                              << "  0. Back to main menu\n\n";
                    if (!readInt("Linear probing option (0-4):", sub, 0, 4)) break;

                    if (sub == 1) {
                        int key;
                        if (!readProbeKey(key)) break;
                        if (search_patient_key(probeTable, TABLE_SIZE, key) != -1) {
                            std::cout << "Error: key " << key << " is already stored.\n";
                        } else if (countProbeKeys(probeTable) >= TABLE_SIZE) {
                            std::cout << "Error: the table is full (" << TABLE_SIZE << " of " << TABLE_SIZE << " slots).\n";
                        } else {
                            traceInsert(probeTable, key);
                            insert_patient_record(probeTable, TABLE_SIZE, key);
                            std::cout << "\n";
                            showProbeTable(probeTable);
                        }
                    } else if (sub == 2) {
                        int key;
                        if (!readProbeKey(key)) break;
                        traceSearch(probeTable, key);
                    } else if (sub == 3) {
                        showProbeTable(probeTable);
                    } else if (sub == 4) {
                        init_key_table(probeTable, TABLE_SIZE);
                        std::cout << "Table cleared.\n";
                    }
                    if (sub != 0) std::cout << "\n";
                }
                break;
            }

            case 18:
                std::cout << "Cleaning dynamic memory and exiting...\n";
                break;
        }

        if (g_cancel) {
            g_cancel = false;
            std::cout << "Action cancelled. Nothing was changed.\n";
        }

        if (choice != 17 && choice != 18 && !g_eof) {
            pauseForMenu();
        }
    }

    // Always release all dynamic memory, whether the user chose Exit or the input ended.
    clearRoster(doctorRoster, doctorCount);
    free_appointments(appointmentRoot);
    appointmentRoot = nullptr;
    record_table_free(recordTable);
    std::cout << "Shutdown complete.\n";

    return 0;
}