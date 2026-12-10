// CS-250 Lab 13, Task 2. Roll number: 555912.
// OpenAI Codex assisted with implementation and testing.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <tuple>
#include <vector>
using namespace std;
static_assert(sizeof(int) == 4, "This lab requires 32-bit int");

template<class T> void printArray(const vector<T>& a) {
    for (T x : a) cout << x << ' ';
    cout << '\n';
}
bool isSorted(const vector<int>& a) {
    for (size_t i = 1; i < a.size(); ++i)
        if (a[i-1] > a[i]) return false;
    return true;
}

// Stable digit counting sort; uint32_t can store abs(INT_MIN).
void countingByDigit(uint32_t arr[], int n, uint64_t exp, int base) {
    vector<int> count(base, 0);
    vector<uint32_t> output(n);
    for (int i = 0; i < n; ++i) ++count[(arr[i] / exp) % base];
    for (int d = 1; d < base; ++d) count[d] += count[d-1];
    for (int i = n-1; i >= 0; --i)
        output[--count[(arr[i] / exp) % base]] = arr[i];
    for (int i = 0; i < n; ++i) arr[i] = output[i];
}

int radixMagnitudes(vector<uint32_t>& a, bool trace, const char* label) {
    if (a.empty()) return 0;
    uint32_t maximum = *max_element(a.begin(), a.end());
    int passes = 0;
    // 64-bit exponent prevents overflow after the billions digit.
    for (uint64_t exp = 1; maximum / exp > 0; exp *= 10) {
        countingByDigit(a.data(), static_cast<int>(a.size()), exp, 10);
        ++passes;
        if (trace) {
            cout << label << " pass " << passes << " (exp=" << exp << "): ";
            printArray(a);
        }
    }
    return passes;
}

int radixSortBase10(vector<int>& a, bool trace = false) {
    vector<uint32_t> negative, positive;
    for (int x : a) {
        if (x < 0) negative.push_back(static_cast<uint32_t>(-int64_t(x)));
        else positive.push_back(static_cast<uint32_t>(x));
    }
    int passes = radixMagnitudes(negative, trace, "Negative magnitudes");
    passes += radixMagnitudes(positive, trace, "Non-negatives");
    size_t out = 0;
    // Larger negative magnitude means a smaller signed integer.
    for (auto it = negative.rbegin(); it != negative.rend(); ++it)
        a[out++] = static_cast<int>(-int64_t(*it));
    for (uint32_t x : positive) a[out++] = static_cast<int>(x);
    return passes; // Actual digit-sort calls across BOTH partitions.
}

int radixSortBase256(vector<int>& a) {
    if (a.empty()) return 0;
    vector<uint32_t> keys(a.size()), output(a.size());
    for (size_t i = 0; i < a.size(); ++i)
        keys[i] = static_cast<uint32_t>(a[i]) ^ 0x80000000u;
    for (int shift = 0; shift <= 24; shift += 8) {
        vector<size_t> count(256, 0);
        for (uint32_t x : keys) ++count[(x >> shift) & 255u];
        for (int d = 1; d < 256; ++d) count[d] += count[d-1];
        for (size_t i = keys.size(); i > 0; --i) {
            uint32_t x = keys[i-1];
            output[--count[(x >> shift) & 255u]] = x;
        }
        keys.swap(output);
    }
    for (size_t i = 0; i < a.size(); ++i) {
        uint32_t bits = keys[i] ^ 0x80000000u; // Restore sign bit.
        int64_t value = bits;
        if (bits > 0x7fffffffu) value -= (int64_t(1) << 32);
        a[i] = static_cast<int>(value); // Value is now in int's range.
    }
    return 4;
}

// Lab 12's last-element-pivot Lomuto partition and recursive quicksort.
// Tracing is removed; count partitions for the benchmark, not digit passes.
int partition(int arr[], int low, int high) {
    int pivot = arr[high], i = low - 1;
    for (int j = low; j < high; ++j)
        if (arr[j] <= pivot) { ++i; swap(arr[i],arr[j]); }
    swap(arr[i+1],arr[high]);
    return i+1;
}
void quickSort(int arr[], int low, int high, int& partitions) {
    if (low < high) {
        int p = partition(arr, low, high);
        ++partitions;
        quickSort(arr, low, p-1, partitions);
        quickSort(arr, p+1, high, partitions);
    }
}

struct Date { int d, m, y; };
int dateKey(Date a, int field) {
    return field == 0 ? a.d : (field == 1 ? a.m : a.y);
}
void countingDate(vector<Date>& a, int field) {
    if (a.empty()) return;
    int lo = dateKey(a[0],field), hi = lo;
    for (Date x : a) { lo = min(lo,dateKey(x,field));
                      hi = max(hi,dateKey(x,field)); }
    vector<int> count(hi-lo+1,0);
    vector<Date> output(a.size());
    for (Date x : a) ++count[dateKey(x,field)-lo];
    for (size_t i = 1; i < count.size(); ++i) count[i] += count[i-1];
    for (size_t i = a.size(); i > 0; --i) {
        Date x = a[i-1];
        output[--count[dateKey(x,field)-lo]] = x;
    }
    a.swap(output);
}
bool isSorted(const vector<Date>& a) {
    for (size_t i = 1; i < a.size(); ++i)
        if (tie(a[i-1].y,a[i-1].m,a[i-1].d) >
            tie(a[i].y,a[i].m,a[i].d)) return false;
    return true;
}
void printDates(const vector<Date>& dates) {
    for (Date x : dates)
        cout << setfill('0') << setw(2) << x.d << '/'
             << setw(2) << x.m << '/' << setw(4) << x.y << ' ';
    cout << setfill(' ') << '\n';
}
bool checkIntegers(const char* name, const vector<int>& input, bool trace=false) {
    auto a = input, b = input, q = input, expected = input;
    sort(expected.begin(),expected.end()); // Verification oracle only.
    radixSortBase10(a,trace);
    radixSortBase256(b);
    int partitions = 0;
    quickSort(q.data(),0,static_cast<int>(q.size())-1,partitions);
    bool ok = isSorted(a) && isSorted(b) && isSorted(q) &&
              a == expected && b == expected && q == expected;
    cout << name << " (base10, base256, quicksort): "
         << (ok ? "PASS" : "FAIL") << '\n';
    if (trace) {
        cout << "Base-10 signed result: "; printArray(a);
        cout << "Base-256 result: "; printArray(b);
    }
    return ok;
}

int randomInt32() {
    // Use several rand() calls so this also works with RAND_MAX=32767.
    uint32_t bits = (uint32_t(rand() & 32767) << 17) |
                    (uint32_t(rand() & 32767) << 2) | uint32_t(rand() & 3);
    int64_t value = bits;
    if (bits > 0x7fffffffu) value -= (int64_t(1) << 32);
    return static_cast<int>(value);
}

int main() {
    cout << "TASK 2: LSD RADIX SORT\n";
    vector<int> sample = {170,-45,75,-90,802,24,-2,66,0};
    cout << "Input: "; printArray(sample);
    bool ok = checkIntegers("Required negative-number test",sample,true);
    ok = checkIntegers("Empty",{}) && ok;
    ok = checkIntegers("Single",{-1}) && ok;
    ok = checkIntegers("All equal",{-7,-7,-7,-7}) && ok;
    ok = checkIntegers("Zeros",{0,0,0}) && ok;
    ok = checkIntegers("INT_MIN / INT_MAX",{numeric_limits<int>::min(),
         numeric_limits<int>::max(),-1,0,1,numeric_limits<int>::min()}) && ok;
    vector<Date> dates = {
        {9,12,2025},{1,1,2026},{31,12,2024},{29,2,2024},{1,3,2024},
        {15,8,2025},{1,1,2000},{31,12,1999},{10,1,2025},{2,1,2025},
        {25,12,2025},{1,12,2025},{9,11,2025},{15,8,2024},{1,1,2025}
    };
    cout << "Dates input:\n"; printDates(dates);
    auto expectedDates = dates;
    sort(expectedDates.begin(),expectedDates.end(),[](Date a,Date b) {
        return tie(a.y,a.m,a.d) < tie(b.y,b.m,b.d);
    });
    for (int field = 0; field < 3; ++field) {
        countingDate(dates,field);
        cout << "After " << (field == 0 ? "day" : field == 1 ? "month" : "year")
             << " pass:\n"; printDates(dates);
    }
    bool datesOk = isSorted(dates);
    for (size_t i = 0; i < dates.size(); ++i)
        datesOk = datesOk && tie(dates[i].y,dates[i].m,dates[i].d) ==
            tie(expectedDates[i].y,expectedDates[i].m,expectedDates[i].d);
    cout << "Dates chronological + permutation: " << (datesOk ? "PASS" : "FAIL") << '\n';
    ok = datesOk && ok;
    const int n = 100000, repeats = 20;
    srand(555912);
    vector<int> data(n);
    for (int& x : data) x = randomInt32();
    cout << "BENCHMARK: n=100000, seed=555912, clock() CPU ms\n";
    cout << "method,digit_passes,partitions,time_ms,check\n";
    cout << fixed << setprecision(3);
    auto expected = data;
    sort(expected.begin(),expected.end());
    for (int method = 0; method < 3; ++method) {
        double ticks = 0;
        int passes = 0, partitions = 0;
        bool pass = true;
        for (int r = 0; r < repeats; ++r) {
            auto a = data;
            partitions = 0;
            clock_t start = clock();
            if (method == 0) passes = radixSortBase10(a);
            else if (method == 1) passes = radixSortBase256(a);
            else quickSort(a.data(),0,n-1,partitions);
            ticks += static_cast<double>(clock()-start);
            pass = isSorted(a) && a == expected && pass;
        }
        ok = pass && ok;
        cout << (method == 0 ? "Base 10" : method == 1 ? "Base 256" : "Lab12 quicksort") << ',';
        if (method < 2) cout << passes << ",N/A,";
        else cout << "N/A," << partitions << ',';
        cout << 1000.0*ticks/CLOCKS_PER_SEC/repeats << ','
             << (pass ? "PASS" : "FAIL") << '\n';
    }
    cout << "ALL TASK 2 CHECKS: " << (ok ? "PASS" : "FAIL") << '\n';
    return ok ? 0 : 1;
}
