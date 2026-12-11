#ifndef STORAGE_STATS_HPP
#define STORAGE_STATS_HPP

#include "heap.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

/* =====================================================================
   MEMBER 5: FILE PERSISTENCE & QUEUE STATISTICS
   1) Save/load waiting queue and treated log to a plain text file.
   2) Compute per-level statistics (waiting count, treated count,
      average wait, and longest wait).
   ===================================================================== */

struct QueueStats {
    int  waiting_by_level[6];
    int  treated_by_level[6];
    long treated_wait_sum[6];
    long longest_wait_sec;
    long total_treated_wait_sec;
    int  total_waiting;
    int  total_treated;
};

inline QueueStats compute_stats(const EmergencyQueue &q,
                                const std::vector<Treated> &log,
                                time_t now)
{
    QueueStats st;
    std::fill(st.waiting_by_level, st.waiting_by_level + 6, 0);
    std::fill(st.treated_by_level, st.treated_by_level + 6, 0);
    std::fill(st.treated_wait_sum, st.treated_wait_sum + 6, 0);
    st.longest_wait_sec = 0;
    st.total_treated_wait_sec = 0;
    st.total_waiting = static_cast<int>(q.size());
    st.total_treated = static_cast<int>(log.size());

    for (size_t i = 0; i < q.items().size(); i++) {
        const Patient &p = q.items()[i];
        if (p.level >= 1 && p.level <= 5) st.waiting_by_level[p.level]++;
        long w = static_cast<long>(difftime(now, p.arrival));
        if (w > st.longest_wait_sec) st.longest_wait_sec = w;
    }

    for (size_t i = 0; i < log.size(); i++) {
        const Patient &p = log[i].p;
        long w = static_cast<long>(difftime(log[i].treated_at, p.arrival));
        if (w < 0) w = 0;
        if (p.level >= 1 && p.level <= 5) {
            st.treated_by_level[p.level]++;
            st.treated_wait_sum[p.level] += w;
        }
        st.total_treated_wait_sec += w;
        if (w > st.longest_wait_sec) st.longest_wait_sec = w;
    }
    return st;
}

inline std::string sanitize_field(std::string s)
{
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') s[i] = ' ';
    return s;
}

inline bool save_state(const std::string &path,
                       const EmergencyQueue &q,
                       const std::vector<Treated> &log,
                       int next_id)
{
    std::ofstream out(path.c_str());
    if (!out.is_open()) return false;

    out << "NEXT_ID|" << next_id << "\n";
    for (size_t i = 0; i < q.items().size(); i++) {
        const Patient &p = q.items()[i];
        out << "W|" << p.id << "|" << sanitize_field(p.name) << "|"
            << sanitize_field(p.condition) << "|" << p.level << "|"
            << static_cast<long>(p.arrival) << "\n";
    }
    for (size_t i = 0; i < log.size(); i++) {
        const Patient &p = log[i].p;
        out << "T|" << p.id << "|" << sanitize_field(p.name) << "|"
            << sanitize_field(p.condition) << "|" << p.level << "|"
            << static_cast<long>(p.arrival) << "|"
            << static_cast<long>(log[i].treated_at) << "\n";
    }
    return out.good();
}

inline bool load_state(const std::string &path,
                       EmergencyQueue &q,
                       std::vector<Treated> &log,
                       int &next_id)
{
    std::ifstream in(path.c_str());
    if (!in.is_open()) return false;

    q.clear();
    log.clear();
    next_id = 1;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, '|')) parts.push_back(item);

        if (parts[0] == "NEXT_ID" && parts.size() >= 2) {
            next_id = std::atoi(parts[1].c_str());
        } else if (parts[0] == "W" && parts.size() >= 6) {
            Patient p;
            p.id = std::atoi(parts[1].c_str());
            p.name = parts[2];
            p.condition = parts[3];
            p.level = std::atoi(parts[4].c_str());
            p.arrival = static_cast<time_t>(std::atol(parts[5].c_str()));
            if (p.level >= 1 && p.level <= 5) q.push(p);
            if (p.id >= next_id) next_id = p.id + 1;
        } else if (parts[0] == "T" && parts.size() >= 7) {
            Treated t;
            t.p.id = std::atoi(parts[1].c_str());
            t.p.name = parts[2];
            t.p.condition = parts[3];
            t.p.level = std::atoi(parts[4].c_str());
            t.p.arrival = static_cast<time_t>(std::atol(parts[5].c_str()));
            t.treated_at = static_cast<time_t>(std::atol(parts[6].c_str()));
            log.push_back(t);
            if (t.p.id >= next_id) next_id = t.p.id + 1;
        }
    }
    return true;
}

#endif
