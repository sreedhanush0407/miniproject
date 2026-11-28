#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Educational sample rates only.
// These are NOT actual cloud-provider prices.

constexpr double CPU_RATE = 0.05;
constexpr double MEMORY_RATE = 0.01;
constexpr double STORAGE_RATE = 0.0005;

constexpr double REFERENCE_CORES = 4.0;
constexpr double REFERENCE_MEMORY_GB = 16.0;

constexpr double CPU_ALERT = 85.0;
constexpr double MEMORY_ALERT = 90.0;


// ================= WORKLOAD CLASS =================

class Workload {

private:

    int id_;
    string name_;

    double cpu_;
    double memory_;
    double storage_;
    double hours_;
    double budget_;

public:

    Workload(
        int id,
        const string& name,
        double cpu,
        double memory,
        double storage,
        double hours,
        double budget
    )
        : id_(id),
          name_(name),
          cpu_(cpu),
          memory_(memory),
          storage_(storage),
          hours_(hours),
          budget_(budget)
    {

        if (id_ <= 0)
            throw invalid_argument("ID must be positive.");

        if (name_.empty())
            throw invalid_argument("Name cannot be empty.");

        if (cpu_ < 0 || cpu_ > 100)
            throw invalid_argument("CPU must be 0-100%.");

        if (memory_ < 0 || memory_ > 100)
            throw invalid_argument("Memory must be 0-100%.");

        if (storage_ < 0 || hours_ < 0 || budget_ < 0)
            throw invalid_argument(
                "Storage, hours and budget cannot be negative."
            );
    }


    // GETTER FUNCTIONS

    int id() const {
        return id_;
    }

    const string& name() const {
        return name_;
    }

    double cpu() const {
        return cpu_;
    }

    double memory() const {
        return memory_;
    }

    double storage() const {
        return storage_;
    }

    double hours() const {
        return hours_;
    }

    double budget() const {
        return budget_;
    }


    // COST CALCULATION

    double estimatedCost() const {

        const double usedCores =
            REFERENCE_CORES * cpu_ / 100.0;

        const double usedMemory =
            REFERENCE_MEMORY_GB * memory_ / 100.0;

        return (
            usedCores * CPU_RATE +
            usedMemory * MEMORY_RATE +
            storage_ * STORAGE_RATE
        ) * hours_;
    }


    // ANOMALY DETECTION

    vector<string> anomalyReasons() const {

        vector<string> reasons;

        if (cpu_ >= CPU_ALERT)
            reasons.push_back("High CPU");

        if (memory_ >= MEMORY_ALERT)
            reasons.push_back("High memory");

        if (estimatedCost() > budget_)
            reasons.push_back("Over budget");

        return reasons;
    }


    bool hasAnomaly() const {

        return !anomalyReasons().empty();
    }

};


// ================= ANALYZER CLASS =================

class Analyzer {

private:

    map<int, Workload> workloads_;

public:


    // FUNCTION OVERLOADING - FIRST VERSION

    void addWorkload(const Workload& workload) {

        auto result = workloads_.emplace(
            workload.id(),
            workload
        );

        if (!result.second)
            throw runtime_error(
                "That workload ID already exists."
            );
    }


    // FUNCTION OVERLOADING - SECOND VERSION

    void addWorkload(
        int id,
        const string& name,
        double cpu,
        double memory,
        double storage,
        double hours,
        double budget
    ) {

        addWorkload(
            Workload(
                id,
                name,
                cpu,
                memory,
                storage,
                hours,
                budget
            )
        );
    }


    // DELETE WORKLOAD

    bool removeWorkload(int id) {

        return workloads_.erase(id) > 0;
    }


    // MAP TO VECTOR CONVERSION

    vector<Workload> toVector() const {

        vector<Workload> result;

        for (const auto& pair : workloads_)
            result.push_back(pair.second);

        return result;
    }


    // DISPLAY COMPLETE REPORT

    void displayReport() const {

        const auto items = toVector();

        if (items.empty()) {

            cout << "\nNo workload records found.\n";

            return;
        }

        cout << fixed << setprecision(2);

        cout << "\n================ CLOUD WORKLOAD REPORT ================\n";

        cout
            << left << setw(6) << "ID"
            << setw(19) << "WORKLOAD"
            << right << setw(9) << "CPU%"
            << setw(10) << "MEM%"
            << setw(13) << "COST(Rs)"
            << "  STATUS\n";

        cout << string(78, '-') << '\n';


        for (const auto& w : items) {

            cout
                << left << setw(6) << w.id()
                << setw(19) << w.name()
                << right << setw(9) << w.cpu()
                << setw(10) << w.memory()
                << setw(13) << w.estimatedCost()
                << "  "
                << (w.hasAnomaly() ? "ANOMALY" : "NORMAL")
                << '\n';

            for (const auto& reason : w.anomalyReasons()) {

                cout << "       -> " << reason << '\n';
            }
        }


        // ACCUMULATE ALGORITHM

        const double total = accumulate(
            items.begin(),
            items.end(),
            0.0,

            [](double sum, const Workload& w) {

                return sum + w.estimatedCost();
            }
        );


        // FIND_IF ALGORITHM

        const auto firstHighCpu = find_if(
            items.begin(),
            items.end(),

            [](const Workload& w) {

                return w.cpu() >= CPU_ALERT;
            }
        );


        // COUNT_IF ALGORITHM

        const auto anomalyCount = count_if(
            items.begin(),
            items.end(),

            [](const Workload& w) {

                return w.hasAnomaly();
            }
        );


        // AVERAGE CPU CALCULATION

        const double averageCpu = accumulate(
            items.begin(),
            items.end(),
            0.0,

            [](double sum, const Workload& w) {

                return sum + w.cpu();
            }
        ) / items.size();


        cout << string(78, '-') << '\n';

        cout
            << "Total estimated cost : Rs "
            << total << '\n';

        cout
            << "Workloads analyzed   : "
            << items.size() << '\n';

        cout
            << "Anomalies detected   : "
            << anomalyCount << '\n';

        cout
            << "Average CPU usage    : "
            << averageCpu << "%\n";


        if (firstHighCpu != items.end()) {

            cout
                << "First high-CPU app   : "
                << firstHighCpu->name()
                << '\n';
        }
    }


    // SORT WORKLOADS BY COST

    void sortByCost() const {

        auto items = toVector();

        sort(
            items.begin(),
            items.end(),

            [](const Workload& a, const Workload& b) {

                return a.estimatedCost() >
                       b.estimatedCost();
            }
        );


        cout << fixed << setprecision(2);

        cout
            << "\n--- Workloads sorted by estimated cost (high to low) ---\n";

        for (const auto& w : items) {

            cout
                << left << setw(20) << w.name()
                << " Rs "
                << w.estimatedCost()
                << '\n';
        }
    }


    // SEARCH WORKLOAD

    void searchByName(const string& keyword) const {

        bool found = false;

        for (const auto& pair : workloads_) {

            const Workload& w = pair.second;

            if (w.name().find(keyword) != string::npos) {

                cout
                    << w.id()
                    << " | "
                    << w.name()
                    << " | Rs "
                    << fixed << setprecision(2)
                    << w.estimatedCost()
                    << " | "
                    << (w.hasAnomaly() ? "ANOMALY" : "NORMAL")
                    << '\n';

                found = true;
            }
        }

        if (!found)
            cout << "No matching workload found.\n";
    }


    // EXPORT REPORT TO CSV FILE

    void exportCSV(const string& filename) const {

        ofstream file(filename);

        if (!file)
            throw runtime_error(
                "Could not create " + filename
            );


        file
            << "ID,Workload,CPU_Percent,Memory_Percent,"
            << "Storage_GB,Hours,Estimated_Cost_INR,"
            << "Budget_INR,Status,Reasons\n";

        file << fixed << setprecision(2);


        for (const auto& pair : workloads_) {

            const Workload& w = pair.second;

            string reasons;

            for (const auto& reason : w.anomalyReasons()) {

                if (!reasons.empty())
                    reasons += "; ";

                reasons += reason;
            }


            file
                << w.id()
                << ",\"" << w.name() << "\","
                << w.cpu() << ','
                << w.memory() << ','
                << w.storage() << ','
                << w.hours() << ','
                << w.estimatedCost() << ','
                << w.budget() << ','
                << (w.hasAnomaly() ? "ANOMALY" : "NORMAL")
                << ",\"" << reasons << "\"\n";
        }

        cout
            << "CSV report saved as: "
            << filename << '\n';
    }


    bool empty() const {

        return workloads_.empty();
    }

};


// ================= SAMPLE DATA =================

void loadSampleData(Analyzer& analyzer) {

    analyzer.addWorkload(
        101, "Ecommerce",
        92, 78, 250, 24, 15
    );

    analyzer.addWorkload(
        102, "BankingApp",
        55, 65, 500, 24, 20
    );

    analyzer.addWorkload(
        103, "CollegePortal",
        35, 94, 120, 12, 8
    );

    analyzer.addWorkload(
        104, "MobileAPI",
        48, 52, 80, 10, 10
    );

    analyzer.addWorkload(
        105, "AnalyticsDB",
        76, 82, 750, 18, 24
    );
}


// ================= INPUT FUNCTIONS =================

int readInt(const string& prompt) {

    int value;

    while (true) {

        cout << prompt;

        if (cin >> value)
            return value;

        cout << "Invalid number. Try again.\n";

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );
    }
}


double readDouble(const string& prompt) {

    double value;

    while (true) {

        cout << prompt;

        if (cin >> value)
            return value;

        cout << "Invalid number. Try again.\n";

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );
    }
}


// ================= ADD WORKLOAD =================

void addFromInput(Analyzer& analyzer) {

    const int id = readInt("Workload ID: ");

    string name;

    cout << "Workload name (one word): ";

    cin >> name;


    const double cpu =
        readDouble("CPU usage (0-100): ");

    const double memory =
        readDouble("Memory usage (0-100): ");

    const double storage =
        readDouble("Storage in GB: ");

    const double hours =
        readDouble("Usage hours: ");

    const double budget =
        readDouble("Budget in Rs: ");


    analyzer.addWorkload(
        id,
        name,
        cpu,
        memory,
        storage,
        hours,
        budget
    );

    cout << "Workload added successfully.\n";
}


// ================= MAIN FUNCTION =================

int main() {

    Analyzer analyzer;

    try {

        // LOAD INITIAL DATA

        loadSampleData(analyzer);

        int choice = 0;


        do {

            cout
                << "\n========== CLOUD WORKLOAD CAPACITY & COST ANALYZER ==========\n"

                << "1. Display complete analysis report\n"

                << "2. Sort workloads by estimated cost\n"

                << "3. Add a new workload\n"

                << "4. Search workload by name\n"

                << "5. Delete workload by ID\n"

                << "6. Export report to CSV\n"

                << "7. Exit\n";


            choice = readInt("Enter your choice: ");


            try {

                switch (choice) {

                    case 1:

                        analyzer.displayReport();

                        break;


                    case 2:

                        analyzer.sortByCost();

                        break;


                    case 3:

                        addFromInput(analyzer);

                        break;


                    case 4: {

                        string keyword;

                        cout << "Enter name or part of name: ";

                        cin >> keyword;

                        analyzer.searchByName(keyword);

                        break;
                    }


                    case 5: {

                        const int id =
                            readInt("Enter workload ID to delete: ");

                        if (analyzer.removeWorkload(id))
                            cout << "Workload deleted.\n";

                        else
                            cout << "Workload ID not found.\n";

                        break;
                    }


                    case 6:

                        analyzer.exportCSV(
                            "cloud_workload_report.csv"
                        );

                        break;


                    case 7:

                        cout
                            << "Thank you for using CloudPulse Analyzer.\n";

                        break;


                    default:

                        cout
                            << "Please choose a number from 1 to 7.\n";
                }

            }

            catch (const exception& e) {

                cout
                    << "Operation error: "
                    << e.what()
                    << '\n';
            }


        } while (choice != 7);

    }

    catch (const exception& e) {

        cerr
            << "Fatal error: "
            << e.what()
            << '\n';

        return 1;
    }

    return 0;
}