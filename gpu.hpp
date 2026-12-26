#pragma once
#include <windows.h>
#include <dxgi.h>
#include <d3dkmthk.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"gdi32.lib")
namespace bb {
class Graphics {
    D3DKMT_HANDLE adapter{};
    PDH_HCOUNTER engines{},memory{},cpuClock{};
    std::wstring luid;
    double aggregate(PDH_HCOUNTER h,bool engine){
        DWORD bytes=0,count=0;
        if(!h||PdhGetFormattedCounterArrayW(h,PDH_FMT_DOUBLE,&bytes,&count,nullptr)!=PDH_MORE_DATA)return -1;
        using Item=PDH_FMT_COUNTERVALUE_ITEM_W;
        std::vector<Item> items(bytes/sizeof(Item)+1);
        if(PdhGetFormattedCounterArrayW(h,PDH_FMT_DOUBLE,&bytes,&count,items.data()))return -1;
        std::map<std::wstring,double> totals;
        for(DWORD j=0;j<count;j++){
            auto& item=items[j];
            if(item.FmtValue.CStatus>1||!item.szName)continue;
            std::wstring name=item.szName;
            auto at=name.find(L"luid_");
            if(at==name.npos||(!luid.empty()&&_wcsnicmp(name.c_str()+at,luid.c_str(),luid.size())!=0))continue;
            totals[engine?name.substr(at):L"all"]+=item.FmtValue.doubleValue;
        }
        double peak=-1;
        for(auto& [key,v]:totals)peak=std::max(peak,v);
        if(peak<0)return -1;
        return engine?std::min(100.,peak):peak/1048576.;
    }
public:
    void init(PDH_HQUERY query){
        IDXGIFactory1* factory{};
        if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))){
            IDXGIAdapter1* gpu{};
            for(UINT i=0;factory->EnumAdapters1(i,&gpu)==S_OK;i++){
                DXGI_ADAPTER_DESC1 desc{};
                auto ok=gpu->GetDesc1(&desc);
                gpu->Release();
                if(FAILED(ok)||(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE))continue;
                wchar_t id[64]{};
                swprintf_s(id,L"luid_0x%08x_0x%08x",UINT(desc.AdapterLuid.HighPart),desc.AdapterLuid.LowPart);
                luid=id;
                D3DKMT_OPENADAPTERFROMLUID open{desc.AdapterLuid};
                if(D3DKMTOpenAdapterFromLuid(&open)>=0)adapter=open.hAdapter;
                break;
            }
            factory->Release();
        }
        PdhAddEnglishCounterW(query,LR"(\GPU Engine(*)\Utilization Percentage)",0,&engines);
        PdhAddEnglishCounterW(query,LR"(\GPU Adapter Memory(*)\Dedicated Usage)",0,&memory);
        PdhAddEnglishCounterW(query,LR"(\Processor Information(_Total)\Processor Frequency)",0,&cpuClock);
    }
    ~Graphics(){if(adapter){D3DKMT_CLOSEADAPTER close{adapter};D3DKMTCloseAdapter(&close);}}
    void sample(double* v){
        v[0]=aggregate(engines,true);
        v[1]=aggregate(memory,false);
        PDH_FMT_COUNTERVALUE cpu{};
        if(cpuClock&&!PdhGetFormattedCounterValue(cpuClock,PDH_FMT_DOUBLE,nullptr,&cpu)&&cpu.CStatus<=1)v[5]=cpu.doubleValue;
        if(!adapter)return;
        D3DKMT_ADAPTER_PERFDATA perf{};
        D3DKMT_QUERYADAPTERINFO q{};
        q.hAdapter=adapter;q.Type=KMTQAITYPE_ADAPTERPERFDATA;
        q.pPrivateDriverData=&perf;q.PrivateDriverDataSize=sizeof(perf);
        if(D3DKMTQueryAdapterInfo(&q)>=0){
            if(perf.Temperature&&perf.Temperature<2000)v[2]=perf.Temperature/10.;
            if(perf.MemoryFrequency)v[4]=perf.MemoryFrequency/1e6;
        }
        D3DKMT_NODE_PERFDATA node{};
        q.Type=KMTQAITYPE_NODEPERFDATA;q.pPrivateDriverData=&node;q.PrivateDriverDataSize=sizeof(node);
        if(D3DKMTQueryAdapterInfo(&q)>=0&&node.Frequency)v[3]=node.Frequency/1e6;
    }
};
}
