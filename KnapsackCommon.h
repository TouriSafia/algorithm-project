#ifndef KNAPSACK_COMMON_H
#define KNAPSACK_COMMON_H
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Instance { std::string id, family; int n=0, replicate=0; double capacity=0; };
struct Item { std::string id; int index=0; double weight=0, profit=0; };
struct Selected { int index; double weight, profit, fraction, weightTaken, profitGained; };
struct Result { double profit=0; std::vector<Selected> selected; };
enum class Strategy { HighestProfit, LowestWeight, HighestRatio };

inline std::string trim(const std::string& s) {
    const std::string ws=" \t\r\n";
    size_t a=s.find_first_not_of(ws);
    if(a==std::string::npos) return "";
    return s.substr(a,s.find_last_not_of(ws)-a+1);
}
inline std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> v; std::stringstream ss(line); std::string x;
    while(std::getline(ss,x,',')) v.push_back(trim(x));
    return v;
}
inline std::string joinPath(const std::string& a,const std::string& b) {
    if(a.empty()) return b;
    char c=a[a.size()-1];
    return (c=='\\'||c=='/') ? a+b : a+"\\"+b;
}
inline bool isDirectory(const std::string& p) {
    DWORD a=GetFileAttributesA(p.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY);
}
inline std::vector<std::string> datasetFolders(const std::string& root) {
    WIN32_FIND_DATAA d; HANDLE h=FindFirstFileA(joinPath(root,"*").c_str(),&d);
    if(h==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot read data folder: "+root);
    std::vector<std::string> v;
    do {
        std::string n=d.cFileName;
        if(n!="." && n!=".." && (d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) &&
           n.find("knapsack_n")==0) v.push_back(joinPath(root,n));
    } while(FindNextFileA(h,&d));
    FindClose(h); std::sort(v.begin(),v.end()); return v;
}
inline std::string findCsv(const std::string& folder,const std::string& prefix) {
    WIN32_FIND_DATAA d; HANDLE h=FindFirstFileA(joinPath(folder,"*.csv").c_str(),&d);
    if(h==INVALID_HANDLE_VALUE) throw std::runtime_error("No CSV files in: "+folder);
    std::string result;
    do {
        std::string n=d.cFileName;
        if(!(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && n.find(prefix)==0) {
            result=joinPath(folder,n); break;
        }
    } while(FindNextFileA(h,&d));
    FindClose(h);
    if(result.empty()) throw std::runtime_error("Missing "+prefix+" CSV in "+folder);
    return result;
}
inline std::vector<Instance> readInstances(const std::string& path) {
    std::ifstream f(path.c_str());
    if(!f) throw std::runtime_error("Cannot open: "+path);
    std::vector<Instance> v; std::string line; std::getline(f,line);
    while(std::getline(f,line)) {
        if(trim(line).empty()) continue;
        std::vector<std::string> c=splitCsv(line);
        if(c.size()<5) throw std::runtime_error("Invalid instance row: "+line);
        Instance x; x.id=c[0]; x.family=c[1]; x.n=std::stoi(c[2]);
        x.replicate=std::stoi(c[3]); x.capacity=std::stod(c[4]);
        if(x.capacity<0) throw std::runtime_error("Negative capacity: "+x.id);
        v.push_back(x);
    }
    return v;
}
inline std::map<std::string,std::vector<Item> > readItems(const std::string& path) {
    std::ifstream f(path.c_str());
    if(!f) throw std::runtime_error("Cannot open: "+path);
    std::map<std::string,std::vector<Item> > m; std::string line; std::getline(f,line);
    while(std::getline(f,line)) {
        if(trim(line).empty()) continue;
        std::vector<std::string> c=splitCsv(line);
        if(c.size()<4) throw std::runtime_error("Invalid item row: "+line);
        Item x; x.id=c[0]; x.index=std::stoi(c[1]);
        x.weight=std::stod(c[2]); x.profit=std::stod(c[3]);
        if(x.weight<=0) throw std::runtime_error("Non-positive weight: "+x.id);
        m[x.id].push_back(x);
    }
    return m;
}
inline Result solve(std::vector<Item> items,double capacity,Strategy s) {
    const auto tie=[](const Item& a,const Item& b){return a.index<b.index;};
    if(s==Strategy::HighestProfit) {
        std::sort(items.begin(),items.end(),[&](const Item&a,const Item&b){
            if(a.profit!=b.profit) return a.profit>b.profit; return tie(a,b);
        });
    } else if(s==Strategy::LowestWeight) {
        std::sort(items.begin(),items.end(),[&](const Item&a,const Item&b){
            if(a.weight!=b.weight) return a.weight<b.weight; return tie(a,b);
        });
    } else {
        std::sort(items.begin(),items.end(),[&](const Item&a,const Item&b){
            double ra=a.profit/a.weight, rb=b.profit/b.weight;
            if(ra!=rb) return ra>rb; return tie(a,b);
        });
    }
    Result r; double remaining=capacity;
    for(size_t i=0;i<items.size() && remaining>0.0;++i) {
        const Item& x=items[i];
        double fraction=(remaining>=x.weight)?1.0:remaining/x.weight;
        if(fraction<=0) continue;
        double wt=fraction*x.weight, pg=fraction*x.profit;
        r.profit+=pg;
        Selected z={x.index,x.weight,x.profit,fraction,wt,pg};
        r.selected.push_back(z);
        remaining-=wt; if(remaining<1e-10) remaining=0;
    }
    return r;
}
inline std::string strategyName(Strategy s) {
    if(s==Strategy::HighestProfit) return "highest_profit";
    if(s==Strategy::LowestWeight) return "lowest_weight";
    return "highest_ratio";
}
inline void runBenchmark(const std::string& root,Strategy strategy,int repetitions=5) {
    if(!isDirectory(root)) throw std::runtime_error("Data folder not found: "+root);
    if(repetitions<1) repetitions=1;
    CreateDirectoryA("results",NULL);
    std::string name=strategyName(strategy);
    std::string summaryPath=joinPath("results",name+"_summary.csv");
    std::string detailsPath=joinPath("results",name+"_details.csv");
    std::ofstream summary(summaryPath.c_str()), details(detailsPath.c_str());
    if(!summary||!details) throw std::runtime_error("Cannot create files in results/");
    summary<<"dataset,n,instance_id,family,replicate,capacity,total_profit,average_time_us\n";
    details<<"dataset,instance_id,family,item_index,weight,profit,fraction,weight_taken,profit_gained\n";
    summary<<std::fixed<<std::setprecision(8); details<<std::fixed<<std::setprecision(8);
    std::vector<std::string> folders=datasetFolders(root);
    if(folders.empty()) throw std::runtime_error("No knapsack_nXXXX folders found in "+root);
    size_t total=0;
    for(size_t fi=0;fi<folders.size();++fi) {
        std::string ip=findCsv(folders[fi],"instances_"), xp=findCsv(folders[fi],"items_");
        std::vector<Instance> instances=readInstances(ip);
        std::map<std::string,std::vector<Item> > items=readItems(xp);
        std::string dataset=folders[fi]; size_t slash=dataset.find_last_of("\\/");
        if(slash!=std::string::npos) dataset=dataset.substr(slash+1);
        std::cout<<"Processing "<<dataset<<" ("<<instances.size()<<" instances)...\n";
        for(size_t i=0;i<instances.size();++i) {
            const Instance& in=instances[i];
            std::map<std::string,std::vector<Item> >::const_iterator it=items.find(in.id);
            if(it==items.end()) throw std::runtime_error("No items found for "+in.id);
            const std::vector<Item>& original=it->second;
            if((int)original.size()!=in.n)
                std::cerr<<"Warning: "<<in.id<<" declares n="<<in.n<<" but has "<<original.size()<<" items.\n";
            double elapsed=0;
            for(int k=0;k<repetitions;++k) {
                std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
                Result timed=solve(original,in.capacity,strategy);
                volatile double keep=timed.profit; (void)keep;
                std::chrono::steady_clock::time_point finish=std::chrono::steady_clock::now();
                elapsed+=std::chrono::duration<double,std::micro>(finish-start).count();
            }
            Result answer=solve(original,in.capacity,strategy);
            summary<<dataset<<','<<in.n<<','<<in.id<<','<<in.family<<','<<in.replicate<<','
                   <<in.capacity<<','<<answer.profit<<','<<elapsed/repetitions<<'\n';
            for(size_t j=0;j<answer.selected.size();++j) {
                const Selected& z=answer.selected[j];
                details<<dataset<<','<<in.id<<','<<in.family<<','<<z.index<<','
                       <<z.weight<<','<<z.profit<<','<<z.fraction<<','
                       <<z.weightTaken<<','<<z.profitGained<<'\n';
            }
            ++total;
        }
    }
    std::cout<<"\nFinished "<<name<<". Instances processed: "<<total
             <<"\nSummary: "<<summaryPath<<"\nDetails: "<<detailsPath<<"\n";
}
#endif
