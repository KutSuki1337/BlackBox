#define NOMINMAX
#include "recorder.hpp"
#include <cstdio>
int main(){
    using namespace bb;
    if(utilization(25,100)!=75||utilization(0,0)!=-1||utilization(6,5)!=-1)return 1;
    Store db(L":memory:");
    db.append({1,{1,2,3,4}});
    db.append({windowMs+2,{10,20,30,-1}});
    auto rows=db.read(windowMs+2);
    if(!db.read(1).empty()||rows.size()!=1||rows.front().value[2]!=30||rows.front().value[3]!=-1)return 3;
    Recorder recorder(true);
    History data;
    unsigned version=0;
    Counters source;
    auto first=source.sample();
    Sleep(1100);
    auto s=source.sample();
    recorder.refresh(data,version);
    if(data.empty()||!recorder.storing())return 4;
    recorder.toggle();
    if(recorder.recording())return 5;
    for(auto x:s.value)printf("%.5f ",x);
    if(first.value[0]!=-1||s.value[0]<0||s.value[0]>100||s.value[1]<0||s.value[1]>100)return 2;
}


