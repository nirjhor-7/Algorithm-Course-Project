#ifndef UI_HPP
#define UI_HPP

#include "aging.hpp"
#include "escalate.hpp"
#include "sim_bench.hpp"
#include "storage_stats.hpp"

#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

/* ---- text you can change ---- */
#define APP_TITLE  "PULSE // TRIAGE ENGINE"
#define NAME_TEXT  "PULSE"
#define SUB_TEXT   "CLINICAL PRIORITY ENGINE"
#define USE_ASCII  0

/* ---- colours (256-colour codes) ---- */
#define BORDER    "\033[0;38;5;45m"
#define TITLE_BAR "\033[0;1;38;5;231;48;5;24m"
#define PLAIN     "\033[0m"
#define CYAN_BOLD "\033[1;38;5;45m"
#define GREY      "\033[0;38;5;245m"
#define LIGHT     "\033[0;38;5;250m"
#define WHITE_B   "\033[0;1;38;5;255m"
#define CHIP      "\033[0;38;5;16;48;5;45m"

#if USE_ASCII
#define H2 "="
#define V2 "|"
#define TL "+"
#define TR "+"
#define BL "+"
#define BR "+"
#define T_DOWN "+"
#define T_UP "+"
#define H1 "-"
#define V1 "|"
#define S_TL "+"
#define S_TR "+"
#define S_BL "+"
#define S_BR "+"
#define J_LEFT "+"
#define J_RIGHT "+"
#define NAME_BLOCK "#"
#else
#define H2 "\xE2\x95\x90"
#define V2 "\xE2\x95\x91"
#define TL "\xE2\x95\x94"
#define TR "\xE2\x95\x97"
#define BL "\xE2\x95\x9A"
#define BR "\xE2\x95\x9D"
#define T_DOWN "\xE2\x95\xA6"
#define T_UP "\xE2\x95\xA9"
#define H1 "\xE2\x94\x80"
#define V1 "\xE2\x94\x82"
#define S_TL "\xE2\x94\x8C"
#define S_TR "\xE2\x94\x90"
#define S_BL "\xE2\x94\x94"
#define S_BR "\xE2\x94\x98"
#define J_LEFT "\xE2\x95\x9F"
#define J_RIGHT "\xE2\x95\xA2"
#define NAME_BLOCK "\xE2\x96\x88"
#endif

#define MAX_W      300
#define MAX_H      120
#define MIN_W      109
#define MIN_H      28
#define FRAME_MS   40
#define PI         3.14159265358979

struct Layout {
    int w, h;
    int divider;
    int split;
    int left_x;
    int left_w;
    int top, bottom;
    int prompt_y;
};

static volatile std::sig_atomic_t running = 1;
static void on_ctrl_c(int sig) { (void)sig; running = 0; }

static void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&t, NULL);
#endif
}

static double now_sec(void)
{
#ifdef _WIN32
    LARGE_INTEGER ticks, per_second;
    QueryPerformanceFrequency(&per_second);
    QueryPerformanceCounter(&ticks);
    return (double)ticks.QuadPart / (double)per_second.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
#endif
}

#ifdef _WIN32
static UINT old_code_page;
#else
static struct termios old_term;
static bool term_saved = false;
#endif

static void console_open(void)
{
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode))
        SetConsoleMode(out, mode | 0x0004);
    old_code_page = GetConsoleOutputCP();
    SetConsoleOutputCP(65001);
#else
    if (tcgetattr(STDIN_FILENO, &old_term) == 0) {
        struct termios raw = old_term;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        term_saved = true;
    }
#endif
    printf("\033[?1049h\033[?25l");
}

static void console_close(void)
{
    printf("\033[0m\033[?25h\033[?1049l");
    fflush(stdout);
#ifdef _WIN32
    SetConsoleOutputCP(old_code_page);
#else
    if (term_saved) tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
#endif
}

static int read_key(void)
{
#ifdef _WIN32
    int c;
    if (!_kbhit()) return -1;
    c = _getch();
    if (c == 0 || c == 0xE0) { _getch(); return -1; }
    return c;
#else
    unsigned char c, junk;
    if (read(STDIN_FILENO, &c, 1) != 1) return -1;
    if (c == 27) {
        int extra = 0;
        while (read(STDIN_FILENO, &junk, 1) == 1) extra++;
        return extra ? -1 : 27;
    }
    return c;
#endif
}

static void window_size(int *w, int *h)
{
    *w = 120;
    *h = 40;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        *w = info.srWindow.Right - info.srWindow.Left + 1;
        *h = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row) {
        *w = ws.ws_col;
        *h = ws.ws_row;
    }
#endif
    if (*w > MAX_W) *w = MAX_W;
    if (*h > MAX_H) *h = MAX_H;
}

static void move_to(int x, int y) { printf("\033[%d;%dH", y + 1, x + 1); }

static void repeat(const std::string &s, int times)
{
    while (times-- > 0) std::fputs(s.c_str(), stdout);
}

static void rule(int x, int y, int len, const char *left,
                 const char *line, const char *right)
{
    move_to(x, y);
    fputs(left, stdout);
    repeat(line, len - 2);
    fputs(right, stdout);
}

static void centred(int x, int y, int width, const std::string &text)
{
    move_to(x + (width - static_cast<int>(text.size())) / 2, y);
    std::fputs(text.c_str(), stdout);
}

static std::string num(long v)
{
    char b[24];
    std::snprintf(b, sizeof b, "%ld", v);
    return b;
}

static std::string fg(int code, bool bold = false)
{
    char b[32];
    std::snprintf(b, sizeof b, bold ? "\033[0;1;38;5;%dm" : "\033[0;38;5;%dm", code);
    return b;
}

static std::string fit(const std::string &s, int w)
{
    std::string r;
    if (w <= 0) return r;
    r = s.substr(0, (size_t)w);
    while (static_cast<int>(r.size()) < w) r += ' ';
    return r;
}

static std::string trim(const std::string &s)
{
    size_t b = s.find_first_not_of(" \t");
    size_t e = s.find_last_not_of(" \t");
    return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
}

static void put(int x, int y, int max_w, const std::string &colour,
                const std::string &text)
{
    if (max_w <= 0) return;
    move_to(x, y);
    std::fputs(colour.c_str(), stdout);
    std::fputs(text.substr(0, (size_t)max_w).c_str(), stdout);
    std::fputs(PLAIN, stdout);
}

static int centre_x(const Layout &L, int width)
{
    if (width >= L.left_w) return L.left_x;
    return L.left_x + (L.left_w - width) / 2;
}

static void put_mid(const Layout &L, int y, const std::string &colour,
                    const std::string &text)
{
    int w = std::min(static_cast<int>(text.size()), L.left_w);
    put(centre_x(L, w), y, w, colour, text);
}

static int centre_y(const Layout &L, int rows)
{
    int space = L.bottom - L.top;
    return L.top + (space > rows ? (space - rows) / 2 : 0);
}

static std::string clock_text(time_t t)
{
    char buf[16];
    struct tm *tmv = std::localtime(&t);
    if (tmv) std::strftime(buf, sizeof buf, "%H:%M:%S", tmv);
    else     std::strcpy(buf, "--:--:--");
    return buf;
}

static std::string wait_text(long secs)
{
    char buf[32];
    if (secs < 0) secs = 0;
    if (secs >= 3600)
        std::snprintf(buf, sizeof buf, "%ldh %02ldm", secs / 3600, (secs % 3600) / 60);
    else
        std::snprintf(buf, sizeof buf, "%ldm %02lds", secs / 60, secs % 60);
    return buf;
}

/* ---- big letters for the name box ---- */
struct Glyph { char ch; int w; const char *row[5]; };

static const Glyph FONT[] = {
    { 'P', 4, { "###.", "#..#", "###.", "#...", "#..." } },
    { 'U', 4, { "#..#", "#..#", "#..#", "#..#", ".##." } },
    { 'L', 4, { "#...", "#...", "#...", "#...", "####" } },
    { 'S', 4, { ".###", "#...", ".##.", "...#", "###." } },
    { 'E', 4, { "####", "#...", "###.", "#...", "####" } },
};

static const Glyph *find_glyph(char c)
{
    for (size_t i = 0; i < sizeof FONT / sizeof FONT[0]; i++)
        if (FONT[i].ch == c) return &FONT[i];
    return nullptr;
}

static void draw_big_name(int x0, int y0, int w, int h)
{
    static const int row_colour[5] = { 123, 87, 51, 45, 39 };
    static const struct { int pw, ph, gap; } sizes[] = {
        { 4, 2, 2 }, { 2, 1, 2 }, { 2, 1, 1 }, { 1, 1, 1 }
    };
    const std::string text = NAME_TEXT;
    const int n = static_cast<int>(text.size());
    int units = 0, s, r, j, c, k, x, y, total = 0;

    if (n == 0) return;
    for (k = 0; k < n; k++) {
        const Glyph *g = find_glyph(text[(size_t)k]);
        if (!g) { units = -1; break; }
        units += g->w;
    }
    for (s = 0; units > 0 && s < 4; s++) {
        total = units * sizes[s].pw + (n - 1) * sizes[s].gap;
        if (total <= w && 5 * sizes[s].ph <= h) break;
    }
    if (units <= 0 || s == 4) {
        printf("\033[0;1;38;5;45m");
        centred(x0, y0 + h / 2, w, text);
        printf(PLAIN);
        return;
    }

    x = x0 + (w - total) / 2;
    y = y0 + (h - 5 * sizes[s].ph) / 2;
    for (r = 0; r < 5; r++)
        for (j = 0; j < sizes[s].ph; j++) {
            move_to(x, y + r * sizes[s].ph + j);
            printf("\033[0;1;38;5;%dm", row_colour[r]);
            for (k = 0; k < n; k++) {
                const Glyph *g = find_glyph(text[(size_t)k]);
                if (k > 0) repeat(" ", sizes[s].gap);
                for (c = 0; c < g->w; c++) {
                    if (g->row[r][c] == '#') repeat(NAME_BLOCK, sizes[s].pw);
                    else                     repeat(" ", sizes[s].pw);
                }
            }
        }
    printf(PLAIN);
}

static Layout make_layout(int w, int h)
{
    Layout L;
    int name_rows = std::max(7, h / 5);

    L.w = w;
    L.h = h;
    L.divider = w - w / 3 - 2;
    L.split = h - 2 - name_rows;
    L.left_x = 2;
    L.left_w = L.divider - 4;
    L.top = 5;
    L.bottom = h - 4;
    L.prompt_y = h - 2;
    return L;
}

static void draw_layout(const Layout *L)
{
    int right = L->divider + 1;
    int side_w = L->w - 1 - right;
    int title_w = static_cast<int>(std::string(APP_TITLE).size()) + 10;
    int title_x = 1 + (L->divider - 1 - title_w) / 2;
    int y;

    printf(PLAIN "\033[2J" BORDER);
    rule(0, 0, L->w, TL, H2, TR);
    rule(0, L->h - 1, L->w, BL, H2, BR);
    for (y = 1; y < L->h - 1; y++) {
        move_to(0, y);           fputs(V2, stdout);
        move_to(L->divider, y);  fputs(V2, stdout);
        move_to(L->w - 1, y);    fputs(V2, stdout);
    }
    move_to(L->divider, 0);          fputs(T_DOWN, stdout);
    move_to(L->divider, L->h - 1);   fputs(T_UP, stdout);
    rule(L->divider, L->split, L->w - L->divider, J_LEFT, H1, J_RIGHT);
    rule(0, L->h - 3, L->divider + 1, J_LEFT, H1, J_RIGHT);

    rule(title_x, 1, title_w, S_TL, H1, S_TR);
    move_to(title_x, 2);                  fputs(V1, stdout);
    move_to(title_x + title_w - 1, 2);    fputs(V1, stdout);
    rule(title_x, 3, title_w, S_BL, H1, S_BR);
    printf(TITLE_BAR);
    move_to(title_x + 1, 2);
    repeat(" ", title_w - 2);
    centred(title_x, 2, title_w, APP_TITLE);

    printf(PLAIN);
    for (y = L->split + 1; y < L->h - 1; y++) {
        move_to(right, y);
        repeat(" ", side_w);
    }
    draw_big_name(right, L->split + 1, side_w, L->h - 3 - L->split);
    put(right + std::max(0, (side_w - (int)std::strlen(SUB_TEXT)) / 2),
        L->h - 2, side_w, GREY, SUB_TEXT);
}

/* ---- minimal geometric emblem + live ECG pulse monitor ---- */
static double ecg_height(double phase)
{
    /* Normalized phase [0, 1) -> ECG deflection in [-1.0, 1.0] */
    double p = phase - std::floor(phase);
    if (p > 0.12 && p < 0.20) return 0.18 * std::sin((p - 0.12) / 0.08 * PI);      /* P wave */
    if (p >= 0.26 && p < 0.30) return -0.22 * ((p - 0.26) / 0.04);                 /* Q dip */
    if (p >= 0.30 && p < 0.35) return -0.22 + 1.22 * ((p - 0.30) / 0.05);         /* R spike up */
    if (p >= 0.35 && p < 0.40) return 1.0 - 1.35 * ((p - 0.35) / 0.05);           /* S dip */
    if (p >= 0.40 && p < 0.44) return -0.35 + 0.35 * ((p - 0.40) / 0.04);         /* return */
    if (p >= 0.54 && p < 0.68) return 0.28 * std::sin((p - 0.54) / 0.14 * PI);     /* T wave */
    return 0.0;
}

static void draw_pulse_monitor(double elapsed, int x0, int y0, int w, int h,
                               int waiting_count, bool aging_on)
{
    if (w < 12 || h < 10) return;

    /* Clear panel */
    printf(PLAIN);
    for (int y = 0; y < h; y++) {
        move_to(x0, y0 + y);
        repeat(" ", w);
    }

    /* 1. Minimalist geometric medical cross emblem */
    static const char *const cross[5] = {
        "    ████    ",
        "    ████    ",
        "████████████",
        "    ████    ",
        "    ████    "
    };
    int emblem_y = y0 + std::max(0, (h - 14) / 3);
    int cross_x = x0 + (w - 12) / 2;
    for (int r = 0; r < 5; r++) {
        int col_code = (r == 2) ? 45 : 43;
        put(cross_x, emblem_y + r, 12, fg(col_code, true), cross[r]);
    }

    /* 2. Live sweeping ECG waveform */
    int ecg_h = 7;
    int ecg_y = emblem_y + 7;
    if (ecg_y + ecg_h + 2 <= y0 + h) {
        int base_row = ecg_y + 4;
        int sweep = static_cast<int>(std::fmod(elapsed * 16.0, (double)w));
        double bpm_rate = 0.055; /* cycles per column */

        std::vector<int> row_at((size_t)w, base_row);
        for (int x = 0; x < w; x++) {
            double v = ecg_height(x * bpm_rate);
            int r = base_row - static_cast<int>(std::lround(v * 3.0));
            if (r < ecg_y) r = ecg_y;
            if (r >= ecg_y + ecg_h) r = ecg_y + ecg_h - 1;
            row_at[(size_t)x] = r;
        }

        for (int x = 0; x < w; x++) {
            int dist = (sweep - x + w) % w;
            if (dist > w - 4 && dist > 0) continue; /* brief erase gap ahead of sweep */

            int colour = 23;
            if (dist == 0)      colour = 231; /* bright white phosphor head */
            else if (dist < 4)  colour = 46;  /* bright emerald */
            else if (dist < 12) colour = 43;  /* teal */
            else if (dist < 22) colour = 30;  /* muted teal */
            else                colour = 238; /* dim trail */

            int r = row_at[(size_t)x];
            int prev_r = (x > 0) ? row_at[(size_t)(x - 1)] : r;
            const char *sym = H1;
            if (dist == 0) {
                sym = "*";
            } else if (r < prev_r) {
                sym = (prev_r - r > 1) ? V1 : "/";
            } else if (r > prev_r) {
                sym = (r - prev_r > 1) ? V1 : "\\";
            }
            put(x0 + x, r, 1, fg(colour, dist < 4), sym);
        }

        /* 3. Minimal telemetry footer */
        int info_y = ecg_y + ecg_h + 1;
        std::string status = "QUEUE: " + num(waiting_count)
                           + "  |  AGING: " + (aging_on ? "ON" : "OFF");
        put(x0 + std::max(0, (w - (int)status.size()) / 2),
            info_y, w, GREY, status);
    }
}

/* =====================================================================
   APPLICATION STATE & SCREENS
   ===================================================================== */

enum Screen { S_HOME, S_FORM, S_ORDER, S_WAIT, S_LOG, S_TREAT, S_ESCALATE, S_SIM, S_STATS };
enum Mode   { M_MENU, M_NAME, M_COND, M_LEVEL, M_ESC_ID, M_ESC_LVL, M_SIM_DOCS };

struct App {
    EmergencyQueue       queue;
    std::vector<Treated> log;
    int                  next_id;
    Screen               screen;
    Mode                 mode;
    std::string          input;
    std::string          f_name, f_cond;
    int                  esc_id;
    int                  sim_doctors;
    bool                 aging_on;
    int                  aging_secs;
    std::string          message;
    int                  message_colour;
    Treated              last;
    int                  last_pool;
    bool                 dirty_content, dirty_prompt;
    time_t               last_tick;

    App() : next_id(1), screen(S_HOME), mode(M_MENU), esc_id(0), sim_doctors(2),
            aging_on(false), aging_secs(DEFAULT_AGING_SECS), message_colour(250),
            last(), last_pool(0), dirty_content(true), dirty_prompt(true),
            last_tick(0) {}
};

static const char *const DATA_FILE = "patients_data.txt";

static void say(App &a, int colour, const std::string &text)
{
    a.message = text;
    a.message_colour = colour;
    a.dirty_content = true;
}

static void add_patient(App &a, const std::string &name, const std::string &cond,
                        int level, time_t when)
{
    Patient p;
    p.id = a.next_id++;
    p.name = name;
    p.condition = cond;
    p.level = level;
    p.arrival = when;
    a.queue.push(p);
}

static void treat_next(App &a)
{
    Patient p;
    time_t now = std::time(nullptr);
    sync_aging_policy(a.queue, a.aging_on, now, a.aging_secs);
    a.last_pool = (int)a.queue.size();
    if (!a.queue.pop(p)) {
        say(a, 203, "No patients are waiting.");
        a.screen = S_HOME;
        return;
    }
    a.last.p = p;
    a.last.treated_at = now;
    a.log.push_back(a.last);
    a.screen = S_TREAT;
}

static void load_demo(App &a)
{
    static const struct { const char *name, *cond; int level, mins_ago; } demo[] = {
        { "Rahim Uddin",   "Fever and cough",      4, 55 },
        { "Nusrat Jahan",  "Broken wrist",         3, 48 },
        { "Karim Hossain", "Chest pain",           2, 41 },
        { "Sadia Akter",   "Small cut on finger",  5, 36 },
        { "Tanvir Ahmed",  "Cardiac arrest",       1, 30 },
        { "Mim Chowdhury", "Severe asthma attack", 2, 24 },
        { "Jamal Khan",    "Food poisoning",       3, 19 },
        { "Farhana Islam", "Heavy bleeding",       1, 12 },
        { "Arif Hasan",    "Sprained ankle",       4,  7 },
        { "Lamia Sultana", "Routine check-up",     5,  3 },
    };
    time_t now = std::time(nullptr);
    for (size_t i = 0; i < sizeof demo / sizeof demo[0]; i++)
        add_patient(a, demo[i].name, demo[i].cond, demo[i].level,
                    now - (time_t)demo[i].mins_ago * 60);
    sync_aging_policy(a.queue, a.aging_on, now, a.aging_secs);
    say(a, 120, "Added 10 demo patients. Try 3, 4, 8 (aging) or 9 (doctors).");
}

static void run_command(App &a, const std::string &cmd)
{
    a.message.clear();
    if (cmd.empty()) return;
    if (cmd.size() != 1) {
        say(a, 203, "Unknown command '" + cmd + "'. Type one menu key.");
        return;
    }
    switch (cmd[0]) {
    case '1':
        a.mode = M_NAME;
        a.screen = S_FORM;
        a.f_name.clear();
        a.f_cond.clear();
        break;
    case '2': treat_next(a); break;
    case '3': a.screen = S_ORDER; break;
    case '4': a.screen = S_WAIT; break;
    case '5': a.screen = S_LOG; break;
    case '6': a.screen = S_HOME; load_demo(a); break;
    case '7':
        a.mode = M_ESC_ID;
        a.screen = S_ESCALATE;
        a.esc_id = 0;
        break;
    case '8':
        a.aging_on = !a.aging_on;
        sync_aging_policy(a.queue, a.aging_on, std::time(nullptr), a.aging_secs);
        say(a, a.aging_on ? 120 : 250,
            a.aging_on ? "Anti-starvation AGING enabled (1 level / 10 min)."
                       : "Anti-starvation AGING disabled (strict level order).");
        break;
    case '9':
        a.mode = M_SIM_DOCS;
        a.screen = S_SIM;
        break;
    case 's': case 'S':
        a.screen = S_STATS;
        break;
    case 'w': case 'W':
        if (save_state(DATA_FILE, a.queue, a.log, a.next_id))
            say(a, 120, std::string("Saved queue & log to ") + DATA_FILE);
        else
            say(a, 203, std::string("Failed to save ") + DATA_FILE);
        break;
    case 'l': case 'L':
        if (load_state(DATA_FILE, a.queue, a.log, a.next_id)) {
            sync_aging_policy(a.queue, a.aging_on, std::time(nullptr), a.aging_secs);
            say(a, 120, std::string("Loaded ") + num((long)a.queue.size()) + " waiting, "
                        + num((long)a.log.size()) + " treated from " + DATA_FILE);
        } else {
            say(a, 203, std::string("Could not open ") + DATA_FILE + " (save first).");
        }
        break;
    case '0': case 'q': case 'Q': running = 0; break;
    case 'm': case 'M': case 'h': case 'H': a.screen = S_HOME; break;
    default:
        say(a, 203, "Unknown command '" + cmd + "'. Type one menu key.");
    }
}

static void submit(App &a)
{
    std::string text = trim(a.input);

    switch (a.mode) {
    case M_MENU:
        run_command(a, text);
        break;
    case M_NAME:
        if (text.empty()) { say(a, 203, "The name cannot be empty."); break; }
        a.f_name = text;
        a.mode = M_COND;
        a.message.clear();
        break;
    case M_COND:
        a.f_cond = text.empty() ? "Not specified" : text;
        a.mode = M_LEVEL;
        a.message.clear();
        break;
    case M_LEVEL: {
        int level = (text.size() == 1 && text[0] >= '1' && text[0] <= '5')
                  ? text[0] - '0' : 0;
        if (!level) {
            say(a, 203, "The emergency level must be a number from 1 to 5.");
            break;
        }
        time_t now = std::time(nullptr);
        add_patient(a, a.f_name, a.f_cond, level, now);
        sync_aging_policy(a.queue, a.aging_on, now, a.aging_secs);
        a.mode = M_MENU;
        a.screen = S_HOME;
        say(a, 120, "Registered " + a.f_name + " as patient #" + num(a.next_id - 1)
                    + " (" + LEVEL_NAME[level] + ").");
        break;
    }
    case M_ESC_ID: {
        int id = std::atoi(text.c_str());
        if (id <= 0 || a.queue.find_index_by_id(id) < 0) {
            say(a, 203, "Patient ID not found in waiting queue.");
            break;
        }
        a.esc_id = id;
        a.mode = M_ESC_LVL;
        a.message.clear();
        break;
    }
    case M_ESC_LVL: {
        if (text == "c" || text == "C") {
            Patient removed;
            if (cancel_patient(a.queue, a.esc_id, removed))
                say(a, 226, "Cancelled patient #" + num(removed.id) + " (" + removed.name + ").");
            a.mode = M_MENU;
            a.screen = S_HOME;
            break;
        }
        int lvl = (text.size() == 1 && text[0] >= '1' && text[0] <= '5') ? text[0] - '0' : 0;
        if (!lvl) {
            say(a, 203, "Enter level 1-5, or 'c' to cancel patient.");
            break;
        }
        UpdateResult res = update_patient_level(a.queue, a.esc_id, lvl);
        if (res.ok) {
            sync_aging_policy(a.queue, a.aging_on, std::time(nullptr), a.aging_secs);
            say(a, 120, "Updated #" + num(a.esc_id) + " " + res.patient_name + ": L"
                        + num(res.old_level) + " -> L" + num(res.new_level));
        }
        a.mode = M_MENU;
        a.screen = S_HOME;
        break;
    }
    case M_SIM_DOCS: {
        int k = std::atoi(text.c_str());
        if (k < 1 || k > 10) {
            say(a, 203, "Enter number of doctors (1 to 10).");
            break;
        }
        a.sim_doctors = k;
        a.mode = M_MENU;
        a.message.clear();
        break;
    }
    }
}

static void handle_key(App &a, int k)
{
    if (k == 3) { running = 0; return; }
    if (k == 27) {
        if (a.mode != M_MENU) {
            a.mode = M_MENU;
            a.screen = S_HOME;
            say(a, 250, "Action cancelled.");
        } else if (a.screen != S_HOME) {
            a.screen = S_HOME;
        }
        a.input.clear();
        a.dirty_prompt = a.dirty_content = true;
        return;
    }
    if (k == '\r' || k == '\n') {
        submit(a);
        a.input.clear();
        a.dirty_prompt = a.dirty_content = true;
        return;
    }
    if (k == 8 || k == 127) {
        if (!a.input.empty()) a.input.pop_back();
        a.dirty_prompt = true;
        return;
    }
    if (k >= 32 && k < 127 && a.input.size() < 40) {
        a.input += (char)k;
        a.dirty_prompt = true;
    }
}

static void draw_prompt(const App &a, const Layout &L)
{
    static const char *const label[] = {
        "", "Name: ", "Condition: ", "Level (1-5): ",
        "Patient ID: ", "New Level (1-5 or 'c' cancel): ", "Doctors (1-10): "
    };
    const char *hint = a.mode == M_MENU ? "type key + Enter (m = menu)"
                                        : "Enter = confirm   Esc = cancel";
    int label_len = (int)std::strlen(label[a.mode]);
    int room = L.divider - 4 - 3 - label_len;
    int hint_x = L.divider - 2 - (int)std::strlen(hint);
    int in_x = 5 + label_len;
    std::string shown = a.input;

    if (room < 1) room = 1;
    if ((int)shown.size() > room) shown = shown.substr(shown.size() - room);

    printf(PLAIN);
    move_to(1, L.prompt_y);
    repeat(" ", L.divider - 1);
    put(2, L.prompt_y, 2, CYAN_BOLD, ">>");
    put(5, L.prompt_y, label_len, GREY, label[a.mode]);
    put(in_x, L.prompt_y, room, WHITE_B, shown);
    put(in_x + (int)shown.size(), L.prompt_y, 1, CYAN_BOLD, "_");
    if (hint_x > in_x + (int)shown.size() + 4)
        put(hint_x, L.prompt_y, (int)std::strlen(hint), GREY, hint);
}

static void draw_home(const App &a, const Layout &L)
{
    static const char *const items[] = {
        "Register new patient",
        "Treat next patient",
        "Treatment order (greedy)",
        "Waiting list",
        "Treated patients log",
        "Load demo patients",
        "Escalate / Cancel patient",
        "Toggle aging (anti-starvation)",
        "Multi-doctor simulation",
        "Stats (s) | Save (w) | Load (l)",
        "Exit"
    };
    static const char *const keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "s", "0" };
    int step = (L.bottom - L.top >= 29) ? 2 : 1;
    int rows = 10 * step + 10;
    int y0 = centre_y(L, rows), y, i, menu_w = 0, mx, bar_max, sx, top_count = 0;
    int count[6] = { 0, 0, 0, 0, 0, 0 };
    const Patient *next = a.queue.peek();

    for (i = 0; i < 11; i++)
        menu_w = std::max(menu_w, 4 + static_cast<int>(std::strlen(items[i])));
    mx = centre_x(L, menu_w);
    for (i = 0; i < 11; i++) {
        y = y0 + i * step;
        put(mx, y, 3, CHIP, std::string(" ") + keys[i] + " ");
        put(mx + 4, y, L.left_w - 4, WHITE_B, items[i]);
    }

    y = y0 + 10 * step + 1;
    put_mid(L, y, CYAN_BOLD,
            std::string("QUEUE STATUS  [Aging: ") + (a.aging_on ? "ON]" : "OFF]"));
    for (const Patient &p : a.queue.items()) count[p.level]++;
    put_mid(L, y + 1, LIGHT, "Waiting: " + num((long)a.queue.size())
                             + "     Treated: " + num((long)a.log.size()));
    bar_max = 10;
    for (i = 1; i <= 5; i++) top_count = std::max(top_count, count[i]);
    sx = centre_x(L, 16 + bar_max);
    for (i = 1; i <= 5; i++) {
        int len = count[i] == 0 ? 0 : top_count <= bar_max ? count[i]
                  : std::max(1, count[i] * bar_max / top_count);
        std::string cnt = num(count[i]);
        put(sx, y + 1 + i, 11, fg(LEVEL_COLOUR[i], true), fit(LEVEL_NAME[i], 11));
        put(sx + 12, y + 1 + i, 3, WHITE_B, std::string(cnt.size() < 3 ? 3 - cnt.size() : 0, ' ') + cnt);
        put(sx + 16, y + 1 + i, bar_max, fg(LEVEL_COLOUR[i]), std::string((size_t)len, '#'));
    }

    y += 7;
    if (next) {
        long wt = (long)difftime(std::time(nullptr), next->arrival);
        int eff = a.aging_on ? effective_level(*next, std::time(nullptr), a.aging_secs) : next->level;
        std::string rest = "#" + num(next->id) + " " + next->name + " - "
                         + LEVEL_NAME[eff] + (eff < next->level ? " (AGED)" : "")
                         + " - waiting " + wait_text(wt);
        int x = centre_x(L, 9 + static_cast<int>(rest.size()));
        put(x, y, 9, CYAN_BOLD, "NEXT UP  ");
        put(x + 9, y, L.left_w - 9, fg(LEVEL_COLOUR[eff], true), rest);
    } else {
        put_mid(L, y, GREY, "NEXT UP  nobody is waiting");
    }
}

struct Row {
    std::string c1, c2;
    Patient     p;
    int         show_level;
    long        wait;
};

struct Cols { int nw, cw, x1, x2, xn, xc, xl, xa, xw, total; };

static Cols make_cols(const Layout &L)
{
    Cols c;
    int room = std::min(44, std::max(12, L.left_w - 38));
    c.nw = room * 9 / 20;
    c.cw = room - c.nw;
    c.total = 38 + room;
    c.x1 = centre_x(L, c.total);
    c.x2 = c.x1 + 4;
    c.xn = c.x2 + 4;
    c.xc = c.xn + c.nw + 1;
    c.xl = c.xc + c.cw + 1;
    c.xa = c.xl + 12;
    c.xw = c.xa + 9;
    return c;
}

static void draw_row(const Cols &c, int y, const Row &r)
{
    put(c.x1, y, 3, LIGHT, fit(r.c1, 3));
    put(c.x2, y, 3, GREY, fit(r.c2, 3));
    put(c.xn, y, c.nw, WHITE_B, fit(r.p.name, c.nw));
    put(c.xc, y, c.cw, LIGHT, fit(r.p.condition, c.cw));
    put(c.xl, y, 11, fg(LEVEL_COLOUR[r.show_level], true), fit(LEVEL_NAME[r.show_level], 11));
    put(c.xa, y, 8, LIGHT, clock_text(r.p.arrival));
    put(c.xw, y, 7, LIGHT, wait_text(r.wait));
}

static void draw_table(const Layout &L, const std::string &title,
                       const std::string &hint, const char *h1, const char *h2,
                       const std::vector<Row> &rows, bool tail,
                       const std::string &empty_text)
{
    Cols c = make_cols(L);
    int cap = L.bottom - L.top - 5;
    int n = (int)rows.size(), first = 0, shown = n, i;

    put_mid(L, L.top, CYAN_BOLD, title);
    put_mid(L, L.top + 1, GREY, hint);
    if (n == 0) {
        put_mid(L, L.top + 3, LIGHT, empty_text);
        return;
    }
    put(c.x1, L.top + 3, c.total, "\033[0;4;38;5;245m",
        fit(h1, 3) + " " + fit(h2, 3) + " " + fit("Name", c.nw) + " "
        + fit("Condition", c.cw) + " " + fit("Level", 11) + " "
        + fit("Arrived", 8) + " " + fit("Waited", 7));
    if (n > cap) {
        shown = cap;
        if (tail) first = n - cap;
    }
    for (i = 0; i < shown; i++) draw_row(c, L.top + 4 + i, rows[first + i]);
    if (n > cap)
        put_mid(L, L.bottom - 1, GREY,
                tail ? "... " + num(n - cap) + " earlier entries not shown"
                     : "... and " + num(n - cap) + " more not shown");
}

static std::vector<int> rank_table(const App &a, std::vector<Patient> &order)
{
    std::vector<int> rank((size_t)a.next_id + 1, 0);
    order = a.queue.in_treatment_order();
    for (size_t i = 0; i < order.size(); i++) rank[(size_t)order[i].id] = (int)i + 1;
    return rank;
}

static void draw_order(const App &a, const Layout &L, time_t now)
{
    std::vector<Patient> order = a.queue.in_treatment_order();
    std::vector<Row> rows;
    for (size_t i = 0; i < order.size(); i++) {
        Row r;
        r.c1 = "#" + num((long)i + 1);
        r.c2 = num(order[i].id);
        r.p = order[i];
        r.show_level = a.aging_on ? effective_level(order[i], now, a.aging_secs) : order[i].level;
        r.wait = (long)difftime(now, order[i].arrival);
        rows.push_back(r);
    }
    draw_table(L, a.aging_on ? "TREATMENT ORDER (greedy + aging)" : "TREATMENT ORDER (greedy)",
               "Lowest effective level first. Same level: earliest arrival first.",
               "No.", "ID", rows, false,
               "(nobody is waiting - press 1 to register or 6 for demo data)");
}

static void draw_wait(const App &a, const Layout &L, time_t now)
{
    std::vector<Patient> order, by_arrival = a.queue.items();
    std::vector<int> rank = rank_table(a, order);
    std::vector<Row> rows;
    std::sort(by_arrival.begin(), by_arrival.end(), arrived_earlier);
    for (size_t i = 0; i < by_arrival.size(); i++) {
        Row r;
        r.c1 = num(by_arrival[i].id);
        r.c2 = "#" + num(rank[(size_t)by_arrival[i].id]);
        r.p = by_arrival[i];
        r.show_level = by_arrival[i].level;
        r.wait = (long)difftime(now, by_arrival[i].arrival);
        rows.push_back(r);
    }
    draw_table(L, "WAITING LIST (by arrival time)",
               "Nxt = this patient's place in the treatment order.",
               "ID", "Nxt", rows, false,
               "(nobody is waiting - press 1 to register or 6 for demo data)");
}

static void draw_log(const App &a, const Layout &L)
{
    std::vector<Row> rows;
    long total = 0;
    for (size_t i = 0; i < a.log.size(); i++) {
        Row r;
        r.c1 = "#" + num((long)i + 1);
        r.c2 = num(a.log[i].p.id);
        r.p = a.log[i].p;
        r.show_level = a.log[i].p.level;
        r.wait = (long)difftime(a.log[i].treated_at, a.log[i].p.arrival);
        total += r.wait;
        rows.push_back(r);
    }
    draw_table(L, "TREATED PATIENTS",
               a.log.empty() ? "Waited = arrival until treatment."
                             : "Average wait: " + wait_text(total / (long)a.log.size())
                               + "   (newest last)",
               "No.", "ID", rows, true,
               "(nobody has been treated yet - press 2 to treat the next patient)");
}

static void draw_treat(const App &a, const Layout &L)
{
    const Patient &p = a.last.p;
    const Patient *next = a.queue.peek();
    int y0 = centre_y(L, 12), y = y0 + 3, vw, x, room;

    put_mid(L, y0, CYAN_BOLD, "NOW TREATING");
    put_mid(L, y0 + 1, GREY, "Chosen from " + num(a.last_pool)
                             + " waiting: lowest level, then earliest arrival.");

    vw = std::max(11, std::max((int)p.name.size(), (int)p.condition.size()));
    x = centre_x(L, 15 + vw);
    room = std::max(1, L.left_w - (x - L.left_x) - 15);
    put(x, y,     15, GREY, "Patient ID   : ");
    put(x + 15, y,     room, WHITE_B, num(p.id));
    put(x, y + 1, 15, GREY, "Name         : ");
    put(x + 15, y + 1, room, WHITE_B, p.name);
    put(x, y + 2, 15, GREY, "Condition    : ");
    put(x + 15, y + 2, room, LIGHT, p.condition);
    put(x, y + 3, 15, GREY, "Level        : ");
    put(x + 15, y + 3, room, fg(LEVEL_COLOUR[p.level], true), LEVEL_NAME[p.level]);
    put(x, y + 4, 15, GREY, "Arrived      : ");
    put(x + 15, y + 4, room, LIGHT, clock_text(p.arrival));
    put(x, y + 5, 15, GREY, "Waited       : ");
    put(x + 15, y + 5, room, LIGHT,
        wait_text((long)difftime(a.last.treated_at, p.arrival)));

    y = y0 + 10;
    put_mid(L, y, CYAN_BOLD, "NEXT IN LINE");
    if (next)
        put_mid(L, y + 1, fg(LEVEL_COLOUR[next->level], true),
                "#" + num(next->id) + " " + next->name + " - " + LEVEL_NAME[next->level]);
    else
        put_mid(L, y + 1, GREY, "nobody else is waiting");
}

static void draw_form(const App &a, const Layout &L)
{
    static const char *const step[] = {
        "", "Step 1 of 3: type the patient's name.",
        "Step 2 of 3: what is wrong? (Enter to skip)",
        "Step 3 of 3: choose the emergency level below."
    };
    int y0 = centre_y(L, 15), i;
    int fx = centre_x(L, 13 + 30);
    int fw = std::max(1, L.left_w - (fx - L.left_x) - 13);
    int lx = centre_x(L, 49);

    put_mid(L, y0, CYAN_BOLD, "REGISTER NEW PATIENT");
    put_mid(L, y0 + 1, GREY, "The arrival time is recorded automatically.");
    put(fx, y0 + 3, 13, GREY, "Name       : ");
    put(fx + 13, y0 + 3, fw, WHITE_B, a.f_name.empty() ? "..." : a.f_name);
    put(fx, y0 + 4, 13, GREY, "Condition  : ");
    put(fx + 13, y0 + 4, fw, LIGHT, a.f_cond.empty() ? "..." : a.f_cond);
    if (a.mode >= M_NAME && a.mode <= M_LEVEL)
        put_mid(L, y0 + 6, WHITE_B, step[a.mode]);

    put_mid(L, y0 + 8, CYAN_BOLD, "EMERGENCY LEVELS");
    for (i = 1; i <= 5; i++) {
        put(lx, y0 + 9 + i, 3, "\033[0;38;5;16;48;5;" + num(LEVEL_COLOUR[i]) + "m",
            std::string(" ") + num(i) + " ");
        put(lx + 4, y0 + 9 + i, 11, fg(LEVEL_COLOUR[i], true), fit(LEVEL_NAME[i] + 3, 11));
        put(lx + 16, y0 + 9 + i, std::max(1, L.left_w - (lx - L.left_x) - 16), LIGHT,
            LEVEL_HELP[i]);
    }
}

static void draw_escalate(const App &a, const Layout &L)
{
    std::vector<Patient> order = a.queue.in_treatment_order();
    int y0 = L.top;
    put_mid(L, y0, CYAN_BOLD, "ESCALATE OR CANCEL PATIENT (Member 2)");
    put_mid(L, y0 + 1, GREY,
            a.mode == M_ESC_ID ? "Type the waiting Patient ID below, then Enter."
                               : "Patient #" + num(a.esc_id) + ": enter new level 1-5, or 'c' to cancel.");

    if (order.empty()) {
        put_mid(L, y0 + 4, LIGHT, "(nobody is waiting - press Esc to return)");
        return;
    }
    int cap = L.bottom - (y0 + 4);
    int n = std::min((int)order.size(), cap);
    int x = centre_x(L, 48);
    for (int i = 0; i < n; i++) {
        const Patient &p = order[(size_t)i];
        std::string line = "ID " + fit(num(p.id), 4) + " | "
                         + fit(p.name, 20) + " | " + LEVEL_NAME[p.level];
        put(x, y0 + 3 + i, 48, fg(LEVEL_COLOUR[p.level], p.id == a.esc_id), line);
    }
}

static void draw_sim(const App &a, const Layout &L, time_t now)
{
    std::vector<SimAssignment> plan = simulate_multi_doctor(a.queue, a.sim_doctors, now);
    put_mid(L, L.top, CYAN_BOLD,
            "MULTI-DOCTOR SCHEDULE (" + num(a.sim_doctors) + " doctors - Member 4)");
    put_mid(L, L.top + 1, GREY,
            "Greedy assignment using a min-heap of doctor free times.");
    if (plan.empty()) {
        put_mid(L, L.top + 4, LIGHT, "(nobody is waiting - load demo data with 6 first)");
        return;
    }
    int x = centre_x(L, 58);
    put(x, L.top + 3, 58, "\033[0;4;38;5;245m",
        "Doc  ID   Name                 Level        Start   Dur");
    int cap = L.bottom - (L.top + 5);
    int n = std::min((int)plan.size(), cap);
    for (int i = 0; i < n; i++) {
        const SimAssignment &s = plan[(size_t)i];
        std::string line = "D" + fit(num(s.doctor_id), 3) + " "
                         + fit(num(s.patient.id), 4) + " "
                         + fit(s.patient.name, 20) + " "
                         + fit(LEVEL_NAME[s.patient.level], 12) + " +"
                         + fit(num(s.start_offset_min) + "m", 6) + " "
                         + num(s.duration_min) + "m";
        put(x, L.top + 4 + i, 58, fg(LEVEL_COLOUR[s.patient.level], true), line);
    }
}

static void draw_stats(const App &a, const Layout &L, time_t now)
{
    QueueStats st = compute_stats(a.queue, a.log, now);
    int y0 = centre_y(L, 12);
    int x = centre_x(L, 54);

    put_mid(L, y0, CYAN_BOLD, "QUEUE STATISTICS (Member 5)");
    put_mid(L, y0 + 1, LIGHT,
            "Waiting: " + num(st.total_waiting)
            + "   Treated: " + num(st.total_treated)
            + "   Longest wait: " + wait_text(st.longest_wait_sec));

    put(x, y0 + 3, 54, "\033[0;4;38;5;245m",
        "Level        Waiting   Treated   Avg Treated Wait");
    for (int lvl = 1; lvl <= 5; lvl++) {
        std::string avg = st.treated_by_level[lvl] > 0
                        ? wait_text(st.treated_wait_sum[lvl] / st.treated_by_level[lvl])
                        : "-";
        std::string row = fit(LEVEL_NAME[lvl], 13)
                        + fit(num(st.waiting_by_level[lvl]), 10)
                        + fit(num(st.treated_by_level[lvl]), 10)
                        + avg;
        put(x, y0 + 3 + lvl, 54, fg(LEVEL_COLOUR[lvl], true), row);
    }
    put_mid(L, y0 + 10, GREY, "Press 'w' to save to file, 'l' to load, 'm' for menu.");
}

static void draw_content(const App &a, const Layout &L)
{
    time_t now = std::time(nullptr);
    printf(PLAIN);
    for (int y = L.top; y <= L.bottom; y++) {
        move_to(1, y);
        repeat(" ", L.divider - 1);
    }
    switch (a.screen) {
    case S_HOME:     draw_home(a, L);        break;
    case S_FORM:     draw_form(a, L);        break;
    case S_ORDER:    draw_order(a, L, now);  break;
    case S_WAIT:     draw_wait(a, L, now);   break;
    case S_LOG:      draw_log(a, L);         break;
    case S_TREAT:    draw_treat(a, L);       break;
    case S_ESCALATE: draw_escalate(a, L);    break;
    case S_SIM:      draw_sim(a, L, now);    break;
    case S_STATS:    draw_stats(a, L, now);  break;
    }
    if (!a.message.empty())
        put_mid(L, L.bottom, fg(a.message_colour, true), a.message);
}

#endif
