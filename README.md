# Flow Forge

**CS 101 · Computing and AI · BSCS semester project**

Flow Forge is a C++ console program that follows material through five processing units. It checks whether the plant can meet a production target, shows which unit limits the feed and estimates profit for the run.

With the supplied settings, **96 kg of feed produces 55.8144 kg of product** and 40.1856 kg of waste. All five units stay within capacity. At 100 kg of feed, the Byproduct unit overloads, but a 54 kg target is still achievable by using less feed.

## Who it is for

Students and instructors can use the simulator to trace a mass balance, try different production targets and see how prices affect profit. The plant and prices are classroom examples. Real plant design requires more detailed data.

## Build and run

Keep [FlowForge.cpp](FlowForge.cpp) and [Information.txt](Information.txt) in the same folder. Open a terminal there. With a C++17 compiler such as g++, use the commands for your system.

**Windows PowerShell or Command Prompt**

```powershell
g++ -std=c++17 -O2 FlowForge.cpp -o FlowForge.exe
.\FlowForge.exe
```

**Linux or macOS**

```bash
g++ -std=c++17 -O2 FlowForge.cpp -o FlowForge
./FlowForge
```

The program uses five standard headers, `iostream`, `string`, `iomanip`, `cmath` and `fstream`.

## First run

Choose **1. Load config** and enter these answers in order. Enter numbers without units.

| Prompt | Answer |
| --- | --- |
| Configuration filename | `Information.txt` |
| Desired product in kg | `54` |
| Product selling price per kg | `5` |
| Available feed in kg | `96` |
| Feed cost per kg | `2` |
| Waste disposal cost per kg | `0.10` |
| Use file operating costs | `y` |

Choose **2. Run**, then **3. Show/save report**. Enter `y` to save a copy or `n` to return to the menu. Choose **1** again to try different inputs or **4. Exit** to finish.

Feed and target must be positive. Prices and costs may be zero. Answering `n` to the operating cost prompt lets you enter five rates for the current configuration. The program leaves the text file unchanged.

## Configuration file

[Information.txt](Information.txt) contains the plant settings. Enter the target, feed and prices at the console. The file accepts only two record types.

```text
UNIT     REACTOR   120  0.90  0.10
UNIT     PURIFIER  95   0.95  0.20
UNIT     SEPARATOR 90   0.80  0.10
UNIT     PACKAGING 70   1.00  0.40
UNIT     BYPRODUCT 20   0.50  0.30
CONNECT  A  B  1.0
CONNECT  B  C  1.0
CONNECT  C  D  0.7
CONNECT  C  E  0.3
```

- **`UNIT name capacity efficiency operating_cost`** defines one unit. Use five rows in the order shown. Their positions assign letters A through E. Capacity is the maximum kg entering that unit per run. Efficiency is the fraction converted to output. The operating cost applies to each kg entering the unit.
- **`CONNECT from to fraction`** sends a share of one unit’s output to another. Use uppercase letters A through E. Links must go forward, and each pair can appear only once. Each fraction must be between 0 and 1. The outgoing shares for a unit can total at most 1.

The loader asks for corrections if a capacity is nonpositive, an efficiency falls outside 0 to 1 or a cost is negative. If a file fails validation, the previous configuration stays available.

```text
A Reactor → B Purifier → C Separator ┬─ 70% → D Packaging
                                     └─ 30% → E Byproduct
```

## Reading the report

The report starts with unit settings and a connection table. Read each row as the sending unit and each column as the receiving unit.

| Report section | What to check in the first run |
| --- | --- |
| 1. Flow Table | Each unit’s input, output, waste, capacity and status. All five show `OK`. |
| 2. Yield | Product is 55.8144 kg, waste is 40.1856 kg and yield is 58.14%. |
| 3. Mass Balance | The check passes because 55.8144 + 40.1856 = 96 kg. |
| 4. Capacity | Byproduct limits the feed to about 97.465887 kg. Maximum product is about 56.666667 kg. |
| 5. Feed Sufficiency | A 54 kg target needs about 92.879257 kg of feed. |
| 6. Economics | Revenue is 279.07, total cost is 255.40 and profit is 23.67. Break-even price is 4.58 per kg. |
| 7. Verdict | The supplied feed is within capacity and the target is feasible. |

The last section always runs the plant at its feed limit. If the supplied feed overloads a unit and the target is achievable, section 8 first shows the economics at the minimum required feed. The plant-limit check then becomes section 9.

### Why a run can overload while the target remains feasible

The Byproduct unit receives `0.90 × 0.95 × 0.80 × 0.30 = 0.2052` of the original feed. With 100 kg of feed it receives 20.52 kg, exceeding its 20 kg capacity by 0.52 kg. Its feed limit is `20 / 0.2052 ≈ 97.465887 kg`.

The target needs only `54 / 0.5814 ≈ 92.879257 kg`. You can keep the target and enter **96 kg** for a safe run. Processing all 100 kg would require raising Byproduct capacity to at least 20.52 kg and rechecking the units.

## Test cases

Use the first run’s prices and file costs. Change only the target and feed.

| Target (kg) | Feed (kg) | Expected result |
| ---: | ---: | --- |
| 54 | 96 | Feasible, within capacity, profit 23.67 |
| 54 | 100 | Overloaded, target feasible. Profit at the minimum feed is 22.90. |
| 45 | 60 | Insufficient feed. Only 34.884 kg of product is available. |
| 56.66 | 97.46 | Feasible, within capacity, product 56.663244 kg and profit 24.03 |
| 56.67 | 100 | Overloaded and target above the plant maximum |

For two-decimal inputs near the limit, use **97.46 kg feed and 56.66 kg target**. Rounding either limit up to 97.47 or 56.67 exceeds the corresponding limit.

## Finding saved reports

Both report types are plain text files in the program’s **working directory**. When you launch from a terminal, look in the folder where you ran the command. In an IDE, check the run configuration’s working directory. Open the files with any text editor.

- **`report_1.txt`, `report_2.txt`, …** are manual copies of the latest run, including any warnings. Option 3 uses the first unused number each time you save.
- **`best_report_1.txt`, `best_report_2.txt`, …** track the highest profit among runs you actually tried in one session. Option 2 saves the first feasible run within capacity, even if it makes a loss. Only a higher qualifying profit replaces it. A new session uses the next available filename.

If a report is missing, check for a save error and confirm the folder is writable. A session with no qualifying run creates no best report.

## Assumptions and limitations

- The simulation uses fixed efficiencies and forward connections. It ignores startup, time delays and recycling.
- If a unit sends some output onward, any unassigned share counts as waste. If it sends nothing onward, its entire output counts as product. Packaging and Byproduct therefore earn the same selling price per kg.
- Feed, processing and disposal costs vary with mass. Use one currency throughout. The model excludes fixed costs, taxes and equipment purchases.
- The program calculates flows for the entire supplied feed before flagging overloads. Profit from an overloaded run is hypothetical. The comparison at the plant limit checks capacity independently of available stock.

## Changes from the original proposal

The final project uses `UNIT` and `CONNECT` records, checks target feasibility and compares revenue with costs. The fifth unit is called Byproduct because its output leaves the plant. The program also saves the best qualifying run in each session.

## Project team

| Student | Registration | Main contribution |
| --- | --- | --- |
| M. Mubeen | 2026521 | Menu, simulation control and reports |
| Abdul Wahab | 2026030 | Split checks, material flow, capacity, feasibility and economics |
| Sooraj Permar | 2026709 | Configuration loading and input validation |

