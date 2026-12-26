#pragma once
#include "analysis.hpp"
#include <fstream>
namespace bb {
inline Rules readRules(std::istream& in){
    Rules r;
    if(!(in>>r.cpu>>r.ram>>r.gpu>>r.temp>>r.hold>>r.stutter))return {};
    for(int v:{r.cpu,r.ram,r.gpu})if(v<1||v>100)return {};
    if(r.temp<30||r.temp>120||r.hold<1||r.hold>60||r.stutter<8||r.stutter>250)return {};
    return r;
}
inline Rules loadRules(){
    try{
        std::ifstream in(location().parent_path()/L"thresholds.txt");
        return readRules(in);
    }catch(...){return {};}
}
inline bool saveRules(const Rules& r){
    try{
        std::ofstream out(location().parent_path()/L"thresholds.txt");
        out<<r.cpu<<' '<<r.ram<<' '<<r.gpu<<' '<<r.temp<<' '<<r.hold<<' '<<r.stutter<<'\n';
        out.close();return bool(out);
    }catch(...){return false;}
}
}
