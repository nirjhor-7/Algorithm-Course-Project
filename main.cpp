/* main.cpp - ISMC Hospital Emergency Queue Manager
   Modular 5-member algorithm project:
     Member 1 (Lead): patient.hpp, heap.hpp, main.cpp
     Member 2       : escalate.hpp (update level / cancel patient)
     Member 3       : aging.hpp    (anti-starvation aging)
     Member 4       : sim_bench.hpp (multi-doctor greedy sim + --bench)
     Member 5       : storage_stats.hpp (file persistence + stats)
*/
#ifndef _WIN32
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#endif

#include "ui.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

/* Comprehensive self-test covering all 5 team modules (no UI). */
static int self_test(void)
{
    int ok = 1;

    /* 1. Member 1: Core Greedy Min-Heap */
    {
        static const struct { int id, level; long at; } in[] = {
            { 1, 3, 0 }, { 2, 1, 60 }, { 3, 5, 10 }, { 4, 1, 30 },
            { 5, 2, 5 }, { 6, 3, 0 },  { 7, 4, 20 }, { 8, 1, 30 },
        };
        static const int expect[] = { 4, 8, 2, 5, 1, 6, 7, 3 };
        EmergencyQueue q;
        for (size_t i = 0; i < sizeof in / sizeof in[0]; i++) {
            Patient p = { in[i].id, "t", "t", in[i].level, (time_t)(1000 + in[i].at) };
            q.push(p);
        }
        std::vector<Patient> order = q.in_treatment_order();
        int pass = (q.size() == 8);
        for (size_t i = 0; i < order.size(); i++)
            if (order[i].id != expect[i]) pass = 0;
        std::printf("[M1] hand-made heap case   : %s\n", pass ? "ok" : "WRONG");
        if (!pass) ok = 0;

        /* 2000 random patients vs std::sort */
        EmergencyQueue big;
        std::vector<Patient> all;
        std::srand(12345);
        for (int n = 1; n <= 2000; n++) {
            Patient p = { n, "x", "y", 1 + std::rand() % 5, (time_t)(1000 + std::rand() % 500) };
            all.push_back(p);
            big.push(p);
        }
        std::sort(all.begin(), all.end(), goes_first);
        std::vector<Patient> got = big.in_treatment_order();
        int rand_ok = 1;
        for (size_t i = 0; i < all.size(); i++)
            if (got[i].id != all[i].id) rand_ok = 0;
        std::printf("[M1] 2000 random vs sort   : %s\n", rand_ok ? "ok" : "WRONG");
        if (!rand_ok) ok = 0;
    }

    /* 2. Member 2: Escalate & Cancel */
    {
        EmergencyQueue q;
        q.push({ 1, "A", "c", 4, 100 });
        q.push({ 2, "B", "c", 2, 100 });
        q.push({ 3, "C", "c", 3, 100 });

        UpdateResult r = update_patient_level(q, 1, 1); /* A becomes L1 */
        Patient next;
        q.pop(next);
        Patient removed;
        bool canc = cancel_patient(q, 3, removed);
        int pass = r.ok && next.id == 1 && canc && removed.id == 3 && q.size() == 1;
        std::printf("[M2] escalate & cancel     : %s\n", pass ? "ok" : "WRONG");
        if (!pass) ok = 0;
    }

    /* 3. Member 3: Anti-Starvation Aging */
    {
        EmergencyQueue q;
        time_t now = 5000;
        /* Patient 1: L5 who waited 3000s (5 boosts -> effective L1) */
        /* Patient 2: L2 who just arrived at 5000 (effective L2) */
        q.push({ 1, "OldL5", "c", 5, 2000 });
        q.push({ 2, "NewL2", "c", 2, 5000 });
        sync_aging_policy(q, true, now, 600);
        Patient first;
        q.pop(first);
        int pass = (first.id == 1);
        std::printf("[M3] anti-starvation aging : %s\n", pass ? "ok" : "WRONG");
        if (!pass) ok = 0;
    }

    /* 4. Member 4: Multi-Doctor Greedy Simulation */
    {
        EmergencyQueue q;
        for (int i = 1; i <= 4; i++)
            q.push({ i, "P", "c", 1, 1000 });
        std::vector<SimAssignment> plan = simulate_multi_doctor(q, 2, 1000);
        /* With 2 doctors and 4 L1 patients (25m each), offsets should be 0, 0, 25, 25 */
        int pass = plan.size() == 4
                && plan[0].start_offset_min == 0 && plan[1].start_offset_min == 0
                && plan[2].start_offset_min == 25 && plan[3].start_offset_min == 25;
        std::printf("[M4] multi-doctor schedule : %s\n", pass ? "ok" : "WRONG");
        if (!pass) ok = 0;
    }

    /* 5. Member 5: Save/Load & Stats */
    {
        EmergencyQueue q1, q2;
        std::vector<Treated> log1, log2;
        q1.push({ 1, "Alice", "Fever", 3, 1000 });
        Treated tr = { { 2, "Bob", "Cut", 5, 900 }, 1020 };
        log1.push_back(tr);

        int next_id = 3, loaded_next = 0;
        const std::string tmp = "/tmp/ismc_test_state.txt";
        bool saved = save_state(tmp, q1, log1, next_id);
        bool loaded = load_state(tmp, q2, log2, loaded_next);
        QueueStats st = compute_stats(q2, log2, 1100);
        std::remove(tmp.c_str());

        int pass = saved && loaded && loaded_next == 3
                && q2.size() == 1 && log2.size() == 1
                && st.total_waiting == 1 && st.total_treated == 1
                && st.longest_wait_sec == 120;
        std::printf("[M5] save/load & stats     : %s\n", pass ? "ok" : "WRONG");
        if (!pass) ok = 0;
    }

    std::printf(ok ? "ALL 5 MODULE TESTS PASSED\n" : "TESTS FAILED\n");
    return ok ? 0 : 1;
}

int main(int argc, char *argv[])
{
    static char buffer[1 << 20];
    App app;
    double start, elapsed = 0;
    int old_w = 0, old_h = 0;

    if (argc > 1 && std::strcmp(argv[1], "--test") == 0)  return self_test();
    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) return run_benchmark();

    setvbuf(stdout, buffer, _IOFBF, sizeof buffer);
    std::signal(SIGINT, on_ctrl_c);
    console_open();

    start = now_sec();
    while (running) {
        int w, h, resized, k;
        time_t now = std::time(nullptr);

        while ((k = read_key()) != -1) handle_key(app, k);
        if (!running) break;

        window_size(&w, &h);
        w -= 1;
        resized = w != old_w || h != old_h;
        old_w = w;
        old_h = h;

        if (w < MIN_W || h < MIN_H) {
            if (resized)
                printf("\033[2J\033[HPlease enlarge the window (at least %d x %d).",
                       MIN_W + 1, MIN_H);
        } else {
            Layout L = make_layout(w, h);
            if (resized) {
                draw_layout(&L);
                app.dirty_content = app.dirty_prompt = true;
            }
            if (now != app.last_tick) {
                app.last_tick = now;
                if (app.aging_on) sync_aging_policy(app.queue, true, now, app.aging_secs);
                app.dirty_content = true;
            }
            if (app.dirty_content) { draw_content(app, L); app.dirty_content = false; }
            if (app.dirty_prompt)  { draw_prompt(app, L);  app.dirty_prompt = false; }
            draw_pulse_monitor(elapsed,
                               L.divider + 2, 2,
                               L.w - L.divider - 4, L.split - 3,
                               (int)app.queue.size(), app.aging_on);
        }
        move_to(0, 0);
        fflush(stdout);
        sleep_ms(FRAME_MS);
        elapsed = now_sec() - start;
    }

    console_close();
    return 0;
}
