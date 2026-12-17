#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include "dataset_reader.hpp"
#include "dynamic_prog.hpp"

using namespace std;
using namespace std::chrono;

int main() {
    string dataset_folder = "knapsack_dataset_students";

    vector<string> folders = {
        "n0010", "n0020", "n0030", "n0050", "n0075",
        "n0100", "n0150", "n0250", "n0400", "n0650",
        "n1000", "n1600", "n2500", "n4000", "n10000"
    };

    ofstream out_csv("dp_results.csv");
    out_csv << "folder,instance_id,family,n,replicate,capacity,top_down_value,bottom_up_value,optimal_value,selected_item_indices,top_down_exTime,bottom_up_exTime,memory_mb\n";

    //max safe table cells (~400 mb ram limit)
    const long long max_cells = 50000000;

    for (int f = 0; f < folders.size(); f++) {
        string folder = folders[f];
        cout << "[" << (f + 1) << "/15] Running " << folder << "..." << endl; //to track the progress in terminal

        vector<Instance> all_instances = read_dataset(dataset_folder, folder);

        if (all_instances.empty()) {
            cout << "load error " << folder << endl;
            continue;
        }

        for (int i = 0; i < all_instances.size(); i++) { //copy the current instance into inst
            Instance inst = all_instances[i];

            //calculate DP 2D table memory in mb
            long long total_cells = (long long)(inst.n + 1) * (inst.capacity + 1); //how much cells it needs
            double memory_mb = (total_cells * sizeof(long long)) / (1024.0 * 1024.0); //memory in mb

            if (total_cells > max_cells) {
                out_csv << folder << "," << inst.instance_id << "," << inst.family << ","
                        << inst.n << "," << inst.replicate << "," << inst.capacity
                        << ",MEMORY_LIMIT_EXCEEDED\n";
                continue;
            }

            //measure Top-Down DP execution time (3runs)
            Result top_down_result; //empty record before starting the stopwatch so it stays alive after the loop finishes
            auto td_start = high_resolution_clock::now(); //captures the exact current moment in nanoseconds
            for (int repeat = 0; repeat < 3; repeat++) {
                top_down_result = return_result_top_down(inst);
            }
            auto td_end = high_resolution_clock::now();

            double top_down_exTime = duration<double, milli>(td_end - td_start).count() / 3.0;

            //measure Bottom-Up DP execution time (3 runs)
            Result bottom_up_result;
            auto bu_start = high_resolution_clock::now();
            for (int repeat = 0; repeat < 3; repeat++) {
                bottom_up_result = return_result_bottom_up(inst);
            }
            auto bu_end = high_resolution_clock::now();

            double bottom_up_exTime = duration<double, milli>(bu_end - bu_start).count() / 3.0;

            //verify that both algorithms return the same optimal value
            string optimal_value = (top_down_result.optimal_value == bottom_up_result.optimal_value) ? "MATCH" : "DISMATCH";

            //write columns
            out_csv << folder << "," << inst.instance_id << "," << inst.family << ","
                    << inst.n << "," << inst.replicate << "," << inst.capacity << ","
                    << top_down_result.optimal_value << "," << bottom_up_result.optimal_value << ","
                    << optimal_value << ",";

            //column selected_item_indices, both algorithms solve the exact same problem and find the exact same optimal solution so their selected_item_indices lists are identical
            for (int k = 0; k < top_down_result.selected_item_indices.size(); k++) { //because selected_item_indices is a vector<int>, we cant send it directly into out_csv <<
                out_csv << top_down_result.selected_item_indices[k];

                if (k + 1 < top_down_result.selected_item_indices.size()) {
                    out_csv << ";";
                }
            }
            //the rest of the columns
            out_csv << "," << top_down_exTime << "," << bottom_up_exTime << "," << memory_mb << "\n";
        }
        cout << "Finished\n";
    }
    out_csv.close();
    cout << "\n results saved to dp_results.csv\n";
    return 0;
}
