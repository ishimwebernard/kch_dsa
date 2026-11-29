#include "../include/module1_staff.h"
#include <iostream>

// Helper: LINEAR search, since the array is NOT kept sorted
// (insertion is at the next available index, so binary search is invalid).
// Returns index or -1. O(n)
int findDoctorIndex(const Doctor doctorRoster[], int doctorCount, int doctorID) {
    for (int i = 0; i < doctorCount; ++i) {
        if (doctorRoster[i].doctorID == doctorID) return i;
    }
    return -1;
}

bool addDoctor(Doctor doctorRoster[], int& doctorCount, int doctorID,
               const std::string& name, const std::string& specialization) {
    if (doctorCount >= MAX_DOCTORS) {
        std::cerr << "Error: doctor roster is full (MAX_DOCTORS = "
                  << MAX_DOCTORS << ").\n";
        return false;
    }

    // Reject duplicate doctor IDs (deletion by ID would be ambiguous otherwise)
    if (findDoctorIndex(doctorRoster, doctorCount, doctorID) != -1) {
        std::cerr << "Error: doctor ID " << doctorID << " already exists.\n";
        return false;
    }

    Doctor& d = doctorRoster[doctorCount];   // next free slot
    d.doctorID       = doctorID;
    d.name           = name;
    d.specialization = specialization;
    d.nurseHead      = nullptr;
    d.nurseCount     = 0;
    ++doctorCount;
    return true;
}

// Free all nurse linked list nodes and reset head pointer
void freeNurseList(Nurse*& head) {
    while (head != nullptr) {
        Nurse* tmp = head;
        head = head->next;
        delete tmp;
    }
}


// 3. Deletion: search by ID, free nurses, shift left, decrement count. O(n)
bool removeDoctor(Doctor doctorRoster[], int& doctorCount, int doctorID) {
    int idx = findDoctorIndex(doctorRoster, doctorCount, doctorID);
    if (idx == -1) {
        std::cerr << "Error: doctor ID " << doctorID << " not found.\n";
        return false;
    }

    // Free all dynamically allocated nurse nodes of this doctor
    freeNurseList(doctorRoster[idx].nurseHead);
    doctorRoster[idx].nurseCount = 0;

    // Shift remaining elements left to keep the array contiguous
    for (int i = idx; i < doctorCount - 1; ++i) {
        doctorRoster[i] = doctorRoster[i + 1];
    }

    // Clear the now-vacated last slot so no stale pointer is left behind
    // (otherwise it would alias the nurse list of the doctor shifted left)
    Doctor& last = doctorRoster[doctorCount - 1];
    last.doctorID = 0;
    last.name.clear();
    last.specialization.clear();
    last.nurseHead  = nullptr;
    last.nurseCount = 0;

    --doctorCount;
    return true;
}

// Nurse tail insertion for a specific doctor
bool addNurse(Doctor &doc, int nurseID, const std::string &name, const std::string &shift) {
    Nurse* node = new Nurse;
    node->nurseID = nurseID;
    node->name = name;
    node->shift = shift;
    node->next = nullptr;

    //When the nurse list is initially empty i.e the nurse is the first one to be added
    if (doc.nurseHead == nullptr) {
        doc.nurseHead = node;
    } else {
        //if not, move to the end of the linked list and add the new nurse
        Nurse* tail = doc.nurseHead;
        while (tail->next != nullptr) {
            tail = tail->next;
        }
        tail->next = node;
    }

    ++doc.nurseCount;
    return true;
}

// Remove nurse by ID from a doctor's linked list
bool removeNurse(Doctor &doc, int nurseID) {
    if (doc.nurseHead == nullptr) {
        std::cerr << "Nurse list is empty.\n";
        return false;
    }

    Nurse* previous = nullptr;
    Nurse* current = doc.nurseHead;

    while (current != nullptr && current->nurseID != nurseID) {
        previous = current;
        current = current->next;
    }

    if (current == nullptr) {
        std::cerr << "Nurse ID " << nurseID << " not found.\n";
        return false;
    }

    if (previous == nullptr) {
        doc.nurseHead = current->next;
    } else {
        previous->next = current->next;
    }

    delete current;
    --doc.nurseCount;

    return true;
}

// Print all doctors currently in the roster
void printDoctorRoster(const Doctor doctorRoster[], int doctorCount) {
    if (doctorCount == 0) {
        std::cout << "Doctor roster is empty.\n";
        return;
    }
    for (int i = 0; i < doctorCount; ++i) {
        std::cout << "ID: " << doctorRoster[i].doctorID 
                  << " | Name: " << doctorRoster[i].name 
                  << " | Specialization: " << doctorRoster[i].specialization 
                  << " | Nurse Count: " << doctorRoster[i].nurseCount << "\n";
    }
}

// Print assigned nurses for a specific doctor
void printNurseList(const Doctor &doc) {
    std::cout << "Nurses for Dr. " << doc.name << " (ID: " << doc.doctorID << "):\n";
    Nurse* current = doc.nurseHead;
    if (current == nullptr) {
        std::cout << "  No nurses assigned.\n";
        return;
    }
    while (current != nullptr) {
        std::cout << "  Nurse ID: " << current->nurseID 
                  << " | Name: " << current->name 
                  << " | Shift: " << current->shift << "\n";
        current = current->next;
    }
}

// Free every doctor's nurse list and reset the roster (call before program exit)
void clearRoster(Doctor doctorRoster[], int &doctorCount) {
    for (int i = 0; i < doctorCount; ++i) {
        freeNurseList(doctorRoster[i].nurseHead);
        doctorRoster[i].nurseCount = 0;
    }
    doctorCount = 0;
}