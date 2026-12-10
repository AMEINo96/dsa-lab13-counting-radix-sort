// CS-250 Lab 13, Task 1. Roll number: 555912.
// OpenAI Codex assisted with implementation and testing.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace std;

struct Student { int id; int marks; };

bool isSorted(const vector<Student>& a) {
    for (size_t i = 1; i < a.size(); ++i)
        if (a[i - 1].marks > a[i].marks) return false;
    return true;
}

void printRecords(const vector<Student>& a) {
    for (const auto& s : a)
        cout << "(" << s.id << ", " << s.marks << ") ";
    cout << '\n';
}

void printCounts(const int count[], size_t k, int minimum) {
    // Include every key, including zero frequencies; wrap for readability.
    for (size_t i = 0; i < k; ++i) {
        cout << minimum + static_cast<int>(i) << ':' << count[i] << ' ';
        if ((i + 1) % 12 == 0) cout << '\n';
    }
    cout << '\n';
}

void countingSort(Student a[], int n, bool trace = false,
                  bool warn = true) {
    if (n <= 0) return; // Do not read a[0] for an empty input.
    int minVal = a[0].marks, maxVal = a[0].marks;
    for (int i = 1; i < n; ++i) {
        minVal = min(minVal, a[i].marks);
        maxVal = max(maxVal, a[i].marks);
    }
    // Widen before subtraction to avoid signed integer overflow.
    const int64_t range = int64_t(maxVal) - minVal + 1;
    if (warn && range > 10LL * n)
        cout << "WARNING: k=" << range << " is much larger than n="
             << n << "; counting sort wastes memory.\n";
    if (range > 100000000)
        throw length_error("Key range too large for counting sort");
    const size_t k = static_cast<size_t>(range);
    int* count = new int[k]();
    Student* output = nullptr;
    try { output = new Student[n]; }
    catch (...) { delete[] count; throw; }
    for (int i = 0; i < n; ++i)
        ++count[static_cast<size_t>(int64_t(a[i].marks) - minVal)];
    if (trace) {
        cout << "count[] BEFORE prefix sums (key:frequency):\n";
        printCounts(count, k, minVal);
    }
    for (size_t i = 1; i < k; ++i) count[i] += count[i - 1];
    if (trace) {
        cout << "count[] AFTER prefix sums (key:cumulative count):\n";
        printCounts(count, k, minVal);
    }
    // Rightmost equal key receives the rightmost free position.
    for (int i = n - 1; i >= 0; --i) {
        size_t key = static_cast<size_t>(int64_t(a[i].marks) - minVal);
        output[--count[key]] = a[i];
    }
    for (int i = 0; i < n; ++i) a[i] = output[i];
    delete[] output;
    delete[] count;
}

void insertionSort(Student a[], int n) {
    for (int i = 1; i < n; ++i) {
        Student key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].marks > key.marks) {
            a[j + 1] = a[j];
            --j;
        }
        a[j + 1] = key;
    }
}

bool equalRecords(const vector<Student>& a, const vector<Student>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].id != b[i].id || a[i].marks != b[i].marks) return false;
    return true;
}

bool testCase(const char* label, vector<Student> a) {
    auto expected = a;
    // Library sort is only a test oracle, never the implementation.
    stable_sort(expected.begin(), expected.end(),
        [](Student x, Student y) { return x.marks < y.marks; });
    countingSort(a.data(), static_cast<int>(a.size()));
    bool ok = isSorted(a) && equalRecords(a, expected);
    cout << label << ": " << (ok ? "PASS" : "FAIL") << '\n';
    return ok;
}

int main() {
    vector<Student> input = {
        {101,42},{102,-50},{103,75},{104,42},{105,0},
        {106,150},{107,-12},{108,42},{109,90},{110,20},
        {111,42},{112,75},{113,-50},{114,10},{115,42},
        {116,100},{117,0},{118,-3},{119,60},{120,42}
    };
    cout << "TASK 1: STABLE COUNTING SORT\nInput (id, marks):\n";
    printRecords(input);
    auto sorted = input;
    countingSort(sorted.data(), static_cast<int>(sorted.size()), true);
    cout << "Sorted records:\n";
    printRecords(sorted);
    vector<int> before, after;
    for (auto s : input) if (s.marks == 42) before.push_back(s.id);
    for (auto s : sorted) if (s.marks == 42) after.push_back(s.id);
    cout << "IDs at marks=42 before: ";
    for (int id : before) cout << id << ' ';
    cout << "\nIDs at marks=42 after:  ";
    for (int id : after) cout << id << ' ';
    bool ok = isSorted(sorted) && before == after;
    cout << "\nSorted + stability: " << (ok ? "PASS" : "FAIL") << '\n';
    ok = testCase("Empty", {}) && ok;
    ok = testCase("Single", {{1,-5}}) && ok;
    ok = testCase("All equal", {{7,5},{3,5},{9,5},{1,5},{4,5}}) && ok;
    ok = testCase("Very large range", {{1,1000000},{2,-1000000},
                                      {3,0},{4,-1000000}}) && ok;
    cout << "BENCHMARK: same random input, seed=555912, clock() CPU ms\n";
    cout << "n,counting_ms,insertion_ms,check\n" << fixed << setprecision(3);
    srand(555912);
    for (int n : {1000,10000,100000}) {
        vector<Student> data(n);
        for (int i = 0; i < n; ++i) data[i] = {i, rand() % 201 - 50};
        // Time batches, so short sorts exceed clock()'s tick resolution.
        int repeats = n == 1000 ? 2000 : (n == 10000 ? 200 : 20);
        vector<vector<Student>> copies(repeats, data);
        clock_t start = clock();
        for (auto& a : copies) countingSort(a.data(), n, false, false);
        double countingMs = 1000.0 * (clock()-start) / CLOCKS_PER_SEC / repeats;
        auto a = copies.back();
        repeats = n == 1000 ? 100 : (n == 10000 ? 3 : 1);
        copies.assign(repeats,data); // Preparation is outside timing.
        start = clock();
        for (auto& b : copies) insertionSort(b.data(), n);
        double insertionMs = 1000.0 * (clock()-start) / CLOCKS_PER_SEC / repeats;
        const auto& b = copies.back();
        bool pass = isSorted(a) && isSorted(b) && equalRecords(a,b);
        ok = pass && ok;
        cout << n << ',' << countingMs << ',' << insertionMs << ','
             << (pass ? "PASS" : "FAIL") << '\n';
    }
    cout << "ALL TASK 1 CHECKS: " << (ok ? "PASS" : "FAIL") << '\n';
    return ok ? 0 : 1;
}
