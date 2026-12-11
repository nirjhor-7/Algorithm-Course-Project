#ifndef SIM_BENCH_HPP
#define SIM_BENCH_HPP

#include "heap.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

/* =====================================================================
   MEMBER 4: MULTI-DOCTOR GREEDY SCHEDULER & BENCHMARKING
   1) Multi-doctor simulation: uses a second min-heap of doctor free
      times to assign waiting patients greedily across `k` doctors.
   2) Benchmark (`--bench`): compares our Binary Min-Heap O(n log n)
      against a Sorted Vector O(n^2) to prove why a heap is needed.
   ===================================================================== */

struct SimAssignment {
    int         doctor_id;
    Patient     patient;
    long        start_offset_min;
    long        duration_min;
    long        wait_min;
};

struct DoctorSlot {
    long free_at_min;
    int  doctor_id;
    bool operator<(const DoctorSlot &o) const
    {
        if (free_at_min != o.free_at_min) return free_at_min > o.free_at_min;
        return doctor_id > o.doctor_id;   /* std::make_heap is max-heap */
    }
};

/* Estimated treatment time (minutes) by emergency level */
inline long treatment_minutes(int level)
{
    static const long mins[6] = { 0, 25, 18, 12, 8, 5 };
    if (level < 1 || level > 5) return 10;
    return mins[level];
}

/* Greedy simulation across `num_doctors` (1..10) on a snapshot of `q`. */
inline std::vector<SimAssignment> simulate_multi_doctor(const EmergencyQueue &q,
                                                        int num_doctors,
                                                        time_t now)
{
    std::vector<SimAssignment> plan;
    if (num_doctors < 1) num_doctors = 1;

    std::vector<Patient> order = q.in_treatment_order();
    std::vector<DoctorSlot> doctors;
    for (int d = 1; d <= num_doctors; d++) {
        DoctorSlot s = { 0, d };
        doctors.push_back(s);
    }
    std::make_heap(doctors.begin(), doctors.end());

    for (size_t i = 0; i < order.size(); i++) {
        std::pop_heap(doctors.begin(), doctors.end());
        DoctorSlot doc = doctors.back();
        doctors.pop_back();

        long dur = treatment_minutes(order[i].level);
        long already_waited = std::max(0L, static_cast<long>(difftime(now, order[i].arrival)) / 60);

        SimAssignment a;
        a.doctor_id = doc.doctor_id;
        a.patient = order[i];
        a.start_offset_min = doc.free_at_min;
        a.duration_min = dur;
        a.wait_min = already_waited + doc.free_at_min;
        plan.push_back(a);

        doc.free_at_min += dur;
        doctors.push_back(doc);
        std::push_heap(doctors.begin(), doctors.end());
    }
    return plan;
}

/* Naive sorted-array priority queue for empirical comparison in --bench.
   push: O(n) shift, pop: O(1) from back. Total for n items: O(n^2). */
class SortedArrayQueue {
public:
    void push(const Patient &p)
    {
        /* Keep highest priority at the back so pop() is O(1) */
        size_t pos = arr.size();
        arr.push_back(p);
        while (pos > 0 && goes_first(arr[pos - 1], arr[pos])) {
            std::swap(arr[pos - 1], arr[pos]);
            pos--;
        }
    }

    bool pop(Patient &out)
    {
        if (arr.empty()) return false;
        out = arr.back();
        arr.pop_back();
        return true;
    }

private:
    std::vector<Patient> arr;
};

inline double clock_ms()
{
    return 1000.0 * static_cast<double>(std::clock()) / CLOCKS_PER_SEC;
}

inline int run_benchmark(void)
{
    static const int sizes[] = { 1000, 3000, 8000, 15000 };
    std::printf("ISMC Benchmark: Binary Min-Heap O(n log n) vs Sorted Array O(n^2)\n");
    std::printf("------------------------------------------------------------------\n");
    std::printf("%10s | %14s | %14s | %10s\n",
                "Patients", "Min-Heap (ms)", "Sorted Arr (ms)", "Speedup");
    std::printf("------------------------------------------------------------------\n");

    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; s++) {
        int n = sizes[s];
        std::vector<Patient> data((size_t)n);
        std::srand(42);
        for (int i = 0; i < n; i++) {
            data[(size_t)i].id = i + 1;
            data[(size_t)i].level = 1 + std::rand() % 5;
            data[(size_t)i].arrival = (time_t)(1000 + std::rand() % 10000);
        }

        double t0 = clock_ms();
        EmergencyQueue heap;
        for (int i = 0; i < n; i++) heap.push(data[(size_t)i]);
        Patient tmp;
        while (heap.pop(tmp)) {}
        double heap_ms = clock_ms() - t0;

        double t1 = clock_ms();
        SortedArrayQueue sq;
        for (int i = 0; i < n; i++) sq.push(data[(size_t)i]);
        while (sq.pop(tmp)) {}
        double arr_ms = clock_ms() - t1;

        double speedup = heap_ms > 0.001 ? arr_ms / heap_ms : 0.0;
        std::printf("%10d | %14.2f | %14.2f | %9.1fx\n",
                    n, heap_ms, arr_ms, speedup);
    }
    std::printf("------------------------------------------------------------------\n");
    return 0;
}

#endif
