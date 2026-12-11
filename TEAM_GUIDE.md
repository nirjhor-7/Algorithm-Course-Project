# PULSE — Team Guide & Viva Breakdown (5 Members)

**Project:** Hospital Emergency Queue Manager (`PULSE`)  
**Main Algorithm:** Greedy Priority Triage using a Binary Min-Heap (benchmarked against Insertion Sort)  
**How to compile & run:**
```bash
make                # build ./emergency_queue
make test           # run all 5 module tests
make bench          # run Min-Heap vs Insertion Sort benchmark
./emergency_queue   # launch the terminal app
```
*(Always compile via `make` or `main.cpp` — never try to run `.hpp` files directly.)*

---

## Member 1 (Project Lead): Core Greedy Engine & Min-Heap
- **Files:** `patient.hpp`, `heap.hpp`, `main.cpp`
- **Demo in app:** `[1]` Register patient, `[2]` Treat next patient, `[3]` Treatment order, `[4]` Waiting list, `[6]` Load demo patients.
- **What to say in Viva:**
  1. **Greedy Rule (`goes_first`):** Always pick the lowest emergency level (`1` = Critical to `5` = Minor). Ties break by earliest arrival time, then smaller ID.
  2. **Why Binary Min-Heap:** `push` and `pop` take **$O(\log n)$** via `sift_up` / `sift_down`, `peek` is **$O(1)$**, and `in_treatment_order()` copies the heap and pops all items in **$O(n \log n)$** without changing the live queue.
  3. **Exchange Argument (Proof):** Swapping any two out-of-order patients improves or preserves priority without breaking the rule, so the greedy order is optimal.

---

## Member 2: Escalate / Cancel Patient
- **File:** `escalate.hpp`
- **Demo in app:** Press `6` (demo data), then **`7`** -> enter a Patient ID -> enter a new level (`1`–`5`) or `c` to cancel.
- **What to say in Viva:**
  1. **Why needed:** A waiting patient's condition can worsen (e.g., L4 -> L1), or they may leave without being seen.
  2. **How it works:** `find_index_by_id` locates the patient in **$O(n)$**. After changing their level, `restore_at()` runs `sift_up` and `sift_down` in **$O(\log n)$** to restore the heap property.
  3. **Cancel:** `erase_at()` swaps the target with the last element, pops the back, and restores heap order in **$O(\log n)$**.

---

## Member 3: Anti-Starvation (Aging)
- **File:** `aging.hpp`
- **Demo in app:** Press `6` (demo data), check **`3`** (Treatment order), then press **`8`** to toggle Aging ON and check **`3`** again—older waiting patients move up.
- **What to say in Viva:**
  1. **The Problem (Starvation):** In strict priority, an L5 patient could wait forever if L1/L2 patients keep arriving.
  2. **How Aging fixes it:** Every 10 minutes (`600s`) of waiting improves the patient's effective level by 1 (capped at L1).
  3. **Heap safety:** Because effective levels change over time, `sync_aging_policy()` runs Floyd's **$O(n)$ `reheapify()`** (bottom-up `sift_down`) so the heap invariant stays valid.

---

## Member 4: Multi-Doctor Scheduler & Benchmark
- **File:** `sim_bench.hpp`
- **Demo in app:** Press `6` (demo data), then **`9`** -> enter number of doctors (e.g. `3`). Also run `./emergency_queue --bench` in terminal.
- **What to say in Viva:**
  1. **Multi-Doctor Greedy Scheduling:** Uses a second min-heap of doctor free times (`DoctorSlot`). Each patient from the greedy order is assigned to whichever doctor becomes free earliest.
  2. **Insertion Sort vs. Min-Heap (`--bench`):** `SortedArrayQueue` implements online Insertion Sort ($O(n)$ per insert = **$O(n^2)$** total).
  3. **Benchmark Result:** At 15,000 patients, Min-Heap takes **~5.1 ms** vs. Insertion Sort's **~790 ms** (**~155x faster**), proving why we upgraded from Insertion Sort to a Min-Heap.

---

## Member 5: File Persistence & Queue Statistics
- **File:** `storage_stats.hpp`
- **Demo in app:** Press **`w`** (save to `patients_data.txt`), **`l`** (load from file), and **`s`** (view Stats screen).
- **What to say in Viva:**
  1. **Persistence:** `save_state()` and `load_state()` serialize waiting patients (`W|...`) and treated patients (`T|...`) to `patients_data.txt` so data survives restarts.
  2. **Statistics (`compute_stats`):** Computes waiting/treated counts, longest wait, and average treated wait time per emergency level (L1–L5) in **$O(n)$** time.
  3. **Space Complexity:** Overall memory usage is **$O(n)$** for $n$ patients.
