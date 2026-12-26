#define NOMINMAX
#include "store.hpp"
#include <cstdio>
#pragma comment(lib,"advapi32.lib")
namespace {
wchar_t serviceName[]=L"BlackBoxRecorder";
SERVICE_STATUS_HANDLE handle{};
HANDLE stopEvent{};
void report(DWORD state,DWORD error=0){
    SERVICE_STATUS s{};
    s.dwServiceType=SERVICE_WIN32_OWN_PROCESS;
    s.dwCurrentState=state;
    s.dwControlsAccepted=state==SERVICE_RUNNING?SERVICE_ACCEPT_STOP|SERVICE_ACCEPT_SHUTDOWN:0;
    s.dwWin32ExitCode=error;
    if(state==SERVICE_STOP_PENDING||state==SERVICE_START_PENDING){s.dwWaitHint=10000;s.dwCheckPoint=1;}
    SetServiceStatus(handle,&s);
}
DWORD WINAPI control(DWORD code,DWORD,LPVOID,LPVOID){
    if(code==SERVICE_CONTROL_STOP||code==SERVICE_CONTROL_SHUTDOWN){
        report(SERVICE_STOP_PENDING);SetEvent(stopEvent);
    }else if(code!=SERVICE_CONTROL_INTERROGATE)return ERROR_CALL_NOT_IMPLEMENTED;
    return NO_ERROR;
}
void collect(bb::Store& db,HANDLE stop,int limit=0){
    bb::Counters counters;
    do{
        db.append(counters.sample());
        if(limit&&!--limit)break;
    }while(WaitForSingleObject(stop,1000)==WAIT_TIMEOUT);
}
void WINAPI serviceMain(DWORD,LPWSTR*){
    handle=RegisterServiceCtrlHandlerExW(serviceName,control,nullptr);
    if(!handle)return;
    report(SERVICE_START_PENDING);
    stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!stopEvent){report(SERVICE_STOPPED,GetLastError());return;}
    DWORD error=0;
    try{
        bb::Store db(bb::machineHistory(),bb::Mode::service);
        report(SERVICE_RUNNING);
        collect(db,stopEvent);
    }catch(...){error=ERROR_WRITE_FAULT;}
    CloseHandle(stopEvent);
    report(SERVICE_STOPPED,error);
}
}
int main(int argc,char** argv){
    if(argc==2&&std::string(argv[1])=="--self-test"){
        auto file=std::filesystem::temp_directory_path()/(L"BlackBoxTest-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".sqlite3");
        bool valid=false;
        {
            bb::Store db(file,bb::Mode::service);
            auto event=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(!event)return 1;
            collect(db,event,2);
            CloseHandle(event);
            bb::Store reader(file,bb::Mode::snapshot);
            auto rows=reader.read(bb::now());
            valid=rows.size()==2&&rows.back().value[1]>=0;
        }
        std::filesystem::remove(file);
        return valid?0:2;
    }
    SERVICE_TABLE_ENTRYW services[]={{serviceName,serviceMain},{nullptr,nullptr}};
    if(!StartServiceCtrlDispatcherW(services)){
        printf("Start BlackBoxRecorder through Windows Services or use --self-test.\n");
        return 1;
    }
}
