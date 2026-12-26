#pragma once
#include "analysis.hpp"
#include <fstream>
#include <commdlg.h>
#include <ctime>
#include <format>
namespace bb {
inline std::string reportTime(long long ms){
    time_t t=ms/1000;
    tm local{};
    localtime_s(&local,&t);
    char out[32]{};
    strftime(out,sizeof out,"%Y-%m-%d %H:%M:%S",&local);
    return out;
}
inline void report(std::ostream& out,const History& rows,const Rules& rules,bool machine){
    if(rows.empty())return;
    out.imbue(std::locale::classic());
    out<<R"(<!doctype html><html lang="en"><meta charset="utf-8"><title>BlackBox performance report</title>
<style>body{margin:4% auto;max-width:980px;background:#10141c;color:#e1e9fa;font:16px Segoe UI,sans-serif}
h1,b{color:#ffa365}p{color:#afbfd5}table{width:100%;border-collapse:collapse;background:#181f2c}
th,td{text-align:right;padding:10px;border-bottom:1px solid #354050}td:first-child,th:first-child{text-align:left}
svg{display:block;width:100%;height:44px;background:#121824} @media print{body,table,svg{background:white}body,h1,p,b{color:black}}</style>
<h1>BlackBox / Performance report</h1><p>)"
       <<(machine?"Service snapshot":"Local history")<<" &middot; "<<reportTime(rows.front().time)
       <<" &ndash; "<<reportTime(rows.back().time)<<" local time &middot; "<<rows.size()<<" samples</p>"
       <<"<table><tr><th>Metric</th><th>Min</th><th>Mean</th><th>Max</th><th>Valid</th><th style='width:32%'>Trend</th></tr>";
    const char* labels[]={"CPU %","RAM %","Disk MiB/s","Network MiB/s","GPU %","VRAM MiB","GPU C","GPU MHz","VRAM MHz","CPU MHz"};
    for(int i=0;i<10;i++){
        double lo=-1,hi=0,sum=0;
        int n=0;
        for(auto& row:rows)if(double x=row.value[i];x>=0){
            if(!n||lo>x)lo=x;
            hi=std::max(hi,x);sum+=x;++n;
        }
        out<<"<tr><td>"<<labels[i]<<"</td>";
        if(!n){out<<"<td colspan='5'>Unavailable</td></tr>";continue;}
        out<<std::format("<td>{:.2f}</td><td>{:.2f}</td><td>{:.2f}</td><td>{}</td>",lo,sum/n,hi,n);
        out<<"<td><svg viewBox='0 0 300 44' preserveAspectRatio='none'><path fill='none' stroke='#4bc4b2' stroke-width='1.5' d='";
        long long last=0;
        for(auto& row:rows)if(double x=row.value[i];x>=0){
            out<<((!last||row.time-last>1800)?"M":"L")
               <<(row.time-rows.front().time)*300./std::max(1LL,rows.back().time-rows.front().time)
               <<" "<<42-40*x/std::max(.001,hi)<<" ";
            last=row.time;
        }
        out<<"'/></svg></td></tr>";
    }
    out<<"</table><p>Each plot uses its own maximum. Gaps indicate missing samples.</p>";
    auto events=anomalies(rows,rules);
    out<<"<h2>Load incidents ("<<events.size()<<")</h2><p>At least "<<rules.hold<<" consecutive readings. CPU "
       <<rules.cpu<<"%, RAM "<<rules.ram<<"%, GPU "<<rules.gpu<<"%, temperature "<<rules.temp<<" C.</p>";
    for(auto& e:events)out<<"<p><b>"<<labels[e.metric]<<"</b> &middot; "<<reportTime(e.first)<<" &ndash; "<<reportTime(e.last)<<" &middot; peak "<<std::format("{:.2f}",e.peak)<<"</p>";
    out<<"</html>";
}
inline void saveReport(HWND owner,const History& rows,const Rules& rules,bool machine){
    wchar_t file[32768]=L"BlackBox.html";
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner=owner;dialog.lpstrFilter=L"HTML report\0*.html\0";
    dialog.lpstrFile=file;dialog.nMaxFile=32768;dialog.lpstrDefExt=L"html";
    dialog.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    if(!GetSaveFileNameW(&dialog))return;
    std::ofstream out(std::filesystem::path(file),std::ios::binary);
    report(out,rows,rules,machine);
    out.close();
    if(!out)MessageBoxW(owner,L"Report could not be saved.",L"BlackBox",MB_ICONERROR);
}
}
