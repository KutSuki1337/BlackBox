#pragma once
#include "store.hpp"
#include "processes.hpp"
#include <mutex>
#include <thread>
#include <atomic>
#include <memory>
#include <condition_variable>
namespace bb {
class Recorder {
    std::mutex lock;
    History h;
    std::deque<std::array<double,3>> delays;
    std::vector<Task> tasks;
    std::atomic<bool> paused{},persistent{};
    std::atomic<unsigned> revision{};
    std::jthread worker;
    void run(std::stop_token stop,bool temporary){
        std::unique_ptr<Store> db;
        try{
            db=std::make_unique<Store>(temporary?std::filesystem::path(L":memory:"):location());
            auto prior=db->read(now());
            std::lock_guard guard(lock);
            h=std::move(prior);
            ++revision;
            persistent=true;
        }catch(...){db.reset();}
        Counters counters;
        Processes processes;
        std::condition_variable_any timer;
        std::mutex sleepMutex;
        std::unique_lock sleeper(sleepMutex);
        bool priming=true;
        while(!stop.stop_requested()){
            auto deadline=steady_clock::now()+seconds(1);
            if(!paused){
                Sample s=counters.sample();
                auto current=processes.sample();
                if(priming){s.value[0]=s.value[2]=s.value[3]=-1;priming=false;}
                if(db){
                    try{db->append(s);}
                    catch(...){persistent=false;db.reset();}
                }
                std::lock_guard guard(lock);
                if(!h.empty()&&h.back().time>s.time)h.clear();
                delays.push_back(counters.delay);
                if(delays.size()>300)delays.pop_front();
                tasks=std::move(current);
                h.push_back(s);
                while(h.size()>1800||h.front().time<s.time-windowMs)h.pop_front();
                ++revision;
            }else priming=true;
            timer.wait_until(sleeper,stop,deadline,[]{return false;});
        }
    }
public:
    explicit Recorder(bool temporary=false):worker([this,temporary](std::stop_token st){run(st,temporary);}){}
    auto latency(){std::lock_guard guard(lock);return delays;}
    bool recording()const{return !paused;}
    bool storing()const{return persistent;}
    void toggle(){paused=!paused;}
    void refresh(History& copy,unsigned& version,std::vector<Task>* list=nullptr){
        if(version==revision.load())return;
        std::lock_guard guard(lock);
        if(list)*list=tasks;
        copy=h;version=revision.load();
    }
};
}
