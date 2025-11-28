#include <iostream>
#include <deque>
#include <vector>
#include <string>
#include <iomanip>
#include <map>
#include <fstream>
#include <sstream>
#include <set>
using namespace std;

struct Reading {
    std::string consumer;
    std::string date; // YYYY-MM-DD
    double units;
    std::string type; // "commercial" or "domestic"
    double amount; // bill amount for this reading
    Reading(const std::string& c, const std::string& d, double u, const std::string& t, double a) : consumer(c), date(d), units(u), type(t), amount(a) {}
};

string getMonth(const string& date) {
    if (date.size() >= 7) return date.substr(0, 7);
    return "unknown";
}

class ElectricityBillTracker {
    deque<Reading> windowReadings;
    vector<Reading> allReadings;
    set<string> dateSet; // for validation
    int windowSize;
    double peakRate;
    double offPeakRate;
    double slabLimit;
    double windowSum;
    map<string, bool> monthPaid; // month (YYYY-MM) -> paid status
public:
    ElectricityBillTracker(int windowSize, double peakRate, double offPeakRate, double slabLimit)
        : windowSize(windowSize), peakRate(peakRate), offPeakRate(offPeakRate), slabLimit(slabLimit), windowSum(0.0) {}

    bool addReading(const string& consumer, const string& date, double reading, const string& type, double amount = -1) {
        if (reading < 0) {
            cout << "Error: Negative readings are not allowed.\n";
            return false;
        }
        if (dateSet.count(date)) {
            cout << "Error: Duplicate date entry.\n";
            return false;
        }
        double bill = amount;
        if (bill < 0) {
            // Calculate bill if not provided
            if (type == "commercial") bill = reading * peakRate;
            else bill = reading * offPeakRate;
        }
        Reading r(consumer, date, reading, type, bill);
        windowReadings.push_back(r);
        allReadings.push_back(r);
        dateSet.insert(date);
        windowSum += reading;
        if (windowReadings.size() > windowSize) {
            windowSum -= windowReadings.front().units;
            windowReadings.pop_front();
        }
        return true;
    }

    double calculateBill(const vector<Reading>& readings) const {
        double peakUnits = 0, offPeakUnits = 0;
        for (const auto& r : readings) {
            if (r.type == "peak") peakUnits += r.units;
            else offPeakUnits += r.units;
        }
        return peakUnits * peakRate + offPeakUnits * offPeakRate;
    }

    double getWindowBill() const {
        vector<Reading> win(windowReadings.begin(), windowReadings.end());
        return calculateBill(win);
    }

    double getAllTimeBill() const {
        return calculateBill(allReadings);
    }

    void printWindowReadings() const {
        cout << "Current window readings:\n";
        cout << left << setw(12) << "Date" << setw(10) << "Units" << "Type" << endl;
        for (const auto& r : windowReadings) {
            cout << left << setw(12) << r.date << setw(10) << r.units << (r.type == "peak" ? "Peak" : "Off-Peak") << endl;
        }
    }

    map<string, double> getMonthlyUsage() const {
        map<string, double> monthUsage;
        for (const auto& r : allReadings) {
            string month = getMonth(r.date);
            monthUsage[month] += r.units;
        }
        return monthUsage;
    }

    map<string, double> getMonthlyBills() const {
        map<string, vector<Reading>> months;
        for (const auto& r : allReadings) {
            string month = getMonth(r.date);
            months[month].push_back(r);
        }
        map<string, double> monthBills;
        for (const auto& kv : months) {
            monthBills[kv.first] = calculateBill(kv.second);
        }
        return monthBills;
    }

    void printMonthlyBreakdown() const {
        auto monthUsage = getMonthlyUsage();
        auto monthBills = getMonthlyBills();
        cout << "\n--- Monthly Bill Breakdown ---\n";
        cout << left << setw(10) << "Month" << setw(12) << "Usage" << setw(12) << "Bill" << "Paid" << endl;
        for (const auto& kv : monthUsage) {
            string paidStr = "No";
            auto it = monthPaid.find(kv.first);
            if (it != monthPaid.end() && it->second) paidStr = "Yes";
            cout << left << setw(10) << kv.first << setw(12) << kv.second << setw(12) << monthBills[kv.first] << paidStr << endl;
        }
        cout << "-----------------------------\n";
    }

    void printSummary() const {
        double windowTotal = 0.0, allTotal = 0.0;
        for (const auto& r : windowReadings) windowTotal += r.units;
        for (const auto& r : allReadings) allTotal += r.units;
        cout << "\n--- Summary Report ---\n";
        cout << "Window size: " << windowSize << endl;
        cout << "Window total usage: " << windowTotal << " units\n";
        cout << "Window bill: " << getWindowBill() << endl;
        cout << "All-time total usage: " << allTotal << " units\n";
        cout << "All-time bill: " << getAllTimeBill() << endl;
        cout << "Average usage (window): " << (windowReadings.empty() ? 0 : windowTotal / windowReadings.size()) << endl;
        cout << "Average usage (all-time): " << (allReadings.empty() ? 0 : allTotal / allReadings.size()) << endl;
        printMonthlyBreakdown();
        double outstanding = getOutstandingAmount();
        cout << "Outstanding (unpaid) amount: " << outstanding << endl;
        cout << "----------------------\n";
    }

    double getOutstandingAmount() const {
        double total = 0.0;
        auto monthBills = getMonthlyBills();
        for (const auto& kv : monthBills) {
            auto it = monthPaid.find(kv.first);
            if (!(it != monthPaid.end() && it->second)) {
                total += kv.second;
            }
        }
        return total;
    }

    void markMonthPaid(const string& month) {
        auto monthBills = getMonthlyBills();
        if (monthBills.find(month) == monthBills.end()) {
            cout << "No bill for month " << month << ".\n";
            return;
        }
        monthPaid[month] = true;
        cout << "Marked " << month << " as paid.\n";
    }

    void markMonthUnpaid(const string& month) {
        auto monthBills = getMonthlyBills();
        if (monthBills.find(month) == monthBills.end()) {
            cout << "No bill for month " << month << ".\n";
            return;
        }
        monthPaid[month] = false;
        cout << "Marked " << month << " as unpaid.\n";
    }

    bool exportToCSV(const string& filename) const {
        ofstream fout(filename);
        if (!fout) return false;
        fout << "consumer,date,units,type,amount\n";
        for (const auto& r : allReadings) {
            fout << r.consumer << "," << r.date << "," << r.units << "," << r.type << "," << r.amount << "\n";
        }
        fout.close();
        return true;
    }

    bool exportPaymentsToCSV(const string& filename) const {
        ofstream fout(filename);
        if (!fout) return false;
        fout << "month,usage,bill,paid\n";
        auto monthUsage = getMonthlyUsage();
        auto monthBills = getMonthlyBills();
        for (const auto& kv : monthUsage) {
            string paidStr = "No";
            auto it = monthPaid.find(kv.first);
            if (it != monthPaid.end() && it->second) paidStr = "Yes";
            fout << kv.first << "," << kv.second << "," << monthBills[kv.first] << "," << paidStr << "\n";
        }
        fout.close();
        return true;
    }

    bool importFromCSV(const string& filename) {
        ifstream fin(filename);
        if (!fin) return false;
        string line;
        getline(fin, line); // skip header
        while (getline(fin, line)) {
            stringstream ss(line);
            string consumer, date, unitsStr, type, amountStr;
            if (!getline(ss, consumer, ',')) consumer = "";
            if (!getline(ss, date, ',')) continue;
            if (!getline(ss, unitsStr, ',')) continue;
            if (!getline(ss, type, ',')) type = "domestic";
            if (!getline(ss, amountStr, ',')) amountStr = "-1";
            double units = stod(unitsStr);
            double amount = stod(amountStr);
            addReading(consumer, date, units, type, amount);
        }
        fin.close();
        return true;
    }
};

void printMenu() {
    cout << "\nMenu:\n";
    cout << "1. Add reading\n";
    cout << "2. Print window readings\n";
    cout << "3. Print summary report\n";
    cout << "4. Import readings from CSV\n";
    cout << "5. Export readings to CSV\n";
    cout << "6. Mark month as paid\n";
    cout << "7. Mark month as unpaid\n";
    cout << "8. Export payment status to CSV\n";
    cout << "9. Exit\n";
}

int main() {
    int windowSize;
    double peakRate, offPeakRate, slabLimit;
    cout << "Enter sliding window size (e.g., 5 for last 5 days): ";
    cin >> windowSize;
    cout << "Enter peak rate per unit (e.g., 12): ";
    cin >> peakRate;
    cout << "Enter off-peak rate per unit (e.g., 7.5): ";
    cin >> offPeakRate;
    cout << "Enter slab limit (e.g., 100): ";
    cin >> slabLimit;
    cin.ignore(); // clear newline

    ElectricityBillTracker tracker(windowSize, peakRate, offPeakRate, slabLimit);
    int choice;
    while (true) {
        printMenu();
        cout << "Enter choice: ";
        cin >> choice;
        cin.ignore();
        if (choice == 1) {
            string consumer, date, type;
            double reading;
            cout << "Enter consumer name: ";
            getline(cin, consumer);
            cout << "Enter date (YYYY-MM-DD): ";
            getline(cin, date);
            cout << "Enter reading (units): ";
            cin >> reading;
            cin.ignore();
            cout << "Enter type (commercial/domestic): ";
            getline(cin, type);
            if (type != "commercial" && type != "domestic") type = "domestic";
            tracker.addReading(consumer, date, reading, type);
        } else if (choice == 2) {
            tracker.printWindowReadings();
        } else if (choice == 3) {
            tracker.printSummary();
        } else if (choice == 4) {
            string filename;
            cout << "Enter CSV filename to import: ";
            getline(cin, filename);
            if (tracker.importFromCSV(filename))
                cout << "Import successful.\n";
            else
                cout << "Import failed.\n";
        } else if (choice == 5) {
            string filename;
            cout << "Enter CSV filename to export: ";
            getline(cin, filename);
            if (tracker.exportToCSV(filename))
                cout << "Export successful.\n";
            else
                cout << "Export failed.\n";
        } else if (choice == 6) {
            string month;
            cout << "Enter month to mark as paid (YYYY-MM): ";
            getline(cin, month);
            tracker.markMonthPaid(month);
        } else if (choice == 7) {
            string month;
            cout << "Enter month to mark as unpaid (YYYY-MM): ";
            getline(cin, month);
            tracker.markMonthUnpaid(month);
        } else if (choice == 8) {
            string filename;
            cout << "Enter CSV filename to export payment status: ";
            getline(cin, filename);
            if (tracker.exportPaymentsToCSV(filename))
                cout << "Export successful.\n";
            else
                cout << "Export failed.\n";
        } else if (choice == 9) {
            cout << "Exiting.\n";
            break;
        } else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}
