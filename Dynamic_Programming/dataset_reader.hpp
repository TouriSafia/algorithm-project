
#ifndef DATASET_READER_HPP
#define DATASET_READER_HPP

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

using namespace std;

//the record of 1 item (child of instance)
struct Item {
    int item_index;
    int weight;
    long long profit;
};

//the record of 1 instance (parent of item)
struct Instance {
    string instance_id;
    string family;
    int n;
    int replicate;
    int capacity;
    vector<Item> items;
};

vector<Instance> read_dataset(string folder, string size) {
    string items_path     = folder + "/knapsack_" + size + "/items_" + size + ".csv";
    string instances_path = folder + "/knapsack_" + size + "/instances_" + size + ".csv";

    vector<Item> all_items;
    vector<Instance> all_instances;
    vector<string> instance_id_of_each_item;
    string line;

    //read items file
    ifstream items_file(items_path);
    getline(items_file, line); //skip header line

    while (getline(items_file, line)) {
        if (line.empty()) continue;//if there's a blank empty line skip the rest of the loop and jump immediately to the next line
        
        stringstream line_stream(line);//chop the line at every comma

        string instance_id_temp;
        string text_to_number;//convert the text of columns 2,3,4 to a number
        Item item;//store the numbers in the temp item record

        getline(line_stream, instance_id_temp, ',');//column 1

        getline(line_stream, text_to_number, ',');//column 2
        item.item_index = stoi(text_to_number);

        getline(line_stream, text_to_number, ',');//column 3
        item.weight = stoi(text_to_number);

        getline(line_stream, text_to_number, ',');//column 4
        item.profit = stoll(text_to_number);

        all_items.push_back(item);

        instance_id_of_each_item.push_back(instance_id_temp);
    }

    //read instances file and copy its items
    ifstream instances_file(instances_path);
    getline(instances_file, line);

    while (getline(instances_file, line)) {
        if (line.empty()) continue;

        stringstream line_stream(line);
        string text_to_number;
        Instance inst;

        getline(line_stream, inst.instance_id, ',');//column 1
    
        getline(line_stream, inst.family, ',');//column 2

        getline(line_stream, text_to_number, ',');//column 3
        inst.n = stoi(text_to_number);

        getline(line_stream, text_to_number, ',');//column 4
        inst.replicate = stoi(text_to_number);

        getline(line_stream, text_to_number, ',');//column 5
        inst.capacity = stoi(text_to_number);

        //we check the instance_id_of_each_item,if it matches instance_id of the temp instance record then,copy every item that belongs to this instance_id into the items of instance 
        for (int i = 0; i < all_items.size(); i++) {
            if (instance_id_of_each_item[i] == inst.instance_id) {
                inst.items.push_back(all_items[i]);
            }
        }
        all_instances.push_back(inst);
    }
    return all_instances;
}
#endif


