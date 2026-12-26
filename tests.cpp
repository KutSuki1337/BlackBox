#define NOMINMAX
#include "recorder.hpp"
#include "export.hpp"
#include <sstream>
#include "frames.hpp"
#include "settings.hpp"
#include "report.hpp"
#include "failures.hpp"
#include <cstdio>
int main(int argc,char** argv){
    using namespace bb;
    if(argc==2 && std::string(argv[1])=="--etw-test"){
        Trace live;
        live.start();
        Sleep(1500);
        live.stop();
        printf("DXGI session status %lu\n",live.error());
        return live.error()?1:0;
    }
    if(utilization(25,100)!=75||utilization(0,0)!=-1||utilization(6,5)!=-1)return 1;
    std::vector<Failure> logs{{0,false,"test","lib","8000"},{1,false,"test","lib","8000"},{2,true,"test","--","--"}};
    if(repeats(logs,logs[0])!=2)return 11;
    DWORD error{};auto log=failures(error);
    printf("Event log %zu rows, status %lu\n",log.size(),error);
    if(error==ERROR_EVT_INVALID_QUERY)return 12;
    std::istringstream cfg("40 50 60 70 8 25"),invalid("80 40 95 70 0 25");
    if(readRules(cfg).gpu!=60||readRules(invalid).hold!=3)return 14;
    History high{{1000,{94}},{2000,{95}},{3000,{97}},{6000,{100}}};
    std::ostringstream html;
    report(html,high,Rules{},false);
    if(!html.str().contains("Load incidents (1)")||!html.str().contains("<svg"))return 15;
    auto events=anomalies(high,Rules{});
    if(events.size()!=1||events.front().peak!=97||events.front().last!=3000)return 10;
    std::istringstream csvTrace("ProcessID,SwapChainAddress,FrameTime\n1,0x1,10\n1,0x1,40\n2,0x2,16\n");
    auto parsed=presentCsv(csvTrace);
    auto pace=pacing(parsed.at(0),33);
    if(parsed.size()!=2||pace.p99!=40||pace.stalls!=1||pace.fps!=40)return 13;
    Stream stream;
    stream.present(10000);stream.present(210000);
    if(stream.intervals.size()!=1||stream.intervals.back()!=20)return 8;
    Trace trace;
    trace.start(L"Z:\\BlackBox-missing.etl");
    if(!trace.error())return 9;
    Store db(L":memory:");
    db.append({1,{1,2,3,4}});
    db.append({windowMs+2,{10,20,30,-1,50,512,65,1234,555,4200}});
    auto rows=db.read(windowMs+2);
    if(!db.read(1).empty()||rows.size()!=1||rows.front().value[2]!=30||rows.front().value[3]!=-1)return 3;
    std::ostringstream result;
    csv(result,rows,0);
    if(!result.str().ends_with("1800002,10.000000,20.000000,30.000000,,50.000000,512.000000,65.000000,1234.000000,555.000000,4200.000000\r\n"))return 6;
    Recorder recorder(true);
    History data;
    unsigned version=0;
    Counters source;
    auto first=source.sample();
    Sleep(1300);
    auto s=source.sample();
    std::vector<Task> list;
    recorder.refresh(data,version,&list);
    if(std::none_of(list.begin(),list.end(),[](const auto& t){return t.pid==GetCurrentProcessId();}))return 7;
    if(data.empty()||!recorder.storing())return 4;
    recorder.toggle();
    if(recorder.recording())return 5;
    for(auto x:s.value)printf("%.5f ",x);
    if(first.value[0]!=-1||s.value[0]<0||s.value[0]>100||s.value[1]<0||s.value[1]>100)return 2;
}
