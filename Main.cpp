//Include all the Libraries Here
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
using namespace std;

//Include every global variable here 
const int max_units=20;
const int max_scenarios=10;







//Sooraj should write his Functions here


















//Wahab should write his Functions here





















//Mubeen should write his Functions here 
bool loadEconomicRates(const string& econFile, double& opHours,
     double& feedPrice, double& prodPrice, double& wastePrice){
    ifstream rates(econFile);
    if (!rates.is_open()){
        cout<<"No File Found !\n";
        opHours=1.0; 
        feedPrice=0.5;
        prodPrice=2.0;
        wastePrice=0.30;
        return false;

    }
     rates>>opHours>>feedPrice>>prodPrice>>wastePrice;
     rates.close();
     cout<<"Succesfully Loaded Ecnomic Rates...\n";
     return true;

     }
void findbottleneck(int i,const double loadPct[],int unitcount,int* ptrBN,double* ptrPeakload){
    if (i>=unitcount){
        return;
    }
    if (loadPct[i]>*ptrPeakload){
        *ptrPeakload = loadPct[i];
        *ptrBN=i;
    }
    findbottleneck(i+1,loadPct,unitcount, ptrBN, ptrPeakload);


}
void checkEquipmentLimits(const double arrivedFlow[], const double maxCap[], double loadPct[], int unitCount, int* ptrBN, double* ptrPeakload){
    

}
     









int main(){
//sooraj should write his code here if any





//wahab should write his code here if any






//Mubeen should write his code here if any
// === TEMP DUMMY DATA START (DELETE AFTER MERGE) ===
    int unitCount = 5;
    double feedRate = 100.00;

    string unitNames[max_units]   = {"Preparation", "Reactor", "Separator", "Purifier", "Packaging"};
    double maxCap[max_units]      = {120.00, 50.00, 60.00, 80.00, 100.00};
    double opCostPerHr[max_units] = {0.00, 0.00, 0.00, 0.00, 0.00};

    double arrivedFlow[max_units]  = {100.00, 57.00, 38.00, 57.10, 69.63};
    double overflowFlow[max_units] = {0.00, 7.00, 0.00, 0.00, 0.00};
    double totalProductKg = 68.239;
    double totalWasteKg   = 24.761;
    // === TEMP DUMMY DATA END ===
    //varibales
    double ophours = 0.0;
    double feedprice = 0.0;
    double pprice = 0.0;
    double wprice = 0.0;
    double loadPct[max_units] = {0};
    int BNIdx = -1;
    double peakLoad = 0.0;
    double safeFeedRate = 0.0;
    double scaleFactors[4] = {0.80, 0.8772, 1.00, 1.20};
    double scenarioMatrix[max_scenarios][5] = {0};
    double bestProfit = 0.0;


    return 0;
}






