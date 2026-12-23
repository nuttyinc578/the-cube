#pragma once
#include "loader.hpp"
#include <winhttp.h>
#include <wincred.h>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <memory>
#include <algorithm>

namespace account {
using namespace std::chrono;
inline constexpr wchar_t key[]=L"NuttyInc/TheCubeInfinite/GitHub/v1";
inline constexpr char client[]="Ov23lidGK36dZlN9a2cW";
inline bool valid(const std::string &s,size_t lo,size_t hi,std::string extra=""){
    return s.size()>=lo&&s.size()<=hi&&std::all_of(s.begin(),s.end(),[&](unsigned char c){
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||extra.find(char(c))!=std::string::npos;
    });
}
inline std::wstring wide(const std::string &s){return std::wstring(s.begin(),s.end());}
inline void wipe(std::string &s){if(!s.empty())SecureZeroMemory(s.data(),s.size());s.clear();}
struct Secret {
    std::string data;
    ~Secret(){wipe(data);}
};
inline bool forget(){
    return CredDeleteW(key,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
}
inline bool store(const std::string &token,const std::string &login){
    std::wstring user=wide(login);
    CREDENTIALW c{}; c.Type=CRED_TYPE_GENERIC;c.TargetName=const_cast<LPWSTR>(key);
    c.UserName=user.data();c.Persist=CRED_PERSIST_LOCAL_MACHINE;
    c.CredentialBlob=(LPBYTE)token.data(); c.CredentialBlobSize=DWORD(token.size());
    return CredWriteW(&c,0)!=0;
}
inline bool restore(Secret &s){
    PCREDENTIALW p=nullptr;
    if(!CredReadW(key,CRED_TYPE_GENERIC,0,&p))return false;
    if(p->CredentialBlobSize>0&&p->CredentialBlobSize<=512)
        s.data.assign((char*)p->CredentialBlob,p->CredentialBlobSize);
    if(p->CredentialBlobSize)SecureZeroMemory(p->CredentialBlob,p->CredentialBlobSize);
    CredFree(p);
    return valid(s.data,10,512,"_");
}
enum Endpoint {Device, Poll, Identity};
struct Internet {
    HINTERNET h;
    ~Internet(){if(h)WinHttpCloseHandle(h);}
};
struct Expired {};
inline json request(Endpoint ep,const std::string &body){
    bool identity=ep==Identity;
    Internet s{WinHttpOpen(L"TheCubeInfinite/7.0.0-nightly.1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    auto guard=[](bool ok){if(!ok)throw std::runtime_error("Connection error");};
    guard(s.h && WinHttpSetTimeouts(s.h,6000,7000,8000,8000));
    Internet c{WinHttpConnect(s.h,identity?L"api.github.com":L"github.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    guard(c.h!=nullptr);
    auto path=identity?L"/user":(ep==Device?L"/login/device/code":L"/login/oauth/access_token");
    Internet q{WinHttpOpenRequest(c.h,identity?L"GET":L"POST",path,nullptr,WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
    DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
    guard(q.h&&WinHttpSetOption(q.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable));
    std::wstring headers=L"Accept: application/json\r\n";
    if(identity)headers+=L"Authorization: Bearer "+wide(body)+L"\r\n";
    else headers+=L"Content-Type: application/x-www-form-urlencoded\r\n";
    DWORD bytes=identity?0:DWORD(body.size());
    BOOL sent=WinHttpSendRequest(q.h,headers.c_str(),DWORD(headers.size()),identity?nullptr:(void*)body.data(),bytes,bytes,0);
    SecureZeroMemory(headers.data(),headers.size()*sizeof(wchar_t));
    guard(sent&&WinHttpReceiveResponse(q.h,nullptr));
    DWORD status=0,len=sizeof status;
    guard(WinHttpQueryHeaders(q.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
                              WINHTTP_HEADER_NAME_BY_INDEX,&status,&len,WINHTTP_NO_HEADER_INDEX));
    if(identity&&status==401)throw Expired{};
    guard(status==200);
    char data[4096]; DWORD count; Secret response;
    do{
        guard(WinHttpReadData(q.h,data,sizeof data,&count)&&response.data.size()+count<=65536);
        response.data.append(data,count);
    }while(count);
    return json::parse(response.data);
}
struct Flow {
    mutable std::mutex guard;
    std::atomic_bool cancelled{false};
    std::string code,message,login;
    Secret token;
    bool done=false,expired=false;
    void finish(std::string msg,bool stale=false){
        std::lock_guard<std::mutex> lock(guard);
        done=true;code.clear();message=msg;expired=stale;
    }
};
template<class Send,class Wait>
void authenticate(Flow &f,bool resume,Send send,Wait wait){
    try{
        if(!resume){
            std::string id="client_id="+std::string(client);
            auto start=send(Device,id+"&scope=");
            auto device=start.at("device_code").template get<std::string>();
            auto code=start.at("user_code").template get<std::string>();
            if(start.at("verification_uri")!="https://github.com/login/device" ||
               !valid(device,1,512,"_-")||code.size()!=9||code[4]!='-'||
               !valid(code.substr(0,4),4,4)||!valid(code.substr(5),4,4))
                throw std::runtime_error("Invalid device code");
            int interval=std::max(5,start.value("interval",5));
            auto until=steady_clock::now()+seconds(std::clamp(start.at("expires_in").template get<int>(),1,1800));
            {std::lock_guard<std::mutex> lock(f.guard);f.code=code;}
            while(!f.cancelled&&interval<=1800&&steady_clock::now()+seconds(interval)<until){
                if(!wait(interval)||f.cancelled)return;
                auto reply=send(Poll,id+"&device_code="+device+"&grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code");
                auto e=reply.value("error","");
                if(e=="authorization_pending")continue;
                if(e=="slow_down"){interval=std::max(interval+5,reply.value("interval",0));continue;}
                if(e=="access_denied")return f.finish("Approval declined. You can still play as a guest.");
                if(e=="expired_token")break;
                if(!e.empty()||!reply.value("scope","").empty())return f.finish("Unexpected GitHub permissions. Sign-in stopped.");
                f.token.data=reply.at("access_token").template get<std::string>();break;
            }
        }
        if(f.cancelled)return;
        if(!valid(f.token.data,10,512,"_"))return f.finish("Code expired. Start a new sign-in.");
        auto login=send(Identity,f.token.data).at("login").template get<std::string>();
        if(!valid(login,1,39,"-"))throw std::runtime_error("Invalid identity");
        {std::lock_guard<std::mutex> lock(f.guard);f.login=login;}
        f.finish("Connected to GitHub");
    }catch(const Expired&){f.finish("Session expired. Sign in again.",true);}
    catch(...){f.finish("GitHub unavailable. Check your connection and retry.");}
}
// Only the UI thread can commit or remove a login. Cancelled workers have no
// reference to the game's session and cannot restore a signed-out account.
struct Session {
    std::shared_ptr<Flow> task;
    std::string user,code,status;
    bool remember=false,saved=false,reconnecting=false;
    void cancel(){if(task)task->cancelled=true;task.reset();code.clear();status.clear();reconnecting=false;}
    void start(bool resume=false){
        cancel();
        auto f=std::make_shared<Flow>();
        if(resume){
            if(!restore(f->token))return;
            remember=saved=true;reconnecting=true;
        }
        task=f;status=resume?"Checking saved account...":"Requesting a sign-in code...";
        std::thread([f,resume]{
            authenticate(*f,resume,request,[&](int sec){
                for(int i=0;i<sec*10&&!f->cancelled;i++)std::this_thread::sleep_for(milliseconds(100));
                return !f->cancelled;
            });
        }).detach();
    }
    void update(){
        auto f=task;if(!f)return;
        std::lock_guard<std::mutex> lock(f->guard);
        code=f->code;if(!f->done)return;
        status=f->message;
        if(f->expired&&saved){if(forget())saved=false;else status="Remove the expired entry in Windows Credential Manager.";}
        if(!f->login.empty()){
            user=f->login;
            if(!reconnecting&&remember){
                saved=store(f->token.data,user);
                if(!saved)status="Signed in for this session. Windows could not save it.";
            }
        }
        task.reset();reconnecting=false;
    }
    bool signout(){
        cancel();
        if(saved&&!forget()){status="Could not forget the account. Try again.";return false;}
        saved=remember=false;user.clear();status="Signed out on this device.";return true;
    }
    ~Session(){cancel();}
};
}
