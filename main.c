/*
 * Industrial Production & OEE Analyzer
 * Educational portfolio project; simulated production records only.
 * Build: gcc -std=c11 -Wall -Wextra main.c -o oee_analyzer
 * Run from the folder containing production_data.csv.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>

#define MAX_RECORDS 1000
#define MAX_GROUPS 64
#define REVIEW_TARGET 75.0  /* Illustrative target, not a universal standard. */
#define HEADER "date,machine,shift,planned_min,downtime_min,ideal_cycle_sec,total_units,rejected_units"

typedef struct {
    char date[11], machine[32], shift[32];
    long planned, downtime, units, rejected;
    double cycle;
} Record;

typedef struct {
    double planned_s, run_s, ideal_s, productive_s;
    long units, good, rejected, downtime;
    int records;
} Totals;

typedef struct {
    char name[32];
    Totals t;
} Group;

static double percent(double numerator, double denominator)
{
    return denominator > 0.0 ? 100.0 * numerator / denominator : 0.0;
}

static double availability(const Totals *t)
{
    return percent(t->run_s, t->planned_s);
}
static double performance(const Totals *t)
{
    return percent(t->ideal_s, t->run_s);
}
static double quality(const Totals *t)
{
    /* Ideal-time weighting keeps the OEE identity valid across cycle times. */
    return percent(t->productive_s, t->ideal_s);
}
static double oee(const Totals *t)
{
    return percent(t->productive_s, t->planned_s);
}

static void accumulate(Totals *t, const Record *r)
{
    long good = r->units - r->rejected;
    t->planned_s += 60.0 * r->planned;
    t->run_s += 60.0 * (r->planned - r->downtime);
    t->ideal_s += r->cycle * r->units;
    t->productive_s += r->cycle * good;
    t->units += r->units;
    t->good += good;
    t->rejected += r->rejected;
    t->downtime += r->downtime;
    ++t->records;
}

/* Parse nonnegative whole numbers with a bound that also protects totals. */
static int integer_field(const char *s, long *value)
{
    char *end;
    errno = 0;
    *value = strtol(s, &end, 10);
    return s != end && *end == '\0' && errno != ERANGE &&
           *value >= 0 && *value <= 1000000L;
}

static int cycle_field(const char *s, double *value)
{
    char *end;
    errno = 0;
    *value = strtod(s, &end);
    return s != end && *end == '\0' && errno != ERANGE &&
           isfinite(*value) && *value > 0.0 && *value <= 3600000.0;
}

/* This deliberately supports the project's simple, unquoted CSV format. */
static int parse_row(char *line, Record *r)
{
    char *field[8], *p = line;
    int i;
    for (i = 0; i < 8; ++i) {
        field[i] = p;
        p = strchr(p, ',');
        if (i < 7) {
            if (!p) return 0;
            *p++ = '\0';
        } else if (p) {
            return 0;
        }
        if (!*field[i]) return 0;
    }
    if (strchr(field[0], '"') || strchr(field[1], '"') ||
        strchr(field[2], '"') ||
        strlen(field[0]) != 10 ||
        strlen(field[1]) >= sizeof r->machine ||
        strlen(field[2]) >= sizeof r->shift ||
        !integer_field(field[3], &r->planned) ||
        !integer_field(field[4], &r->downtime) ||
        !cycle_field(field[5], &r->cycle) ||
        !integer_field(field[6], &r->units) ||
        !integer_field(field[7], &r->rejected))
        return 0;

    if (r->planned == 0 || r->downtime > r->planned ||
        r->rejected > r->units ||
        r->cycle * r->units > 60.0 * (r->planned - r->downtime) + 1e-7)
        return 0;

    strcpy(r->date, field[0]);
    strcpy(r->machine, field[1]);
    strcpy(r->shift, field[2]);
    return 1;
}

static int load_data(Record records[])
{
    FILE *f = fopen("production_data.csv", "r");
    char line[512];
    int n = 0, line_no = 1;

    if (!f) {
        perror("Cannot open production_data.csv");
        return -1;
    }
    if (!fgets(line, sizeof line, f)) {
        fprintf(stderr, "Input file is empty or unreadable.\n");
        fclose(f);
        return -1;
    }
    line[strcspn(line, "\r\n")] = '\0';
    if (strcmp(line, HEADER) != 0) {
        fprintf(stderr, "Unexpected CSV header. Use the supplied dataset format.\n");
        fclose(f);
        return -1;
    }

    while (fgets(line, sizeof line, f)) {
        ++line_no;
        if (!strchr(line, '\n') && !feof(f)) {
            fprintf(stderr, "Line %d is too long.\n", line_no);
            fclose(f);
            return -1;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (!line[0]) continue;
        if (n == MAX_RECORDS || !parse_row(line, &records[n])) {
            fprintf(stderr, "Invalid input or record limit on line %d.\n", line_no);
            fclose(f);
            return -1;
        }
        ++n;
    }
    if (ferror(f)) {
        perror("Error reading CSV");
        fclose(f);
        return -1;
    }
    fclose(f);
    if (!n) {
        fprintf(stderr, "No production records found.\n");
        return -1;
    }
    return n;
}

static int group_add(Group groups[], int *count, const char *name,
                     const Record *r)
{
    int i;
    for (i = 0; i < *count; ++i)
        if (strcmp(groups[i].name, name) == 0) break;
    if (i == *count) {
        if (*count == MAX_GROUPS) return 0;
        strcpy(groups[i].name, name);
        ++*count;
    }
    accumulate(&groups[i].t, r);
    return 1;
}

static const char *status(const Totals *t)
{
    return oee(t) < REVIEW_TARGET ? "REVIEW" : "ON TARGET";
}

static void print_report(FILE *out, const Totals *all,
                         const Group machines[], int nm,
                         const Group shifts[], int ns)
{
    int i, best = 0, worst = 0;

    fprintf(out, "=============================================================\n");
    fprintf(out, "           INDUSTRIAL PRODUCTION OEE ANALYZER\n");
    fprintf(out, "            SIMULATED MANUFACTURING PERFORMANCE\n");
    fprintf(out, "=============================================================\n\n");
    fprintf(out, "Records analyzed:        %d\n", all->records);
    fprintf(out, "Total units:             %ld\n", all->units);
    fprintf(out, "Good units:              %ld\n", all->good);
    fprintf(out, "Rejected units:          %ld\n", all->rejected);
    fprintf(out, "Total downtime:          %ld min\n", all->downtime);
    fprintf(out, "Availability:            %.2f%%\n", availability(all));
    fprintf(out, "Performance:             %.2f%%\n", performance(all));
    fprintf(out, "Quality (unit yield):    %.2f%%\n", percent(all->good, all->units));
    fprintf(out, "Quality (OEE factor):    %.2f%%\n", quality(all));
    fprintf(out, "OVERALL OEE:             %.2f%%\n\n", oee(all));

    fprintf(out, "MACHINE PERFORMANCE\n");
    fprintf(out, "%-10s %7s %7s %8s %7s %9s %s\n",
            "Machine", "Avail%", "Perf%", "Qual%", "OEE%", "Down(min)", "Status");
    fprintf(out, "-------------------------------------------------------------\n");
    for (i = 0; i < nm; ++i) {
        const Totals *t = &machines[i].t;
        fprintf(out, "%-10s %7.2f %7.2f %8.2f %7.2f %9ld %s\n",
                machines[i].name, availability(t), performance(t),
                quality(t), oee(t), t->downtime, status(t));
        if (oee(t) > oee(&machines[best].t)) best = i;
        if (oee(t) < oee(&machines[worst].t)) worst = i;
    }
    fprintf(out, "\nSHIFT PERFORMANCE\n");
    fprintf(out, "%-15s %9s %12s\n", "Shift", "OEE%", "Down(min)");
    for (i = 0; i < ns; ++i)
        fprintf(out, "%-15s %9.2f %12ld\n", shifts[i].name,
                oee(&shifts[i].t), shifts[i].t.downtime);

    fprintf(out, "\nBest machine:  %s (%.2f%% OEE)\n", machines[best].name,
            oee(&machines[best].t));
    fprintf(out, "Review first:  %s (%.2f%% OEE)\n", machines[worst].name,
            oee(&machines[worst].t));
    fprintf(out, "Review target: %.0f%% OEE (illustrative)\n", REVIEW_TARGET);
    fprintf(out, "\nAggregation: ideal good-production seconds / planned seconds.\n");
    fprintf(out, "The OEE quality factor is ideal-time weighted across cycle\n");
    fprintf(out, "times. Unit yield is reported separately. Zero-denominator\n");
    fprintf(out, "rates are displayed as 0.00%%. Not a real-time control system.\n");
}

static int write_csv(const Record records[], int n)
{
    FILE *out = fopen("oee_report.csv", "w");
    int i, ok;
    if (!out) { perror("Cannot write oee_report.csv"); return 0; }
    fprintf(out, "date,machine,shift,planned_min,downtime_min,run_min,ideal_cycle_sec,total_units,good_units,rejected_units,availability_pct,performance_pct,quality_pct,oee_pct,status\n");
    for (i = 0; i < n; ++i) {
        const Record *r = &records[i];
        Totals t = {0};
        accumulate(&t, r);
        fprintf(out, "%s,%s,%s,%ld,%ld,%ld,%.3f,%ld,%ld,%ld,%.2f,%.2f,%.2f,%.2f,%s\n",
                r->date, r->machine, r->shift, r->planned, r->downtime,
                r->planned - r->downtime, r->cycle, r->units, t.good,
                r->rejected, availability(&t), performance(&t), quality(&t),
                oee(&t), status(&t));
    }
    ok = !ferror(out);
    if (fclose(out) != 0) ok = 0;
    if (!ok) fprintf(stderr, "CSV output could not be completed.\n");
    return ok;
}

int main(void)
{
    static Record records[MAX_RECORDS];
    Group machines[MAX_GROUPS] = {0}, shifts[MAX_GROUPS] = {0};
    Totals all = {0};
    int count, i, nm = 0, ns = 0, ok;
    FILE *report;

    count = load_data(records);
    if (count < 0) return EXIT_FAILURE;
    for (i = 0; i < count; ++i) {
        const Record *r = &records[i];
        accumulate(&all, r);
        if (!group_add(machines, &nm, r->machine, r) ||
            !group_add(shifts, &ns, r->shift, r)) {
            fprintf(stderr, "Too many machine or shift groups.\n");
            return EXIT_FAILURE;
        }
    }

    print_report(stdout, &all, machines, nm, shifts, ns);
    if (!write_csv(records, count)) return EXIT_FAILURE;
    report = fopen("analysis_report.txt", "w");
    if (!report) { perror("Cannot write analysis_report.txt"); return EXIT_FAILURE; }
    print_report(report, &all, machines, nm, shifts, ns);
    ok = !ferror(report);
    if (fclose(report) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "Text report could not be completed.\n");
        return EXIT_FAILURE;
    }
    printf("\nSaved: oee_report.csv and analysis_report.txt\n");
    return EXIT_SUCCESS;
}
