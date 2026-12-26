#pragma once
#include "store.hpp"
#include <vector>
#include <algorithm>
namespace bb {
struct Rules {
    int cpu=90,ram=90,gpu=95,temp=85,hold=3,stutter=33;
};
struct Incident {
    int metric;
    long long first,last;
    double peak;
    int count;
};
inline std::vector<Incident> anomalies(const History& rows,const Rules& r){
    std::vector<Incident> result;
    for(auto [i,limit]:{std::pair{0,r.cpu},std::pair{1,r.ram},std::pair{4,r.gpu},std::pair{6,r.temp}}){
        Incident current{i};
        auto finish=[&]{
            if(current.count>=r.hold)result.push_back(current);
            current=Incident{i};
        };
        for(auto& row:rows){
            auto value=row.value[i];
            if(current.count&&(row.time-current.last>1800||value<limit))finish();
            if(value<limit)continue;
            if(!current.count)current.first=row.time;
            current.last=row.time;
            current.peak=std::max(current.peak,value);
            current.count++;
        }
        finish();
    }
    std::sort(result.begin(),result.end(),[](auto& a,auto& b){return a.last>b.last;});
    return result;
}
}
