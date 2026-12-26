#pragma once
#include "processes.hpp"
#include <winevt.h>
#include <format>
#pragma comment(lib,"wevtapi.lib")
namespace bb {
struct Failure {
    long long time{};
    bool hang{};
    std::string app,module,code;
};
struct EventHandle {
    EVT_HANDLE h;
    ~EventHandle(){if(h)EvtClose(h);}
};
inline std::vector<EVT_VARIANT> values(EVT_HANDLE ctx,EVT_HANDLE event){
    DWORD bytes{},count{};
    EvtRender(ctx,event,EvtRenderEventValues,0,nullptr,&bytes,&count);
    if(!bytes||bytes>1048576)return {};
    std::vector<EVT_VARIANT> v((bytes+sizeof(EVT_VARIANT)-1)/sizeof(EVT_VARIANT));
    if(!EvtRender(ctx,event,EvtRenderEventValues,bytes,v.data(),&bytes,&count))return {};
    v.resize(count);
    return v;
}
inline std::string field(const std::vector<EVT_VARIANT>& v,size_t i){
    if(i>=v.size())return "--";
    auto& x=v[i];
    if(x.Type==EvtVarTypeString&&x.StringVal)return utf8(x.StringVal);
    if(x.Type==EvtVarTypeHexInt32||x.Type==EvtVarTypeUInt32)return std::format("{:08X}",x.UInt32Val);
    return "--";
}
inline std::vector<Failure> failures(DWORD& error){
    std::vector<Failure> result;
    error=0;
    EventHandle query{EvtQuery(nullptr,L"Application",
        L"*[System[TimeCreated[timediff(@SystemTime) <= 604800000] and ((Provider[@Name='Application Error'] and EventID=1000) or (Provider[@Name='Application Hang'] and EventID=1002))]]",
        EvtQueryChannelPath|EvtQueryReverseDirection)};
    if(!query.h){error=GetLastError();return {};}
    EventHandle sys{EvtCreateRenderContext(0,nullptr,EvtRenderContextSystem)};
    EventHandle user{EvtCreateRenderContext(0,nullptr,EvtRenderContextUser)};
    if(!sys.h||!user.h){error=GetLastError();return {};}
    for(int i=0;i<200;++i){
        DWORD n{};
        EventHandle event{};
        if(!EvtNext(query.h,1,&event.h,1000,0,&n)){
            error=GetLastError();if(error==ERROR_NO_MORE_ITEMS)error=0;
            break;
        }
        auto meta=values(sys.h,event.h);
        auto data=values(user.h,event.h);
        if(meta.size()<=EvtSystemTimeCreated)continue;
        bool hang=meta[EvtSystemEventID].UInt16Val==1002;
        long long time=meta[EvtSystemTimeCreated].FileTimeVal/10000LL-11644473600000LL;
        result.push_back({time,hang,field(data,0),hang?"--":field(data,3),hang?"--":field(data,6)});
    }
    return result;
}
inline int repeats(const std::vector<Failure>& rows,const Failure& e){
    return int(std::count_if(rows.begin(),rows.end(),[&](const Failure& other){
        return e.hang==other.hang&&e.app==other.app&&e.module==other.module&&e.code==other.code;
    }));
}
}
