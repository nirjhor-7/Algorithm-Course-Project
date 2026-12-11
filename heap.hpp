#ifndef HEAP_HPP
#define HEAP_HPP

#include "patient.hpp"
#include <algorithm>
#include <vector>

/* =====================================================================
   MEMBER 1 (PROJECT LEAD): CORE BINARY MIN-HEAP
   Maintains the greedy priority order in O(log n) per push/pop.
   The next patient to be treated is always at heap[0].
   ===================================================================== */
class EmergencyQueue {
public:
    /* Custom comparator hook (defaults to standard goes_first;
       Aging module can supply a time-aware comparator). */
    typedef bool (*CmpFn)(const Patient &a, const Patient &b, time_t now, int aging_secs);

    EmergencyQueue() : cmp_fn(nullptr), cmp_now(0), cmp_aging_secs(0) {}

    void set_policy(CmpFn fn, time_t now, int aging_secs)
    {
        cmp_fn = fn;
        cmp_now = now;
        cmp_aging_secs = aging_secs;
    }

    void push(const Patient &p)
    {
        heap.push_back(p);
        sift_up(heap.size() - 1);
    }

    bool pop(Patient &out)
    {
        if (heap.empty()) return false;
        out = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) sift_down(0);
        return true;
    }

    const Patient *peek() const { return heap.empty() ? nullptr : &heap[0]; }
    size_t size() const { return heap.size(); }
    bool empty() const { return heap.empty(); }
    void clear() { heap.clear(); }
    const std::vector<Patient> &items() const { return heap; }

    /* Returns all waiting patients in exact greedy treatment order.
       Works on a copy so the live queue is never modified. O(n log n). */
    std::vector<Patient> in_treatment_order() const
    {
        EmergencyQueue copy = *this;
        std::vector<Patient> out;
        Patient p;
        while (copy.pop(p)) out.push_back(p);
        return out;
    }

    /* Floyd's O(n) bottom-up heapify: restores the heap property
       after priorities change (used by Aging and File Load). */
    void reheapify()
    {
        if (heap.size() < 2) return;
        for (size_t i = heap.size() / 2; i > 0; i--)
            sift_down(i - 1);
    }

    /* Helpers used by Member 2 (Escalate / Cancel) */
    int find_index_by_id(int id) const
    {
        for (size_t i = 0; i < heap.size(); i++)
            if (heap[i].id == id) return static_cast<int>(i);
        return -1;
    }

    Patient &at(size_t idx) { return heap[idx]; }
    const Patient &at(size_t idx) const { return heap[idx]; }

    void restore_at(size_t idx)
    {
        sift_up(idx);
        sift_down(idx);
    }

    bool erase_at(size_t idx, Patient &removed)
    {
        if (idx >= heap.size()) return false;
        removed = heap[idx];
        if (idx == heap.size() - 1) {
            heap.pop_back();
            return true;
        }
        heap[idx] = heap.back();
        heap.pop_back();
        restore_at(idx);
        return true;
    }

private:
    std::vector<Patient> heap;
    CmpFn  cmp_fn;
    time_t cmp_now;
    int    cmp_aging_secs;

    bool before(const Patient &a, const Patient &b) const
    {
        if (cmp_fn) return cmp_fn(a, b, cmp_now, cmp_aging_secs);
        return goes_first(a, b);
    }

    void sift_up(size_t i)
    {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!before(heap[i], heap[parent])) break;
            std::swap(heap[i], heap[parent]);
            i = parent;
        }
    }

    void sift_down(size_t i)
    {
        size_t n = heap.size();
        for (;;) {
            size_t l = 2 * i + 1, r = l + 1, best = i;
            if (l < n && before(heap[l], heap[best])) best = l;
            if (r < n && before(heap[r], heap[best])) best = r;
            if (best == i) break;
            std::swap(heap[i], heap[best]);
            i = best;
        }
    }
};

#endif
