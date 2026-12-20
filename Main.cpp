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
