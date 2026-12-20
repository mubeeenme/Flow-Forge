// FlowForge follows material through five units and calculates product, waste and profit.
#include <iostream>
#include <string>
#include <iomanip>
#include <cmath>
#include <fstream>
using namespace std;

// Allow a tiny difference because decimal calculations can round slightly.
const double tolerance = 1e-6;
const int MAX_UNITS = 5;
// The five UNIT rows in the file match letters A to E and array positions 0 to 4.
enum { REACTOR, PURIFIER, SEPARATOR, PACKAGING, BYPRODUCT };

// ---------- Shared data (inputs are filled by loadConfig) ----------
struct Unit {
    string unitname;
    double capacity, efficiency, opcost;
};
struct connection {
    char from, to;
    double fraction;
};
Unit units[MAX_UNITS];
double split[MAX_UNITS][MAX_UNITS];          // split[i][j] > 0 means i sends to j
double feed, target, priceperkg, feedcostperkg, disposalcost;

// ---------- Shared data (results of the simulation) ----------
double product, yield, feedneeded;
double inflow[MAX_UNITS], outflow[MAX_UNITS], waste[MAX_UNITS];
double maxfeed[MAX_UNITS], excess[MAX_UNITS];
bool exceeded[MAX_UNITS], anyExceeded, feasible;
double plantlimit;
int bottleneckIndex;
string reason, fix;
double revenue, feedcost, unitruncost[MAX_UNITS], totalunitruncost;
double totaldisposalcost, totalcost, profit, breakeven, profitperkg;

// ====================== SOORAJ: input ======================
// Read a number and ask again if the answer is negative or contains extra text.
double getnumber(string message) {
    double value;
    string rest;
    while (cin) {
        cout << message;
        if (!(cin >> value)) {
            if (cin.eof() || cin.bad()) break;
            cin.clear();
            getline(cin, rest);
            cout << "Please enter a valid number.\n";
            continue;
        }
        getline(cin, rest);
        // Reject extra text after a number, such as 12kg.
        if (rest.find_first_not_of(" \t\r") != string::npos) cout << "Please enter a valid number.\n";
        else if (value < 0) cout << "Please enter a nonnegative number.\n";
        else return value;
    }
    return 0;
}

// Keep asking until the number is between the two limits, including both ends.
double getInRange(string message, double low, double high) {
    double value = getnumber(message);
    while (cin && (value < low || value > high)) {
        cout << "Enter a value from " << low << " to " << high << ".\n";
        value = getnumber(message);
    }
    return value;
}

// Accept y or n in either uppercase or lowercase.
bool yesNo(string message) {
    string answer;
    cout << message;
    while (getline(cin, answer)) {
        if (answer == "y" || answer == "Y") return true;
        if (answer == "n" || answer == "N") return false;
        cout << "Please enter y or n: ";
    }
    return false;
}

// Wahab's split checks run before a new plant replaces the current one.
// Each row shows where one unit sends its output. Its shares cannot add up to more than 100%.
bool checksplits(double grid[][MAX_UNITS]) {
    for (int i = 0; i < MAX_UNITS; i++) {
        double total = 0;
        for (int j = 0; j < MAX_UNITS; j++) {
            if (grid[i][j] < 0 || grid[i][j] > 1) {
                cout << "Invalid split. Use a fraction from 0 to 1.\n";
                return false;
            }
            total += grid[i][j];
        }
        if (total > 1 + 1e-15) {  // Allow for rounding when adding fractions.
            cout << "Splits from unit " << char('A' + i) << " exceed 1.\n";
            return false;
        }
    }
    return true;
}

// Read the units and connections from the file, then ask for the inputs for this run.
bool loadConfig(const string& fname) {
    ifstream file(fname);
    if (!file) {
        cout << "Cannot open " << fname << ".\n";
        return false;
    }
    // Check the new plant in temporary arrays so a bad file leaves the previous plant intact.
    Unit pending[MAX_UNITS];
    double grid[MAX_UNITS][MAX_UNITS] = {};
    bool seen[MAX_UNITS][MAX_UNITS] = {};
    int unitCount = 0;
    string type, rest;
    while (file >> type) {
        if (type == "UNIT") {
            if (unitCount >= MAX_UNITS) {
                cout << "Too many units.\n";
                return false;
            }
            Unit& u = pending[unitCount];
            if (!(file >> u.unitname >> u.capacity >> u.efficiency >> u.opcost)) {
                cout << "Invalid UNIT row.\n";
                return false;
            }
            unitCount++;
        } else if (type == "CONNECT") {
            connection link;
            if (!(file >> link.from >> link.to >> link.fraction)) {
                cout << "Invalid CONNECT row.\n";
                return false;
            }
            // Subtracting 'A' converts a unit letter to its array index. For example, 'C' becomes 2.
            int i = link.from - 'A', j = link.to - 'A';
            if (i < 0 || i >= MAX_UNITS || j < 0 || j >= MAX_UNITS) {
                cout << "Use unit letters A to E.\n";
                return false;
            }
            // In this plant each connection goes to a later unit, preventing loops.
            if (i >= j) {
                cout << "Only forward connections are allowed.\n";
                return false;
            }
            if (seen[i][j]) {
                cout << "Duplicate connection.\n";
                return false;
            }
            seen[i][j] = true;
            grid[i][j] = link.fraction;
        } else {
            cout << "Unknown record.\n";
            return false;
        }
        if (getline(file, rest) && rest.find_first_not_of(" \t\r") != string::npos) {
            cout << "Invalid " << type << " row.\n";
            return false;
        }
    }
    if (file.bad() || unitCount != MAX_UNITS) {
        cout << "Expected five readable UNIT rows.\n";
        return false;
    }
    if (!checksplits(grid)) return false;

    target = getnumber("Desired product (kg): ");
    while (cin && target == 0) target = getnumber("Enter a positive number for the target: ");
    priceperkg = getnumber("Product selling price per kg: ");
    feed = getnumber("Available feed (kg): ");
    while (cin && feed == 0) feed = getnumber("Enter a positive number for the feed: ");
    feedcostperkg = getnumber("Feed cost per kg: ");
    disposalcost = getnumber("Waste disposal cost per kg: ");
    bool useFile = yesNo("Use file operating costs per kg entering each unit? (y/n): ");
    for (int i = 0; i < MAX_UNITS; i++) {
        Unit& u = pending[i];
        if (u.capacity <= 0)
            u.capacity = getInRange("Enter capacity for " + u.unitname + ": ", 0.001, 1000000);
        if (u.efficiency < 0 || u.efficiency > 1)
            u.efficiency = getInRange("Enter efficiency (0 to 1) for " + u.unitname + ": ", 0, 1);
        if (!useFile || u.opcost < 0)
            u.opcost = getInRange("Enter operating cost per kg for " + u.unitname + ": ", 0, 1000000);
    }
    if (!cin) return false;
    for (int i = 0; i < MAX_UNITS; i++) {
        units[i] = pending[i];
        for (int j = 0; j < MAX_UNITS; j++) split[i][j] = grid[i][j];
    }
    cout << "Data stored successfully.\n";
    return true;
}

// ====================== WAHAB: simulation ======================
// Clear the old flows and product so the next run starts at zero.
void resetFlows(double& product) {
    for (int i = 0; i < MAX_UNITS; i++)
        inflow[i] = outflow[i] = waste[i] = 0;
    product = 0;
}

// Process one unit at a time. All calls share the same product total by reference.
void processUnit(int unit, double in, double& product) {
    // A unit can receive material from several paths, so add each incoming amount.
    inflow[unit] += in;
    double out = in * units[unit].efficiency;
    outflow[unit] += out;
    waste[unit] += in - out;
    // Track the fraction of this unit's output sent to other units.
    double sent = 0;
    for (int j = 0; j < MAX_UNITS; j++) {
        if (split[unit][j] > 0) {
            sent += split[unit][j];
            // Call this same function for the next unit with its share of the output.
            processUnit(j, out * split[unit][j], product);
        }
    }
    // Recursion stops here if no material goes to another unit.
    if (sent == 0) product += out;  // Both terminal units contribute to the product.
    else if (sent < 1) waste[unit] += out * (1 - sent);
}

// Check that the feed equals the finished product plus all waste.
bool computeBalance(double feed, double product, double& error) {
    double totalWaste = 0;
    for (int i = 0; i < MAX_UNITS; i++) totalWaste += waste[i];
    // fabs gives the size of the difference, whether the result is positive or negative.
    error = fabs(feed - (product + totalWaste));
    return error < tolerance;
}

// Mark overloaded units and record how many kg each one is over its limit.
void flagExceeded() {
    anyExceeded = false;
    for (int i = 0; i < MAX_UNITS; i++) {
        exceeded[i] = inflow[i] > units[i].capacity + tolerance;
        excess[i] = exceeded[i] ? inflow[i] - units[i].capacity : 0;
        if (exceeded[i]) anyExceeded = true;
    }
}

// Return the index of the unit that allows the least feed into the whole plant.
int bottleneck(double feed, double* plantlimit) {
    int b = REACTOR;
    for (int i = 0; i < MAX_UNITS; i++) {
        if (inflow[i] > 0) {
            // Find the share of the original feed that reaches this unit.
            double fraction = inflow[i] / feed;
            maxfeed[i] = units[i].capacity / fraction;
            if (maxfeed[i] < maxfeed[b]) b = i;
        } else {
            maxfeed[i] = 1e30;  // A unit with no inflow cannot limit this run.
        }
    }
    // Write the limit into the variable whose address was passed to this function.
    *plantlimit = maxfeed[b];
    return b;
}
// ====================== MUBEEN: report and menu ======================
// Check whether the available feed and plant capacity are enough to meet the target.
void checkFeasibility(bool balanceOk, double plantlimit, int b) {
    fix = "";
    feasible = false;
    feedneeded = 0;
    if (yield <= 0) {            // protects against dividing by zero
        reason = "Yield is zero";
        return;
    }
    // Divide the target by the yield to find the kg of feed needed.
    feedneeded = target / yield;
    if (!balanceOk) {
        reason = "Mass balance failed";
        return;
    }
    if (feedneeded > plantlimit + tolerance) {
        reason = "Bottleneck " + units[b].unitname + " cannot handle the feed needed";
        if (feedneeded > feed + tolerance) {
            reason += " and the available feed is insufficient";
            double possible = product;
            if (plantlimit < feed) possible = plantlimit * yield;
            fix = "Reduce the target to at most " + to_string(possible);
        } else {
            fix = "Reduce the target to at most " + to_string(plantlimit * yield) + " kg.";
        }
        return;
    }
    if (feedneeded > feed + tolerance) {
        reason = "Not enough feed for the target";
        fix = "Increase the feed to at least " + to_string(feedneeded) +
              ", or reduce the target to at most " + to_string(product);
        return;
    }
    feasible = true;
    reason = "Target is achievable within the feed and capacity limits";
}

// Calculate revenue, costs and profit for the amount of feed used in this run.
void computeeconomics(double product, double totalwaste, double feedUsed) {
    totalunitruncost = 0;
    revenue = priceperkg * product;
    feedcost = feedcostperkg * feedUsed;
    for (int i = 0; i < MAX_UNITS; i++) {
        // Each unit charges its own rate per kg entering that unit.
        unitruncost[i] = inflow[i] * units[i].opcost;
        totalunitruncost = totalunitruncost + unitruncost[i];
    }
    totaldisposalcost = disposalcost * totalwaste;
    totalcost = feedcost + totalunitruncost + totaldisposalcost;
    profit = revenue - totalcost;
    profitperkg = (product > 0) ? profit / product : 0;
    // Break-even is the selling price per kg that covers the total cost.
    breakeven = (product > 0) ? totalcost / product : 0;
}


// Send the same cost and profit figures to the screen or a report file.
void printEconomics(ostream& out) {
    out << "Revenue:           " << revenue << endl;
    out << "Feed cost:         " << feedcost << endl;
    out << "Unit running cost: " << totalunitruncost << endl;
    out << "Disposal cost:     " << totaldisposalcost << endl;
    out << "Total cost:        " << totalcost << endl;
    out << "Profit:            " << profit << endl;
    if (product > 0) {
        out << "Profit per kg:     " << profitperkg << endl;
        out << "Break-even:        " << breakeven << endl;
    } else {
        out << "Profit per kg:     N/A\nBreak-even:        N/A\n";
    }
}

// Run the plant with the supplied feed, then check the results and calculate costs.
bool runSimulation() {
    resetFlows(product);
    processUnit(REACTOR, feed, product);

    double totalWaste = 0;
    for (int i = 0; i < MAX_UNITS; i++) totalWaste += waste[i];
    double error = 0;
    bool ok = computeBalance(feed, product, error);
    flagExceeded();
    // Pass the address of plantlimit so bottleneck can update it and return the unit index.
    bottleneckIndex = bottleneck(feed, &plantlimit);
    // Yield is the fraction of feed that becomes finished product.
    yield = (feed > 0) ? (product / feed) : 0;
    checkFeasibility(ok, plantlimit, bottleneckIndex);
    computeeconomics(product, totalWaste, feed);
    if (!isfinite(totalcost) || !isfinite(profit) || !isfinite(feedneeded)
        || !isfinite(breakeven) || !isfinite(profitperkg)) {
        cout << "Values too large for this calculation.\n";
        return false;
    }
    return true;
}

// Show costs at a lower feed when the target is still possible, then show the plant at its limit.
void printExtraRuns(ostream& out) {
    bool showFeasible = feasible && anyExceeded;
    if (showFeasible) {
        resetFlows(product);
        processUnit(REACTOR, feedneeded, product);
        double totalWaste = 0;
        for (int i = 0; i < MAX_UNITS; i++) totalWaste += waste[i];
        computeeconomics(product, totalWaste, feedneeded);
        out << "\n--- 8. Economics at the feasible feed ---\n";
        out << "Feed used:         " << setprecision(6) << feedneeded << endl;
        out << setprecision(2);
        printEconomics(out);
    }

    resetFlows(product);
    processUnit(REACTOR, plantlimit, product);
    flagExceeded();
    out << "\n--- " << (showFeasible ? 9 : 8) << ". Run at plant limit ---\n";
    out << "Feed used: " << setprecision(6) << plantlimit << endl;
    out << setprecision(2) << left << setw(12) << "Unit" << right
        << setw(10) << "In" << setw(10) << "Capacity" << "   Status\n";
    for (int i = 0; i < MAX_UNITS; i++) {
        out << left << setw(12) << units[i].unitname
            << right << setw(10) << inflow[i] << setw(10) << units[i].capacity << "   "
            << (exceeded[i] ? "EXCEEDED by " : "OK");
        if (exceeded[i]) out << excess[i];
        out << endl;
    }
    double error = 0;
    bool ok = computeBalance(plantlimit, product, error);
    out << setprecision(6) << "Product: " << product << endl;
    out << "Balance " << (ok ? "PASS" : "FAIL") << "  error = " << error << endl;

    runSimulation();  // Restore the original feed, flows and costs for repeated reports.
}

// Combine the plant settings, flows, checks and financial results in one report.
void printReport(ostream& out) {
    out << fixed << setprecision(2);
    out << "=== FLOW FORGE REPORT ===\n\n";

    out << left << setw(12) << "Unit" << right << setw(10) << "Eff"
        << setw(12) << "Capacity" << setw(10) << "Cost/kg" << "\n";
    for (int i = 0; i < MAX_UNITS; i++) {
        out << left << setw(12) << units[i].unitname << right << setw(10) << units[i].efficiency
            << setw(12) << units[i].capacity << setw(10) << units[i].opcost << "\n";
    }
    out << "\nLinks (row = from, column = to)\n" << setw(12) << " ";
    for (int j = 0; j < MAX_UNITS; j++) out << setw(12) << units[j].unitname;
    out << "\n";
    for (int i = 0; i < MAX_UNITS; i++) {
        out << left << setw(12) << units[i].unitname << right;
        for (int j = 0; j < MAX_UNITS; j++) out << setw(12) << split[i][j];
        out << "\n";
    }
    out << "\n--- 1. Flow Table ---\n";
    out << left << setw(12) << "Unit" << right << setw(9) << "In" << setw(9) << "Out"
        << setw(9) << "Waste" << setw(11) << "Capacity" << "  Status\n";
    double totalwaste = 0;
    for (int i = 0; i < MAX_UNITS; i++) {
        totalwaste += waste[i];
        out << left << setw(12) << units[i].unitname << right << setw(9) << inflow[i]
            << setw(9) << outflow[i] << setw(9) << waste[i] << setw(11) << units[i].capacity;
        if (exceeded[i]) out << "  EXCEEDED by " << excess[i] << "\n";
        else if (fabs(inflow[i] - units[i].capacity) < tolerance) out << "  OK (equal to limit)\n";
        else out << "  OK\n";
    }
    out << "\n--- 2. Yield ---\n";
    out << setprecision(6) << "Product : " << product << "\n";
    out << "Total waste : " << totalwaste << "\n";
    out << "Overall yield : " << yield * 100 << "%\n";
    out << "\n--- 3. Mass Balance ---\n";
    double error = 0;
    bool ok = computeBalance(feed, product, error);
    out << "Feed : " << feed << "\n";
    out << "Product + Waste : " << product + totalwaste << "\n";
    out << "Error : " << error << "\n";
    out << "Balance : " << (ok ? "PASS" : "FAIL") << "\n";
    out << "\n--- 4. Capacity ---\n";
    if (!anyExceeded) out << "Units over limit : None\n";
    for (int i = 0; i < MAX_UNITS; i++) {
        if (exceeded[i])
            out << units[i].unitname << " exceeded capacity by " << excess[i] << " kg\n";
    }
    out << "Maximum feed by unit (kg):\n";
    for (int i = 0; i < MAX_UNITS; i++) {
        out << "  " << units[i].unitname << ": ";
        if (inflow[i] > 0) out << maxfeed[i] << "\n";
        else out << "No inflow\n";
    }
    out << "Bottleneck Unit: " << units[bottleneckIndex].unitname << endl;
    out << "Max feed: " << plantlimit << endl;
    out << "Max Product: " << plantlimit * yield << endl;
    out << "\n--- 5. Feed Sufficiency ---\n";
    out << "Target: " << target << endl;
    if (yield > 0) out << "Feed needed: " << feedneeded << endl;
    else out << "Feed needed: N/A (zero yield)\n";
    out << "Feed available: " << feed << endl;
    out << "\n--- 6. Economics ---\n";
    out << fixed << setprecision(2);
    printEconomics(out);
    if (anyExceeded) {
        out << "WARNING! This profit is for an overloaded run the plant cannot achieve.\n";
    } else if (!feasible) {
        out << "Target was not reached.\n";
    }
    out << "\n--- 7. Verdict ---\n";
    out << "Run at supplied feed: " << (anyExceeded ? "OVERLOADED" : "Within capacity") << "\n";
    out << "Target status: " << (feasible ? "FEASIBLE\n" : "NOT FEASIBLE\n");
    out << "Reason: " << reason << endl;
    if (!feasible && fix != "") out << "Suggested Fix: " << fix << endl;
    if (fix != "" && feedneeded > plantlimit + tolerance && plantlimit <= feed) {
        // Round down so the two-decimal target stays within the limit.
        double maximum = plantlimit * yield;
        double safeTarget = floor(maximum * 100 + 1e-9) / 100;
        if (safeTarget > 0 && maximum > safeTarget)
            out << "For a target with two decimal places, use " << safeTarget << " kg.\n";
    }
    if (anyExceeded) {
        out << setprecision(6);
        if (feasible) out << "Suggested Fix: Keep the current target. ";
        out << "Reduce feed to " << plantlimit << " kg to stay within capacity.\n";
        if (feasible && feedneeded + tolerance < plantlimit)
            out << "Minimum feed for this target: " << feedneeded << " kg.\n";
        if (fix != "" && feedneeded > plantlimit + tolerance && feedneeded <= feed + tolerance) {
            double needed = feedneeded * (inflow[bottleneckIndex] / feed);
            out << "To keep the original target, use " << setprecision(9) << feedneeded << " kg of feed and increase "
                << units[bottleneckIndex].unitname << " capacity to at least " << needed
                << " kg. Recheck all units.\n" << setprecision(6);
        }
        out << "To process all " << feed << " kg instead, increase these capacities:\n";
        for (int i = 0; i < MAX_UNITS; i++)
            if (exceeded[i]) out << units[i].unitname << " to at least " << inflow[i] << " kg\n";
    }
    printExtraRuns(out);
}

// Save the report and check that the file was written successfully.
bool savereport(const string& Report) {
    ofstream inReport(Report);
    if (inReport) printReport(inReport);
    inReport.close();
    if (!inReport) {
        cout << "Could not save " << Report << ".\n";
        return false;
    }
    cout << "Report saved to " << Report << "\n";
    return true;
}

// Find the first unused report number so earlier reports are kept.
string nextFilename(const string& prefix) {
    int n = 1;
    while (ifstream(prefix + to_string(n) + ".txt").good()) {
        n++;
    }
    return prefix + to_string(n) + ".txt";
}

// Use the menu to load a plant, run it, view or save the report, or exit.
int main() {
    bool haveConfig = false, haveResults = false, hasBest = false;
    double bestProfit = 0;
    string bestFile = nextFilename("best_report_");
    string choice;
    while (cin) {
        cout << "\n1. Load config  2. Run  3. Show/save report  4. Exit\n> ";
        if (!getline(cin, choice)) break;
        if (choice.size() != 1) choice = "0";
        switch (choice[0]) {
            case '1': {
                string fname;
                cout << "Enter config filename (e.g. Information.txt): ";
                if (!getline(cin, fname)) break;
                if (loadConfig(fname)) {
                    haveConfig = true;
                    haveResults = false;
                } else if (cin && haveConfig) {
                    cout << "Load failed. Previous configuration kept.\n";
                }
                break;
            }
            case '2':
                if (!haveConfig) {
                    cout << "Load a plant first.\n";
                    break;
                }
                haveResults = runSimulation();
                if (!haveResults) break;
                cout << "Simulation complete.\n";
                // Keep the most profitable run so far that meets the target without overloading any unit.
                if (feasible && !anyExceeded && (!hasBest || profit > bestProfit)
                    && savereport(bestFile)) {
                    bestProfit = profit;
                    hasBest = true;
                    cout << "New best feasible run!\n";
                }
                break;
            case '3':
                if (!haveResults) {
                    cout << "Run the simulation first.\n";
                } else {
                    printReport(cout);
                    if (yesNo("\nSave report to file? (y/n): "))
                        savereport(nextFilename("report_"));
                }
                break;
            case '4':
                cout << "Goodbye!\n";
                return 0;
            default:
                cout << "Please enter 1 to 4.\n";
        }
    }
    cout << "Input ended.\n";
    return 0;
}

// Keep asking until the number is between the two limits, including both ends.
double getInRange(string message, double low, double high) {
    double value = getnumber(message);
    while (cin && (value < low || value > high)) {
        cout << "Enter a value from " << low << " to " << high << ".\n";
        value = getnumber(message);
    }
    return value;
}

// Accept y or n in either uppercase or lowercase.
bool yesNo(string message) {
    string answer;
    cout << message;
    while (getline(cin, answer)) {
        if (answer == "y" || answer == "Y") return true;
        if (answer == "n" || answer == "N") return false;
        cout << "Please enter y or n: ";
    }
    return false;
}

// Wahab's split checks run before a new plant replaces the current one.
// Each row shows where one unit sends its output. Its shares cannot add up to more than 100%.
bool checksplits(double grid[][MAX_UNITS]) {
    for (int i = 0; i < MAX_UNITS; i++) {
        double total = 0;
        for (int j = 0; j < MAX_UNITS; j++) {
            if (grid[i][j] < 0 || grid[i][j] > 1) {
                cout << "Invalid split. Use a fraction from 0 to 1.\n";
                return false;
            }
            total += grid[i][j];
        }
        if (total > 1 + 1e-15) {  // Allow for rounding when adding fractions.
            cout << "Splits from unit " << char('A' + i) << " exceed 1.\n";
            return false;
        }
    }
    return true;
}

// Read the units and connections from the file, then ask for the inputs for this run.
bool loadConfig(const string& fname) {
    ifstream file(fname);
    if (!file) {
        cout << "Cannot open " << fname << ".\n";
        return false;
    }
    // Check the new plant in temporary arrays so a bad file leaves the previous plant intact.
    Unit pending[MAX_UNITS];
    double grid[MAX_UNITS][MAX_UNITS] = {};
    bool seen[MAX_UNITS][MAX_UNITS] = {};
    int unitCount = 0;
    string type, rest;
    while (file >> type) {
        if (type == "UNIT") {
            if (unitCount >= MAX_UNITS) {
                cout << "Too many units.\n";
                return false;
            }
            Unit& u = pending[unitCount];
            if (!(file >> u.unitname >> u.capacity >> u.efficiency >> u.opcost)) {
                cout << "Invalid UNIT row.\n";
                return false;
            }
            unitCount++;
        } else if (type == "CONNECT") {
            connection link;
            if (!(file >> link.from >> link.to >> link.fraction)) {
                cout << "Invalid CONNECT row.\n";
                return false;
            }
            // Subtracting 'A' converts a unit letter to its array index. For example, 'C' becomes 2.
            int i = link.from - 'A', j = link.to - 'A';
            if (i < 0 || i >= MAX_UNITS || j < 0 || j >= MAX_UNITS) {
                cout << "Use unit letters A to E.\n";
                return false;
            }
            // In this plant each connection goes to a later unit, preventing loops.
            if (i >= j) {
                cout << "Only forward connections are allowed.\n";
                return false;
            }
            if (seen[i][j]) {
                cout << "Duplicate connection.\n";
                return false;
            }
            seen[i][j] = true;
            grid[i][j] = link.fraction;
        } else {
            cout << "Unknown record.\n";
            return false;
        }
        if (getline(file, rest) && rest.find_first_not_of(" \t\r") != string::npos) {
            cout << "Invalid " << type << " row.\n";
            return false;
        }
    }
    if (file.bad() || unitCount != MAX_UNITS) {
        cout << "Expected five readable UNIT rows.\n";
        return false;
    }
    if (!checksplits(grid)) return false;

    target = getnumber("Desired product (kg): ");
    while (cin && target == 0) target = getnumber("Enter a positive number for the target: ");
    priceperkg = getnumber("Product selling price per kg: ");
    feed = getnumber("Available feed (kg): ");
    while (cin && feed == 0) feed = getnumber("Enter a positive number for the feed: ");
    feedcostperkg = getnumber("Feed cost per kg: ");
    disposalcost = getnumber("Waste disposal cost per kg: ");
    bool useFile = yesNo("Use file operating costs per kg entering each unit? (y/n): ");
    for (int i = 0; i < MAX_UNITS; i++) {
        Unit& u = pending[i];
        if (u.capacity <= 0)
            u.capacity = getInRange("Enter capacity for " + u.unitname + ": ", 0.001, 1000000);
        if (u.efficiency < 0 || u.efficiency > 1)
            u.efficiency = getInRange("Enter efficiency (0 to 1) for " + u.unitname + ": ", 0, 1);
        if (!useFile || u.opcost < 0)
            u.opcost = getInRange("Enter operating cost per kg for " + u.unitname + ": ", 0, 1000000);
    }
    if (!cin) return false;
    for (int i = 0; i < MAX_UNITS; i++) {
        units[i] = pending[i];
        for (int j = 0; j < MAX_UNITS; j++) split[i][j] = grid[i][j];
    }
    cout << "Data stored successfully.\n";
    return true;
}

// ====================== WAHAB: simulation ======================
// Clear the old flows and product so the next run starts at zero.
void resetFlows(double& product) {
    for (int i = 0; i < MAX_UNITS; i++)
        inflow[i] = outflow[i] = waste[i] = 0;
    product = 0;
}

// Process one unit at a time. All calls share the same product total by reference.
void processUnit(int unit, double in, double& product) {
    // A unit can receive material from several paths, so add each incoming amount.
    inflow[unit] += in;
    double out = in * units[unit].efficiency;
    outflow[unit] += out;
    waste[unit] += in - out;
    // Track the fraction of this unit's output sent to other units.
    double sent = 0;
    for (int j = 0; j < MAX_UNITS; j++) {
        if (split[unit][j] > 0) {
            sent += split[unit][j];
            // Call this same function for the next unit with its share of the output.
            processUnit(j, out * split[unit][j], product);
        }
    }
    // Recursion stops here if no material goes to another unit.
    if (sent == 0) product += out;  // Both terminal units contribute to the product.
    else if (sent < 1) waste[unit] += out * (1 - sent);
}

// Check that the feed equals the finished product plus all waste.
bool computeBalance(double feed, double product, double& error) {
    double totalWaste = 0;
    for (int i = 0; i < MAX_UNITS; i++) totalWaste += waste[i];
    // fabs gives the size of the difference, whether the result is positive or negative.
    error = fabs(feed - (product + totalWaste));
    return error < tolerance;
}

// Mark overloaded units and record how many kg each one is over its limit.
void flagExceeded() {
    anyExceeded = false;
    for (int i = 0; i < MAX_UNITS; i++) {
        exceeded[i] = inflow[i] > units[i].capacity + tolerance;
        excess[i] = exceeded[i] ? inflow[i] - units[i].capacity : 0;
        if (exceeded[i]) anyExceeded = true;
    }
}

// Return the index of the unit that allows the least feed into the whole plant.
int bottleneck(double feed, double* plantlimit) {
    int b = REACTOR;
    for (int i = 0; i < MAX_UNITS; i++) {
        if (inflow[i] > 0) {
            // Find the share of the original feed that reaches this unit.
            double fraction = inflow[i] / feed;
            maxfeed[i] = units[i].capacity / fraction;
            if (maxfeed[i] < maxfeed[b]) b = i;
        } else {
            maxfeed[i] = 1e30;  // A unit with no inflow cannot limit this run.
        }
    }
    // Write the limit into the variable whose address was passed to this function.
    *plantlimit = maxfeed[b]:
    return b;
}
