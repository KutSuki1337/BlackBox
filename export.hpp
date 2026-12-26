#pragma once
#include "store.hpp"
#include <fstream>
#include <iomanip>
#include <commdlg.h>
#pragma comment(lib,"comdlg32.lib")
namespace bb {
inline void csv(std::ostream& out,const History& rows,long long from){
    out.imbue(std::locale::classic());
    out<<"unix_ms,cpu_percent,physical_memory_percent,disk_MiB_s,network_MiB_s,gpu_percent,vram_MiB,gpu_C,gpu_MHz,memory_MHz,cpu_MHz\r\n";
    for(auto& row:rows)if(row.time>=from){
        out<<row.time;
        for(auto v:row.value){
            out<<',';
            if(v>=0)out<<std::fixed<<std::setprecision(6)<<v;
        }
        out<<"\r\n";
    }
}
inline void exportWindow(HWND owner,const History& rows,long long start){
    wchar_t file[32768]=L"BlackBox.csv";
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner=owner;
    dialog.lpstrFilter=L"CSV data\0*.csv\0";
    dialog.lpstrFile=file;dialog.nMaxFile=32768;
    dialog.lpstrDefExt=L"csv";
    dialog.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    if(!GetSaveFileNameW(&dialog)){
        if(CommDlgExtendedError())MessageBoxW(owner,L"Save dialog unavailable",L"BlackBox",MB_ICONERROR);
        return;
    }
    std::ofstream out(std::filesystem::path(file),std::ios::binary);
    csv(out,rows,start);
    out.close();
    if(!out)MessageBoxW(owner,L"Could not write the complete CSV file.",L"BlackBox",MB_ICONERROR);
}
}
