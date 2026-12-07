#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <limits>
#include <cstdio>
using namespace std;

const int MAXS = 100;
const double LIMIT = 300000;
enum Type { MERIT, NEED, SPORTS };
const string TN[3] = {"Merit", "Need-Based", "Sports Quota"};

struct InvalidRecord : runtime_error {
    InvalidRecord(const string &m) : runtime_error(m) {}
};

string f2(double v) { char b[32]; snprintf(b, 32, "%.2f", v); return b; }

class Student {
    int id = 0, level = 0;
    string name, cat = "General";
    double marks = 0, att = 0, income = 0;
    Type type = MERIT;
public:
    Student() {}
    Student(int i, string n, double m, double a, double inc, string c, Type t, int l)
        : id(i), level(l), name(n), cat(c), marks(m), att(a), income(inc), type(t) {
        string s = " for ID " + to_string(i);
        const string C[] = {"General", "OBC", "SC", "ST", "EWS"};
        if (i <= 0) throw InvalidRecord("Student ID must be positive (got " + to_string(i) + ")");
        if (n.empty()) throw InvalidRecord("Name is empty" + s);
        if (m < 0 || m > 100) throw InvalidRecord("Marks out of range 0-100" + s);
        if (a < 0 || a > 100) throw InvalidRecord("Attendance out of range 0-100" + s);
        if (inc < 0) throw InvalidRecord("Family income cannot be negative" + s);
        if (find(C, C + 5, c) == C + 5) throw InvalidRecord("Unknown category '" + c + "'" + s);
        if (l < 0 || l > 3) throw InvalidRecord("Sports level must be 0-3" + s);
        if (t == SPORTS && l == 0) throw InvalidRecord("Sports applicant needs sports level 1-3" + s);
    }
    int getId() const { return id; }
    int getLevel() const { return level; }
    string getName() const { return name; }
    string getCat() const { return cat; }
    double getMarks() const { return marks; }
    double getAtt() const { return att; }
    double getIncome() const { return income; }
    Type getType() const { return type; }
};

class Scholarship {
protected:
    const string title;
    const double base;
public:
    Scholarship(string t, double b) : title(t), base(b) {}
    virtual ~Scholarship() {}
    virtual bool eligibility(const Student &s) const = 0;
    virtual double amount(const Student &s) const = 0;
    virtual double priority(const Student &s) const = 0;
};

class MeritScholarship : public Scholarship {
public:
    MeritScholarship() : Scholarship("Merit Scholarship", 25000) {}
    bool eligibility(const Student &s) const override { return s.getMarks() >= 85 && s.getAtt() >= 75; }
    double amount(const Student &s) const override { return base + (s.getMarks() - 85) * 1000; }
    double priority(const Student &s) const override { return s.getMarks() * 0.7 + s.getAtt() * 0.3; }
};

class NeedScholarship : public Scholarship {
public:
    NeedScholarship() : Scholarship("Need-Based Scholarship", 30000) {}
    bool eligibility(const Student &s) const override {
        return s.getIncome() <= LIMIT && s.getMarks() >= 50 && s.getAtt() >= 75;
    }
    double amount(const Student &s) const override {
        string c = s.getCat();
        double cf = (c == "SC" || c == "ST") ? 1.15 : (c == "OBC" || c == "EWS") ? 1.10 : 1.0;
        return base * (1 + (LIMIT - s.getIncome()) / LIMIT * 0.5) * cf;
    }
    double priority(const Student &s) const override {
        return (LIMIT - s.getIncome()) / LIMIT * 70 + s.getMarks() * 0.3;
    }
};

class SportsScholarship : public Scholarship {
public:
    SportsScholarship() : Scholarship("Sports Quota Scholarship", 15000) {}
    bool eligibility(const Student &s) const override {
        return s.getLevel() >= 1 && s.getMarks() >= 40 && s.getAtt() >= 65;
    }
    double amount(const Student &s) const override { return base * s.getLevel(); }
    double priority(const Student &s) const override { return s.getLevel() * 25.0 + s.getMarks() * 0.25; }
};

enum Status { AWARDED, NOT_ELIGIBLE, FUND_SHORT, PENDING };

struct Allocation {
    int idx = -1, rank = 0;
    double amount = 0, priority = 0;
    Status status = NOT_ELIGIBLE;
};

class FundManager {
    const double fund;
    double remaining;
    vector<Allocation> rec;
public:
    vector<string> invalid;
    FundManager(double f) : fund(f), remaining(f) {
        if (f <= 0) throw InvalidRecord("Fund must be greater than zero");
    }

    void allocate(const Student st[], int n, Scholarship *const sch[]) {
        for (int i = 0; i < n; i++) {
            Allocation a;
            a.idx = i;
            const Scholarship *s = sch[st[i].getType()];
            if (s->eligibility(st[i])) {
                a.amount = s->amount(st[i]);
                a.priority = s->priority(st[i]);
                a.status = PENDING;
            }
            rec.push_back(a);
        }
        stable_sort(rec.begin(), rec.end(), [&](const Allocation &x, const Allocation &y) {
            bool xe = x.status == PENDING, ye = y.status == PENDING;
            if (xe != ye) return xe;
            if (!xe) return st[x.idx].getId() < st[y.idx].getId();
            return x.priority > y.priority;
        });
        int r = 1;
        for (auto &a : rec) {
            if (a.status != PENDING) continue;
            a.rank = r++;
            if (a.amount <= remaining) { remaining -= a.amount; a.status = AWARDED; }
            else a.status = FUND_SHORT;
        }
    }

    void report(ostream &o, const Student st[]) const {
        string E(78, '='), L(78, '-');
        o << E << "\n                 COLLEGE SCHOLARSHIP ALLOCATION REPORT\n" << E << "\n"
          << "Total Fund      : Rs. " << f2(fund) << "\n\n"
          << left << setw(6) << "Rank" << setw(7) << "ID" << setw(18) << "Name" << setw(14) << "Type"
          << right << setw(9) << "Priority" << setw(13) << "Award (Rs.)" << "  " << left << "Status\n" << L << "\n";
        double total = 0;
        int given = 0;
        for (const auto &a : rec) {
            const Student &s = st[a.idx];
            bool ok = a.status == AWARDED;
            if (ok) { total += a.amount; given++; }
            o << left << setw(6) << (a.rank ? to_string(a.rank) : "-") << setw(7) << s.getId()
              << setw(18) << s.getName() << setw(14) << TN[s.getType()] << right
              << setw(9) << (a.rank ? f2(a.priority) : "-") << setw(13) << (ok ? f2(a.amount) : "-")
              << "  " << left
              << (ok ? "AWARDED" : a.status == FUND_SHORT ? "NOT AWARDED (insufficient fund)" : "NOT ELIGIBLE") << "\n";
        }
        o << L << "\nStudents processed : " << rec.size() << "\nAwards given       : " << given
          << "\nTotal distributed  : Rs. " << f2(total) << "\nFund remaining     : Rs. " << f2(remaining) << "\n";
        if (!invalid.empty()) {
            o << "\nInvalid records rejected (" << invalid.size() << "):\n";
            for (const auto &m : invalid) o << "  - " << m << "\n";
        }
        o << E << "\n";
    }

    void save(const string &file, const Student st[]) const {
        ofstream out(file);
        if (!out) throw runtime_error("Cannot open file '" + file + "' for writing");
        report(out, st);
    }
};

Student students[MAXS];
int cnt = 0;
vector<string> rejected;

void addStudent(int id, string name, double m, double a, double inc, string cat, Type t, int l) {
    try {
        Student s(id, name, m, a, inc, cat, t, l);
        if (cnt >= MAXS) throw InvalidRecord("Student list is full");
        for (int i = 0; i < cnt; i++)
            if (students[i].getId() == id) throw InvalidRecord("Duplicate student ID " + to_string(id));
        students[cnt++] = s;
    } catch (const InvalidRecord &e) {
        rejected.push_back(e.what());
        cout << "  [Rejected] " << e.what() << "\n";
    }
}

void loadSample() {
    struct R { int id; const char *n; double m, a, inc; const char *c; Type t; int l; };
    const R d[] = {
        {101, "Aarav Sharma", 94.5, 92, 450000, "General", MERIT, 0},
        {102, "Diya Verma", 88, 85, 520000, "OBC", MERIT, 0},
        {103, "Rohan Meena", 91.2, 70, 380000, "ST", MERIT, 0},
        {104, "Kavya Singh", 72, 88, 120000, "SC", NEED, 0},
        {105, "Manish Gupta", 65.5, 80, 250000, "General", NEED, 0},
        {106, "Pooja Yadav", 58, 90, 90000, "OBC", NEED, 0},
        {107, "Imran Khan", 55, 78, 410000, "General", NEED, 0},
        {108, "Neha Rathore", 68, 82, 300000, "EWS", SPORTS, 3},
        {109, "Vikram Chauhan", 52, 70, 600000, "General", SPORTS, 2},
        {110, "Sneha Joshi", 45, 60, 200000, "OBC", SPORTS, 1},
        {111, "Arjun Patel", 120, 90, 150000, "General", MERIT, 0},
        {112, "Riya Saini", 80, 85, -5000, "SC", NEED, 0},
        {113, "", 75, 85, 100000, "General", NEED, 0},
        {101, "Duplicate Rec", 80, 85, 100000, "General", NEED, 0}};
    cout << "Loading sample records...\n";
    for (const R &r : d) addStudent(r.id, r.n, r.m, r.a, r.inc, r.c, r.t, r.l);
    cout << "Sample load complete. Records stored: " << cnt << "\n";
}

void addInteractive() {
    int id, t, l;
    double m, a, inc;
    string name, cat;
    cout << "Student ID: "; cin >> id;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Name: "; getline(cin, name);
    cout << "Marks (%): "; cin >> m;
    cout << "Attendance (%): "; cin >> a;
    cout << "Annual family income (Rs.): "; cin >> inc;
    cout << "Category (General/OBC/SC/ST/EWS): "; cin >> cat;
    cout << "Apply for (1=Merit, 2=Need-Based, 3=Sports): "; cin >> t;
    cout << "Sports level (0=None, 1=District, 2=State, 3=National): "; cin >> l;
    if (cin.fail()) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Invalid number entered.\n"; return; }
    if (t < 1 || t > 3) { cout << "  [Rejected] Invalid scholarship type choice.\n"; return; }
    addStudent(id, name, m, a, inc, cat, Type(t - 1), l);
}

void showAll() {
    if (!cnt) { cout << "No student records available.\n"; return; }
    cout << left << setw(6) << "ID" << setw(18) << "Name" << right << setw(8) << "Marks%" << setw(8) << "Att%"
         << setw(12) << "Income" << "  " << left << setw(9) << "Category" << setw(14) << "Applies For" << "Sport\n"
         << string(82, '-') << "\n";
    for (int i = 0; i < cnt; i++) {
        const Student &s = students[i];
        cout << left << setw(6) << s.getId() << setw(18) << s.getName() << right << fixed << setprecision(1)
             << setw(8) << s.getMarks() << setw(8) << s.getAtt() << setw(12) << setprecision(0) << s.getIncome()
             << "  " << left << setw(9) << s.getCat() << setw(14) << TN[s.getType()] << "L" << s.getLevel() << "\n";
    }
}

void runAllocation() {
    if (!cnt) { cout << "No student records. Add or load records first.\n"; return; }
    double fund;
    cout << "Enter total scholarship fund (Rs.): ";
    if (!(cin >> fund)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Invalid fund amount.\n"; return; }
    Scholarship *sch[3] = {new MeritScholarship, new NeedScholarship, new SportsScholarship};
    try {
        FundManager fm(fund);
        fm.invalid = rejected;
        fm.allocate(students, cnt, sch);
        cout << "\n";
        fm.report(cout, students);
        fm.save("allocation_report.txt", students);
        cout << "\nReport saved to allocation_report.txt\n";
    } catch (const exception &e) {
        cout << "Error: " << e.what() << "\n";
    }
    for (auto p : sch) delete p;
}

int main() {
    int ch = -1;
    do {
        cout << "\n===== College Scholarship System =====\n1. Add student record\n2. Load sample records\n"
             << "3. Display all students\n4. Run allocation and save report\n0. Exit\nChoice: ";
        if (!(cin >> ch)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); ch = -1; }
        switch (ch) {
        case 1: addInteractive(); break;
        case 2: loadSample(); break;
        case 3: showAll(); break;
        case 4: runAllocation(); break;
        case 0: cout << "Goodbye.\n"; break;
        default: cout << "Invalid choice.\n";
        }
    } while (ch != 0);
}
