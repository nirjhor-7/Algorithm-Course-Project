#ifndef PATIENT_HPP
#define PATIENT_HPP

#include <ctime>
#include <string>

/* 5-level emergency triage scale */
static const char *const LEVEL_NAME[6] = {
    "", "L1 CRITICAL", "L2 EMERGENT", "L3 URGENT", "L4 STANDARD", "L5 MINOR"
};

static const char *const LEVEL_HELP[6] = {
    "",
    "life-threatening, treat at once",
    "high risk or severe pain",
    "needs several tests or treatments",
    "one simple procedure needed",
    "check-up, can safely wait"
};

static const int LEVEL_COLOUR[6] = { 255, 196, 208, 226, 46, 39 };

struct Patient {
    int         id;
    std::string name;
    std::string condition;
    int         level;       /* 1 = most urgent ... 5 = least urgent */
    time_t      arrival;
};

struct Treated {
    Patient p;
    time_t  treated_at;
};

/* Greedy comparator without aging:
   1) lower emergency level first (1 before 2 ... before 5)
   2) same level: earlier arrival first
   3) same second: smaller id first (deterministic tie-breaker) */
inline bool goes_first(const Patient &a, const Patient &b)
{
    if (a.level   != b.level)   return a.level   < b.level;
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.id < b.id;
}

inline bool arrived_earlier(const Patient &a, const Patient &b)
{
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.id < b.id;
}

#endif
