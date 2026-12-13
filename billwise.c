/*
 * BillWise - Monthly Bill Tracker (C / Terminal edition)
 *
 * Records four utility bills per month, tracks payment status, compares a
 * month with the previous one, highlights the highest bill of the year and
 * warns when any bill jumps by more than 20%.
 *
 * Build (MSVC):   cl /nologo billwise.c
 * Build (gcc):    gcc billwise.c -o billwise
 * Data is stored in billwise_data.csv next to the current working directory.
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_RECORDS 2048
#define NUM_CATS 4
#define LINE_LEN 256
#define DATA_FILE "billwise_data.csv"
#define SPIKE_LIMIT 20.0

static const char *CAT_NAMES[NUM_CATS] = {
    "Electricity", "Water", "Gas", "Internet"
};

static const char *MONTH_NAMES[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

typedef struct {
    int year;
    int month;          /* 1..12 */
    int cat;            /* 0..NUM_CATS-1 */
    double amount;
    int paid;           /* 1 = paid, 0 = unpaid */
} Bill;

static Bill bills[MAX_RECORDS];
static int bill_count = 0;

/* ---------- input helpers ---------- */

static void prompt_line(const char *prompt, char *buf, size_t n)
{
    char *p;
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)n, stdin)) {
        printf("\nInput closed. Exiting.\n");
        exit(0);
    }
    p = buf + strcspn(buf, "\r\n");
    *p = '\0';
}

static int read_int(const char *prompt, int min, int max)
{
    char line[LINE_LEN];
    char *end;
    long value;

    for (;;) {
        prompt_line(prompt, line, sizeof(line));
        value = strtol(line, &end, 10);
        while (end != line && isspace((unsigned char)*end))
            end++;
        if (end != line && *end == '\0' && value >= min && value <= max)
            return (int)value;
        printf("  Please enter a whole number from %d to %d.\n", min, max);
    }
}

static double read_money(const char *prompt)
{
    char line[LINE_LEN];
    char *end;
    double value;

    for (;;) {
        prompt_line(prompt, line, sizeof(line));
        value = strtod(line, &end);
        while (end != line && isspace((unsigned char)*end))
            end++;
        if (end != line && *end == '\0' && value >= 0.0)
            return value;
        printf("  Please enter a non-negative amount.\n");
    }
}

static int read_yes_no(const char *prompt)
{
    char line[LINE_LEN];

    for (;;) {
        prompt_line(prompt, line, sizeof(line));
        if (line[0] == 'y' || line[0] == 'Y') return 1;
        if (line[0] == 'n' || line[0] == 'N') return 0;
        printf("  Please answer y or n.\n");
    }
}

/* ---------- data layer ---------- */

static void load_data(void)
{
    FILE *f = fopen(DATA_FILE, "r");
    Bill b;

    if (!f) return;
    while (bill_count < MAX_RECORDS &&
           fscanf(f, "%d,%d,%d,%lf,%d", &b.year, &b.month, &b.cat,
                  &b.amount, &b.paid) == 5) {
        if (b.year >= 2000 && b.year <= 2100 &&
            b.month >= 1 && b.month <= 12 &&
            b.cat >= 0 && b.cat < NUM_CATS &&
            b.amount >= 0.0) {
            b.paid = b.paid ? 1 : 0;
            bills[bill_count++] = b;
        }
    }
    fclose(f);
}

static void save_data(void)
{
    FILE *f = fopen(DATA_FILE, "w");
    int i;

    if (!f) {
        printf("ERROR: could not write %s\n", DATA_FILE);
        return;
    }
    for (i = 0; i < bill_count; i++) {
        fprintf(f, "%d,%d,%d,%.2f,%d\n",
                bills[i].year, bills[i].month, bills[i].cat,
                bills[i].amount, bills[i].paid);
    }
    fclose(f);
}

static int find_index(int year, int month, int cat)
{
    int i;
    for (i = 0; i < bill_count; i++) {
        if (bills[i].year == year && bills[i].month == month &&
            bills[i].cat == cat)
            return i;
    }
    return -1;
}

static int get_bill(int year, int month, int cat, Bill *out)
{
    int i = find_index(year, month, cat);
    if (i < 0) return 0;
    *out = bills[i];
    return 1;
}

static void upsert(int year, int month, int cat, double amount, int paid)
{
    int i = find_index(year, month, cat);
    if (i >= 0) {
        bills[i].amount = amount;
        bills[i].paid = paid;
        return;
    }
    if (bill_count >= MAX_RECORDS) {
        printf("ERROR: maximum number of records reached.\n");
        return;
    }
    bills[bill_count].year = year;
    bills[bill_count].month = month;
    bills[bill_count].cat = cat;
    bills[bill_count].amount = amount;
    bills[bill_count].paid = paid;
    bill_count++;
}

static void previous_month(int year, int month, int *py, int *pm)
{
    if (month == 1) {
        *py = year - 1;
        *pm = 12;
    } else {
        *py = year;
        *pm = month - 1;
    }
}

static int compare_bills(const void *a, const void *b)
{
    const Bill *x = (const Bill *)a;
    const Bill *y = (const Bill *)b;
    if (x->year != y->year) return x->year - y->year;
    if (x->month != y->month) return x->month - y->month;
    return x->cat - y->cat;
}

/* ---------- features ---------- */

static void add_month(void)
{
    int year, month, c, paid;
    double amount;

    printf("\n-- Add / edit bills for a month --\n");
    year = read_int("Year (2000-2100): ", 2000, 2100);
    month = read_int("Month (1-12): ", 1, 12);

    for (c = 0; c < NUM_CATS; c++) {
        printf("\n%s\n", CAT_NAMES[c]);
        amount = read_money("  Amount (Rs.): ");
        paid = read_yes_no("  Paid? (y/n): ");
        upsert(year, month, c, amount, paid);
    }
    save_data();
    printf("\nSaved bills for %s %d.\n", MONTH_NAMES[month - 1], year);
}

static void view_month(void)
{
    int year, month, c, found = 0, paid_count = 0;
    double total = 0.0;
    Bill b;

    printf("\n-- View a month --\n");
    year = read_int("Year (2000-2100): ", 2000, 2100);
    month = read_int("Month (1-12): ", 1, 12);

    printf("\n%-14s %12s   %s\n", "Category", "Amount", "Status");
    printf("-------------------------------------------\n");
    for (c = 0; c < NUM_CATS; c++) {
        if (get_bill(year, month, c, &b)) {
            printf("%-14s %12.2f   %s\n", CAT_NAMES[c], b.amount,
                   b.paid ? "PAID" : "UNPAID");
            total += b.amount;
            if (b.paid) paid_count++;
            found = 1;
        } else {
            printf("%-14s %12s   %s\n", CAT_NAMES[c], "-", "no record");
        }
    }
    printf("-------------------------------------------\n");
    if (found) {
        printf("%-14s %12.2f   %d/%d paid\n", "TOTAL", total,
               paid_count, NUM_CATS);
    } else {
        printf("No records for %s %d.\n", MONTH_NAMES[month - 1], year);
    }
}

static void compare_month(void)
{
    int year, month, py, pm, c, has_cur, has_prev;
    double cur_total = 0.0, prev_total = 0.0;
    Bill cur, prev;

    printf("\n-- Compare with previous month --\n");
    year = read_int("Year (2000-2100): ", 2000, 2100);
    month = read_int("Month (1-12): ", 1, 12);
    previous_month(year, month, &py, &pm);

    printf("\n%s %d  vs  %s %d\n", MONTH_NAMES[month - 1], year,
           MONTH_NAMES[pm - 1], py);
    printf("%-14s %10s %10s %10s %9s   %s\n",
           "Category", "This", "Last", "Change", "%", "Note");
    printf("-----------------------------------------------------------------------\n");

    for (c = 0; c < NUM_CATS; c++) {
        has_cur = get_bill(year, month, c, &cur);
        has_prev = get_bill(py, pm, c, &prev);
        if (has_cur) cur_total += cur.amount;
        if (has_prev) prev_total += prev.amount;

        if (!has_cur && !has_prev) {
            printf("%-14s %10s %10s %10s %9s   %s\n", CAT_NAMES[c],
                   "-", "-", "-", "-", "no data");
        } else if (!has_prev || prev.amount == 0.0) {
            printf("%-14s %10.2f %10s %10s %9s   %s\n", CAT_NAMES[c],
                   has_cur ? cur.amount : 0.0, "-", "-", "-",
                   "no baseline");
        } else {
            double now = has_cur ? cur.amount : 0.0;
            double diff = now - prev.amount;
            double pct = diff / prev.amount * 100.0;
            printf("%-14s %10.2f %10.2f %+10.2f %+8.1f%%   %s\n",
                   CAT_NAMES[c], now, prev.amount, diff, pct,
                   pct > SPIKE_LIMIT ? "SPIKE WARNING (>20%)" : "");
        }
    }

    printf("-----------------------------------------------------------------------\n");
    if (prev_total > 0.0) {
        double diff = cur_total - prev_total;
        double pct = diff / prev_total * 100.0;
        printf("%-14s %10.2f %10.2f %+10.2f %+8.1f%%   %s\n",
               "TOTAL", cur_total, prev_total, diff, pct,
               pct > SPIKE_LIMIT ? "SPIKE WARNING (>20%)" : "");
    } else {
        printf("%-14s %10.2f %10.2f\n", "TOTAL", cur_total, prev_total);
    }
}

static void year_summary(void)
{
    int year, i, months[12], month_count = 0, paid_count = 0;
    int top_cat = -1, top_month = -1;
    double total = 0.0, top = -1.0;

    printf("\n-- Yearly summary --\n");
    year = read_int("Year (2000-2100): ", 2000, 2100);

    for (i = 0; i < 12; i++) months[i] = 0;
    for (i = 0; i < bill_count; i++) {
        if (bills[i].year != year) continue;
        total += bills[i].amount;
        if (bills[i].paid) paid_count++;
        if (!months[bills[i].month - 1]) {
            months[bills[i].month - 1] = 1;
            month_count++;
        }
        if (bills[i].amount > top) {
            top = bills[i].amount;
            top_cat = bills[i].cat;
            top_month = bills[i].month;
        }
    }

    printf("\nYear: %d\n", year);
    printf("Total spend       : Rs. %.2f\n", total);
    printf("Monthly average   : Rs. %.2f (over %d month(s) with records)\n",
           month_count ? total / month_count : 0.0, month_count);
    printf("Bills paid        : %d of %d\n", paid_count, month_count * NUM_CATS);
    if (top_cat >= 0) {
        printf("Highest bill      : %s, %s - Rs. %.2f\n",
               CAT_NAMES[top_cat], MONTH_NAMES[top_month - 1], top);
    } else {
        printf("Highest bill      : no records for %d\n", year);
    }
}

static void view_all(void)
{
    int i;

    printf("\n-- All records (sorted by year, month, category) --\n");
    if (bill_count == 0) {
        printf("No records yet.\n");
        return;
    }
    qsort(bills, (size_t)bill_count, sizeof(bills[0]), compare_bills);
    printf("%-6s %-11s %-14s %12s   %s\n",
           "Year", "Month", "Category", "Amount", "Status");
    printf("--------------------------------------------------------\n");
    for (i = 0; i < bill_count; i++) {
        printf("%-6d %-11s %-14s %12.2f   %s\n",
               bills[i].year, MONTH_NAMES[bills[i].month - 1],
               CAT_NAMES[bills[i].cat], bills[i].amount,
               bills[i].paid ? "PAID" : "UNPAID");
    }
    save_data();
}

static void load_demo(void)
{
    /* Jan-May 2026. March totals Rs. 3600, April totals Rs. 5200,
       electricity jumps 1600 -> 2600 (+62.5%) to trigger the warning. */
    static const double demo[5][NUM_CATS] = {
        {1800, 400, 300,  800},   /* 3300 */
        {1700, 420, 320,  800},   /* 3240 */
        {1600, 500, 400, 1100},   /* 3600 */
        {2600, 600, 500, 1500},   /* 5200 */
        {2200, 620, 520, 1500}    /* 4840 */
    };
    int m, c;

    for (m = 0; m < 5; m++) {
        for (c = 0; c < NUM_CATS; c++) {
            upsert(2026, m + 1, c, demo[m][c],
                   !(m == 3 && c == 1));  /* one unpaid bill in April */
        }
    }
    save_data();
    printf("\nDemo data loaded: Jan-May 2026 (March Rs. 3600, April Rs. 5200).\n");
    printf("April electricity is +62.5%% - open 'Compare' to see the warning.\n");
}

static void clear_all(void)
{
    if (!read_yes_no("Delete ALL records? (y/n): ")) {
        printf("Cancelled.\n");
        return;
    }
    bill_count = 0;
    save_data();
    printf("All records cleared.\n");
}

/* ---------- main ---------- */

int main(void)
{
    int choice;

    printf("=================================================\n");
    printf(" BillWise - Monthly Bill Tracker (C / Terminal)\n");
    printf("=================================================\n");
    load_data();
    printf("Loaded %d record(s) from %s.\n", bill_count, DATA_FILE);

    for (;;) {
        printf("\n1. Add / edit bills for a month\n");
        printf("2. View a month\n");
        printf("3. Compare with previous month\n");
        printf("4. Yearly summary\n");
        printf("5. View all records\n");
        printf("6. Load demo data\n");
        printf("7. Clear all data\n");
        printf("0. Save & exit\n");

        choice = read_int("\nChoose an option: ", 0, 7);
        switch (choice) {
        case 0:
            save_data();
            printf("Saved. Goodbye!\n");
            return 0;
        case 1: add_month(); break;
        case 2: view_month(); break;
        case 3: compare_month(); break;
        case 4: year_summary(); break;
        case 5: view_all(); break;
        case 6: load_demo(); break;
        case 7: clear_all(); break;
        default: break;
        }
    }
}
