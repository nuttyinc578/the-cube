#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace cpe {
using json=nlohmann::json;
constexpr float ground=15.5f;
inline double noise(int64_t i){
    uint64_t x=uint64_t(i)*0x9e3779b97f4a7c15ULL+71131;
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return double((x^(x>>31))>>40)/16777216.;
}

inline int field(const json &j,const char *key,int lo,int hi){
    auto &v=j.at(key);
    if(!v.is_number_integer()||v<lo||v>hi)throw std::runtime_error("Invalid environment setting");
    return v.get<int>();
}
struct Theme {
    int sky=0,light=0,grass=0,water=0;
    json dump()const{return {{"sky",sky},{"light",light},{"grass",grass},{"water",water}};}
    static Theme parse(const json &j){
        return {field(j,"sky",0,5),field(j,"light",0,5),field(j,"grass",0,5),field(j,"water",0,5)};
    }
};
struct Terrain {
    int seed=0,height=5,width=10,depth=0,flow=0;
    static constexpr size_t maxEdits=512;
    std::map<int64_t,int> edits; // Absolute 2 m nodes, in quarter metres above the valley floor.
    json dump(bool visible=false,double camera=0)const{
        json list=json::array();
        for(auto &[n,h]:edits)if(!visible||std::abs(n-camera)<=32)list.push_back({n,h});
        return {{"seed",seed},{"height",height},{"width",width},{"depth",depth},{"flow",flow},{"edits",list}};
    }
    static Terrain parse(const json &j){
        Terrain result{field(j,"seed",0,999),field(j,"height",0,7),field(j,"width",6,24),
                       field(j,"depth",0,8),field(j,"flow",-6,6)};
        if(j.contains("edits")){
            auto &list=j.at("edits");
            if(!list.is_array()||list.size()>maxEdits)throw std::runtime_error("Too many terrain edits");
            for(auto &node:list){
                if(!node.is_array()||node.size()!=2||!node[0].is_number_integer()||
                   node[0]<-1000000000016LL||node[0]>1000000000016LL||node[0].get<int64_t>()%2||
                   !node[1].is_number_integer()||node[1]<0||node[1]>28||
                   !result.edits.emplace(node[0].get<int64_t>(),node[1].get<int>()).second)
                    throw std::runtime_error("Invalid terrain point");
            }
        }
        return result;
    }
    // All consumers sample the same 2 m polyline in absolute coordinates.
    // Leave the starting workshop flat, even when the seed changes.
    double node(int64_t x)const{
        if(auto it=edits.find(x);it!=edits.end())return ground-it->second*.25;
        auto band=[&](int span){
            auto i=int64_t(std::floor(double(x)/span));
            double t=double(x-i*span)/span;
            i+=seed*104729LL;
            return noise(i)+(noise(i+1)-noise(i))*t*t*(3-2*t);
        };
        double edge=std::clamp((std::abs(double(x)-16)-16)/8.,0.,1.);
        return ground-height*edge*(.07+.72*band(width)+.21*band(width*3/5));
    }
    float floorAt(double x)const{
        int64_t n=int64_t(std::floor(x/2))*2;
        return float(node(n)+(node(n+2)-node(n))*(x-n)*.5);
    }
    float surface()const{return ground-depth;}
};
}

// Water Physics Engine. The free surface is level across the valley. A body's
// submerged fraction determines displaced volume and drag at each CPE step.
namespace wpe {
inline void immerse(float dt,float gravity,float current,float surface,float y,float radius,
                    float density,float &vx,float &vy,float &spin){
    float wet=std::clamp((y+radius-surface)/(2*radius),0.f,1.f);
    if(!wet)return;
    vy-=gravity*dt*wet*1.6f/density;
    vx+=(current-vx)*(1-std::exp(-3.4f*wet*dt));
    vy*=std::exp(-4.6f*wet*dt);
    spin*=std::exp(-2.8f*wet*dt);
}
}
