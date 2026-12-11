# PULSE: Hospital Emergency Queue Manager
**Lab Project Report Draft (Mapped 1-to-1 to your DIU Report Template)**

> **Note before pasting into Word:** Your template file had leftover Computer Graphics text (`CSE412/422`, `OpenGL`, `DDA/Bresenham`, `Tapasy Rabeya`, `Shahadat Hossain`). Make sure to update the **Course Code/Title**, **Supervisor/Instructor Name**, **Student Names & IDs**, and **Date** on Pages 1–2.

---

## Cover Page
- **Title:** PULSE: Hospital Emergency Queue Manager Using Greedy Algorithm and Binary Min-Heap
- **Submitted By:** *(Fill in 5 Student Names & Student IDs)*
- **Course:** Algorithms Lab *(update with your exact course code, e.g., CSE222)*
- **Institution:** Daffodil International University, Dhaka, Bangladesh

---

## Declaration
We hereby declare that this lab project has been done by us under the supervision of **[Instructor Name, Designation]**, Department of Computer Science and Engineering, Daffodil International University. We also declare that neither this project nor any part of it has been submitted elsewhere as lab projects.

---

## Course & Program Outcome (Adapted for Algorithms Lab)

| CO | Course Outcome Statement |
| :--- | :--- |
| **CO1** | Design and implement fundamental algorithmic techniques (Greedy Algorithms, Priority Queues, Sorting) to solve real-world scheduling problems. |
| **CO2** | Analyze time and space complexity ($O(\log n)$, $O(n \log n)$, $O(n^2)$) and empirically benchmark data structures using C++. |
| **CO3** | Perform effectively as an individual and as a member of a 5-person team to design, modularize, and document a software project. |
| **CO4** | Present a complete algorithmic project through technical documentation, automated testing, and live demonstration. |

---

# Chapter 1: Introduction

### 1.1 Introduction
Hospital emergency departments receive patients continuously with varying levels of medical urgency. Treating patients strictly in First-Come-First-Served (FCFS) order can endanger critical patients, while manually re-sorting the waiting list on every arrival becomes slow as queues grow. **PULSE** is a terminal-based Hospital Emergency Queue Manager written in C++11 that automates patient triage using a **Greedy Algorithm** backed by a **Binary Min-Heap**, while also benchmarking against an **Insertion Sort** baseline.

### 1.2 Motivation
In real-world emergency rooms, delays of even a few minutes for critical cases (such as cardiac arrest or severe bleeding) can be fatal. Our team was motivated to build a fast, deterministic, and transparent triage system that prioritizes urgency first, handles ties fairly by arrival time, prevents starvation of minor cases, and demonstrates why choosing the right data structure ($O(\log n)$ Min-Heap vs. $O(n^2)$ Insertion Sort) matters in practice.

### 1.3 Objectives
- To implement a **Greedy Triage Algorithm** based on a 5-level emergency scale (`L1 CRITICAL` to `L5 MINOR`) and arrival time.
- To implement **Insertion Sort** (`SortedArrayQueue`) as a baseline and upgrade the live engine to a **Binary Min-Heap** (`EmergencyQueue`) for $O(\log n)$ insertions and removals.
- To prevent starvation of low-priority patients using **Anti-Starvation Aging** and Floyd's $O(n)$ `reheapify()`.
- To support real-world hospital workflows: priority escalation/cancellation, multi-doctor greedy scheduling, file persistence, and wait-time statistics.
- To build a clean, non-blocking terminal interface with automated unit tests (`--test`) and empirical benchmarks (`--bench`).

### 1.4 Feasibility Study
Existing hospital management suites are often heavy web or desktop applications requiring databases and external frameworks. Similarly, naive priority queues implemented with sorted arrays (Insertion Sort) degrade quadratically ($O(n^2)$) under high patient volume [1]. A lightweight, zero-dependency C++11 terminal application using an in-memory binary min-heap and plain-text file persistence is technically feasible, portable across Linux/Windows/macOS, and executes in milliseconds.

### 1.5 Gap Analysis
1. **Performance Gap:** Simple Insertion Sort requires $O(n)$ shifts per arrival ($O(n^2)$ total). Replacing it with a Binary Min-Heap reduces operations to $O(\log n)$.
2. **Starvation Gap:** Pure greedy triage can starve L4/L5 patients indefinitely when L1–L3 patients keep arriving; our **Aging** module resolves this.
3. **Operational Gap:** Basic textbook heaps do not support mid-queue updates, multi-doctor scheduling, or persistent storage—all of which we integrated cleanly.

### 1.6 Project Outcome
A modular, 5-member C++11 terminal application (**PULSE**) featuring:
- A verified Greedy Min-Heap triage engine passing 5 automated module tests (`--test`).
- A **155.0× speedup** at 15,000 patients compared to the Insertion Sort baseline (`--bench`).
- Live interactive screens for Registration, Treatment Order, Waiting List, Escalation/Cancellation, Aging toggle, Multi-Doctor Scheduling, Statistics, and Save/Load.

---

# Chapter 2: System Architecture & Design

### 2.1 Requirement Analysis & Design Specification

#### 2.1.1 System Overview
The system is organized into modular C++11 headers orchestrated by `main.cpp`. Incoming patients are stored in `EmergencyQueue` (a vector-backed binary min-heap) and displayed through a non-blocking ANSI/UTF-8 terminal UI (`ui.hpp`) featuring a live ECG telemetry sidebar.

#### 2.1.2 Module Components (5-Member Architecture)
1. **Core Heap & Greedy Engine (`patient.hpp`, `heap.hpp`, `main.cpp`):** Defines `Patient`, `goes_first`, `EmergencyQueue`, and the `--test` harness.
2. **Escalate & Cancel (`escalate.hpp`):** Updates a waiting patient's emergency level or removes them, restoring heap order via `sift_up` / `sift_down`.
3. **Anti-Starvation Aging (`aging.hpp`):** Computes `effective_level` (+1 priority per 10 minutes waiting) and restores heap validity via Floyd's `reheapify()`.
4. **Multi-Doctor Scheduler & Benchmark (`sim_bench.hpp`):** Schedules patients across $k$ doctors using a doctor-availability min-heap, and benchmarks Min-Heap vs. Insertion Sort (`--bench`).
5. **Persistence & Statistics (`storage_stats.hpp`):** Saves/loads queue state to `patients_data.txt` and calculates per-level average and longest wait times.

### 2.2 Use of Modern Tools
- **C++11 (`g++ -std=c++11 -O2 -Wall -Wextra`):** Core language for high-performance, zero-dependency implementation.
- **GNU Make (`Makefile`):** Automates compilation, unit testing (`make test`), benchmarking (`make bench`), and sanitizer checks (`make debug`).
- **AddressSanitizer & UBSan (`-fsanitize=address,undefined`):** Verifies zero memory leaks or out-of-bounds accesses.
- **VS Code & Git/GitHub:** Modular development, version control, and team collaboration.

### 2.3 Algorithm Used

1. **Greedy Choice Rule (`goes_first`):**
   Given two patients $A$ and $B$, $A$ is treated before $B$ if:
   - $A.\text{level} < B.\text{level}$ (lower level number = higher urgency), OR
   - $A.\text{level} == B.\text{level}$ and $A.\text{arrival} < B.\text{arrival}$ (FCFS tie-breaker), OR
   - $A.\text{arrival} == B.\text{arrival}$ and $A.\text{id} < B.\text{id}$ (deterministic tie-breaker).

   **Correctness (Exchange Argument):** Suppose an optimal schedule treats $B$ before $A$ even though `goes_first(A, B)` is true. Swapping $A$ and $B$ leaves all other positions unchanged, moves $A$ earlier, and fixes an out-of-order pair without violating the triage rule. Repeating this eliminates all inversions, proving the greedy order is optimal.

2. **Binary Min-Heap (`EmergencyQueue`):**
   - `push(p)`: Append to vector and `sift_up` in $O(\log n)$.
   - `pop(out)`: Replace root with last element and `sift_down` in $O(\log n)$.
   - `peek()`: Read `heap[0]` in $O(1)$.
   - `in_treatment_order()`: Copy heap and pop $n$ times in $O(n \log n)$ without mutating the live queue.
   - `reheapify()`: Floyd's bottom-up heapify in $O(n)$ when aging changes effective levels.

3. **Insertion Sort Baseline (`SortedArrayQueue`):**
   Maintains a sorted `std::vector` by shifting elements on every `push()` in $O(n)$ time, resulting in $O(n^2)$ total time for $n$ patients.

4. **Multi-Doctor Greedy Scheduling (`simulate_multi_doctor`):**
   Uses a second min-heap of doctor free times `(free_at_min, doctor_id)` to assign each patient in the greedy treatment order to the earliest available doctor in $O(n \log k)$.

### 2.4 Complexity Summary
| Operation | Binary Min-Heap | Insertion Sort (`SortedArrayQueue`) |
| :--- | :--- | :--- |
| Register (`push`) | $O(\log n)$ | $O(n)$ |
| Treat Next (`pop`) | $O(\log n)$ | $O(1)$ |
| Peek Next | $O(1)$ | $O(1)$ |
| Process $n$ Patients | **$O(n \log n)$** | **$O(n^2)$** |
| Space Complexity | $O(n)$ | $O(n)$ |

### 2.5 Terminal Rendering & Live Telemetry Logic
Instead of blocking `std::cin`, `ui.hpp` configures non-blocking raw terminal input (`termios` on Linux/macOS, `_kbhit`/`_getch` on Windows) and updates a `FRAME_MS = 40` ms loop. Content redraws only on user input or 1-second wait-time ticks, while `draw_pulse_monitor()` animates a sweeping ECG waveform (`ecg_height`) across the right sidebar.

---

# Chapter 3: Implementation and Results

### 3.1 Implementation
Each module was implemented as a self-contained header included by `main.cpp`:
- **Registration & Triage (`1`, `2`, `3`, `4`, `5`, `6`):** Records patient name, condition, level (1–5), and system timestamp; displays both the greedy treatment order (`[3]`) and arrival-ordered waiting list (`[4]` with `Nxt` rank).
- **Escalate/Cancel (`7`):** Searches by ID (`O(n)`), updates level or erases entry, and calls `restore_at()` (`O(\log n)`).
- **Aging (`8`):** Toggles anti-starvation (+1 level every 600s waiting) and re-heapifies in $O(n)$.
- **Multi-Doctor Simulation (`9`):** Simulates 1–10 doctors and displays start offset and duration per patient.
- **Stats & Persistence (`s`, `w`, `l`):** Computes per-level counts/averages and saves/loads `patients_data.txt`.

### 3.2 Output

#### 3.2.1 Automated Module Tests (`./emergency_queue --test`)
All 5 module tests passed under both `-O2` and `-fsanitize=address,undefined`:
```text
[M1] hand-made heap case   : ok
[M1] 2000 random vs sort   : ok
[M2] escalate & cancel     : ok
[M3] anti-starvation aging : ok
[M4] multi-doctor schedule : ok
[M5] save/load & stats     : ok
ALL 5 MODULE TESTS PASSED
```

#### 3.2.2 Empirical Benchmark (`./emergency_queue --bench`)
| Patients ($n$) | Min-Heap $O(n \log n)$ (ms) | Insertion Sort $O(n^2)$ (ms) | Speedup |
| :--- | :--- | :--- | :--- |
| 1,000 | 0.24 | 3.86 | 16.1× |
| 3,000 | 0.80 | 25.67 | 32.1× |
| 8,000 | 2.14 | 201.70 | 94.3× |
| 15,000 | 5.10 | 789.87 | **155.0×** |

*(Tip: Take screenshots of the PULSE terminal UI—Home menu, Treatment Order `[3]`, and Multi-Doctor Sim `[9]`—and paste them here in Section 3.2.)*

### 3.3 Discussion
The benchmark confirms theoretical complexity: as $n$ increases 15× (from 1,000 to 15,000), Insertion Sort slows down by ~204× ($O(n^2)$), whereas the Binary Min-Heap scales smoothly at ~21× ($O(n \log n)$), achieving a **155.0× speedup** at 15,000 patients.

---

# Chapter 4: Engineering Standards and Mapping

### 4.1 Impact on Society, Environment and Sustainability
- **4.1.1 Impact on Life:** Reduces triage decision delays for life-threatening emergencies (L1/L2) while ensuring minor cases (L4/L5) are not forgotten via aging.
- **4.1.2 Impact on Society & Environment:** Lightweight terminal software runs on low-power or legacy clinic hardware without needing cloud servers or heavy graphical stacks.
- **4.1.3 Ethical Aspects:** All code was written transparently by the team, avoids biased prioritization (deterministic ID/arrival tie-breaking), and includes anti-starvation safeguards so low-priority patients are treated fairly.
- **4.1.4 Sustainability Plan:** Modular header design (`patient.hpp`, `heap.hpp`, etc.) allows future upgrades (e.g., database storage or networked terminals) without rewriting the core engine.

### 4.2 Complex Engineering Problem

#### 4.2.1 Mapping of Program Outcome
| PO | Justification of Mapping (Project Perspective) |
| :--- | :--- |
| **PO1** | Applied algorithmic theory (Greedy choice, Binary Min-Heap, Exchange Argument, Asymptotic analysis) to solve emergency triage scheduling. |
| **PO5** | Used modern C++11, GNU Make, AddressSanitizer/UBSan, and automated benchmarking (`--bench`) to validate performance. |
| **PO9** | Divided the system into 5 independent modules, each owned, tested, and documented by one team member. |
| **PO10** | Documented architecture, complexity proofs, and benchmark results clearly in this technical report and live viva demonstration. |

#### 4.2.2 Complex Problem Solving (CEP)
- **EP1 (Depth of Knowledge):** Requires understanding heap invariants, strict weak ordering, dynamic priority re-heapification, and $O(n \log n)$ vs. $O(n^2)$ trade-offs.
- **EP3 (Depth of Analysis):** Analyzed starvation edge cases and empirically benchmarked Min-Heap against Insertion Sort across 1,000–15,000 patients.
- **EP4 (Familiarity of Issues):** Addresses standard hospital triage (5-level urgency scale) and classic priority-queue scheduling problems.

#### 4.2.3 Complex Engineering Activities (CEA)
- **EA1 (Range of Resources):** Combined C++11 STL containers, POSIX/Win32 terminal control, file I/O, and automated sanitizer testing.
- **EA3 (Innovation):** Extended a basic Insertion Sort triage brief into a multi-doctor, anti-starvation, real-time terminal monitoring system (**PULSE**).

---

# Chapter 5: Conclusion

### 5.1 Summary
We designed and implemented **PULSE**, a modular C++11 Hospital Emergency Queue Manager. Starting from the Insertion Sort baseline, we upgraded the core engine to a Binary Min-Heap, proved its greedy optimality, added escalation/cancellation, anti-starvation aging, multi-doctor scheduling, and file persistence, and verified a **155.0× speedup** at 15,000 patients.

### 5.2 Limitation
- Patient lookup for escalation/cancellation (`find_index_by_id`) is $O(n)$ in a plain vector heap.
- Single-terminal in-memory storage (`patients_data.txt`) does not support concurrent multi-terminal network sync.

### 5.3 Future Work
- Add an `id -> heap_index` hash map for $O(\log n)$ indexed-heap updates.
- Add a SQLite or networked backend so multiple reception desks can share one live queue.

---

# References
[1] T. H. Cormen, C. E. Leiserson, R. L. Rivest, and C. Stein, *Introduction to Algorithms*, 4th ed. MIT Press, 2022. (Heapsort, Priority Queues, Greedy Algorithms).  
[2] R. Sedgewick and K. Wayne, *Algorithms*, 4th ed. Addison-Wesley, 2011.
