#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <chrono>
#include <algorithm>
#include <windows.h>
#include <psapi.h>

using namespace std;
using namespace chrono;

const double TIME_LIMIT_MS = 30000.0;

struct Item {
    int index;
    long long weight;
    long long profit;
};

struct Instance {
    string id;
    string family;
    int n;
    int replicate;
    long long capacity;
    vector<Item> items;
};

struct Result {
    long long bestProfit = 0;
    vector<int> selectedItems;
    bool timeout = false;
    double timeMs = 0;
};

struct Node {
    int nextItem;
    long long currentWeight;
    long long currentProfit;
    vector<int> selectedItems;
};

// ------------------------------------
// READ INSTANCES
// ------------------------------------

bool readInstances(
    const string& filename,
    map<string, Instance>& instances
) {
    ifstream file(filename.c_str());

    if (!file.is_open()) {
        cout << "ERROR: Cannot open " << filename << endl;
        return false;
    }

    string line;
    getline(file, line);

    while (getline(file, line)) {
        stringstream ss(line);

        string id, family, n, replicate, capacity;

        getline(ss, id, ',');
        getline(ss, family, ',');
        getline(ss, n, ',');
        getline(ss, replicate, ',');
        getline(ss, capacity, ',');

        if (id.empty()) continue;

        Instance inst;

        inst.id = id;
        inst.family = family;
        inst.n = stoi(n);
        inst.replicate = stoi(replicate);
        inst.capacity = stoll(capacity);

        instances[id] = inst;
    }

    file.close();
    return true;
}

// ------------------------------------
// READ ITEMS
// ------------------------------------

bool readItems(
    const string& filename,
    map<string, Instance>& instances
) {
    ifstream file(filename.c_str());

    if (!file.is_open()) {
        cout << "ERROR: Cannot open " << filename << endl;
        return false;
    }

    string line;
    getline(file, line);

    while (getline(file, line)) {
        stringstream ss(line);

        string id, index, weight, profit;

        getline(ss, id, ',');
        getline(ss, index, ',');
        getline(ss, weight, ',');
        getline(ss, profit, ',');

        if (instances.find(id) != instances.end()) {
            Item item;

            item.index = stoi(index);
            item.weight = stoll(weight);
            item.profit = stoll(profit);

            instances[id].items.push_back(item);
        }
    }

    file.close();

    for (map<string, Instance>::iterator it =
         instances.begin(); it != instances.end(); ++it) {

        sort(
            it->second.items.begin(),
            it->second.items.end(),
            [](const Item& a, const Item& b) {
                return a.index < b.index;
            }
        );
    }

    return true;
}

// ------------------------------------
// RECURSIVE DFS
// ------------------------------------

void recursiveDFS(
    const vector<Item>& items,
    int pos,
    long long weight,
    long long profit,
    long long capacity,
    vector<int>& selected,
    Result& result,
    steady_clock::time_point deadline
) {
    if (steady_clock::now() >= deadline) {
        result.timeout = true;
        return;
    }

    if (profit > result.bestProfit) {
        result.bestProfit = profit;
        result.selectedItems = selected;
    }

    if (pos >= (int)items.size()) {
        return;
    }

    // Include item
    if (weight + items[pos].weight <= capacity) {

        selected.push_back(items[pos].index);

        recursiveDFS(
            items,
            pos + 1,
            weight + items[pos].weight,
            profit + items[pos].profit,
            capacity,
            selected,
            result,
            deadline
        );

        selected.pop_back();

        if (result.timeout) return;
    }

    // Exclude item
    recursiveDFS(
        items,
        pos + 1,
        weight,
        profit,
        capacity,
        selected,
        result,
        deadline
    );
}

Result runRecursiveDFS(const Instance& inst) {

    Result result;
    vector<int> selected;

    steady_clock::time_point start = steady_clock::now();

    steady_clock::time_point deadline =
        start + milliseconds((long long)TIME_LIMIT_MS);

    recursiveDFS(
        inst.items,
        0,
        0,
        0,
        inst.capacity,
        selected,
        result,
        deadline
    );

    steady_clock::time_point end = steady_clock::now();

    result.timeMs =
        duration<double, milli>(end - start).count();

    return result;
}

// ------------------------------------
// ITERATIVE DFS
// ------------------------------------

Result runIterativeDFS(const Instance& inst) {

    Result result;

    steady_clock::time_point start = steady_clock::now();

    steady_clock::time_point deadline =
        start + milliseconds((long long)TIME_LIMIT_MS);

    vector<Node> stack;

    Node root;

    root.nextItem = 0;
    root.currentWeight = 0;
    root.currentProfit = 0;

    stack.push_back(root);

    while (!stack.empty()) {

        if (steady_clock::now() >= deadline) {
            result.timeout = true;
            break;
        }

        Node current = stack.back();
        stack.pop_back();

        if (current.currentProfit > result.bestProfit) {
            result.bestProfit = current.currentProfit;
            result.selectedItems = current.selectedItems;
        }

        if (current.nextItem >= (int)inst.items.size()) {
            continue;
        }

        int i = current.nextItem;

        // Exclude item
        Node excludeNode = current;

        excludeNode.nextItem = i + 1;

        stack.push_back(excludeNode);

        // Include item
        if (
            current.currentWeight + inst.items[i].weight
            <= inst.capacity
        ) {

            Node includeNode = current;

            includeNode.nextItem = i + 1;

            includeNode.currentWeight += inst.items[i].weight;

            includeNode.currentProfit += inst.items[i].profit;

            includeNode.selectedItems.push_back(
                inst.items[i].index
            );

            stack.push_back(includeNode);
        }
    }

    steady_clock::time_point end = steady_clock::now();

    result.timeMs =
        duration<double, milli>(end - start).count();

    return result;
}

// ------------------------------------
// MEMORY
// ------------------------------------

double getMemoryMB() {

    PROCESS_MEMORY_COUNTERS pmc;

    if (
        GetProcessMemoryInfo(
            GetCurrentProcess(),
            &pmc,
            sizeof(pmc)
        )
    ) {
        return pmc.PeakWorkingSetSize /
            (1024.0 * 1024.0);
    }

    return 0.0;
}

// ------------------------------------
// SELECTED ITEMS TO STRING
// ------------------------------------

string selectedToString(const vector<int>& items) {

    stringstream ss;

    for (size_t i = 0; i < items.size(); i++) {

        if (i > 0) {
            ss << ";";
        }

        ss << items[i];
    }

    return ss.str();
}

// ------------------------------------
// MAIN
// ------------------------------------

int main() {

    string folders[] = {
        "n0010",
        "n0020",
        "n0030"
    };

    string outputFile =
        "dfs_benchmark_n0010_n0020_n0030.csv";

    set<string> completed;

    // Read old CSV
    ifstream oldFile(outputFile.c_str());

    if (oldFile.is_open()) {

        string line;

        getline(oldFile, line);

        while (getline(oldFile, line)) {

            stringstream ss(line);

            string folder;
            string instanceId;

            getline(ss, folder, ',');
            getline(ss, instanceId, ',');

            if (!folder.empty() && !instanceId.empty()) {

                completed.insert(
                    folder + "|" + instanceId
                );
            }
        }

        oldFile.close();
    }

    cout << "Previously saved instances: "
         << completed.size() << endl;

    // Open CSV in append mode
    ofstream output;

output.open("test_output.csv", ios::out | ios::app);

if (output.fail()) {
    cout << "ERROR: Cannot open output CSV!" << endl;
    cout << "Filename: " << outputFile << endl;
    cout << "Check the filename and file permissions." << endl;
    return 1;
}

    // Create header only if CSV is empty
    if (completed.empty()) {

        output
            << "folder,instance_id,family,n,replicate,capacity,"
            << "status,recursive_dfs_value,iterative_dfs_value,"
            << "optimal_value,selected_item_indices,"
            << "recursive_dfs_exTime,iterative_dfs_exTime,"
            << "memory_mb\n";
    }

    // Process datasets
    for (int f = 0; f < 3; f++) {

        string folder = folders[f];

        string instancesFile =
            "instances_" + folder + ".csv";

        string itemsFile =
            "items_" + folder + ".csv";

        map<string, Instance> instances;

        cout << "\nProcessing " << folder << endl;

        if (!readInstances(instancesFile, instances)) {
            return 1;
        }

        if (!readItems(itemsFile, instances)) {
            return 1;
        }

        int processed = 0;
        int skipped = 0;

        for (
            map<string, Instance>::iterator it =
            instances.begin();
            it != instances.end();
            ++it
        ) {

            Instance& inst = it->second;

            string key = folder + "|" + inst.id;

            // Skip instances already saved
            if (completed.count(key)) {

                skipped++;

                continue;
            }

            cout << "\nProcessing " << inst.id << endl;

            // Run Recursive DFS
            Result recursiveResult =
                runRecursiveDFS(inst);

            // Run Iterative DFS
            Result iterativeResult =
                runIterativeDFS(inst);

            string status =
                string("recursive=") +
                (recursiveResult.timeout
                    ? "TIMEOUT" : "COMPLETED") +
                ";iterative=" +
                (iterativeResult.timeout
                    ? "TIMEOUT" : "COMPLETED");

            string recursiveValue =
                recursiveResult.timeout
                ? ""
                : to_string(recursiveResult.bestProfit);

            string iterativeValue =
                iterativeResult.timeout
                ? ""
                : to_string(iterativeResult.bestProfit);

            string optimalValue = "";
            string selectedItems = "";

            if (!recursiveResult.timeout) {

                optimalValue =
                    to_string(recursiveResult.bestProfit);

                selectedItems =
                    selectedToString(
                        recursiveResult.selectedItems
                    );
            }
            else if (!iterativeResult.timeout) {

                optimalValue =
                    to_string(iterativeResult.bestProfit);

                selectedItems =
                    selectedToString(
                        iterativeResult.selectedItems
                    );
            }

            output
                << folder << ","
                << inst.id << ","
                << inst.family << ","
                << inst.n << ","
                << inst.replicate << ","
                << inst.capacity << ","
                << status << ","
                << recursiveValue << ","
                << iterativeValue << ","
                << optimalValue << ","
                << "\"" << selectedItems << "\","
                << (recursiveResult.timeout
                    ? "" : to_string(recursiveResult.timeMs))
                << ","
                << (iterativeResult.timeout
                    ? "" : to_string(iterativeResult.timeMs))
                << ","
                << getMemoryMB()
                << "\n";

            output.flush();

            completed.insert(key);

            processed++;

            cout << "Saved: " << inst.id
                 << " | " << status << endl;
        }

        cout << "\n" << folder << " finished."
             << "\nPreviously saved: " << skipped
             << "\nNewly processed: " << processed
             << "\nTotal instances: " << instances.size()
             << endl;
    }

    output.close();

    cout << "\n================================" << endl;
    cout << "BENCHMARK FINISHED!" << endl;
    cout << "Output: " << outputFile << endl;
    cout << "Total saved instances: "
         << completed.size() << endl;
    cout << "================================" << endl;

    return 0;
}