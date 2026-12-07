# College Scholarship Eligibility and Distribution System

A console-based C++ program that stores student academic and family-income data, checks eligibility using multiple criteria, calculates awards per scholarship type, and distributes scholarships in ranked order until the fund runs out. A final report is saved to `allocation_report.txt`.

## OOP Concepts Used

| Concept | Where |
|---|---|
| Inheritance | `MeritScholarship`, `NeedScholarship`, `SportsScholarship` inherit from `Scholarship` |
| Virtual functions | `eligibility()`, `amount()`, `priority()` in the base class |
| Function overriding | Each derived class overrides all three with `override` |
| Array of objects | `Student students[MAX_STUDENTS]`, `Allocation records[MAX_STUDENTS]`, `Scholarship* schemes[3]` |
| Exception handling | `InvalidRecordException` for bad marks, attendance, income, category, duplicate ID, etc. |
| File handling | Report written with `ofstream` to `allocation_report.txt` |
| Constant members | `const title`, `const baseAmount`, `const minMarks`, `const totalFund`, `const` getter functions |

## Classes

- **Student**: id, name, marks, attendance, family income, category, applied scholarship type, sports level. Validates data in its constructor and throws on invalid input.
- **Scholarship (base)**: abstract interface with virtual `eligibility()`, `amount()` and `priority()`.
- **MeritScholarship**, **NeedScholarship**, **SportsScholarship**: concrete rules (below).
- **FundManager**: holds the fund, ranks eligible students, allocates awards, writes and saves the report. Records are kept in a global `Student` array that rejects duplicate IDs.

## Scholarship Rules

| Type | Eligibility | Award | Ranking score |
|---|---|---|---|
| Merit | Marks >= 85% and attendance >= 75% | Rs. 25,000 + Rs. 1,000 per mark above 85 | 0.7 x marks + 0.3 x attendance |
| Need-Based | Income <= Rs. 3,00,000, marks >= 50%, attendance >= 75% | Rs. 30,000 x income factor (up to 1.5) x category factor (SC/ST 1.15, OBC/EWS 1.10) | 0.7 x need score + 0.3 x marks |
| Sports Quota | Sports level 1-3, marks >= 40%, attendance >= 65% | Rs. 15,000 x sports level (District 1, State 2, National 3) | 25 x level + 0.25 x marks |

## How Allocation Works

1. Each student is checked against the rule of the scholarship they applied for.
2. Eligible students get an award amount and a priority score.
3. All eligible students are ranked by priority (highest first).
4. Going down the ranked list, an award is given if the remaining fund covers it. Otherwise the student is marked "NOT AWARDED (insufficient fund)".
5. The report is printed on screen and saved to `allocation_report.txt`.

## Build and Run

```bash
g++ -std=c++11 -o scholarship_system scholarship_system.cpp
./scholarship_system
```

On Windows: `scholarship_system.exe`

## Menu

```
1. Add student record
2. Load sample records
3. Display all students
4. Run allocation and save report
0. Exit
```

Quick demo: choose `2` (load sample data, which includes some invalid records to show exception handling), then `4` and enter a fund such as `250000`.

## Sample Output (fund = Rs. 2,50,000)

```
Rank  ID     Name              Type           Priority  Award (Rs.)  Status
1     101    Aarav Sharma      Merit             93.75     34500.00  AWARDED
2     108    Neha Rathore      Sports Quota      92.00     45000.00  AWARDED
3     102    Diya Verma        Merit             87.10     28000.00  AWARDED
4     106    Pooja Yadav       Need-Based        66.40     44550.00  AWARDED
5     104    Kavya Singh       Need-Based        63.60     44850.00  AWARDED
6     109    Vikram Chauhan    Sports Quota      63.00     30000.00  AWARDED
7     105    Manish Gupta      Need-Based        31.32            -  NOT AWARDED (insufficient fund)
```

## Invalid Record Handling

Records are rejected with a clear message (and listed in the report) when:
- marks or attendance are outside 0-100
- family income is negative
- name is empty or the category is unknown
- the student ID is not positive or is a duplicate
- a sports applicant has no sports level

## Files

- `scholarship_system.cpp` - complete source code
- `README.md` - this file
- `allocation_report.txt` - generated report
