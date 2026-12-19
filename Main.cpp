//Include all the Libraries Here
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>


//Include every global variable here 
const double tolerence =1e-6; // learn tolerence

const int MAX_UNITS = 5;

// Giving each index a readable name makes the grid easier to read:
enum { REACTOR, PURIFIER, SEPARATOR, PACKAGING, BYPRODUCT };   // 0, 1, 2, 3, 4

string name[MAX_UNITS]       = {"Reactor", "Purifier", "Separator", "Packaging", "Byproduct"};
double efficiency[MAX_UNITS] = {0.90, 0.95, 0.80, 1.00, 0.50};
double capacity[MAX_UNITS]   = {100, 95, 90, 70, 20};
double unitCost[MAX_UNITS]   = {0.00, 0.00, 0.00, 0.40, 0.00};
double product;
double split[MAX_UNITS][MAX_UNITS] = {0};   // the grid, every cell starts at 0
double inflow[MAX_UNITS]={0};
double outflow[MAX_UNITS]={0};
double waste[MAX_UNITS]={0};
bool   exceeded[MAX_UNITS];    // true if the unit is overloaded
double excess[MAX_UNITS];      // by how much
double feed =96;
double maxfeed[MAX_UNITS];
double target=54;
double feedneeded;
double yield;
bool feasible=false;
string reason="";
string fix="";
double priceperkg=5;
double feedcostperkg=2;
double revenue;
double feedcost;
double unitruncost[MAX_UNITS];
double totalunitruncost;
double disposalcost=0.1;
double totaldisposalcost;
double totalcost;
double profit;
double breakeven;
double profitperkg;







//Sooraj should write his code here


















//Wahab should write his code here
void resetFlows(double& product) {
    for (int i = 0; i < MAX_UNITS; i++) {
        inflow[i]  = 0;
        outflow[i] = 0;
        waste[i]   = 0;
    }  product=0;
}
bool checksplits(){
    for(int i=0;i<MAX_UNITS;i++){
       double total=0;
       for(int j=0;j<MAX_UNITS;j++){
        if(split[i][j]<0 || split[i][j]>1){
            cout << "ERROR: split leaving from " << name[i] << " to " << name[j] << " should be between 0 and 1 (value " << split[i][j] << ")" << endl;
            return false;
        }
        total=total+split[i][j];
        if (total>1+tolerence){
            cout << "ERROR: splits from " << name[i] << " add up to " << total << " (more than 1)" << endl;
            return false;
         
        } 
        
       }
    } return true;
}




















//Mubeen should write here 










