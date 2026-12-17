#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <string>
#include <chrono>
#include <unordered_map>

#ifdef _WIN32
    #include <windows.h>
    #include <psapi.h>
#else
    #include <sys/resource.h>
#endif

using namespace std;

struct Item {
    int id;
    long long weight;
    long long value;
};

struct InstanceSpec {
    string instance_id;
    string family;
    int n;
    int replicate;
    long long capacity;
};

struct Node {
    int level;
    long long current_weight;
    long long current_value;
    vector<int> selected_indices;
};

struct BFSResult {
    long long optimal_value;
    long long total_weight;
    vector<int> selected_ids;
    double avg_time_ms;
    double process_rss_mb;
    bool timed_out;
    bool out_of_memory;
};

string trim(const string& s) {
    size_t start = 0;
    while (start < s.size() &&
          (s[start] == ' ' || s[start] == '\t' ||
           s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    size_t end = s.size();
    while (end > start &&
          (s[end - 1] == ' ' || s[end - 1] == '\t' ||
           s[end - 1] == '\r' || s[end - 1] == '\n')) {
        end--;
    }
    return s.substr(start, end - start);
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] >= 'A' && s[i] <= 'Z')
            s[i] = s[i] + ('a' - 'A');
    }
    return s;
}

vector<string> splitCSVLine(const string& line) {
    vector<string> cols;
    stringstream ss(line);
    string cell;
    char delim = (line.find(';') != string::npos) ? ';' : ',';

    while (getline(ss, cell, delim))
        cols.push_back(trim(cell));

    return cols;
}

double getPeakProcessMemoryMB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;

    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return static_cast<double>(pmc.PeakWorkingSetSize) /
               (1024.0 * 1024.0);

    return 0.0;
#else
    struct rusage usage;

    if (getrusage(RUSAGE_SELF, &usage) == 0)
        return static_cast<double>(usage.ru_maxrss) / 1024.0;

    return 0.0;
#endif
}

bool loadItemsByInstance(
    const string& path,
    unordered_map<string, vector<Item>>& items_by_inst,
    vector<Item>& shared_items
) {
    ifstream fin(path);
    if (!fin.is_open()) return false;

    items_by_inst.clear();
    shared_items.clear();

    string line;
    bool first_line = true;
    int col_inst = -1, col_id = -1, col_w = -1, col_v = -1;

    unordered_map<string, int> inst_counters;
    int shared_counter = 0;

    while (getline(fin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        vector<string> cols = splitCSVLine(line);
        if (cols.empty()) continue;

        if (first_line) {
            first_line = false;
            bool has_header = false;

            for (size_t i = 0; i < cols.size(); ++i) {
                string lc = toLower(cols[i]);

                if (lc == "instance_id" || lc == "instance" ||
                    lc == "inst_id") {
                    col_inst = i;
                    has_header = true;
                }
                else if (lc == "id" || lc == "item_id" ||
                         lc == "item" || lc == "index") {
                    col_id = i;
                    has_header = true;
                }
                else if (lc == "weight" || lc == "w" || lc == "poids") {
                    col_w = i;
                    has_header = true;
                }
                else if (lc == "value" || lc == "val" || lc == "v" ||
                         lc == "profit" || lc == "valeur") {
                    col_v = i;
                    has_header = true;
                }
            }

            if (has_header) continue;

            if (cols.size() >= 4) {
                col_inst = 0; col_id = 1; col_w = 2; col_v = 3;
            }
            else if (cols.size() == 3) {
                col_id = 0; col_w = 1; col_v = 2;
            }
            else if (cols.size() == 2) {
                col_w = 0; col_v = 1;
            }
        }

        int max_wv = (col_w > col_v) ? col_w : col_v;

        if (col_w < 0 || col_v < 0 ||
            static_cast<int>(cols.size()) <= max_wv)
            continue;

        string inst_key =
            (col_inst >= 0 && col_inst < (int)cols.size())
            ? cols[col_inst] : "";

        int fallback_idx = inst_key.empty()
            ? shared_counter : inst_counters[inst_key];

        int item_id = fallback_idx;

        if (col_id >= 0 && col_id < (int)cols.size()) {
            try {
                item_id = stoi(cols[col_id]);
            } catch (...) {
                item_id = fallback_idx;
            }
        }

        long long w = 0, v = 0;

        try {
            w = stoll(cols[col_w]);
            v = stoll(cols[col_v]);
        } catch (...) {
            continue;
        }

        if (w < 0 || v < 0) continue;

        if (!inst_key.empty()) {
            items_by_inst[inst_key].push_back({item_id, w, v});
            inst_counters[inst_key]++;
        } else {
            shared_items.push_back({item_id, w, v});
            shared_counter++;
        }
    }

    return (!items_by_inst.empty() || !shared_items.empty());
}

bool loadInstancesCSV(
    const string& path,
    vector<InstanceSpec>& instances
) {
    ifstream fin(path);
    if (!fin.is_open()) return false;

    instances.clear();

    string line;
    bool first_line = true;

    int col_inst = -1, col_fam = -1, col_n = -1;
    int col_rep = -1, col_cap = -1;
    int auto_idx = 1;

    while (getline(fin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        vector<string> cols = splitCSVLine(line);
        if (cols.empty()) continue;

        if (first_line) {
            first_line = false;
            bool has_header = false;

            for (size_t i = 0; i < cols.size(); ++i) {
                string lc = toLower(cols[i]);

                if (lc == "instance_id" || lc == "instance" || lc == "id") {
                    col_inst = i; has_header = true;
                }
                else if (lc == "family" || lc == "type" || lc == "class") {
                    col_fam = i; has_header = true;
                }
                else if (lc == "n" || lc == "num_items" || lc == "items") {
                    col_n = i; has_header = true;
                }
                else if (lc == "replicate" || lc == "rep" || lc == "run") {
                    col_rep = i; has_header = true;
                }
                else if (lc == "capacity" || lc == "cap" ||
                         lc == "w" || lc == "max_weight") {
                    col_cap = i; has_header = true;
                }
            }

            if (has_header) continue;

            if (cols.size() >= 5) {
                col_inst = 0; col_fam = 1; col_n = 2;
                col_rep = 3; col_cap = 4;
            }
            else if (cols.size() >= 2) {
                col_inst = 0;
                col_cap = cols.size() - 1;
            }
            else {
                col_cap = 0;
            }
        }

        if (col_cap < 0 || col_cap >= (int)cols.size())
            continue;

        string inst_id =
            (col_inst >= 0 && col_inst < (int)cols.size() &&
             !cols[col_inst].empty())
            ? cols[col_inst] : ("inst_" + to_string(auto_idx));

        string family =
            (col_fam >= 0 && col_fam < (int)cols.size() &&
             !cols[col_fam].empty())
            ? cols[col_fam] : "unknown";

        int n_val = 0;

        if (col_n >= 0 && col_n < (int)cols.size()) {
            try { n_val = stoi(cols[col_n]); }
            catch (...) { n_val = 0; }
        }

        int rep_val = auto_idx;

        if (col_rep >= 0 && col_rep < (int)cols.size()) {
            try { rep_val = stoi(cols[col_rep]); }
            catch (...) { rep_val = auto_idx; }
        }

        long long cap = 0;

        try { cap = stoll(cols[col_cap]); }
        catch (...) { continue; }

        instances.push_back({
            inst_id, family, n_val, rep_val, cap
        });

        auto_idx++;
    }

    return !instances.empty();
}

// BFS using a queue - no 64-bit mask limitation

bool runSingleBFS(
    long long capacity,
    const vector<Item>& items,
    long long& best_value,
    long long& best_weight,
    vector<int>& best_indices,
    double& elapsed_ms,
    double timeout_seconds
) {
    int n = static_cast<int>(items.size());

    best_value = 0;
    best_weight = 0;
    best_indices.clear();

    auto start_time = chrono::steady_clock::now();

    queue<Node> q;
    q.push(Node{0, 0, 0, {}});

    size_t step_counter = 0;

    while (!q.empty()) {
        if (++step_counter % 4096 == 0) {
            auto now = chrono::steady_clock::now();
            chrono::duration<double> running = now - start_time;

            if (running.count() > timeout_seconds) {
                elapsed_ms =
                    chrono::duration<double, milli>(now - start_time).count();
                return false;
            }
        }

        Node current = q.front();
        q.pop();

        if (current.current_value > best_value) {
            best_value = current.current_value;
            best_weight = current.current_weight;
            best_indices = current.selected_indices;
        }

        if (current.level == n) continue;

        int idx = current.level;

        // Include item
        if (items[idx].weight <= capacity - current.current_weight) {
            vector<int> new_indices = current.selected_indices;
            new_indices.push_back(idx);

            q.push(Node{
                idx + 1,
                current.current_weight + items[idx].weight,
                current.current_value + items[idx].value,
                new_indices
            });
        }

        // Exclude item
        q.push(Node{
            idx + 1,
            current.current_weight,
            current.current_value,
            current.selected_indices
        });
    }

    auto end_time = chrono::steady_clock::now();

    elapsed_ms =
        chrono::duration<double, milli>(end_time - start_time).count();

    return true;
}

BFSResult solveBFS(
    long long capacity,
    const vector<Item>& items,
    int num_runs,
    double timeout_seconds
) {
    long long best_value = 0, best_weight = 0;
    vector<int> best_indices;

    double total_ms = 0.0;
    int completed = 0;

    bool timed_out = false, oom = false;

    try {
        for (int r = 0; r < num_runs; ++r) {
            long long rv = 0, rw = 0;
            vector<int> ri;
            double rms = 0.0;

            bool ok = runSingleBFS(
                capacity, items, rv, rw, ri, rms, timeout_seconds
            );

            total_ms += rms;
            completed++;

            if (!ok) {
                timed_out = true;
                break;
            }

            best_value = rv;
            best_weight = rw;
            best_indices = ri;
        }
    }
    catch (const bad_alloc&) {
        oom = true;
    }

    vector<int> selected_ids;

    if (!timed_out && !oom) {
        for (int idx : best_indices)
            selected_ids.push_back(items[idx].id);
    }

    double avg_ms = completed > 0 ? total_ms / completed : 0.0;
    double rss_mb = getPeakProcessMemoryMB();

    return {
        best_value, best_weight, selected_ids,
        avg_ms, rss_mb, timed_out, oom
    };
}

string joinIndices(const vector<int>& ids) {
    string out;

    for (size_t i = 0; i < ids.size(); ++i) {
        out += to_string(ids[i]);
        if (i + 1 < ids.size()) out += ";";
    }

    return out;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: ./bfs_knapsack <folder_path> [num_runs] [timeout_sec]\n";
        return EXIT_FAILURE;
    }

    string folder = argv[1];

    while (!folder.empty() &&
          (folder.back() == '/' || folder.back() == '\\'))
        folder.pop_back();

    int num_runs = (argc >= 3) ? stoi(argv[2]) : 5;
    double timeout_sec = (argc >= 4) ? stod(argv[3]) : 30.0;

    string tag = folder;

    size_t last_sep = folder.find_last_of("/\\");
    if (last_sep != string::npos)
        tag = folder.substr(last_sep + 1);

    string suffix = tag;

    if (suffix.rfind("knapsack_", 0) == 0)
        suffix = suffix.substr(9);

    string items_path = folder + "/items_" + suffix + ".csv";
    string inst_path = folder + "/instances_" + suffix + ".csv";

    unordered_map<string, vector<Item>> items_by_inst;
    vector<Item> shared_items;
    vector<InstanceSpec> instances;

    if (!loadItemsByInstance(items_path, items_by_inst, shared_items)) {
        cerr << "Error reading items file: " << items_path << "\n";
        return EXIT_FAILURE;
    }

    if (!loadInstancesCSV(inst_path, instances)) {
        cerr << "Error reading instances file: " << inst_path << "\n";
        return EXIT_FAILURE;
    }

    ifstream check_hdr("bfs_results.csv");

    bool is_empty = (!check_hdr.good() ||
        check_hdr.peek() == ifstream::traits_type::eof());

    check_hdr.close();

    ofstream csv("bfs_results.csv", ios::app);

    if (is_empty) {
        csv << "folder,n,instance_id,family,replicate,capacity,status,"
            << "optimal_value,total_weight,avg_time_ms,process_rss_mb,"
            << "selected_items\n";
    }

    for (const auto& inst : instances) {
        const vector<Item>* inst_items = nullptr;

        auto it = items_by_inst.find(inst.instance_id);

        if (it != items_by_inst.end() && !it->second.empty())
            inst_items = &(it->second);
        else if (!shared_items.empty())
            inst_items = &shared_items;

        if (!inst_items || inst_items->empty())
            continue;

        int actual_n = static_cast<int>(inst_items->size());

        BFSResult res = solveBFS(
            inst.capacity, *inst_items, num_runs, timeout_sec
        );

        string status = res.out_of_memory ? "OOM" :
                        (res.timed_out ? "TIMEOUT" : "OK");

        cout << "[" << tag << " | " << inst.instance_id
             << " (" << inst.family << ", rep=" << inst.replicate
             << ") | n=" << actual_n
             << " | W=" << inst.capacity << "] "
             << "Status=" << status
             << " | OptVal=" << res.optimal_value
             << " | AvgTime=" << res.avg_time_ms << " ms"
             << " | RSS=" << res.process_rss_mb << " MB\n";

        csv << tag << "," << actual_n << "," << inst.instance_id
            << "," << inst.family << "," << inst.replicate
            << "," << inst.capacity << "," << status << ","
            << (status == "OK" ? res.optimal_value : 0) << ","
            << (status == "OK" ? res.total_weight : 0) << ","
            << res.avg_time_ms << "," << res.process_rss_mb
            << ",\"" << joinIndices(res.selected_ids) << "\"\n";

        csv.flush();
    }

    csv.close();
    return 0;
}