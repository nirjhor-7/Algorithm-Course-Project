#ifndef AGING_HPP
#define AGING_HPP

#include "heap.hpp"
#include <algorithm>

/* =====================================================================
   MEMBER 3: ANTI-STARVATION (AGING)
   Prevents low-priority (L4/L5) patients from waiting forever when
   critical patients keep arriving.

   Rule: Every `aging_secs` seconds spent waiting improves the patient's
   effective emergency level by 1, capped at Level 1 (CRITICAL).
   ===================================================================== */

static const int DEFAULT_AGING_SECS = 600;   /* 10 minutes per level-up */

inline int effective_level(const Patient &p, time_t now, int aging_secs)
{
    if (aging_secs <= 0) return p.level;
    long waited = static_cast<long>(difftime(now, p.arrival));
    if (waited <= 0) return p.level;
    int boost = static_cast<int>(waited / aging_secs);
    return std::max(1, p.level - boost);
}

inline bool is_aged(const Patient &p, time_t now, int aging_secs)
{
    return effective_level(p, now, aging_secs) < p.level;
}

/* Aging-aware greedy comparator passed to EmergencyQueue::set_policy. */
inline bool goes_first_aged(const Patient &a, const Patient &b,
                            time_t now, int aging_secs)
{
    int la = effective_level(a, now, aging_secs);
    int lb = effective_level(b, now, aging_secs);
    if (la != lb) return la < lb;
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.id < b.id;
}

/* Updates the queue's policy and runs Floyd's O(n) reheapify so the
   heap invariant remains valid with the current effective levels. */
inline void sync_aging_policy(EmergencyQueue &q, bool enabled,
                              time_t now, int aging_secs)
{
    if (enabled) q.set_policy(goes_first_aged, now, aging_secs);
    else         q.set_policy(nullptr, 0, 0);
    q.reheapify();
}

#endif
