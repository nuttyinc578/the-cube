#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <bcrypt.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>
namespace fs=std::filesystem;
using json=nlohmann::json;
namespace loader {
inline constexpr auto version="7.0.0-nightly.5";
inline fs::path root(){
    wchar_t exe[32768]{};
    if(!GetModuleFileNameW(nullptr,exe,32768))throw std::runtime_error("Missing installation");
    return fs::path(exe).parent_path();
}
inline fs::path profile(){
    wchar_t home[MAX_PATH]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,home)))
        throw std::runtime_error("No profile directory");
    return fs::path(home)/L"NuttyInc"/L"The Cube Infinite"/L"7-nightly";
}
inline bool linked(const fs::path &p){
    auto a=GetFileAttributesW(p.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_REPARSE_POINT);
}
inline json read(const fs::path &path,size_t max=4194304){
    if(linked(path) || fs::file_size(path)>max)throw std::runtime_error("Invalid data file");
    std::ifstream file(path,std::ios::binary);
    return json::parse(file);
}
inline void write(const fs::path &path,const json &value){
    fs::create_directories(path.parent_path());
    auto tmp=path;tmp+=L".tmp."+std::to_wstring(GetCurrentProcessId());
    if(linked(path)||linked(tmp)||linked(path.parent_path())) throw std::runtime_error("Redirected data file");
    auto bytes=value.dump();
    auto f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)throw std::runtime_error("No writable temporary file");
    DWORD n=0;
    bool ok=WriteFile(f,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(f);
    CloseHandle(f);
    if(!ok || !MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());throw std::runtime_error("Failed to save");
    }
}
inline std::string digest(const fs::path &p){
    if(linked(p) || fs::file_size(p)>128*1024*1024)throw std::runtime_error("Invalid package");
    std::ifstream file(p,std::ios::binary);
    if(!file)throw std::runtime_error("Missing file");
    BCRYPT_ALG_HANDLE provider=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    auto check=[](NTSTATUS result){if(result<0)throw std::runtime_error("SHA-256 unavailable");};
    struct Cleanup{BCRYPT_ALG_HANDLE &a;BCRYPT_HASH_HANDLE &h;
        ~Cleanup(){if(h)BCryptDestroyHash(h);if(a)BCryptCloseAlgorithmProvider(a,0);}} cleanup{provider,hash};
    check(BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,nullptr,0));
    check(BCryptCreateHash(provider,&hash,nullptr,0,nullptr,0,0));
    unsigned char chunk[16384],sum[32];
    while(file.read((char*)chunk,sizeof chunk)||file.gcount())
        check(BCryptHashData(hash,chunk,ULONG(file.gcount()),0));
    if(!file.eof())throw std::runtime_error("Read failed");
    check(BCryptFinishHash(hash,sum,32,0));
    std::string hex;const char *alphabet="0123456789abcdef";
    for(auto b:sum){hex+=alphabet[b>>4];hex+=alphabet[b&15];}
    return hex;
}
inline bool verify(const fs::path &folder){
    try{
        auto m=read(folder/"cpe-manifest.json",16384);
        if(m.at("version")!=version || m.at("loader")!="3.0")return false;
        for(auto name:{"The Cube Infinite.exe","The Cube Infinite Studios.exe","cpe.exe","spring.json","cpe/engine.py","cpe/infinite_physics.py","Open CPE Command Prompt.cmd"})
            if(m.at("files").at(name)!=digest(folder/name))return false;
        return true;
    }catch(...){return false;}
}
struct Config {float spring=17;bool infinite=false;};
inline Config parse(const json &j){
    if(!j.is_object()||j.size()!=2)throw std::runtime_error("Invalid CPE profile");
    float speed=j.at("springSpeed").get<float>();
    if(!(speed>=5 && speed<=32))throw std::runtime_error("Invalid spring speed");
    return {speed,j.at("infinite").get<bool>()};
}
struct Loader {
    fs::path dir;
    bool intact=false,custom=false,invalid=false;
    Config cfg;
    Loader(const fs::path &install,const fs::path &userdata):dir(userdata){
        intact=verify(install);
        if(!intact)return;
        try{
            cfg=parse(read(install/"spring.json",4096));
            if(fs::exists(dir/"loader.json")&&read(dir/"loader.json",4096).at("custom").get<bool>()){
                cfg=parse(read(dir/"physics.json",4096));custom=true;
            }
        }catch(...){invalid=true;}
    }
    void configure(bool use){
        Config next;
        if(use){
            if(!intact)throw std::runtime_error("Repair the package first");
            if(!fs::exists(dir/"physics.json"))
                write(dir/"physics.json",{{"springSpeed",23},{"infinite",true}});
            next=parse(read(dir/"physics.json",4096));
        }
        write(dir/"loader.json",{{"custom",use}});
        cfg=next;custom=use;invalid=false;
    }
};
}
