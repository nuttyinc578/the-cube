#pragma once
#include "environment.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <vector>

namespace cpe {
constexpr float pi = 3.14159265f;
constexpr int maxObjects = 12000;
// The first six IDs are part of the original save format. Eraser is a tool.
enum Kind { Cube, Orb, Beam, Deck, Ramp, Spring, Eraser, Wheel, StringTool, AxleTool, Buggy };
struct Shape { float w,h; bool fixed; };
constexpr Shape shapes[] = {{1,1,false},{1,1,false},{3,.5f,false},{3,.5f,true},{3,.5f,true},{2,.5f,true},
                            {0,0,true},{1.5f,1.5f,false}};

// Strings use u as maximum length. An axle pins B's centre to local (u,v) on A.
struct Link {int a,b,axle; float u,v;};
static_assert(sizeof(Link)==20);
struct Gem {int sides=-1; float radius=.5f,weight=1; unsigned rgb=0;};
struct Part {
    Kind kind = Cube;
    double x = 0;
    float y = 0, angle = 0, vx = 0, vy = 0, spin = 0;
    int tint = 0;
    Gem gem;
};
using Layout = std::map<int,Part>;
inline float sag(const Link &l,const Part &a,const Part &b){
    if(l.axle)return 0;
    float dx=float(b.x-a.x),dy=b.y-a.y;
    return std::min(1.8f,.4f*std::sqrt(std::max(0.f,l.u*l.u-dx*dx-dy*dy)));
}
struct State {
    bool infinite = false;
    double camera = 16;
    float gravity = 20;
    Layout pieces;
    std::vector<Link> links;
    int drive=0;
    Terrain terrain;
    Theme theme;
    float floorAt(double x)const{return infinite?terrain.floorAt(x):ground;}

    bool canJoin(int a,int b)const{
        if(a==b||!pieces.count(a)||!pieces.count(b)||links.size()>=maxObjects)return false;
        if(shapes[pieces.at(a).kind].fixed&&shapes[pieces.at(b).kind].fixed)return false;
        for(auto &l:links)if((l.a==a&&l.b==b)||(l.a==b&&l.b==a))return false;
        return true;
    }
    Link joint(int a,int b,bool axle)const{
        if(axle&&pieces.at(a).kind==Wheel)std::swap(a,b);
        auto &p=pieces.at(a),&q=pieces.at(b);
        float dx=float(q.x-p.x),dy=q.y-p.y;
        if(!axle)return {a,b,0,std::hypot(dx,dy),0};
        float c=std::cos(p.angle),s=std::sin(p.angle);
        return {a,b,1,dx*c+dy*s,dy*c-dx*s};
    }

    json dump(bool visible=false) const {
        json list=json::array();
        auto include=[&](const Part &p){return !visible||std::abs(p.x-camera)<=30;};
        for (auto &[id,p] : pieces){
            if(!include(p))continue;
            json a={id,int(p.kind),p.x,p.y,p.angle,p.vx,p.vy,p.spin,p.tint};
            if(p.gem.sides>=0)a.push_back({p.gem.sides,p.gem.radius,p.gem.weight,p.gem.rgb});
            list.push_back(std::move(a));
        }
        json joints=json::array();
        for(auto &l:links)if(include(pieces.at(l.a))&&include(pieces.at(l.b)))
            joints.push_back({l.a,l.b,l.axle,l.u,l.v});
        return {{"schema",1},{"infinite",infinite},{"camera",camera},{"gravity",gravity},
                {"pieces",std::move(list)},{"links",std::move(joints)},{"drive",drive},
                {"terrain",terrain.dump(visible,camera)},{"theme",theme.dump()}};
    }
    static State parse(const json &v) {
        State s;
        if(v.at("schema")!=1 || !v.at("pieces").is_array() || v.at("pieces").size()>maxObjects)
            throw std::runtime_error("Unknown build");
        s.infinite=v.at("infinite").get<bool>();
        if(v.contains("terrain"))s.terrain=Terrain::parse(v.at("terrain"));
        if(v.contains("theme"))s.theme=Theme::parse(v.at("theme"));
        s.camera=v.at("camera").get<double>();
        s.gravity=v.at("gravity").get<float>();
        if(!std::isfinite(s.camera) || std::abs(s.camera)>1e12 || (!s.infinite && s.camera!=16) ||
            !(s.gravity>=-40 && s.gravity<=40)) throw std::runtime_error("Invalid view");
        for(auto &a:v.at("pieces")){
            if(!a.is_array() || (a.size()!=9 && a.size()!=10) || !a[0].is_number_integer() || !a[1].is_number_integer() ||
               !a[8].is_number_integer() || a[0]<1 || a[0]>100000000 || a[1]<0 || a[1]==int(Eraser) || a[1]>int(Wheel) ||
               a[8]<0 || a[8]>5) throw std::runtime_error("Invalid piece");
            int id=a[0].get<int>();
            Part p{Kind(a[1].get<int>()),a[2].get<double>(),a[3].get<float>(),a[4].get<float>(),
                   a[5].get<float>(),a[6].get<float>(),a[7].get<float>(),a[8].get<int>()};
            if(a.size()==10){
                auto &g=a[9];
                if(p.kind!=Cube||!g.is_array()||g.size()!=4||!g[0].is_number_integer()||
                   !(g[0]==0||(g[0]>=3&&g[0]<=8))||!g[3].is_number_integer()||g[3]<0||g[3]>16777215)
                    throw std::runtime_error("Invalid add-on");
                p.gem={g[0].get<int>(),g[1].get<float>(),g[2].get<float>(),g[3].get<unsigned>()};
                if(!(p.gem.radius>=.375f&&p.gem.radius<=1.45f&&p.gem.weight>=.1f&&p.gem.weight<=8))
                    throw std::runtime_error("Invalid shape");
            }
            if(!(std::abs(p.x)<=1e12+100 && std::abs(p.y)<100 && std::abs(p.angle)<1e7 &&
                std::abs(p.vx)<500 && std::abs(p.vy)<500 && std::abs(p.spin)<500)
                || !s.pieces.emplace(id,p).second) throw std::runtime_error("Damaged build");
        }
        if(v.contains("drive")){
            auto &d=v.at("drive");
            if(!d.is_number_integer()||d<-1||d>1)throw std::runtime_error("Invalid drive");
            s.drive=d.get<int>();
        }
        if(v.contains("links")){
            auto &links=v.at("links");
            if(!links.is_array()||links.size()>maxObjects)throw std::runtime_error("Too many links");
            std::set<std::pair<int,int>> seen;
            for(auto &j:links){
                if(!j.is_array()||j.size()!=5)throw std::runtime_error("Invalid link");
                for(int i:{0,1,2})if(!j[i].is_number_integer()||j[i]<0||j[i]>100000000)
                    throw std::runtime_error("Invalid endpoint");
                Link l{j[0].get<int>(),j[1].get<int>(),j[2].get<int>(),j[3].get<float>(),j[4].get<float>()};
                auto &a=s.pieces.at(l.a),&b=s.pieces.at(l.b);
                if(l.a==l.b||!seen.insert(std::minmax(l.a,l.b)).second||
                   (shapes[a.kind].fixed&&shapes[b.kind].fixed)||
                   !(l.axle==1?std::hypot(l.u,l.v)<=3.01f:
                     l.axle==0&&l.u>=.05f&&l.u<=12&&l.v==0))
                    throw std::runtime_error("Invalid joint");
                s.links.push_back(l);
            }
        }
        return s;
    }
};

struct Spark {double x; float y,vx,vy,life; int tint;};

// Stable ABI for CPE's Python contact solver. Distances are in metres.
struct Body {
    double x,y,angle,vx,vy,spin,w,h,mass;
    int id,kind,sides,launched,held;
};
static_assert(sizeof(Body)==96);
using Solver=int(*)(Body*,int,double,double,int,int,const Link*,int,const double*);
inline Solver solve=nullptr;
inline int generation=0;
struct Hand {int id=0;double x=0;float y=0;};
class World {
    int next=1,revision=++generation;
    std::vector<Body> frame;
    std::vector<Link> activeLinks;
    std::array<double,98> terrain{}; // origin followed by 97 heights
    double origin=-1e15;
    uint32_t seed=71131;
    float rand01(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;}
    bool nearby(double x)const{return state.infinite?std::abs(x-state.camera)<48:x>=0&&x<=32;}
public:
    State state;
    Hand hand,second;
    std::vector<Spark> sparks;
    int follow=0;
    float springSpeed=17,wind=0,scale=1,remaining=0;
    unsigned hits=0;
    void reset(State s){
        release();second={};follow=0;vortex=remaining=0;sparks.clear();
        origin=-1e15;
        state=std::move(s);revision=++generation;
        next=state.pieces.empty()?1:state.pieces.rbegin()->first+1;
    }
    void pan(double x){
        if(state.infinite)state.camera=std::clamp(x,-1e12,1e12);
    }
    void mode(bool inf){
        if(inf==state.infinite) return;
        auto s=state;s.infinite=inf;
        if(!inf) s.camera=16;
        reset(std::move(s));
    }
    void gravity(float g){state.gravity=g;}
    bool roomFor(int n)const{return state.pieces.size()+n<=maxObjects&&next<=100000001-n;}
    Part fit(Part p)const{
        auto s=shapes[p.kind];
        float rx=.5f*(s.w*std::abs(std::cos(p.angle))+s.h*std::abs(std::sin(p.angle)));
        float ry=.5f*(s.w*std::abs(std::sin(p.angle))+s.h*std::abs(std::cos(p.angle)));
        if(p.kind==Orb||p.kind==Wheel)rx=ry=s.w/2;
        if(p.gem.sides>=0)rx=ry=p.gem.radius;
        float surface=state.floorAt(p.x);
        if(state.infinite)for(int side:{-1,1}){
            float slope=state.floorAt(p.x+side*rx);
            if(p.kind==Wheel||p.kind==Orb)slope+=rx*.66f;
            surface=std::min(surface,slope);
        }
        p.y=std::clamp(p.y,ry,surface-ry);
        if(!state.infinite) p.x=std::clamp(p.x,double(rx),32.-rx);
        return p;
    }
    void reshape(const Terrain &land){
        auto nextState=state;
        nextState.terrain=land;
        reset(std::move(nextState));
        // Raise a connected rig as one unit when the new hills would bury it.
        std::map<int,std::vector<int>> neighbours;
        for(auto &l:state.links){
            neighbours[l.a].push_back(l.b);neighbours[l.b].push_back(l.a);
        }
        std::set<int> seen;
        for(auto &[id,part]:state.pieces){
            if(!seen.insert(id).second)continue;
            std::vector<int> group{id};
            float lift=0;
            for(size_t i=0;i<group.size();i++){
                auto &p=state.pieces.at(group[i]);
                lift=std::max(lift,p.y-fit(p).y);
                for(int other:neighbours[group[i]])if(seen.insert(other).second)group.push_back(other);
            }
            for(int key:group){
                auto &p=state.pieces.at(key);
                p.y-=lift;
                if(lift>0)p.y=fit(p).y;
            }
        }
    }
    int add(Part p){
        if(!roomFor(1)||p.kind==Eraser||p.kind>Wheel)return 0;
        p=fit(p);
        const int id=next++;state.pieces[id]=p;
        return id;
    }
    void starter(bool inf){
        State s; s.infinite=inf; reset(s);
        add({Ramp,6,10,.38f,0,0,0,4});add({Deck,11,12,0,0,0,0,2});
        add({Spring,15,15.25f,0,0,0,0,1}); add({Ramp,21,12,-.38f,0,0,0,5});
        add({Deck,25,9.5f,0,0,0,0,2});
        for(int i=0;i<3;i++) for(int j=0;j<3-i;j++)
            add({Cube,23.5+j*1.04+i*.52f,14.98f-1.04f*i,0,0,0,0,(i+j*2)%6});
        add({Orb,5,7,0,0,0,0,1});add({Cube,11,10,0,0,0,0,3});
        add({Orb,15,9,0,0,0,0,0});
    }
    int at(double x,float y)const{
        for(auto i=state.pieces.rbegin();i!=state.pieces.rend();++i){
            auto &p=i->second;
            if(!nearby(p.x)||std::abs(p.x-x)>2)continue;
            float a=float(x-p.x),b=y-p.y;
            if(p.kind==Orb||p.kind==Wheel||p.gem.sides>=0){
                float radius=p.kind==Wheel?.75f:p.gem.radius;
                if(a*a+b*b<=radius*radius)return i->first;
            }else{
                auto s=shapes[p.kind];
                float c=std::cos(p.angle),sn=std::sin(p.angle);
                if(std::abs(a*c+b*sn)<=s.w/2&&std::abs(b*c-a*sn)<=s.h/2)return i->first;
            }
        }
        return 0;
    }
    int linkAt(double x,float y)const{
        for(int i=int(state.links.size())-1;i>=0;i--){
            auto &l=state.links[i];
            auto &a=state.pieces.at(l.a),&b=state.pieces.at(l.b);
            if(!nearby(a.x)&&!nearby(b.x))continue;
            float drop=sag(l,a,b),px=float(a.x-x),py=a.y-y;
            for(int j=1;j<=12;j++){
                float t=j/12.f;
                float nx=float(a.x-x+(b.x-a.x)*t),ny=a.y-y+(b.y-a.y)*t+4*drop*t*(1-t);
                float dx=nx-px,dy=ny-py;
                float u=std::clamp(-(px*dx+py*dy)/std::max(.0001f,dx*dx+dy*dy),0.f,1.f);
                if(std::hypot(px+u*dx,py+u*dy)<.17f)return i;
                px=nx;py=ny;
            }
        }
        return -1;
    }
    void erase(int id){
        if(hand.id==id)release();
        if(second.id==id)second={};
        if(follow==id)follow=0;
        auto &links=state.links;
        links.erase(std::remove_if(links.begin(),links.end(),[=](auto &l){return l.a==id||l.b==id;}),links.end());
        state.pieces.erase(id);
    }
    void grab(int id,double x,float y){
        release();
        if(id!=second.id&&state.pieces.count(id)&&!shapes[state.pieces.at(id).kind].fixed)hand={id,x,y};
    }
    void drag(double x,float y){if(hand.id){hand.x=x;hand.y=y;}}
    void release(){hand={};}
    void burst(double x,float y,int tint,int count){
        for(int i=0;i<count && sparks.size()<450;i++)
            sparks.push_back({x,y,(rand01()-.5f)*8,-rand01()*8,.25f+rand01()*.65f,tint});
    }
    void pulse(double x,float y,bool attract=false){
        for(auto &[id,p]:state.pieces)if(nearby(p.x)&&!shapes[p.kind].fixed){
            float dx=float(p.x-x),dy=p.y-y,r=std::hypot(dx,dy);
            if(r>12)continue;
            if(r<.01f){dx=0;dy=-1;r=1;}
            float force=(attract?-10.f:19.f)*(1-r/12)/r;
            p.vx+=dx*force;p.vy+=dy*force;
        }
        burst(x,y,attract?4:1,36);
    }
    // Each vault is a rotating field. Its centre pulls bodies in, then launches
    // them tangentially. Gravity and contact constraints remain active.
    float vortex=0;
    double vaultX=16;
    void vault(){
        if(!state.infinite)return;
        vaultX=32*std::floor(state.camera/32)+16;
        vortex=3;
        burst(vaultX,7.625f,4,35);
    }
    void step(){
        constexpr float dt=1.f/120;
        bool field=vortex>0;
        vortex=std::max(0.f,vortex-dt);
        remaining=std::max(0.f,remaining-dt);
        float g=state.gravity*(remaining>0?scale:1);
        frame.clear();
        double start=32*std::floor(state.camera/32)-80;
        if(state.infinite&&origin!=start){
            terrain[0]=origin=start;
            for(int i=0;i<=96;i++)terrain[i+1]=state.terrain.node(int64_t(start)+i*2);
        }
        activeLinks.clear();
        std::set<int> held;
        for(auto &l:state.links){
            bool a=nearby(state.pieces.at(l.a).x),b=nearby(state.pieces.at(l.b).x);
            if(!a&&!b)continue;
            activeLinks.push_back(l);
            // Freeze an off-screen endpoint instead of breaking a contraption in two.
            if(a!=b)held.insert(a?l.b:l.a);
        }
        for(auto &[id,p]:state.pieces){
            bool frozen=!nearby(p.x);
            if(frozen&&!held.count(id))continue;
            auto s=shapes[p.kind];
            if(p.gem.sides>=0)s.w=s.h=2*p.gem.radius;
            if(!s.fixed&&!frozen){
                auto &land=state.terrain;
                if(state.infinite&&land.depth&&land.floorAt(p.x)>land.surface()){
                    float radius=p.kind==Beam||(p.kind==Cube&&p.gem.sides<0)?
                        .5f*(s.w*std::abs(std::sin(p.angle))+s.h*std::abs(std::cos(p.angle))):s.w*.5f;
                    wpe::immerse(dt,g,float(land.flow),land.surface(),p.y,radius,p.gem.weight,
                                 p.vx,p.vy,p.spin);
                }
                if(p.kind==Wheel&&state.infinite&&state.drive)
                    p.spin+=std::clamp(state.drive*14.f-p.spin,-.65f,.65f);
                if(remaining>0)p.vx+=wind*dt/40;
                if(field){
                    float x=float(vaultX-p.x),y=7.625f-p.y,r=std::hypot(x,y);
                    if(r<13&&r>.0001f){
                        x/=r;y/=r;
                        if(vortex==0){p.vx-=12*x;p.vy-=12*y;}
                        else{
                            p.vx+=dt*((1-r/14)*(54*x-35*y)-1.25f*p.vx);
                            p.vy+=dt*((1-r/14)*(54*y+35*x)-1.25f*p.vy-g);
                        }
                    }
                }
                for(auto &h:{hand,second})if(h.id==id){
                    p.vx+=.35f*(float(h.x-p.x)*20-p.vx);
                    p.vy+=.35f*((h.y-p.y)*20-p.vy);
                }
                p.vx=std::clamp(p.vx,-40.f,40.f);p.vy=std::clamp(p.vy,-40.f,40.f);
            }
            frame.push_back({p.x,p.y,p.angle,p.vx,p.vy,p.spin,s.w,s.h,s.w*s.h*p.gem.weight,
                             id,int(p.kind),p.gem.sides,0,int(frozen)});
        }
        if(!solve||!solve(frame.data(),int(frame.size()),g,state.camera,state.infinite,revision,
                          activeLinks.data(),int(activeLinks.size()),terrain.data()))
            throw std::runtime_error("CPE step failed");
        for(auto &b:frame){
            auto &p=state.pieces.at(b.id);
            if(shapes[p.kind].fixed||b.held)continue;
            p.x=std::clamp(b.x,-1e12,1e12);p.y=std::clamp(float(b.y),0.f,ground);
            if(!state.infinite)p.x=std::clamp(p.x,0.,32.);
            p.angle=std::remainder(b.angle,2*pi);
            p.vx=std::clamp(float(b.vx),-40.f,40.f);p.vy=std::clamp(float(b.vy),-40.f,40.f);
            p.spin=std::clamp(float(b.spin)*.9987f,-80.f,80.f);
            // A fast throw or a switch from the flat arena can start below a ridge.
            if(state.infinite&&p.y>state.floorAt(p.x)){
                p.y=state.floorAt(p.x)-.25f;
                p.vy=std::min(0.f,p.vy);
            }
            if(b.launched){p.vy=-springSpeed;burst(p.x,p.y,1,20);hits++;}
        }
        for(auto &p:sparks){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=13*dt;p.life-=dt;}
        sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto &s){return s.life<=0;}),sparks.end());
        if(follow&&state.pieces.count(follow)&&state.infinite)pan(state.pieces.at(follow).x);
    }
    size_t active()const{
        return std::count_if(state.pieces.begin(),state.pieces.end(),[&](auto &p){return nearby(p.second.x);});
    }
};
}
