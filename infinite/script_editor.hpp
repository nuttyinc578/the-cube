#pragma once
#include "addons.hpp"

extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace studios {
inline constexpr auto example="spawn 8\nwind 450\ngravity 0.5\nwait 3\nwind -650\nspawn 5\ngravity 1\nwait 4";
inline HINSTANCE module(){return reinterpret_cast<HINSTANCE>(&__ImageBase);}
inline void setSource(HWND window,const std::string &text,bool undoable=false){
    std::wstring lines;
    for(char c:text){
        if(c=='\n')lines+=L'\r';
        if(c!='\r')lines+=wchar_t(c);
    }
    if(undoable){
        SendDlgItemMessageW(window,202,EM_SETSEL,0,-1);
        SendDlgItemMessageW(window,202,EM_REPLACESEL,TRUE,LPARAM(lines.c_str()));
    }else SetDlgItemTextW(window,202,lines.c_str());
}
inline INT_PTR CALLBACK scriptDialog(HWND window,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowLongPtrW(window,DWLP_USER,lp);
        auto &source=*reinterpret_cast<std::string*>(lp);
        SendDlgItemMessageW(window,202,EM_SETLIMITTEXT,4096,0);
        setSource(window,source.empty()?example:source);
        auto box=GetDlgItem(window,202);
        SetFocus(box);SendMessageW(box,EM_SETSEL,0,0);
        return FALSE;
    }
    if(msg==WM_CLOSE){EndDialog(window,IDCANCEL);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    int action=LOWORD(wp);
    if(action==IDCANCEL){EndDialog(window,IDCANCEL);return TRUE;}
    if(action==205){
        setSource(window,example,true);
        SetFocus(GetDlgItem(window,202));return TRUE;
    }
    if(action!=IDOK&&action!=204)return FALSE;
    try{
        wchar_t buf[4097]{};
        GetDlgItemTextW(window,202,buf,4097);
        std::string text;
        for(auto c:std::wstring(buf)){
            if(c>127)throw std::runtime_error("Use plain English characters.");
            if(c!='\r')text+=char(c);
        }
        if(text.size()>2048)throw std::runtime_error("Use up to 2048 characters.");
        if(text.find_first_not_of(" \n\t")==text.npos)text.clear();
        auto status=std::string("Using the selected event preset.");
        if(!text.empty()){
            auto stages=addons::compileScript(text);
            int count=0;for(auto &p:stages)count+=p.count;
            status="Ready to run. Stages: "+std::to_string(stages.size())+"     Parts: "+std::to_string(count);
        }
        SetDlgItemTextA(window,203,status.c_str());
        if(action==IDOK){
            *reinterpret_cast<std::string*>(GetWindowLongPtrW(window,DWLP_USER))=text;
            EndDialog(window,IDOK);
        }
    }catch(const std::exception &e){SetDlgItemTextA(window,203,e.what());}
    return TRUE;
}
}
