#pragma once
#include <box2d/box2d.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

namespace cpe {
using json = nlohmann::json;
constexpr float pi = 3.14159265f, ground = 15.5f;
constexpr int maxObjects = 12000;
enum Kind { Cube, Orb, Beam, Deck, Ramp, Spring, Eraser };
struct Shape { float w,h; bool fixed; };
constexpr Shape shapes[] = {{1,1,false},{1,1,false},{3,.5f,false},{3,.5f,true},{3,.5f,true},{2,.5f,true}};
struct Part {
    Kind kind = Cube;
    double x = 0;
    float y = 0, angle = 0, vx = 0, vy = 0, spin = 0;
    int tint = 0;
};
using Layout = std::map<int,Part>;
struct State {
    bool infinite = false;
    double camera = 16;
    float gravity = 20;
    Layout pieces;

    json dump() const {
        json list=json::array();
        for (auto &[id,p] : pieces)
            list.push_back({id,int(p.kind),p.x,p.y,p.angle,p.vx,p.vy,p.spin,p.tint});
        return {{"schema",1},{"infinite",infinite},{"camera",camera},{"gravity",gravity},{"pieces",list}};
    }
    static State parse(const json &v) {
        State s;
        if(v.at("schema")!=1 || !v.at("pieces").is_array() || v.at("pieces").size()>maxObjects)
            throw std::runtime_error("Unknown build");
        s.infinite=v.at("infinite").get<bool>();
        s.camera=v.at("camera").get<double>();
        s.gravity=v.at("gravity").get<float>();
        if(!std::isfinite(s.camera) || std::abs(s.camera)>1e12 || (!s.infinite && s.camera!=16) ||
            !(s.gravity>=-40 && s.gravity<=40)) throw std::runtime_error("Invalid view");
        for(auto &a:v.at("pieces")){
            if(!a.is_array() || a.size()!=9 || !a[0].is_number_integer() || !a[1].is_number_integer() ||
               !a[8].is_number_integer() || a[0]<1 || a[0]>100000000 || a[1]<0 || a[1]>=int(Eraser) ||
               a[8]<0 || a[8]>5) throw std::runtime_error("Invalid piece");
            int id=a[0].get<int>();
            Part p{Kind(a[1].get<int>()),a[2].get<double>(),a[3].get<float>(),a[4].get<float>(),
                   a[5].get<float>(),a[6].get<float>(),a[7].get<float>(),a[8].get<int>()};
            if(!(std::abs(p.x)<=1e12+100 && std::abs(p.y)<100 && std::abs(p.angle)<1e7 &&
                std::abs(p.vx)<500 && std::abs(p.vy)<500 && std::abs(p.spin)<500)
                || !s.pieces.emplace(id,p).second) throw std::runtime_error("Damaged build");
        }
        return s;
    }
};

struct Spark {double x; float y,vx,vy,life; int tint;};

// CPE 3.0 uses metres and a 120 Hz fixed tick. Infinite keeps absolute coordinates
// in doubles, shifting Box2D's float origin before simulating the next district.
class World : private b2ContactListener {
    b2World space{{0,20}};
    std::map<int,b2Body*> live;
    b2Body *frame=nullptr;
    b2MouseJoint *hand=nullptr;
    double origin=0;
    int next=1;
    std::vector<int> launches;
    uint32_t seed=71131;
    float rand01(){seed=1664525u*seed+1013904223u; return (seed>>8)/16777216.f;}
    void BeginContact(b2Contact *c) override {
        auto a=int(c->GetFixtureA()->GetBody()->GetUserData().pointer);
        auto b=int(c->GetFixtureB()->GetBody()->GetUserData().pointer);
        if(a && b){
            if(state.pieces.at(a).kind==Spring) launches.push_back(b);
            if(state.pieces.at(b).kind==Spring) launches.push_back(a);
        }
    }
    void border(){
        release();
        if(frame) space.DestroyBody(frame);
        b2BodyDef bd; frame=space.CreateBody(&bd);
        auto wall=[&](float x,float y,float w,float h){
            b2PolygonShape poly; poly.SetAsBox(w,h,{x,y},0);
            auto f=frame->CreateFixture(&poly,0); f->SetFriction(.62f); f->SetRestitution(.18f);
        };
        wall(0,ground+1,112,1);
        wall(0,-1,112,1);
        if(!state.infinite){wall(-1,8,1,10);wall(33,8,1,10);}
    }
    void wake(int id, const Part &p){
        const auto s=shapes[p.kind];
        b2BodyDef bd; bd.type=s.fixed?b2_staticBody:b2_dynamicBody;
        bd.position.Set(float(p.x-origin),p.y); bd.angle=p.angle;
        bd.linearVelocity.Set(p.vx,p.vy); bd.angularVelocity=p.spin;
        bd.userData.pointer=uintptr_t(id); bd.bullet=!s.fixed;
        bd.angularDamping=.16f;
        auto *b=live[id]=space.CreateBody(&bd);
        b2CircleShape ball; ball.m_radius=.5f;
        b2PolygonShape box; box.SetAsBox(s.w*.5f,s.h*.5f);
        b2FixtureDef f; f.shape=p.kind==Orb?static_cast<b2Shape*>(&ball):static_cast<b2Shape*>(&box);
        f.density=1; f.friction=.51f; f.restitution=p.kind==Orb?.74f:.2f;
        b->CreateFixture(&f);
    }
    bool nearby(double x)const{
        if(!state.infinite)return x>=0 && x<=32;
        return std::abs(x-state.camera)<48;
    }
    void stream(){
        double dest=state.infinite?std::floor(state.camera/32)*32:0;
        if(dest!=origin){
            // Recreate the static ground at the new origin. Reattach the mouse on the next move.
            int held=heldId;
            b2Vec2 target=hand?hand->GetTarget():b2Vec2(0,0);
            double tx=target.x+origin;
            release();
            if(std::abs(dest-origin)>160) {
                for(auto &[id,b]:live) space.DestroyBody(b);
                live.clear();
            }
            space.ShiftOrigin({float(dest-origin),0});
            origin=dest; border();
            if(held && live.count(held)) grab(held,tx,target.y);
        }
        for(auto i=live.begin();i!=live.end();){
            if(std::abs(state.pieces.at(i->first).x-state.camera)>55){
                if(heldId==i->first) release();
                space.DestroyBody(i->second); i=live.erase(i);
            } else ++i;
        }
        for(auto &[id,p]:state.pieces)
            if(nearby(p.x)&&!live.count(id)) wake(id,p);
    }
public:
    State state;
    std::vector<Spark> sparks;
    int heldId=0,follow=0;
    float springSpeed=17;
    unsigned hits=0;
    World(){space.SetContactListener(this);border();}
    ~World(){space.SetContactListener(nullptr);}
    void reset(State s){
        release();follow=0;vortex=0;launches.clear();sparks.clear();
        for(auto &[id,b]:live) space.DestroyBody(b);
        live.clear(); state=std::move(s);
        next=state.pieces.empty()?1:state.pieces.rbegin()->first+1;
        origin=state.infinite?std::floor(state.camera/32)*32:0;
        border(); space.SetGravity({0,state.gravity});stream();
    }
    void pan(double x){
        if(!state.infinite) return;
        state.camera=std::clamp(x,-1e12,1e12);stream();
    }
    void mode(bool inf){
        if(inf==state.infinite) return;
        auto s=state;s.infinite=inf;
        if(!inf) s.camera=16;
        reset(std::move(s));
    }
    void gravity(float g){
        state.gravity=g;space.SetGravity({0,g});
        for(auto &[id,b]:live) b->SetAwake(true);
    }
    int add(Part p){
        if(state.pieces.size()>=maxObjects || next>100000000) return 0;
        auto s=shapes[p.kind];
        float rx=.5f*(s.w*std::abs(std::cos(p.angle))+s.h*std::abs(std::sin(p.angle)));
        float ry=.5f*(s.w*std::abs(std::sin(p.angle))+s.h*std::abs(std::cos(p.angle)));
        p.y=std::clamp(p.y,ry,ground-ry);
        if(!state.infinite) p.x=std::clamp(p.x,double(rx),32.-rx);
        const int id=next++;state.pieces[id]=p;
        if(nearby(p.x))wake(id,p);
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
        for(auto it=live.rbegin();it!=live.rend();++it)
            if(it->second->GetFixtureList()->TestPoint({float(x-origin),y})) return it->first;
        return 0;
    }
    void erase(int id){
        if(!live.count(id))return;
        if(heldId==id)release();
        if(follow==id)follow=0;
        space.DestroyBody(live.at(id));live.erase(id);state.pieces.erase(id);
    }
    void grab(int id,double x,float y){
        release();
        if(!live.count(id)||live.at(id)->GetType()!=b2_dynamicBody)return;
        b2MouseJointDef d;d.bodyA=frame;d.bodyB=live.at(id);d.target={float(x-origin),y};
        d.maxForce=1100*d.bodyB->GetMass();b2LinearStiffness(d.stiffness,d.damping,6,.74f,frame,d.bodyB);
        hand=static_cast<b2MouseJoint*>(space.CreateJoint(&d));heldId=id;
        d.bodyB->SetAwake(true);
    }
    void drag(double x,float y){if(hand) hand->SetTarget({float(x-origin),y});}
    void release(){if(hand)space.DestroyJoint(hand);hand=nullptr;heldId=0;}
    void burst(double x,float y,int tint,int count){
        for(int i=0;i<count && sparks.size()<450;i++)
            sparks.push_back({x,y,(rand01()-.5f)*8,-rand01()*8,.25f+rand01()*.65f,tint});
    }
    void pulse(double x,float y,bool attract=false){
        for(auto &[id,b]:live) if(b->GetType()==b2_dynamicBody){
            b2Vec2 d=b->GetPosition()-b2Vec2(float(x-origin),y);
            float r=d.Normalize();if(r>12)continue;
            if(r<.01f)d.Set(0,-1);
            float force=(attract?-10.f:19.f)*(1-r/12);
            b->ApplyLinearImpulseToCenter((force*b->GetMass())*d,true);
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
        if(vortex>0){
            vortex=std::max(0.f,vortex-dt);
            for(auto &[id,b]:live)if(b->GetType()==b2_dynamicBody){
                b2Vec2 d=b2Vec2(float(vaultX-origin),7.625f)-b->GetPosition();
                float r=d.Normalize();
                if(r>13)continue;
                b2Vec2 spin(-d.y,d.x);
                b2Vec2 acc=(1-r/14)*(54.f*d+35.f*spin)-1.25f*b->GetLinearVelocity()-space.GetGravity();
                if(vortex==0) b->ApplyLinearImpulseToCenter((-12.f*b->GetMass())*d,true);
                else b->ApplyForceToCenter(b->GetMass()*acc,true);
            }
        }
        space.Step(dt,8,3);
        for(int id:launches) if(live.count(id)){
            auto *b=live.at(id);if(b->GetType()!=b2_dynamicBody)continue;
            auto v=b->GetLinearVelocity();b->SetLinearVelocity({v.x,-springSpeed});
            burst(origin+b->GetPosition().x,b->GetPosition().y,1,20);hits++;
        }
        launches.clear();
        for(auto &[id,b]:live){
            auto &p=state.pieces.at(id);
            auto pos=b->GetPosition(), v=b->GetLinearVelocity();
            p.x=origin+pos.x;p.y=pos.y;p.angle=std::remainder(b->GetAngle(),2*pi);
            p.vx=v.x;p.vy=v.y;p.spin=b->GetAngularVelocity();
        }
        for(auto &p:sparks){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=13*dt;p.life-=dt;}
        sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto &s){return s.life<=0;}),sparks.end());
        if(follow && live.count(follow) && state.infinite)pan(state.pieces.at(follow).x);
        else if(state.infinite){
            bool out=false;
            for(auto &[id,b]:live)if(std::abs(state.pieces.at(id).x-state.camera)>55){out=true;break;}
            if(out)stream();
        }
    }
    size_t active()const{return live.size();}
};
} // namespace cpe
