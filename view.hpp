#pragma once
#include "recorder.hpp"
#include "export.hpp"
#include "imgui.h"
#include "frames.hpp"
#include "settings.hpp"
#include "report.hpp"
#include "failures.hpp"
#include <cmath>
#include <ctime>
#include <format>
#include <string>
namespace ui {
using namespace ImGui;
using namespace bb;
using namespace std;
constexpr ImU32 bg=IM_COL32(13,16,22,255),panel=IM_COL32(22,27,36,255);
constexpr ImU32 border=IM_COL32(45,53,67,255),soft=IM_COL32(156,170,191,255);
constexpr ImU32 white=IM_COL32(237,242,250,255),orange=IM_COL32(255,154,88,255);
constexpr ImU32 colors[]={orange,IM_COL32(104,177,255,255),IM_COL32(169,143,255,255),IM_COL32(70,219,179,255)};
constexpr const char* names[]={"CPU","Memory","Disk I/O","Network"};
constexpr const char* labels[]={"Processor load","Physical memory in use","Disk reads + writes","Network receive + send"};
inline ImFont *body,*bold,*big,*captionFont;
inline void theme(){
    auto& io=GetIO();io.IniFilename=nullptr;
    auto font=[&](const char* name,float px){
        auto f=io.Fonts->AddFontFromFileTTF(name,px,nullptr,io.Fonts->GetGlyphRangesCyrillic());
        return f?f:io.Fonts->AddFontDefault();
    };
    body=font("C:/Windows/Fonts/segoeui.ttf",17);
    bold=font("C:/Windows/Fonts/seguisb.ttf",21);
    big=font("C:/Windows/Fonts/seguisb.ttf",32);
    captionFont=font("C:/Windows/Fonts/segoeui.ttf",15);
    auto& s=GetStyle();
    s.CellPadding={8,6};s.FramePadding={10,6};s.FrameRounding=6;s.WindowPadding={0,0};s.WindowBorderSize=0;
    s.Colors[ImGuiCol_WindowBg]=ColorConvertU32ToFloat4(bg);
    s.Colors[ImGuiCol_PopupBg]=ColorConvertU32ToFloat4(panel);
    s.PopupRounding=6;
}
inline ImDrawList* dl;
inline void text(float x,float y,const string& t,ImU32 c=white,ImFont* f=body,bool right=false){
    float px=f->FontSize;
    if(right)x-=f->CalcTextSizeA(px,FLT_MAX,0,t.c_str()).x;
    dl->AddText(f,px,{roundf(x),roundf(y)},c,t.c_str());
}
inline void box(float x,float y,float w,float h,ImU32 fill=panel,ImU32 line=border){
    dl->AddRectFilled({x,y},{x+w,y+h},fill,10);
    dl->AddRect({x,y},{x+w,y+h},line,10);
}
inline bool button(float x,float y,float w,string title,bool selected=false){
    SetCursorScreenPos({x,y});
    bool pressed=InvisibleButton(title.c_str(),{w,34});
    box(x,y,w,34,selected?orange:IsItemHovered()?border:panel,selected?orange:border);
    text(x+(w-CalcTextSize(title.c_str()).x)/2,y+8,title,selected?bg:white);
    return pressed;
}
inline string stamp(long long ms){
    time_t t=ms/1000;tm local{};
    localtime_s(&local,&t);
    char out[16]{};
    strftime(out,sizeof out,"%H:%M:%S",&local);
    return out;
}
inline string number(double v){
    return v<0?"--":format("{:.{}f}",v,v>0&&v<1?2:1);
}
inline string unit(int i){return i<2?"%":"MiB/s";}
struct Stats {
    int count{};
    double sum{},peak{-1},low{-1};
    long long peakAt{};
    void add(double v,long long at){
        if(v<0)return;
        if(!count||v<low)low=v;
        if(v>peak){peak=v;peakAt=at;}
        sum+=v;++count;
    }
};
inline void curve(const History& data,int id,long long end,int seconds,double top,float x,float y,float w,float h){
    auto c=colors[id%4];
    auto fade=(c&0xffffff)|0x44000000;
    auto clear=c&0xffffff;
    long long start=end-seconds*1000LL,last=0;
    ImVec2 prev;
    dl->PushClipRect({x-2,y-2},{x+w+3,y+h+3},true);
    for(auto& row:data){
        auto v=row.value[id];
        if(row.time<start||v<0)continue;
        ImVec2 p{x+w*float(row.time-start)/(seconds*1000),y+h*(1-float(v/top))};
        if(last&&row.time-last<1800){
            // Follow the slope of each sample pair, including sharp peaks.
            auto uv=GetFontTexUvWhitePixel();
            dl->PrimReserve(6,4);
            auto first=dl->_VtxCurrentIdx;
            for(int offset:{0,1,2,0,2,3})dl->PrimWriteIdx(ImDrawIdx(first+offset));
            dl->PrimWriteVtx(prev,uv,fade);
            dl->PrimWriteVtx(p,uv,fade);
            dl->PrimWriteVtx({p.x,y+h},uv,clear);
            dl->PrimWriteVtx({prev.x,y+h},uv,clear);
            dl->AddLine(prev,p,c,2);
        }else dl->AddCircleFilled(p,2,c);
        prev=p;last=row.time;
    }
    if(last)dl->AddCircleFilled(prev,3,c);
    dl->PopClipRect();
}
inline void hardware(const History& data,long long end,float W){
    constexpr const char* title[]={"GPU engine","Dedicated VRAM","GPU temperature","GPU clock","Memory clock","CPU frequency"};
    constexpr const char* units[]={"%","MiB","C","MHz","MHz","MHz"};
    float w=(W-80)/3;
    for(int i=0;i<6;i++){
        float x=26+(w+14)*(i%3),y=135+(i/3)*204;
        box(x,y,w,190);
        text(x+17,y+15,title[i],white,bold);
        text(x+w-16,y+18,units[i],soft,body,true);
        double value=data.empty()?-1:data.back().value[i+4];
        text(x+17,y+48,number(value),colors[i%4],big);
        double peak=-1;
        for(auto& row:data)if(row.time>=end-300000)peak=max(peak,row.value[i+4]);
        if(peak>=0)curve(data,i+4,end,300,max(1.,peak*1.1),x+18,y+96,w-36,57);
        text(x+17,y+161,peak<0?"Unavailable from driver":"5 min peak   "+number(peak),soft,captionFont);
    }
    text(28,548,"First hardware adapter    /    busiest GPU engine    /    driver-reported sensors",soft);
}
inline bool containsName(const string& a,const string& b){
    return search(a.begin(),a.end(),b.begin(),b.end(),[](unsigned char x,unsigned char y){return tolower(x)==tolower(y);})!=a.end();
}
inline void processes(vector<Task>& tasks,float W,float H){
    static char search[128]{};
    static int order=0;
    SetCursorScreenPos({26,144});SetNextItemWidth(240);
    InputTextWithHint("##find","Filter by name or PID",search,sizeof search);
    SameLine(290);SetNextItemWidth(160);
    Combo("Sort by",&order,"CPU\0Memory\0Read\0Write\0Threads\0");
    auto key=[](const Task& t)->double{
        switch(order){case 1:return t.ram;case 2:return t.read;case 3:return t.write;case 4:return t.threads;default:return t.cpu;}
    };
    if(!is_sorted(tasks.begin(),tasks.end(),[&](auto& a,auto& b){return key(a)>key(b);}))
        stable_sort(tasks.begin(),tasks.end(),[&](auto& a,auto& b){return key(a)>key(b);});
    text(W-26,147,to_string(tasks.size())+" processes   /   last sample",soft,body,true);
    SetCursorScreenPos({26,190});
    if(BeginTable("tasks",8,ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY|ImGuiTableFlags_Resizable,{W-52,H-245})){
        TableSetupScrollFreeze(0,1);
        TableSetupColumn("Process",ImGuiTableColumnFlags_WidthStretch,2.4f);
        for(auto col:{"PID","CPU %","RAM MiB","Read MiB/s","Write MiB/s","Threads","Handles"})TableSetupColumn(col,ImGuiTableColumnFlags_WidthStretch,1);
        TableHeadersRow();
        for(auto& t:tasks){
            if(*search&&!strstr(to_string(t.pid).c_str(),search)&&!containsName(t.name,search))continue;
            TableNextColumn();TextUnformatted(t.name.c_str());
            if(IsItemHovered())SetTooltip("%s",t.name.c_str());
            TableNextColumn();Text("%lu",t.pid);
            for(double d:{t.cpu,t.ram,t.read,t.write}){TableNextColumn();TextUnformatted(number(d).c_str());}
            TableNextColumn();Text("%lu",t.threads);
            TableNextColumn();TextUnformatted(t.handles?to_string(t.handles).c_str():"--");
        }
        EndTable();
    }
    text(26,H-36,"Working set and process I/O include cached operations. Restricted values appear as --.",soft,captionFont);
}
inline Trace trace;
inline void latencyPane(Recorder& recorder,float W,float H){
    auto rows=recorder.latency();
    float width=(W-80)/3;
    for(int i=0;i<3;++i){
        float x=26+i*(width+14);
        box(x,140,width,145);
        text(x+18,158,array{"DPC time","Interrupt time","Disk transfer"}[i],white,bold);
        double peak=-1;
        for(auto& row:rows)peak=max(peak,row[i]);
        string suffix=i==2?" ms":" %";
        text(x+18,193,number(rows.empty()?-1:rows.back()[i])+suffix,colors[i],big);
        text(x+18,247,"Peak   "+number(peak)+suffix,soft);
    }
    text(26,299,"CPU time spent servicing interrupts and deferred calls, plus average disk transfer latency. Peaks cover up to 300 samples.",soft);
    box(26,342,W-52,235);
    text(46,362,"DXGI event tracing",white,bold);
    bool active=trace.running();
    if(button(46,402,145,active?"Stop capture":"Start live ETW",active)){
        if(active)trace.stop();else trace.start();
    }
    if(button(202,402,120,"Open ETL")){
        wchar_t file[32768]{};
        OPENFILENAMEW dialog{sizeof(dialog)};
        dialog.hwndOwner=GetActiveWindow();dialog.lpstrFilter=L"ETW trace\0*.etl\0";
        dialog.lpstrFile=file;dialog.nMaxFile=32768;
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dialog))trace.start(file);
    }
    auto err=trace.error();
    text(345,410,err==5?"Access denied. Use an ETL file or start with ETW permissions.":err?"ETW error "+to_string(err):active?"Capturing DXGI Present events":"Ready for a live session or an ETL file",err?orange:soft);
    text(46,457,"Present call duration by process    /    lost events "+to_string(trace.dropped()),soft);
    auto streams=trace.snapshot();
    sort(streams.begin(),streams.end(),[](auto& a,auto& b){return a.calls.size()>b.calls.size();});
    int j=0;
    for(auto& s:streams)if(!s.calls.empty()&&j<3){
        text(46,485+25.f*j++,format("PID {}      {} calls      last {:.2f} ms      peak {:.2f} ms",s.pid,s.calls.size(),s.calls.back(),*max_element(s.calls.begin(),s.calls.end())));
    }
    if(!j)text(46,493,"No paired Present calls in this trace.",soft);
}
inline Rules rules;
inline void settings(float W){
    static string msg;
    box(26,140,W-52,425);
    text(46,161,"Detection thresholds",white,bold);
    text(46,199,"Changes apply immediately to the loaded history. Save to reuse these limits at startup.",soft);
    int line=0;
    auto setting=[&](const char* title,int& v,int low,int high,const char* fmt){
        float at=242+line++*42.f;
        text(46,at+3,title);
        SetCursorScreenPos({285,at});
        SetNextItemWidth(W-356);
        if(SliderInt((string("##")+title).c_str(),&v,low,high,fmt,ImGuiSliderFlags_AlwaysClamp))msg="Unsaved settings";
    };
    setting("CPU load",rules.cpu,1,100,"%d %%");
    setting("Physical memory",rules.ram,1,100,"%d %%");
    setting("GPU engine",rules.gpu,1,100,"%d %%");
    setting("GPU temperature",rules.temp,30,120,"%d C");
    setting("Consecutive samples",rules.hold,1,60,"%d");
    setting("Slow frame threshold",rules.stutter,8,250,"%d ms");
    if(button(46,510,130,"Save settings",true))msg=saveRules(rules)?"Settings saved":"Could not write settings";
    if(button(189,510,157,"Restore defaults")){rules={};msg="Defaults loaded. Save to keep them.";}
    text(370,517,msg,soft);
}
inline string reason(int metric){
    switch(metric){case 0:return "CPU saturation";case 1:return "Memory pressure";case 4:return "GPU saturation";default:return "GPU temperature";}
}
inline void incidents(const History& data,float W,float H){
    auto events=anomalies(data,rules);
    text(26,144,"Load incidents",white,bold);
    text(W-26,147,to_string(events.size())+" episodes   /   last 30 min",soft,body,true);
    text(26,181,format("At least {} consecutive samples     CPU {}%     RAM {}%     GPU {}%     GPU temperature {} C",rules.hold,rules.cpu,rules.ram,rules.gpu,rules.temp),soft);
    SetCursorScreenPos({26,226});
    if(BeginTable("incidents",5,ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY,{W-52,H-276})){
        TableSetupScrollFreeze(0,1);
        for(auto name:{"Metric","Start","Last sample","Duration","Peak"})TableSetupColumn(name);
        TableHeadersRow();
        for(auto& e:events){
            TableNextColumn();TextColored(ColorConvertU32ToFloat4(orange),"%s",reason(e.metric).c_str());
            TableNextColumn();TextUnformatted(stamp(e.first).c_str());
            TableNextColumn();TextUnformatted(stamp(e.last).c_str());
            TableNextColumn();Text("%.1f s",(e.last-e.first)/1000.);
            TableNextColumn();Text("%.1f %s",e.peak,e.metric==6?"C":"%");
        }
        EndTable();
    }
    if(events.empty())text(38,292,"No sustained threshold crossings in the recorded history.",soft);
}
inline string dateTime(long long time){
    time_t t=time/1000;tm local{};
    localtime_s(&local,&t);
    char out[32]{};
    strftime(out,sizeof out,"%Y-%m-%d %H:%M:%S",&local);
    return out;
}
inline DWORD logError=0;
inline vector<Failure> logRows;
inline bool logLoaded=false;
inline void crashPane(const History& history,float W,float H){
    text(26,146,"Application failures",white,bold);
    if(button(W-135,137,109,"Refresh")||!logLoaded){
        logRows=failures(logError);logLoaded=true;
    }
    text(26,183,logError?"Application log error "+to_string(logError):"Last 7 days   /   up to 200 events   /   matching app, module and code grouped by count",soft);
    SetCursorScreenPos({26,225});
    if(BeginTable("failures",6,ImGuiTableFlags_RowBg|ImGuiTableFlags_Resizable|ImGuiTableFlags_ScrollY,{W-52,H-287})){
        TableSetupScrollFreeze(0,1);
        TableSetupColumn("Local time",ImGuiTableColumnFlags_WidthFixed,160);
        TableSetupColumn("Event",ImGuiTableColumnFlags_WidthFixed,80);
        TableSetupColumn("Application");TableSetupColumn("Module");
        TableSetupColumn("Exception",ImGuiTableColumnFlags_WidthFixed,104);
        TableSetupColumn("Matches",ImGuiTableColumnFlags_WidthFixed,74);
        TableHeadersRow();
        for(auto& row:logRows){
            TableNextColumn();TextUnformatted(dateTime(row.time).c_str());
            if(IsItemHovered()){
                auto it=lower_bound(history.begin(),history.end(),row.time,[](const Sample& s,long long t){return s.time<t;});
                if(it!=history.begin()&&(it==history.end()||it->time>row.time))--it;
                if(it!=history.end()&&abs(it->time-row.time)<2000)
                    SetTooltip("  CPU %s%%   RAM %s%%   GPU %s%%  ",number(it->value[0]).c_str(),number(it->value[1]).c_str(),number(it->value[4]).c_str());
                else SetTooltip("  No nearby sample  ");
            }
            TableNextColumn();TextColored(ColorConvertU32ToFloat4(row.hang?colors[1]:orange),"%s",row.hang?"Hang":"Crash");
            for(auto& t:{row.app,row.module,row.code}){TableNextColumn();TextUnformatted(t.c_str());if(IsItemHovered())SetTooltip("%s",t.c_str());}
            TableNextColumn();Text("%d",repeats(logRows,row));
        }
        EndTable();
    }
    if(!logError&&logRows.empty())text(38,289,"No application error or hang events in the last week.",soft);
    text(26,H-39,"Hover over the event time to inspect a nearby sample. Event time can differ from fault time.",soft,captionFont);
}
inline vector<Stream> imported;
inline bool csvMode=false;
inline void gaming(HWND owner,float W,float H){
    static int selected=0;
    static string error;
    if(button(26,139,145,"ETW streams",!csvMode)){csvMode=false;selected=0;error.clear();}
    if(button(182,139,170,"PresentMon CSV",csvMode)){
        wchar_t file[32768]{};
        OPENFILENAMEW dialog{sizeof(dialog)};
        dialog.hwndOwner=owner;dialog.lpstrFilter=L"PresentMon CSV\0*.csv\0";
        dialog.lpstrFile=file;dialog.nMaxFile=32768;
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dialog)){
            try{
                if(filesystem::file_size(file)>32*1024*1024)throw runtime_error("CSV exceeds 32 MiB");
                ifstream in{filesystem::path(file)};
                imported=presentCsv(in);csvMode=true;selected=0;error.clear();
            }catch(const exception& e){error=e.what();}
        }
    }
    if(!error.empty()){text(26,206,error,orange);return;}
    auto list=csvMode?imported:trace.snapshot();
    if(list.empty()){
        box(26,199,W-52,188);
        text(48,225,"Frame pacing",white,bold);
        text(48,271,"Start live ETW or open a DXGI trace under Latency. You can also import a PresentMon CSV here.",soft);
        text(48,310,"Choose a process and swap chain to inspect FPS, p99 frame time and slow frames.",soft);
        return;
    }
    selected=clamp(selected,0,int(list.size())-1);
    auto label=[](const Stream& s){return format("PID {}  /  0x{:X}",s.pid,s.chain);};
    SetCursorScreenPos({373,140});SetNextItemWidth(315);
    if(BeginCombo("Swap chain",label(list[selected]).c_str())){
        for(int i=0;i<int(list.size());i++)if(Selectable(label(list[i]).c_str(),i==selected))selected=i;
        EndCombo();
    }
    auto& s=list[selected];
    auto p=pacing(s,rules.stutter);
    float w=(W-94)/4;
    int i=0;
    for(auto [key,v]:{pair{"Average FPS",number(p.fps)},pair{"p99 frame time",number(p.p99)+" ms"},
         pair{"Longest frame",number(p.peak)+" ms"},pair{"Slow frames",to_string(p.stalls)}}){
        float x=26+i*(w+14);
        box(x,203,w,108);text(x+17,218,key,soft);text(x+17,251,v,colors[i],big);++i;
    }
    box(26,334,W-52,H-389);
    text(46,351,"Frame intervals",white,bold);
    text(W-46,354,format("{} frames   /   threshold {} ms",s.intervals.size(),rules.stutter),soft,body,true);
    float baseline=H-93,scale=(baseline-405)/float(max(p.peak,double(rules.stutter)*1.25));
    float dx=(W-96)/max(1.f,float(s.intervals.size()));
    float limit=baseline-scale*rules.stutter;
    dl->AddLine({48,limit},{W-48,limit},orange);
    int j=0;
    for(double ms:s.intervals){
        float x=48+dx*(j+++.5f);
        dl->AddLine({x,baseline},{x,baseline-scale*float(ms)},ms>=rules.stutter?orange:colors[1],clamp(dx*.75f,1.f,6.f));
    }
    if(IsMouseHoveringRect({48,395},{W-48,baseline})&&!s.intervals.empty()){
        auto k=min(s.intervals.size()-1,size_t((GetIO().MousePos.x-48)/dx));
        SetTooltip("  Frame %d   %.2f ms  ",int(k+1),s.intervals[k]);
    }
    text(26,H-39,"Last 1,800 intervals per stream. Live ETW measures Present starts, not display scanout.",soft,captionFont);
}
inline int page=0;
inline void draw(HWND owner,Recorder& recorder){
    static History personal;
    static unsigned revision=0;
    static History snapshot;
    static bool machine=false;
    static string serviceError;
    static int id=0,span=60;
    static vector<Task> tasks;
    recorder.refresh(personal,revision,&tasks);
    auto& data=machine?snapshot:personal;
    auto size=GetIO().DisplaySize;
    SetNextWindowPos({0,0});SetNextWindowSize(size);
    Begin("BlackBox",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollWithMouse);
    dl=GetWindowDrawList();
    float W=size.x,H=size.y;
    bool live=recorder.recording();
    long long end=data.empty()?bb::now():data.back().time;
    long long start=end-span*1000LL;
    Stats stats[4];
    for(auto& s:data)if(s.time>=start)
        for(int i=0;i<4;i++)stats[i].add(s.value[i],s.time);
    dl->AddRectFilled({26,18},{62,54},orange,9);
    for(int i=0;i<4;i++){
        float height=array<float,4>{10,22,15,7}[i];
        dl->AddLine({35.f+6*i,36-height/2},{35.f+6*i,36+height/2},bg,3);
    }
    text(74,21,"BlackBox",white,bold);
    if(button(185,19,164,machine?"Return to live":"Service snapshot",machine)){
        serviceError.clear();
        if(machine)machine=false;
        else try{
            snapshot=Store(machineHistory(),Mode::snapshot).read(bb::now());
            if(snapshot.empty())throw runtime_error("No samples from the service in the last 30 minutes.");
            machine=true;page=0;
        }catch(const exception& e){serviceError=e.what();OpenPopup("Service history");}
    }
    if(button(361,19,130,"HTML report")&&!data.empty())saveReport(owner,data,rules,machine);
    if(BeginPopup("Service history")){
        Text("   %s   ",serviceError.c_str());
        if(Button("Close"))CloseCurrentPopup();
        EndPopup();
    }
    dl->AddCircleFilled({W-359,36},4,live?colors[3]:orange);
    text(W-347,27,live?"Local live":"Paused",live?colors[3]:orange);
    if(button(W-237,19,88,live?"Pause":"Resume"))recorder.toggle();
    if(button(W-139,19,113,"Export CSV")&&!data.empty())exportWindow(owner,data,start);
    dl->AddLine({0,72},{W,72},border);
    constexpr const char* pages[]={"Overview","Hardware","Processes","Latency","Incidents","Failures","Gaming","Settings"};
    for(int i=0;i<int(std::size(pages));i++)if(button(26+111.f*i,84,104,pages[i],page==i))page=i;
    if(page==7){settings(W);End();return;}
    if(page==6){gaming(owner,W,H);End();return;}
    if(page==5){crashPane(data,W,H);End();return;}
    if(page==4){incidents(data,W,H);End();return;}
    if(page==3){latencyPane(recorder,W,H);End();return;}
    if(page==2){processes(tasks,W,H);End();return;}
    if(page==1){hardware(data,end,W);End();return;}
    if(W>1040)text(W-26,94,stamp(end),soft,body,true);
    float card=(W-94)/4;
    for(int i=0;i<4;i++){
        float x=26+i*(card+14);
        SetCursorScreenPos({x,129});
        if(InvisibleButton(names[i],{card,137}))id=i;
        box(x,129,card,137,IsItemHovered()?IM_COL32(30,36,47,255):panel,id==i?colors[i]:border);
        dl->AddCircleFilled({x+21,152},4,colors[i]);
        text(x+33,142,names[i]);
        text(x+card-16,143,unit(i),soft,captionFont,true);
        text(x+16,164,number(data.empty()?-1:data.back().value[i]),white,big);
        curve(data,i,end,span,i<2?100:max(.01,stats[i].peak*1.1),x+17,209,card-34,40);
    }
    float split=W-295,bottom=H-62;
    box(26,284,split-40,bottom-284);
    text(46,301,labels[id],white,bold);
    int slot=0;
    for(auto [s,label]:{pair{60,"1 min"},pair{300,"5 min"},pair{1800,"30 min"}}){
        if(button(split-244+72.f*slot++,296,65,label,s==span))span=s;
    }
    auto& stat=stats[id];
    float x=96,y=365,w=split-144,h=bottom-y-48;
    double top=id<2?100:max(.01,stat.peak*1.1);
    for(int j=0;j<=4;j++){
        float gy=y+h*j/4;
        dl->AddLine({x,gy},{x+w,gy},border);
        text(x-12,gy-8,id<2?to_string(100-j*25):format("{:.3g}",top*(4-j)/4),soft,captionFont,true);
        float gx=x+(w-58)*j/4;
        text(gx,y+h+14,stamp(start+span*250LL*j),soft,captionFont);
    }
    curve(data,id,end,span,top,x,y,w,h);
    if(!stat.count)text(x+15,y+20,"Waiting for a valid sample...",soft);
    if(IsMouseHoveringRect({x,y},{x+w,y+h})){
        auto mx=GetIO().MousePos.x;
        long long time=start+llround((mx-x)/w*span*1000);
        dl->AddLine({mx,y},{mx,y+h},soft);
        auto it=lower_bound(data.begin(),data.end(),time,[](auto& sample,long long t){return sample.time<t;});
        if(it!=data.begin()&&(it==data.end()||time-prev(it)->time<it->time-time))--it;
        if(it!=data.end()&&abs(it->time-time)<900){
            BeginTooltip();
            Text("   %s   ",stamp(it->time).c_str());
            for(int i=0;i<4;i++)TextColored(ColorConvertU32ToFloat4(colors[i]),"   %-9s  %s %s   ",names[i],number(it->value[i]).c_str(),unit(i).c_str());
            EndTooltip();
        }else SetTooltip("  No sample at %s  ",stamp(time).c_str());
    }
    box(split,284,W-split-26,bottom-284);
    text(split+20,301,"Window statistics",white,bold);
    text(split+20,337,string(names[id])+"   /   "+to_string(stat.count)+" samples",soft);
    int line=0;
    for(auto [label,v]:{pair{"Average",stat.count?stat.sum/stat.count:-1.0},pair{"Peak",stat.peak},pair{"Minimum",stat.low}}){
        float at=378+line++*45.f;
        text(split+20,at,label,soft);
        text(W-46,at,number(v)+" "+unit(id),colors[id],body,true);
        dl->AddLine({split+20,at+31},{W-46,at+31},border);
    }
    text(split+20,515,stat.count?"Peak at "+stamp(stat.peakAt):"No valid samples",soft,captionFont);
    text(26,H-39,machine?"Service snapshot   /   local process and latency views stay live":recorder.storing()?"Local SQLite   /   30 min retention":"Memory only   /   storage unavailable",soft,captionFont);
    text(W-26,H-39,"1 s interval    /    Windows "+to_string(sizeof(void*)*8)+"-bit    /    v0.1.0",soft,captionFont,true);
    End();
}
}
