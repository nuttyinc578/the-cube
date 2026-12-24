#pragma once
#include "loader.hpp"
#include <array>
#include <string>

namespace game {
struct Requirement {
    std::wstring name,minimum,result=L"Check manually";
    bool matched=false;
    void capacity(ULONGLONG bytes,int gb){
        result=std::to_wstring(bytes>>30)+L" GB";
        matched=(bytes>>30)>=unsigned(gb);
        if(!matched)result+=L"   /   Low";
    }
};
using Hardware=std::array<Requirement,4>;

// A local advisory check. An adapter name alone cannot reliably identify
// every integrated GPU, so leave unfamiliar models for the player to review.
inline Hardware inspectHardware(const fs::path &install){
    Hardware rows={{{L"RAM",L"2 GB"},{L"Storage",L"20 GB free"},
                    {L"CPU",L"Intel (Intel Inside)"},{L"Graphics",L"Integrated, Intel UHD or NVIDIA"}}};
    ULONGLONG kb{};
    MEMORYSTATUSEX memory{sizeof(MEMORYSTATUSEX)};
    if(GetPhysicallyInstalledSystemMemory(&kb))rows[0].capacity(kb*1024,2);
    else if(GlobalMemoryStatusEx(&memory))rows[0].capacity(memory.ullTotalPhys,2);
    ULARGE_INTEGER free{};
    if(GetDiskFreeSpaceExW(install.c_str(),&free,nullptr,nullptr))rows[1].capacity(free.QuadPart,20);
    wchar_t vendor[128]{};
    DWORD bytes=sizeof(vendor);
    if(RegGetValueW(HKEY_LOCAL_MACHINE,L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                    L"VendorIdentifier",RRF_RT_REG_SZ,nullptr,vendor,&bytes)==ERROR_SUCCESS){
        rows[2].matched=std::wstring(vendor)==L"GenuineIntel";
        rows[2].result=rows[2].matched?L"Intel":L"Other CPU";
    }
    DISPLAY_DEVICEW device{sizeof(DISPLAY_DEVICEW)};
    for(DWORD i=0;EnumDisplayDevicesW(nullptr,i,&device,0);++i){
        if(!(device.StateFlags&DISPLAY_DEVICE_ACTIVE))continue;
        std::wstring name=device.DeviceString;
        if(name.find(L"NVIDIA")!=name.npos)rows[3].result=L"NVIDIA";
        else if(name.find(L"Intel")!=name.npos&&name.find(L"UHD")!=name.npos)rows[3].result=L"Intel UHD";
        else if(name.find(L"Intel")!=name.npos&&(name.find(L"HD Graphics")!=name.npos||
                name.find(L"Iris")!=name.npos))rows[3].result=L"Integrated";
        else continue;
        rows[3].matched=true;
        break;
    }
    return rows;
}
}
