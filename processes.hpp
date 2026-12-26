#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
namespace bb {
inline std::string utf8(const wchar_t* name){
    int n=WideCharToMultiByte(CP_UTF8,0,name,-1,nullptr,0,nullptr,nullptr);
    std::string out(n,'\0');
    if(n){WideCharToMultiByte(CP_UTF8,0,name,-1,out.data(),n,nullptr,nullptr);out.pop_back();}
    return out;
}
struct Task {
    DWORD pid{},threads{},handles{};
    std::string name;
    double cpu{-1},ram{-1},read{-1},write{-1};
};
class Processes {
    struct Prior { ULONGLONG birth{},cpu{},read{},write{},time{}; bool io{}; };
    std::map<DWORD,Prior> prior;
    static ULONGLONG ticks(FILETIME t){return ULONGLONG(t.dwHighDateTime)<<32|t.dwLowDateTime;}
public:
    std::vector<Task> sample(){
        std::vector<Task> rows;
        std::map<DWORD,Prior> next;
        HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
        if(snapshot==INVALID_HANDLE_VALUE)return rows;
        PROCESSENTRY32W pe{sizeof(pe)};
        DWORD cores=std::max<DWORD>(1,GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
        for(BOOL ok=Process32FirstW(snapshot,&pe);ok;ok=Process32NextW(snapshot,&pe)){
            if(!pe.th32ProcessID)continue;
            Task t{pe.th32ProcessID,pe.cntThreads,0,utf8(pe.szExeFile)};
            HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,t.pid);
            if(p){
                PROCESS_MEMORY_COUNTERS mem{sizeof(mem)};
                if(GetProcessMemoryInfo(p,&mem,sizeof(mem)))t.ram=mem.WorkingSetSize/1048576.;
                GetProcessHandleCount(p,&t.handles);
                FILETIME birth,exit,k,u;
                IO_COUNTERS io{};
                bool readable=GetProcessIoCounters(p,&io)!=0;
                if(GetProcessTimes(p,&birth,&exit,&k,&u)){
                    Prior cur{ticks(birth),ticks(k)+ticks(u),io.ReadTransferCount,io.WriteTransferCount,GetTickCount64(),readable};
                    auto old=prior[t.pid];
                    if(old.birth==cur.birth&&old.time&&cur.time>old.time){
                        double dt=(cur.time-old.time)/1000.;
                        if(cur.cpu>=old.cpu)t.cpu=std::min(100.,(cur.cpu-old.cpu)/(100000.*dt*cores));
                        if(old.io&&cur.io&&cur.read>=old.read&&cur.write>=old.write){
                            t.read=(cur.read-old.read)/1048576./dt;
                            t.write=(cur.write-old.write)/1048576./dt;
                        }
                    }
                    next[t.pid]=cur;
                }
                CloseHandle(p);
            }
            rows.push_back(std::move(t));
        }
        CloseHandle(snapshot);
        prior.swap(next);
        return rows;
    }
};
}
