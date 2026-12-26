#pragma once
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <vector>
#include "gpu.hpp"
#pragma comment(lib,"pdh.lib")
namespace bb {
using namespace std::chrono;
struct Sample {
    long long time{};
    std::array<double,10> value{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
};
inline long long now(){
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
inline double utilization(ULONGLONG idle,ULONGLONG total){
    return !total||idle>total?-1:100.0*(total-idle)/total;
}
class Counters {
    Graphics gpu;
    PDH_HQUERY query{};
    PDH_HCOUNTER disk{},net{};
    ULONGLONG idle{},total{};
    static ULONGLONG ticks(FILETIME t){
        return (ULONGLONG(t.dwHighDateTime)<<32)|t.dwLowDateTime;
    }
    static bool valid(DWORD status){return status==PDH_CSTATUS_VALID_DATA||status==PDH_CSTATUS_NEW_DATA;}
    double network(){
        DWORD bytes=0,count=0;
        if(!net||PdhGetFormattedCounterArrayW(net,PDH_FMT_DOUBLE,&bytes,&count,nullptr)!=PDH_MORE_DATA)return -1;
        std::vector<PDH_FMT_COUNTERVALUE_ITEM_W> data((bytes+sizeof(PDH_FMT_COUNTERVALUE_ITEM_W)-1)/sizeof(PDH_FMT_COUNTERVALUE_ITEM_W));
        if(PdhGetFormattedCounterArrayW(net,PDH_FMT_DOUBLE,&bytes,&count,data.data())!=ERROR_SUCCESS)return -1;
        double rate=0;
        bool seen=false;
        for(DWORD i=0;i<count;++i){
            auto& v=data[i].FmtValue;
            if(valid(v.CStatus)){rate+=v.doubleValue;seen=true;}
        }
        return seen?rate/1048576:-1;
    }
public:
    Counters(){
        if(PdhOpenQueryW(nullptr,0,&query)==ERROR_SUCCESS){
            gpu.init(query);
            PdhAddEnglishCounterW(query,LR"(\PhysicalDisk(_Total)\Disk Bytes/sec)",0,&disk);
            PdhAddEnglishCounterW(query,LR"(\Network Interface(*)\Bytes Total/sec)",0,&net);
        }
    }
    Counters(const Counters&)=delete;
    ~Counters(){if(query)PdhCloseQuery(query);}
    Sample sample(){
        Sample result{now()};
        FILETIME i,k,u;
        if(GetSystemTimes(&i,&k,&u)){
            auto t=ticks(k)+ticks(u);
            if(total&&t>=total&&ticks(i)>=idle)result.value[0]=utilization(ticks(i)-idle,t-total);
            idle=ticks(i);total=t;
        }
        MEMORYSTATUSEX m{sizeof(m)};
        if(GlobalMemoryStatusEx(&m)&&m.ullTotalPhys)
            result.value[1]=100.0*(m.ullTotalPhys-m.ullAvailPhys)/m.ullTotalPhys;
        if(query&&PdhCollectQueryData(query)==ERROR_SUCCESS){
            PDH_FMT_COUNTERVALUE d{};
            if(disk&&PdhGetFormattedCounterValue(disk,PDH_FMT_DOUBLE,nullptr,&d)==ERROR_SUCCESS&&valid(d.CStatus))
                result.value[2]=d.doubleValue/1048576;
            result.value[3]=network();
            gpu.sample(result.value.data()+4);
        }
        return result;
    }
};
}
