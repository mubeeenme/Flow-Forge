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
    *plantlimit = maxfeed[b]:
    return b;
}
