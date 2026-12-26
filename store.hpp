#pragma once
#include "counters.hpp"
#include <winsqlite/winsqlite3.h>
#include <shlobj.h>
#include <filesystem>
#include <deque>
#include <stdexcept>
#pragma comment(lib,"winsqlite3.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
namespace bb {
using History=std::deque<Sample>;
constexpr long long windowMs=1800000;
inline std::filesystem::path location(){
    PWSTR dir=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir)))
        throw std::runtime_error("Local AppData unavailable");
    std::filesystem::path folder(dir);
    CoTaskMemFree(dir);
    folder/=L"BlackBox";
    std::filesystem::create_directories(folder);
    return folder/L"history.sqlite3";
}
inline std::filesystem::path machineHistory(){
    PWSTR dir=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_ProgramData,0,nullptr,&dir)))throw std::runtime_error("ProgramData unavailable");
    std::filesystem::path file(dir);
    CoTaskMemFree(dir);
    return file/L"BlackBoxRecorder"/L"system.sqlite3";
}
enum class Mode { personal, service, snapshot };
class Store {
    sqlite3* db{};
    void exec(const char* sql){
        if(sqlite3_exec(db,sql,nullptr,nullptr,nullptr)!=SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db));
    }
    struct Query {
        sqlite3_stmt* q{};
        Query(sqlite3* db,const char* sql,long long stamp){
            if(sqlite3_prepare_v2(db,sql,-1,&q,nullptr)!=SQLITE_OK)
                throw std::runtime_error(sqlite3_errmsg(db));
            sqlite3_bind_int64(q,1,stamp);
        }
        ~Query(){sqlite3_finalize(q);}
        int step(){
            int rc=sqlite3_step(q);
            if(rc!=SQLITE_ROW&&rc!=SQLITE_DONE)throw std::runtime_error("History I/O failed");
            return rc;
        }
    };
public:
    explicit Store(const std::filesystem::path& file,Mode mode=Mode::personal){
        try{
            if(mode==Mode::snapshot){
                auto path=file.u8string();
                if(sqlite3_open_v2(reinterpret_cast<const char*>(path.c_str()),&db,SQLITE_OPEN_READONLY,nullptr)!=SQLITE_OK)
                    throw std::runtime_error("No service database. Check installation and permissions.");
                sqlite3_busy_timeout(db,300);
                return;
            }
            if(sqlite3_open16(file.c_str(),&db)!=SQLITE_OK)throw std::runtime_error("Cannot open history");
            sqlite3_busy_timeout(db,500);
            exec(mode==Mode::service?"PRAGMA journal_mode=DELETE;":"PRAGMA journal_mode=WAL;");
            exec("PRAGMA synchronous=NORMAL;"
                 "CREATE TABLE IF NOT EXISTS samples(t INTEGER PRIMARY KEY,cpu REAL,ram REAL,disk REAL,net REAL);"
                 "CREATE TABLE IF NOT EXISTS hardware(t INTEGER PRIMARY KEY REFERENCES samples(t) ON DELETE CASCADE,gpu REAL,vram REAL,temp REAL,core REAL,mem REAL,cpu_mhz REAL);PRAGMA foreign_keys=ON;");
        }catch(...){sqlite3_close(db);throw;}
    }
    Store(const Store&)=delete;
    ~Store(){sqlite3_close(db);}
    History read(long long time){
        History h;
        Query st(db,"SELECT * FROM samples LEFT JOIN hardware USING(t) WHERE samples.t>=? AND samples.t<=? ORDER BY samples.t DESC LIMIT 1800",time-windowMs);
        sqlite3_bind_int64(st.q,2,time);
        while(st.step()==SQLITE_ROW){
            Sample s{sqlite3_column_int64(st.q,0)};
            for(int i=0;i<10;i++)if(sqlite3_column_type(st.q,i+1)!=SQLITE_NULL)s.value[i]=sqlite3_column_double(st.q,i+1);
            h.push_front(s);
        }
        return h;
    }
    void append(const Sample& s){
        Query add(db,"INSERT OR REPLACE INTO samples VALUES(?,?,?,?,?)",s.time);
        for(int i=0;i<4;i++)sqlite3_bind_double(add.q,i+2,s.value[i]);
        add.step();
        Query gpu(db,"INSERT OR REPLACE INTO hardware VALUES(?,?,?,?,?,?,?)",s.time);
        for(int i=0;i<6;i++)sqlite3_bind_double(gpu.q,i+2,s.value[i+4]);
        gpu.step();
        Query trim(db,"DELETE FROM samples WHERE t<?",s.time-windowMs);
        trim.step();
    }
};
}
