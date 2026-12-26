#pragma once
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <atomic>
#include <mutex>
#include <thread>
#include <map>
#include <deque>
#include <vector>
#include <string>
#include <algorithm>
#pragma comment(lib,"advapi32.lib")
namespace bb {
struct Stream {
    DWORD pid{};
    unsigned long long chain{};
    long long previous{};
    std::deque<double> intervals,calls;
    void append(std::deque<double>& q,double ms){
        if(ms>=0&&ms<=10000){q.push_back(ms);if(q.size()>1800)q.pop_front();}
    }
    void present(long long ticks){
        if(previous&&ticks>previous)append(intervals,(ticks-previous)/10000.);
        previous=ticks;
    }
};
using Key=std::pair<DWORD,unsigned long long>;
class Trace {
    static constexpr GUID dxgi={0xca11c036,0x0102,0x4a2d,{0xa6,0xad,0xf0,0x3c,0xfe,0xd5,0xd3,0xc9}};
    struct Properties { EVENT_TRACE_PROPERTIES p{}; wchar_t name[128]{}; };
    std::wstring name=L"BlackBox-DXGI-"+std::to_wstring(GetCurrentProcessId()),file;
    TRACEHANDLE session{},reader{INVALID_PROCESSTRACE_HANDLE};
    EVENT_TRACE_LOGFILEW input{};
    std::thread consumer;
    std::mutex guard;
    std::map<Key,Stream> streams;
    std::map<std::pair<DWORD,DWORD>,std::pair<Key,long long>> pending;
    std::atomic<bool> done{},cancel{};
    std::atomic<ULONG> status{},lost{};
    static ULONG WINAPI buffer(EVENT_TRACE_LOGFILEW* log){
        auto self=static_cast<Trace*>(log->Context);
        self->lost=log->EventsLost;
        return !self->cancel;
    }
    static void WINAPI receive(EVENT_RECORD* record){
        auto& e=record->EventHeader;
        if(!IsEqualGUID(e.ProviderId,dxgi))return;
        auto id=e.EventDescriptor.Id;
        if(id!=42&&id!=43)return;
        auto self=static_cast<Trace*>(record->UserContext);
        auto thread=std::make_pair(e.ProcessId,e.ThreadId);
        auto at=e.TimeStamp.QuadPart;
        std::lock_guard lock(self->guard);
        if(id==42){
            size_t width=e.Flags&EVENT_HEADER_FLAG_32_BIT_HEADER?4:8;
            if(record->UserDataLength<width+4)return;
            DWORD flags{};
            auto data=static_cast<const unsigned char*>(record->UserData);
            memcpy(&flags,data+width,4);
            self->pending.erase(thread);
            if(flags&1)return; // DXGI_PRESENT_TEST
            unsigned long long chain{};
            memcpy(&chain,data,width);
            Key key{e.ProcessId,chain};
            if(self->streams.size()>=64&&!self->streams.contains(key))return;
            auto& stream=self->streams[key];
            stream.pid=e.ProcessId;stream.chain=chain;
            stream.present(at);
            if(self->pending.size()<4096)self->pending[thread]={key,at};
        }else if(auto it=self->pending.find(thread);it!=self->pending.end()){
            auto& stream=self->streams.at(it->second.first);
            stream.append(stream.calls,(at-it->second.second)/10000.);
            self->pending.erase(it);
        }
    }
public:
    bool running()const{return consumer.joinable()&&!done;}
    ULONG error()const{return status;}
    ULONG dropped()const{return lost;}
    std::vector<Stream> snapshot(){
        std::lock_guard lock(guard);
        std::vector<Stream> out;
        for(auto& [key,v]:streams)out.push_back(v);
        return out;
    }
    void stop(){
        cancel=true;
        if(session){
            Properties props;
            props.p.Wnode.BufferSize=sizeof(props);
            ControlTraceW(session,nullptr,&props.p,EVENT_TRACE_CONTROL_STOP);
            session=0;
        }
        if(reader!=INVALID_PROCESSTRACE_HANDLE)CloseTrace(reader);
        if(consumer.joinable())consumer.join();
        reader=INVALID_PROCESSTRACE_HANDLE;
    }
    ~Trace(){stop();}
    void start(std::wstring source={}){
        stop();
        streams.clear();pending.clear();file=std::move(source);
        input={};status=0;lost=0;cancel=false;done=false;
        if(file.empty()){
            Properties props;
            auto& p=props.p;
            p.Wnode.BufferSize=sizeof(props);p.Wnode.Flags=WNODE_FLAG_TRACED_GUID;
            p.Wnode.ClientContext=1;p.LogFileMode=EVENT_TRACE_REAL_TIME_MODE;
            p.FlushTimer=1;p.LoggerNameOffset=offsetof(Properties,name);
            TRACEHANDLE created{};
            status=StartTraceW(&created,name.c_str(),&p);
            if(status)return;
            session=created;
            status=EnableTraceEx2(session,&dxgi,EVENT_CONTROL_CODE_ENABLE_PROVIDER,TRACE_LEVEL_VERBOSE,2,0,0,nullptr);
            if(status){stop();return;}
            input.LoggerName=name.data();
            input.ProcessTraceMode=PROCESS_TRACE_MODE_REAL_TIME;
        }else input.LogFileName=file.data();
        input.ProcessTraceMode|=PROCESS_TRACE_MODE_EVENT_RECORD;
        input.Context=this;input.EventRecordCallback=receive;input.BufferCallback=buffer;
        reader=OpenTraceW(&input);
        if(reader==INVALID_PROCESSTRACE_HANDLE){status=GetLastError();stop();return;}
        consumer=std::thread([this]{
            auto handle=reader;
            auto rc=ProcessTrace(&handle,1,nullptr,nullptr);
            if(!cancel)status=rc;
            done=true;
        });
    }
};
}
