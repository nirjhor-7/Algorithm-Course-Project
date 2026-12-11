#ifndef ESCALATE_HPP
#define ESCALATE_HPP

#include "heap.hpp"

/* =====================================================================
   MEMBER 2: ESCALATE / UPDATE LEVEL & CANCEL PATIENT
   Allows changing a waiting patient's emergency level (e.g., condition
   worsens) or removing a patient who leaves, then restoring the heap.
   Time complexity: O(n) lookup by ID + O(log n) sift_up / sift_down.
   ===================================================================== */

struct UpdateResult {
    bool        ok;
    int         old_level;
    int         new_level;
    std::string patient_name;
};

/* Change the emergency level of patient `id` to `new_level` (1..5). */
inline UpdateResult update_patient_level(EmergencyQueue &q, int id, int new_level)
{
    UpdateResult res = { false, 0, new_level, "" };
    if (new_level < 1 || new_level > 5) return res;

    int idx = q.find_index_by_id(id);
    if (idx < 0) return res;

    Patient &p = q.at(static_cast<size_t>(idx));
    res.ok = true;
    res.old_level = p.level;
    res.patient_name = p.name;

    p.level = new_level;
    q.restore_at(static_cast<size_t>(idx));   /* sift_up or sift_down in O(log n) */
    return res;
}

/* Remove a waiting patient by ID (e.g., left without being seen). */
inline bool cancel_patient(EmergencyQueue &q, int id, Patient &removed_out)
{
    int idx = q.find_index_by_id(id);
    if (idx < 0) return false;
    return q.erase_at(static_cast<size_t>(idx), removed_out);
}

#endif
