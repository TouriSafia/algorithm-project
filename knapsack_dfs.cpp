#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>

using namespace std;
using namespace chrono;

// Structure representing an item
struct Item {
    int index;
    long long weight;
    long long profit;
};

// Structure representing the result
struct Result {
    long long bestProfit = 0;
    vector<int> selectedItems;
    unsigned long long visitedNodes = 0;
};

// Frame used by Iterative DFS
struct Frame {
    int i;
    long long currentWeight;
    long long currentProfit;
    int stage;
    bool includedFromParent;
};

// Split a CSV line
vector<string> splitCSVLine(const string& line) {
    vector<string> fields;
    string field;
    stringstream ss(line);

    while (getline(ss, field, ',')) {
        fields.push_back(field);
    }

    return fields;
}

// Read capacity from instances CSV file
bool readCapacity(
    const string& filename,
    const string& instanceID,
    long long& capacity
) {
    ifstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot open instances file.\n";
        return false;
    }

    string line;
    getline(file, line);

    while (getline(file, line)) {
        vector<string> fields = splitCSVLine(line);

        if (fields.size() >= 5 && fields[0] == instanceID) {
            capacity = stoll(fields[4]);
            return true;
        }
    }

    return false;
}

// Read items from items CSV file
bool readItems(
    const string& filename,
    const string& instanceID,
    vector<Item>& items
) {
    ifstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Cannot open items file.\n";
        return false;
    }

    string line;
    getline(file, line);

    while (getline(file, line)) {
        vector<string> fields = splitCSVLine(line);

        if (fields.size() >= 4 && fields[0] == instanceID) {
            Item item;

            item.index = stoi(fields[1]);
            item.weight = stoll(fields[2]);
            item.profit = stoll(fields[3]);

            items.push_back(item);
        }
    }

    sort(items.begin(), items.end(),
        [](const Item& a, const Item& b) {
            return a.index < b.index;
        }
    );

    return !items.empty();
}

// Recursive DFS
void recursiveDFS(
    const vector<Item>& items,
    int i,
    long long currentWeight,
    long long currentProfit,
    long long capacity,
    vector<int>& selectedItems,
    Result& result
) {
    result.visitedNodes++;

    // Base case
    if (i == (int)items.size()) {

        if (currentProfit > result.bestProfit) {
            result.bestProfit = currentProfit;
            result.selectedItems = selectedItems;
        }

        return;
    }

    // Include current item
    if (currentWeight + items[i].weight <= capacity) {

        selectedItems.push_back(items[i].index);

        recursiveDFS(
            items,
            i + 1,
            currentWeight + items[i].weight,
            currentProfit + items[i].profit,
            capacity,
            selectedItems,
            result
        );

        selectedItems.pop_back();
    }

    // Exclude current item
    recursiveDFS(
        items,
        i + 1,
        currentWeight,
        currentProfit,
        capacity,
        selectedItems,
        result
    );
}

// Iterative DFS using an explicit stack
Result iterativeDFS(
    const vector<Item>& items,
    long long capacity
) {
    Result result;

    vector<Frame> st;
    vector<int> selectedItems;

    // Initial frame
    st.push_back({0, 0, 0, 0, false});

    while (!st.empty()) {

        Frame& current = st.back();

        // First visit to the node
        if (current.stage == 0) {

            result.visitedNodes++;

            // All items have been considered
            if (current.i == (int)items.size()) {

                if (current.currentProfit > result.bestProfit) {
                    result.bestProfit = current.currentProfit;
                    result.selectedItems = selectedItems;
                }

                bool wasIncluded = current.includedFromParent;

                st.pop_back();

                if (wasIncluded) {
                    selectedItems.pop_back();
                }

                continue;
            }

            current.stage = 1;

            // Include branch
            if (current.currentWeight + items[current.i].weight <= capacity) {

                selectedItems.push_back(items[current.i].index);

                st.push_back({
                    current.i + 1,
                    current.currentWeight + items[current.i].weight,
                    current.currentProfit + items[current.i].profit,
                    0,
                    true
                });
            }
        }

        // Exclude branch
        else if (current.stage == 1) {

            current.stage = 2;

            st.push_back({
                current.i + 1,
                current.currentWeight,
                current.currentProfit,
                0,
                false
            });
        }

        // Both branches completed
        else {

            bool wasIncluded = current.includedFromParent;

            st.pop_back();

            if (wasIncluded) {
                selectedItems.pop_back();
            }
        }
    }

    return result;
}

// Display results
void printResult(
    const string& title,
    const Result& result,
    double microseconds
) {
    cout << "\n" << title << "\n";

    cout << "Maximum profit: "
         << result.bestProfit << "\n";

    cout << "Selected item indices: ";

    if (result.selectedItems.empty()) {
        cout << "(none)";
    }
    else {
        for (int index : result.selectedItems) {
            cout << index << " ";
        }
    }

    cout << "\nVisited nodes: "
         << result.visitedNodes << "\n";

    cout << "Execution time: "
         << microseconds << " microseconds\n";
}

// Main function
int main(int argc, char* argv[]) {

    if (argc != 4) {
        cout << "Usage:\n";
        cout << "knapsack.exe instances.csv items.csv instanceID\n";
        return 1;
    }

    string instancesFile = argv[1];
    string itemsFile = argv[2];
    string instanceID = argv[3];

    long long capacity = 0;
    vector<Item> items;

    if (!readCapacity(instancesFile, instanceID, capacity)) {
        cout << "Error: Instance not found in instances file.\n";
        return 1;
    }

    if (!readItems(itemsFile, instanceID, items)) {
        cout << "Error: No items found for this instance.\n";
        return 1;
    }

    cout << "Instance: " << instanceID << "\n";
    cout << "Number of items: " << items.size() << "\n";
    cout << "Capacity: " << capacity << "\n";

    const int repetitions = 5;

    double recursiveTotalUs = 0;
    double iterativeTotalUs = 0;

    Result recursiveResult;
    Result iterativeResult;

    // Repeat Recursive DFS 5 times
    for (int run = 0; run < repetitions; run++) {

        Result currentResult;
        vector<int> selectedItems;

        auto start = high_resolution_clock::now();

        recursiveDFS(
            items,
            0,
            0,
            0,
            capacity,
            selectedItems,
            currentResult
        );

        auto end = high_resolution_clock::now();

        recursiveTotalUs +=
            duration<double, micro>(end - start).count();

        recursiveResult = currentResult;
    }

    // Repeat Iterative DFS 5 times
    for (int run = 0; run < repetitions; run++) {

        auto start = high_resolution_clock::now();

        Result currentResult = iterativeDFS(items, capacity);

        auto end = high_resolution_clock::now();

        iterativeTotalUs +=
            duration<double, micro>(end - start).count();

        iterativeResult = currentResult;
    }

    // Calculate average execution times
    double recursiveAverageUs =
        recursiveTotalUs / repetitions;

    double iterativeAverageUs =
        iterativeTotalUs / repetitions;

    cout << "\nNumber of repetitions: " << repetitions << "\n";

    // Display average results
    printResult(
        "RECURSIVE DFS",
        recursiveResult,
        recursiveAverageUs
    );

    printResult(
        "ITERATIVE DFS",
        iterativeResult,
        iterativeAverageUs
    );

    // Correctness check
    cout << "\nCorrectness check: ";

    if (recursiveResult.bestProfit == iterativeResult.bestProfit) {
        cout << "Both DFS versions return the same maximum profit.\n";
    }
    else {
        cout << "ERROR: Results are different!\n";
    }

    return 0;
}