#define NOMINMAX
#include "counters.hpp"
#include <cstdio>
int main(){
    using namespace bb;
    if(utilization(25,100)!=75||utilization(0,0)!=-1||utilization(6,5)!=-1)return 1;
    Counters source;
    auto first=source.sample();
    Sleep(1100);
    auto s=source.sample();
    for(auto x:s.value)printf("%.5f ",x);
    if(first.value[0]!=-1||s.value[0]<0||s.value[0]>100||s.value[1]<0||s.value[1]>100)return 2;
}
