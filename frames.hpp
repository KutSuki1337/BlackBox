#pragma once
#include "trace.hpp"
#include <charconv>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <istream>
namespace bb {
struct Pacing {
    double fps{},p99{},peak{};
    int stalls{};
};
inline Pacing pacing(const Stream& stream,int threshold){
    std::vector<double> times(stream.intervals.begin(),stream.intervals.end());
    if(times.empty())return {};
    std::sort(times.begin(),times.end());
    double sum=std::accumulate(times.begin(),times.end(),0.);
    return {sum?1000.*times.size()/sum:0,times[size_t(std::ceil(times.size()*.99))-1],
        times.back(),int(std::count_if(times.begin(),times.end(),[&](double v){return v>=threshold;}))};
}
inline std::vector<std::string> columns(const std::string& line){
    std::vector<std::string> out(1);
    bool quote=false;
    for(char c:line){
        if(c=='"')quote=!quote;
        else if(c==','&&!quote)out.emplace_back();
        else if(c!='\r')out.back()+=c;
    }
    return out;
}
inline std::vector<Stream> presentCsv(std::istream& input){
    std::string line;
    getline(input,line);
    if(line.starts_with("\xef\xbb\xbf"))line.erase(0,3);
    auto header=columns(line);
    auto index=[&](const char* key){return size_t(std::find(header.begin(),header.end(),key)-header.begin());};
    auto frame=index("MsBetweenPresents"),pid=index("ProcessID"),chain=index("SwapChainAddress");
    if(frame==header.size())frame=index("FrameTime");
    if(frame==header.size())throw std::runtime_error("Expected FrameTime or MsBetweenPresents (ms)");
    std::map<Key,Stream> streams;
    size_t bytes=0;
    while(getline(input,line)){
        if((bytes+=line.size()+1)>32*1024*1024)throw std::runtime_error("CSV exceeds 32 MiB");
        auto row=columns(line);
        if(row.size()!=header.size())continue;
        double v=0;
        auto& t=row[frame];
        auto res=std::from_chars(t.data(),t.data()+t.size(),v);
        if(res.ec!=std::errc{}||res.ptr!=t.data()+t.size()||!std::isfinite(v)||v<=0||v>10000)continue;
        DWORD id=pid<row.size()?strtoul(row[pid].c_str(),nullptr,10):0;
        auto address=chain<row.size()?strtoull(row[chain].c_str(),nullptr,0):0;
        Key key{id,address};
        if(streams.size()>=64&&!streams.contains(key))continue;
        auto& s=streams[key];s.pid=id;s.chain=address;
        s.append(s.intervals,v);
    }
    std::vector<Stream> out;
    for(auto& [key,s]:streams)out.push_back(std::move(s));
    if(out.empty())throw std::runtime_error("No valid frame times in this file");
    return out;
}
}
