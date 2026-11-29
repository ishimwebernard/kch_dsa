#include <iostream>
#include <string>
#include "../include/module1_staff.h"
#include "../include/module2_triage.h"
#include "../include/module3_appointments.h"
#include "../include/module4_records.h"

static int total = 0, passed = 0;
static void check(bool ok, const std::string &name) {
    ++total;
    if (ok) ++passed;
    std::cout << (ok ? "PASS: " : "FAIL: ") << name << "\n";
}

// ---------------- Module 1 ----------------
static void test_module1() {
    Doctor roster[MAX_DOCTORS];
    int count = 0;
    check(addDoctor(roster, count, 101, "Alex", "Cardiology") &&
          addDoctor(roster, count, 102, "Beatrice", "Neurology") &&
          addDoctor(roster, count, 103, "Charles", "Ortho") && count == 3,
          "M1 add three doctors");
    check(roster[0].doctorID == 101 && roster[1].doctorID == 102 && roster[2].doctorID == 103,
          "M1 doctors stored at next available index (arrival order)");
    check(!addDoctor(roster, count, 102, "Dup", "X") && count == 3,
          "M1 duplicate doctor rejected");

    addNurse(roster[0], 501, "N1", "Day");
    addNurse(roster[0], 502, "N2", "Night");
    addNurse(roster[1], 503, "N3", "Day");
    check(roster[0].nurseCount == 2 && roster[0].nurseHead->nurseID == 501 &&
          roster[0].nurseHead->next->nurseID == 502 &&
          roster[0].nurseHead->next->next == nullptr, "M1 nurse tail insertion");

    check(!removeNurse(roster[2], 999), "M1 remove nurse from empty list fails");
    check(!removeNurse(roster[0], 999) && roster[0].nurseCount == 2,
          "M1 remove missing nurse fails");
    addNurse(roster[0], 504, "N4", "Day");   // list: 501 -> 502 -> 504
    check(removeNurse(roster[0], 502) && roster[0].nurseCount == 2 &&
          roster[0].nurseHead->next->nurseID == 504, "M1 delete middle nurse");
    check(removeNurse(roster[0], 504) && roster[0].nurseHead->next == nullptr &&
          roster[0].nurseCount == 1, "M1 delete tail nurse");
    check(removeNurse(roster[0], 501) && roster[0].nurseHead == nullptr &&
          roster[0].nurseCount == 0, "M1 delete head nurse (list becomes empty)");

    // Give Charles a nurse so we can verify the list travels with him when shifted
    addNurse(roster[2], 505, "N5", "Night");

    check(removeDoctor(roster, count, 102) && count == 2 && roster[0].doctorID == 101 &&
          roster[1].doctorID == 103, "M1 doctor deletion shifts array left");
    check(roster[1].nurseCount == 1 && roster[1].nurseHead != nullptr &&
          roster[1].nurseHead->nurseID == 505, "M1 shifted doctor keeps his nurse list");
    check(roster[2].nurseHead == nullptr && roster[2].nurseCount == 0,
          "M1 vacated last slot is cleared");
    check(!removeDoctor(roster, count, 999) && count == 2, "M1 delete missing doctor fails");

    clearRoster(roster, count);   // frees remaining nurse lists (valgrind-clean)
    check(count == 0, "M1 clearRoster empties roster");

    // Full-array condition
    Doctor big[MAX_DOCTORS];
    int bc = 0;
    for (int i = 0; i < MAX_DOCTORS; ++i) addDoctor(big, bc, i + 1, "D", "S");
    check(bc == MAX_DOCTORS && !addDoctor(big, bc, 9999, "Over", "S"),
          "M1 full roster rejects insert");
    clearRoster(big, bc);
}

// ---------------- Module 2 ----------------
static bool heap_ok(const PriorityQueue &pq) {
    for (int i = 1; i < pq.patientCount; ++i)
        if (pq.patientHeap[parent(i)].acuityScore < pq.patientHeap[i].acuityScore) return false;
    return true;
}
static void test_module2() {
    PriorityQueue pq;
    int a[] = {14, 22, 45, 10, 8, 30, 95};
    for (int i = 0; i < 7; ++i) pq_insert(&pq, Patient{i + 1, a[i], "P"});
    int expect[] = {95, 14, 45, 10, 8, 22, 30};
    bool same = true;
    for (int i = 0; i < 7; ++i) if (pq.patientHeap[i].acuityScore != expect[i]) same = false;
    check(same, "M2 final heap array = [95,14,45,10,8,22,30]");
    check(heap_ok(pq), "M2 max-heap dominance after inserts");

    Patient m = extract_max(&pq);
    int after[] = {45, 14, 30, 10, 8, 22};
    bool same2 = pq.patientCount == 6;
    for (int i = 0; i < 6 && same2; ++i) if (pq.patientHeap[i].acuityScore != after[i]) same2 = false;
    check(m.acuityScore == 95 && same2 && heap_ok(pq), "M2 extract_max trace [45,14,30,10,8,22]");

    int order[] = {45, 30, 22, 14, 10, 8};
    bool sorted = true;
    for (int i = 0; i < 6; ++i) if (extract_max(&pq).acuityScore != order[i]) sorted = false;
    check(sorted && is_empty(&pq), "M2 repeated extraction is heapsort order");
    check(extract_max(&pq).patientID == -1, "M2 extract from empty returns sentinel");

    PriorityQueue full;
    for (int i = 0; i < MAX_PATIENTS; ++i) pq_insert(&full, Patient{i, (i % 100) + 1, "P"});
    check(is_full(&full) && heap_ok(full), "M2 fill to capacity stays a heap");
}

// ---------------- Module 3 ----------------
// Tests the two core BST operations:
//   insert_appointment - places each slot by comparing against the root and
//                        descending left (earlier) or right (later); duplicates ignored
//   search_appointment - follows the same path from the root, O(h)
// Times are written without a leading zero (0815 would be an octal literal in C++).
static void test_module3() {
    AppointmentNode* root = nullptr;
    int t[] = {1030, 815, 1400, 900, 1130, 745, 1530};
    for (int i = 0; i < 7; ++i) root = insert_appointment(root, t[i], 101 + i);
    check(root->appointmentTime == 1030 && root->left->appointmentTime == 815 &&
          root->right->appointmentTime == 1400, "M3 BST root/children shape");
    check(root->left->right->appointmentTime == 900 && root->left->left->appointmentTime == 745 &&
          root->right->left->appointmentTime == 1130 && root->right->right->appointmentTime == 1530,
          "M3 BST leaves shape");
    check(search_appointment(root, 900) && search_appointment(root, 1530),
          "M3 search finds booked slots");
    check(!search_appointment(root, 1000) && !search_appointment(nullptr, 900),
          "M3 search misses / empty tree");
    root = insert_appointment(root, 900, 999);           // duplicate slot is ignored
    check(root->left->right->patientID == 104, "M3 duplicate slot keeps original booking");
    free_appointments(root);
}

// ---------------- Module 4 ----------------
static void test_module4() {
    check(generate_key("11998801A") == 486, "M4 generate_key(\"11998801A\") == 486");
    check(is_valid_citizen_id("11998801A") && !is_valid_citizen_id("1199880A") &&
          !is_valid_citizen_id("119988011") && !is_valid_citizen_id("1199880AA"),
          "M4 citizen ID validation");
    check(hash_function(15, 9) == 6 && hash_function(28, 9) == 1 && hash_function(486, 9) == 0,
          "M4 modulo hash");

    int table[TABLE_SIZE];
    init_key_table(table, TABLE_SIZE);
    int keys[] = {15, 28, 19, 20, 33, 12, 10};
    bool ok = true;
    for (int k : keys) ok = insert_patient_record(table, TABLE_SIZE, k) && ok;
    int expect[TABLE_SIZE] = {-1, 28, 19, 20, 12, 10, 15, 33, -1};
    bool same = true;
    for (int i = 0; i < TABLE_SIZE; ++i) if (table[i] != expect[i]) same = false;
    check(ok && same, "M4 linear probing layout [-1,28,19,20,12,10,15,33,-1]");
    check(search_patient_key(table, TABLE_SIZE, 10) == 5 &&
          search_patient_key(table, TABLE_SIZE, 99) == -1, "M4 linear probing search");

    // wrap-around + full table
    int small[3];
    init_key_table(small, 3);
    check(insert_patient_record(small, 3, 2) && insert_patient_record(small, 3, 5) &&
          small[0] == 5, "M4 probing wraps to slot 0");
    check(insert_patient_record(small, 3, 8) && !insert_patient_record(small, 3, 11),
          "M4 full table returns false");

    RecordTable rt;
    check(record_insert(rt, "11998801A", "Alice", "Asthma") &&
          record_insert(rt, "11998802B", "Bob", "None") &&
          record_insert(rt, "11998803C", "Eve", "Flu") &&
          rt.recordCount == 3, "M4 chained insert");
    int cmp = 0;
    const PatientRecord* r = record_find(rt, "11998802B", &cmp);
    check(r != nullptr && r->name == "Bob" && cmp >= 1, "M4 chained find");
    check(record_find(rt, "00000000Z") == nullptr, "M4 chained find miss");
    check(!record_insert(rt, "11998801A", "Dup", "x"), "M4 duplicate citizen ID rejected");
    // IDs with swapped digits share the same ASCII-sum key -> same bucket, still distinguishable
    check(generate_key("11998801A") == generate_key("11998810A") &&
          record_insert(rt, "11998810A", "Carl", "Flu") &&
          record_find(rt, "11998810A")->name == "Carl" &&
          record_find(rt, "11998801A")->name == "Alice", "M4 colliding keys resolved via chain");
    check(record_remove(rt, "11998801A") && record_find(rt, "11998801A") == nullptr &&
          record_find(rt, "11998810A") != nullptr && !record_remove(rt, "11998801A"),
          "M4 chained delete");
    record_table_free(rt);
    check(rt.recordCount == 0, "M4 table freed");
}

// ---------------- Module 4: linear probing----------------
static bool all_slots_empty(const int t[], int m) {
    for (int i = 0; i < m; ++i)
        if (t[i] != EMPTY_SLOT) return false;
    return true;
}

static void test_probing() {
    // --- 1. Initialisation ---
    int t[TABLE_SIZE];
    init_key_table(t, TABLE_SIZE);
    check(all_slots_empty(t, TABLE_SIZE) && search_patient_key(t, TABLE_SIZE, 15) == -1,
          "PROBE init: every slot is -1, search on empty table misses");

    // --- 2. Step-by-step trace of the spec keys [15, 28, 19, 20, 33, 12, 10], m = 9 ---
    check(insert_patient_record(t, TABLE_SIZE, 15) && t[6] == 15,
          "PROBE 15 -> slot 6 (direct, h=6)");
    check(insert_patient_record(t, TABLE_SIZE, 28) && t[1] == 28,
          "PROBE 28 -> slot 1 (direct, h=1)");
    check(insert_patient_record(t, TABLE_SIZE, 19) && t[2] == 19,
          "PROBE 19 -> slot 2 (h=1 taken, 1 probe)");
    check(insert_patient_record(t, TABLE_SIZE, 20) && t[3] == 20,
          "PROBE 20 -> slot 3 (h=2 taken by displaced 19)");
    check(insert_patient_record(t, TABLE_SIZE, 33) && t[7] == 33,
          "PROBE 33 -> slot 7 (h=6 taken by 15)");
    check(insert_patient_record(t, TABLE_SIZE, 12) && t[4] == 12,
          "PROBE 12 -> slot 4 (h=3 taken by displaced 20)");
    check(insert_patient_record(t, TABLE_SIZE, 10) && t[5] == 10,
          "PROBE 10 -> slot 5 (h=1, probes 1,2,3,4 all taken)");
    int expectFinal[TABLE_SIZE] = {-1, 28, 19, 20, 12, 10, 15, 33, -1};
    bool sameFinal = true;
    for (int i = 0; i < TABLE_SIZE; ++i)
        if (t[i] != expectFinal[i]) sameFinal = false;
    check(sameFinal, "PROBE final layout [-1,28,19,20,12,10,15,33,-1]");

    // --- 3. Search: every key is found at the slot it was placed in ---
    int keys[]  = {15, 28, 19, 20, 33, 12, 10};
    int slots[] = { 6,  1,  2,  3,  7,  4,  5};
    bool allFound = true;
    for (int i = 0; i < 7; ++i)
        if (search_patient_key(t, TABLE_SIZE, keys[i]) != slots[i]) allFound = false;
    check(allFound, "PROBE search finds each displaced key at its probed slot");
    check(search_patient_key(t, TABLE_SIZE, 99) == -1,
          "PROBE search miss: home slot 0 empty ends the probe");
    check(search_patient_key(t, TABLE_SIZE, 46) == -1,
          "PROBE search miss after a long chain (h=1, slots 1-7 occupied, slot 8 empty)");

    // --- 4. Wrap-around from the last slot back to slot 0 ---
    int w[TABLE_SIZE];
    init_key_table(w, TABLE_SIZE);
    check(insert_patient_record(w, TABLE_SIZE, 8) && w[8] == 8,
          "PROBE 8 -> slot 8 (last slot)");
    check(insert_patient_record(w, TABLE_SIZE, 17) && w[0] == 17,
          "PROBE 17 (h=8) wraps around to slot 0");
    check(insert_patient_record(w, TABLE_SIZE, 26) && w[1] == 26,
          "PROBE 26 (h=8) wraps past slot 0 to slot 1");
    check(search_patient_key(w, TABLE_SIZE, 26) == 1 &&
          search_patient_key(w, TABLE_SIZE, 17) == 0,
          "PROBE search follows the wrap-around chain");

    // --- 5. Full table: insert fails cleanly, search terminates ---
    int f[TABLE_SIZE];
    init_key_table(f, TABLE_SIZE);
    bool filled = true;
    for (int i = 0; i < TABLE_SIZE; ++i)
        filled = insert_patient_record(f, TABLE_SIZE, i) && filled;
    bool intact = true;
    for (int i = 0; i < TABLE_SIZE; ++i)
        if (f[i] != i) intact = false;
    check(filled && intact, "PROBE fill all 9 slots with keys 0..8");
    check(!insert_patient_record(f, TABLE_SIZE, 18), "PROBE insert into full table returns false");
    intact = true;
    for (int i = 0; i < TABLE_SIZE; ++i)
        if (f[i] != i) intact = false;
    check(intact, "PROBE failed insert leaves the full table unchanged");
    check(search_patient_key(f, TABLE_SIZE, 5) == 5 && search_patient_key(f, TABLE_SIZE, 99) == -1,
          "PROBE search on full table: hit works, miss terminates after m probes");

    // --- 6. Invalid input ---
    int e[TABLE_SIZE];
    init_key_table(e, TABLE_SIZE);
    check(!insert_patient_record(e, TABLE_SIZE, -5) && all_slots_empty(e, TABLE_SIZE),
          "PROBE negative key rejected, table untouched");
    check(search_patient_key(e, TABLE_SIZE, -5) == -1, "PROBE search with negative key returns -1");
    check(!insert_patient_record(e, 0, 5) && search_patient_key(e, 0, 5) == -1 &&
          hash_function(5, 0) == -1, "PROBE table size 0 rejected");
    check(hash_function(0, 9) == 0 && hash_function(8, 9) == 8 && hash_function(9, 9) == 0 &&
          hash_function(18, 9) == 0, "PROBE modulo hash boundaries (0, 8, 9, 18 with m=9)");

    // --- 7. Real citizen IDs through the full pipeline (generate_key -> hash -> probe) ---
    int c[TABLE_SIZE];
    init_key_table(c, TABLE_SIZE);
    int k1 = generate_key("11998801A");
    int k2 = generate_key("11998802B");
    int k3 = generate_key("11998803C");
    check(k1 == 486 && k2 == 488 && k3 == 490, "PROBE ASCII keys 486, 488, 490");
    check(insert_patient_record(c, TABLE_SIZE, k1) && insert_patient_record(c, TABLE_SIZE, k2) &&
          insert_patient_record(c, TABLE_SIZE, k3) &&
          c[0] == 486 && c[2] == 488 && c[4] == 490,
          "PROBE citizen IDs land in slots 0, 2, 4 (h = 0, 2, 4)");
    check(insert_patient_record(c, TABLE_SIZE, 495) && c[1] == 495,
          "PROBE 495 (h=0, same home as 486) is displaced to slot 1");
    check(insert_patient_record(c, TABLE_SIZE, generate_key("11998810A")) && c[3] == 486,
          "PROBE ID with the same ASCII sum (486) probes 0,1,2 and lands in slot 3");
    check(search_patient_key(c, TABLE_SIZE, 486) == 0,
          "PROBE search for a repeated key returns the first slot holding it");
}


int main() {
    test_module1();
    test_module2();
    test_module3();
    test_module4();
    test_probing();
    std::cout << "Summary: " << passed << "/" << total << " tests passed\n";
    return passed == total ? 0 : 1;
}