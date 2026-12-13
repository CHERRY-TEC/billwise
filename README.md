# BillWise — Monthly Bill Tracker

A small, dependency-free bill tracker with four utility bills per month:
electricity, water, gas and internet. Two editions of the same idea:

- **`billwise.c`** — terminal (C) edition — the primary project
- **`index.html`** — browser edition (HTML + CSS + JavaScript)

## Team

| Name | Roll number |
| --- | --- |
| Kunta Sharanya | 26MVCSER0050 |
| Moode Madhavi | 26MVCSER0056 |
| Singireddy Charishma | 26MVCSER0082 |

Built for the **Python Programming for the AI Era Hackathon** at Malla Reddy Technical Campus.

## Features

1. **Record bills** — electricity, water, gas and internet for any month.
2. **Paid / Unpaid** — set while saving; viewable in every table.
3. **Compare months** — this month vs last month with Rs. and % change per category.
4. **Highest bill of the year** — plus total spend, monthly average and paid count.
5. **Spike warning** — flags any bill that rises by more than 20% vs the previous month.
6. **Demo data** — five months (Jan–May 2026) with a >20% electricity spike.

## Build and run (terminal edition)

Windows with Visual Studio Build Tools:

```
build.bat
billwise.exe
```

Or with gcc / MinGW on any platform:

```
gcc billwise.c -o billwise
./billwise
```

The program is menu-driven. Data persists in `billwise_data.csv` in the
current working directory (git-ignored). Choose **6. Load demo data** first
if you want to see the March → April spike immediately.

### Menu

```
1. Add / edit bills for a month
2. View a month
3. Compare with previous month
4. Yearly summary
5. View all records
6. Load demo data
7. Clear all data
0. Save & exit
```

## Browser edition

Open `index.html` in any modern browser. No build step, no server required.
Data is stored locally in the browser via `localStorage`.

## Files

- `billwise.c` — complete C terminal app
- `build.bat` — Windows build helper
- `index.html` — browser app (HTML + CSS + JavaScript)
- `LINKEDIN_POST.md` — ready-to-post LinkedIn announcement
