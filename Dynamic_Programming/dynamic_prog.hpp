#ifndef DYNAMIC_ALGORITHM_HPP
#define DYNAMIC_ALGORITHM_HPP

#include <iostream>
#include <vector>
#include <algorithm>
#include "dataset_reader.hpp"

using namespace std;

//record stores optimal value & selected item indices
struct Result {
    long long optimal_value;
    vector<int> selected_item_indices;
};

//Recursive Dynamic Programming (Top-Down with Memoization)
long long recursive_top_down(int i, int current_capacity, const vector<Item>& items, vector<vector<long long>>& memoization) {
    //base case
    if (i == 0 || current_capacity == 0) {//if there are 0 items left or 0 space left so we cant add any more profit
        return 0;
    }

    if (memoization[i][current_capacity] != -1) {//the problem is already solved
        return memoization[i][current_capacity];
    }

    int item_weight = items[i - 1].weight;
    long long item_profit = items[i - 1].profit;

    //recurrence
    if (item_weight > current_capacity) {
        //the item is heavier than current capacity so we check item i - 1 with the same capacity
        memoization[i][current_capacity] = recursive_top_down(i - 1, current_capacity, items, memoization);
    } else { //the item fits,we have 2 options and we take the max between em
        
        long long leave = recursive_top_down(i - 1, current_capacity, items, memoization);
        //in take we add the profit and the capacity shrinks
        long long take = item_profit + recursive_top_down(i - 1, current_capacity - item_weight, items, memoization);

        memoization[i][current_capacity] = max(leave, take);
    }
    return memoization[i][current_capacity];
}

Result return_result_top_down(const Instance& inst) {
    //memoization saves the best profit,we initialize every cell in every row to -1 bcz it's not solved yet
    vector<vector<long long>> memoization(inst.n + 1, vector<long long>(inst.capacity + 1, -1));
    //start from inst.n items and full inst.capacity
    long long optimal_value = recursive_top_down(inst.n, inst.capacity, inst.items, memoization);

    //Backtracking (walk backward from inst.n down to 1 to get the selected item indices)
    vector<int> selected_item_indices;
    int remaining_capacity = inst.capacity;

    for (int i = inst.n; i >= 1; i--) {
        //profit of leave with the same remaining_capacity
        long long profit_of_leave = recursive_top_down(i - 1, remaining_capacity, inst.items, memoization);

        //something changed so we took the item, push the item_index of the selected item into the selected_item_indices
        if (memoization[i][remaining_capacity] != profit_of_leave) {
            selected_item_indices.push_back(inst.items[i - 1].item_index);
            remaining_capacity -= inst.items[i - 1].weight; //since we added the item to the bag, the capacity decreases
        }
    }
    //reverse it so item indices are ordered from smallest to largest
    reverse(selected_item_indices.begin(), selected_item_indices.end());

    return {optimal_value, selected_item_indices};
}


//Iterative Dynamic Programming (Bottom-Up with Tabulation)
Result return_result_bottom_up(const Instance& inst) {
    //base case:initialize item,capacity to 0
    vector<vector<long long>> tabulation(inst.n + 1, vector<long long>(inst.capacity + 1, 0));

    //fill the table row by row 
    for (int i = 1; i <= inst.n; i++) {
        int item_weight = inst.items[i - 1].weight;
        long long item_profit = inst.items[i - 1].profit;
        //check capacity,inst.capacity=max capacity of the bag
        for (int current_capacity = 0; current_capacity <= inst.capacity; current_capacity++) {
            //recurrence
            if (item_weight > current_capacity) {
                //item is too heavy, get the previous profit
                tabulation[i][current_capacity] = tabulation[i - 1][current_capacity];
            } else {
                //item fits,take the max between leave and take
                long long leave = tabulation[i - 1][current_capacity];
                long long take = item_profit + tabulation[i - 1][current_capacity - item_weight];
                tabulation[i][current_capacity] = max(leave, take);
            }
        }
    }
    long long optimal_value = tabulation[inst.n][inst.capacity];


    //selected_item_indices
    //Backtracking from inst.n down to 1 to recover selected item indices
    vector<int> selected_item_indices;
    int current_capacity = inst.capacity;

    for (int i = inst.n; i >= 1; i--) {
        //something changed compared to previous row
        if (tabulation[i][current_capacity] != tabulation[i - 1][current_capacity]) {
            selected_item_indices.push_back(inst.items[i - 1].item_index);
            current_capacity -= inst.items[i - 1].weight;//since we added the item to the bag, the capacity decreases
        }
    }
    reverse(selected_item_indices.begin(), selected_item_indices.end());

    return {optimal_value, selected_item_indices};
}
#endif
 