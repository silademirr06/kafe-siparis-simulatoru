/*
 * UYB207 Isletim Sistemleri - Final Projesi
 * Kafe Siparis Cizelgeleme Simulatoru
 *
 * Benzetim: Barista = CPU, siparis = surec, hazirlama suresi = burst time.
 * Algoritmalar: FCFS, SJF (kesmesiz), Round Robin
 *
 * Derleme   : gcc -Wall -Wextra -O2 -o kafe_sim kafe_sim.c
 * Calistirma:
 *   ./kafe_sim           -> hazir ornek siparis listesi
 *   ./kafe_sim -i        -> siparisleri klavyeden gir
 *   ./kafe_sim -q 4      -> Round Robin zaman dilimi (quantum) = 4 dk
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_P    20
#define MAX_SEG  512
#define QSIZE    8192

typedef struct { int pid, at, bt; char name[24]; char code[4]; } Process;
typedef struct { int ct, wt, tat, rt; } Result;
typedef struct { int idx, start, end; } Seg;          /* idx = -1 -> barista bosta */
typedef struct { Seg s[MAX_SEG]; int n; } Gantt;
typedef struct { Result r[MAX_P]; Gantt g; double avg_wt, avg_tat, avg_rt; } Outcome;

/* ---------- Yardimci fonksiyonlar ---------- */

static void set_order(Process *p, int pid, const char *name, int at, int bt)
{
    p->pid = pid; p->at = at; p->bt = bt;
    snprintf(p->name, sizeof p->name, "%s", name);
    for (int i = 0; i < 3; i++)
        p->code[i] = name[i] ? (char)toupper((unsigned char)name[i]) : ' ';
    p->code[3] = '\0';
}

static void add_seg(Gantt *g, int idx, int s, int e)
{
    if (e <= s) return;
    if (g->n > 0 && g->s[g->n - 1].idx == idx && g->s[g->n - 1].end == s) {
        g->s[g->n - 1].end = e;                       /* ayni siparis: birlestir */
        return;
    }
    if (g->n < MAX_SEG) g->s[g->n++] = (Seg){idx, s, e};
}

static void finalize(const Process *p, int n, Outcome *o, const int *first)
{
    double w = 0, t = 0, r = 0;
    for (int i = 0; i < n; i++) {
        o->r[i].tat = o->r[i].ct - p[i].at;
        o->r[i].wt  = o->r[i].tat - p[i].bt;
        o->r[i].rt  = first[i] - p[i].at;
        w += o->r[i].wt; t += o->r[i].tat; r += o->r[i].rt;
    }
    o->avg_wt = w / n; o->avg_tat = t / n; o->avg_rt = r / n;
}

/* Varis zamanina gore (esitlikte girdi sirasina gore) siralama */
static void order_by_arrival(const Process *p, int n, int *ord)
{
    for (int i = 0; i < n; i++) ord[i] = i;
    for (int i = 1; i < n; i++) {
        int k = ord[i], j = i - 1;
        while (j >= 0 && p[ord[j]].at > p[k].at) { ord[j + 1] = ord[j]; j--; }
        ord[j + 1] = k;
    }
}

/* ---------- Algoritmalar ---------- */

static void fcfs(const Process *p, int n, Outcome *o)
{
    int ord[MAX_P], first[MAX_P] = {0}, t = 0;
    memset(o, 0, sizeof *o);
    order_by_arrival(p, n, ord);
    for (int k = 0; k < n; k++) {
        int i = ord[k];
        if (t < p[i].at) { add_seg(&o->g, -1, t, p[i].at); t = p[i].at; }
        first[i] = t;
        add_seg(&o->g, i, t, t + p[i].bt);
        t += p[i].bt;
        o->r[i].ct = t;
    }
    finalize(p, n, o, first);
}

static void sjf(const Process *p, int n, Outcome *o)
{
    int done[MAX_P] = {0}, first[MAX_P] = {0}, t = 0, finished = 0;
    memset(o, 0, sizeof *o);
    while (finished < n) {
        int best = -1, next_at = -1;
        for (int i = 0; i < n; i++) {
            if (done[i]) continue;
            if (p[i].at <= t) {
                if (best < 0 || p[i].bt < p[best].bt ||
                    (p[i].bt == p[best].bt && p[i].at < p[best].at))
                    best = i;
            } else if (next_at < 0 || p[i].at < next_at) next_at = p[i].at;
        }
        if (best < 0) {                                /* barista bosta */
            add_seg(&o->g, -1, t, next_at); t = next_at; continue;
        }
        first[best] = t;
        add_seg(&o->g, best, t, t + p[best].bt);
        t += p[best].bt;
        o->r[best].ct = t; done[best] = 1; finished++;
    }
    finalize(p, n, o, first);
}

static void round_robin(const Process *p, int n, int q, Outcome *o)
{
    static int queue[QSIZE];
    int head = 0, tail = 0, rem[MAX_P], first[MAX_P] = {0}, added[MAX_P] = {0};
    int t = 0, finished = 0;
    memset(o, 0, sizeof *o);
    for (int i = 0; i < n; i++) { rem[i] = p[i].bt; first[i] = -1; }

    #define ENQ_ARRIVALS() do { int ord_[MAX_P]; order_by_arrival(p, n, ord_); \
        for (int k_ = 0; k_ < n; k_++) { int j_ = ord_[k_]; \
            if (!added[j_] && p[j_].at <= t) { queue[tail++ % QSIZE] = j_; added[j_] = 1; } } } while (0)

    ENQ_ARRIVALS();
    while (finished < n) {
        if (head == tail) {                            /* kuyruk bos: barista bosta */
            int next_at = -1;
            for (int i = 0; i < n; i++)
                if (!added[i] && (next_at < 0 || p[i].at < next_at)) next_at = p[i].at;
            add_seg(&o->g, -1, t, next_at); t = next_at;
            ENQ_ARRIVALS();
            continue;
        }
        int i = queue[head++ % QSIZE];
        int run = rem[i] < q ? rem[i] : q;
        if (first[i] < 0) first[i] = t;
        add_seg(&o->g, i, t, t + run);
        t += run; rem[i] -= run;
        ENQ_ARRIVALS();                                /* yeni gelen siparisler once kuyruga */
        if (rem[i] > 0) queue[tail++ % QSIZE] = i;     /* yarim kalan siparis sona */
        else { o->r[i].ct = t; finished++; }
    }
    #undef ENQ_ARRIVALS
    finalize(p, n, o, first);
}

/* ---------- Cikti fonksiyonlari ---------- */

static void print_gantt(const Process *p, const Gantt *g)
{
    char bar[1024], times[1024];
    int col = 0;
    memset(bar, ' ', sizeof bar); memset(times, ' ', sizeof times);
    bar[col++] = '|';
    for (int k = 0; k < g->n; k++) {
        const Seg *s = &g->s[k];
        int w = (s->end - s->start) * 3;
        char lab[16], num[16];
        if (s->idx < 0) snprintf(lab, sizeof lab, w >= 4 ? "BOS" : "--");
        else            snprintf(lab, sizeof lab, "%s", p[s->idx].code);
        int len = (int)strlen(lab), left = (w - len) / 2;
        if (left < 0) left = 0;
        memcpy(bar + col + left, lab, (size_t)len);
        snprintf(num, sizeof num, "%d", s->start);
        memcpy(times + col - 1, num, strlen(num));
        col += w;
        bar[col++] = '|';
    }
    {
        char num[16];
        snprintf(num, sizeof num, "%d", g->s[g->n - 1].end);
        memcpy(times + col - 1, num, strlen(num));
    }
    bar[col] = '\0';
    int tl = col - 1 + 2;
    times[tl] = '\0';
    for (int i = tl - 1; i >= 0 && times[i] == ' '; i--) times[i] = '\0';
    printf("  %s\n  %s\n", bar, times);
}

static void print_algo(const char *title, const Process *p, const Outcome *o)
{
    printf("\n>> %s\n", title);
    print_gantt(p, &o->g);
    printf("  Ort. bekleme: %.2f | Ort. teslim: %.2f | Ort. ilk ilgi: %.2f | Siparis gecisi: %d\n",
           o->avg_wt, o->avg_tat, o->avg_rt, o->g.n > 0 ? o->g.n - 1 : 0);
}

static void print_input(const Process *p, int n, int q)
{
    printf("=====================================================================\n");
    printf("  KAFE SIPARIS CIZELGELEME SIMULATORU  (Barista = CPU, q=%d dk)\n", q);
    printf("=====================================================================\n");
    printf("  Kod  Siparis        Gelis(dk)  Hazirlama(dk)\n");
    for (int i = 0; i < n; i++) {
        char nm[24]; snprintf(nm, sizeof nm, "%s", p[i].name);
        for (char *c = nm; *c; c++) if (*c == '_') *c = ' ';
        printf("  %-4s %-15s %5d %10d\n", p[i].code, nm, p[i].at, p[i].bt);
    }
}

static void print_comparison(const Process *p, int n, const Outcome *a,
                             const Outcome *b, const Outcome *c)
{
    printf("\n=====================================================================\n");
    printf("  KARSILASTIRMA  (WT = bekleme, TAT = teslim suresi, dk)\n");
    printf("---------------------------------------------------------------------\n");
    printf("  Siparis |   FCFS        |   SJF         |   Round Robin\n");
    printf("          |  WT    TAT    |  WT    TAT    |  WT    TAT\n");
    printf("---------------------------------------------------------------------\n");
    for (int i = 0; i < n; i++)
        printf("   %-6s | %3d   %4d    | %3d   %4d    | %3d   %4d\n", p[i].code,
               a->r[i].wt, a->r[i].tat, b->r[i].wt, b->r[i].tat, c->r[i].wt, c->r[i].tat);
    printf("---------------------------------------------------------------------\n");
    printf("  Ortalama| %5.2f %6.2f    | %5.2f %6.2f    | %5.2f %6.2f\n",
           a->avg_wt, a->avg_tat, b->avg_wt, b->avg_tat, c->avg_wt, c->avg_tat);
    printf("=====================================================================\n");

    const char *name[3] = {"FCFS", "SJF", "Round Robin"};
    double v[3] = {a->avg_wt, b->avg_wt, c->avg_wt};
    int best = 0;
    for (int k = 1; k < 3; k++) if (v[k] < v[best]) best = k;
    printf("  Sonuc: en dusuk ortalama musteri bekleme suresi -> %s (%.2f dk)\n", name[best], v[best]);
}

/* ---------- Giris ---------- */

static int read_orders(Process *p)
{
    int n;
    printf("Siparis sayisi (1-%d): ", MAX_P);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_P) return -1;
    for (int i = 0; i < n; i++) {
        char name[24]; int at, bt;
        printf("Siparis %d - ad (bosluksuz), gelis zamani, hazirlama suresi: ", i + 1);
        if (scanf("%23s %d %d", name, &at, &bt) != 3 || at < 0 || bt < 1 || bt > 100)
            return -1;
        set_order(&p[i], i + 1, name, at, bt);
    }
    return n;
}

int main(int argc, char **argv)
{
    Process p[MAX_P];
    int n = 5, quantum = 3, interactive = 0;
    set_order(&p[0], 1, "Latte",        0, 5);
    set_order(&p[1], 2, "Cappuccino",   1, 3);
    set_order(&p[2], 3, "Frappe",       2, 8);
    set_order(&p[3], 4, "Espresso",     3, 2);
    set_order(&p[4], 5, "Turk_Kahvesi", 4, 4);

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-i")) interactive = 1;
        else if (!strcmp(argv[i], "-q") && i + 1 < argc) quantum = atoi(argv[++i]);
    }
    if (quantum < 1) { fprintf(stderr, "Hata: quantum >= 1 olmali.\n"); return 1; }
    if (interactive) {
        n = read_orders(p);
        if (n < 0) { fprintf(stderr, "Hata: gecersiz giris.\n"); return 1; }
    }

    Outcome f, s, r;
    fcfs(p, n, &f);
    sjf(p, n, &s);
    round_robin(p, n, quantum, &r);

    print_input(p, n, quantum);
    print_algo("FCFS (Gelen siparis once hazirlanir)", p, &f);
    print_algo("SJF (En kisa hazirlanan siparis once, kesmesiz)", p, &s);
    print_algo("Round Robin (Barista her siparise q dk ayirir)", p, &r);
    print_comparison(p, n, &f, &s, &r);
    return 0;
}
