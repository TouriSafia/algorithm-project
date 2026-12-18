#include "KnapsackCommon.h"
int main(int argc,char* argv[]) {
    std::string data=(argc>=2)?argv[1]:"data";
    int repetitions=(argc>=3)?std::stoi(argv[2]):5;
    try { runBenchmark(data,Strategy::HighestProfit,repetitions); }
    catch(const std::exception& e) { std::cerr<<"Error: "<<e.what()<<'\n'; return 1; }
    return 0;
}
