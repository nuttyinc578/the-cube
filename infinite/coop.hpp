#pragma once
#include "game.hpp"
namespace game {
// Only the host simulates the room. The guest sends bounded pointer edits,
// never key presses, filenames, account data or replacement world state.
inline void Game::connect(int side){
    release();solo=world.state;wasReady=ready;soloItem=item;soloEvent=event;role=side;waiting=false;
    peerHere=false;guestX=-1e14;pending=json::array();
    build=true;ready=true;paused=false;selection=0;jewel=false;
    world.mode(true);world.follow=0;world.second={};
    if(role==2){cpe::State empty;empty.infinite=true;world.reset(empty);}
    change(Play);
}
inline void Game::disconnect(){
    if(role==2){world.reset(std::move(solo));ready=wasReady;item=soloItem;event=soloEvent;shared={};}
    world.second={};peerHere=waiting=false;role=0;pending=json::array();
    selection=0;jewel=false;change(Home);message(L"Room closed");
}
inline void Game::sendEdit(int button){
    if(pending.size()>=32){
        if(button==4)pending.back()={4,0,0,0,0,0,false};
        return;
    }
    pending.push_back({button,mx,my,selection,color,rotation,jewel});
    if(button==0&&linking()&&anchor)pending.back().push_back(anchor);
}
inline std::string Game::transmit(){
    json data={{"pointer",{std::clamp(mx,0.f,1280.f),std::clamp(my,0.f,720.f),page==Play}}};
    if(role==1){
        data["world"]=world.state.dump(true);
        data["build"]=build;data["paused"]=paused||page!=Play;data["vortex"]=world.vortex;
        data["vault"]=world.vaultX;data["time"]=world.remaining;
        if(auto *p=current()){
            data["pack"]=p->manifest();data["item"]=item;data["event"]=event;
        }
    }else{
        data["edits"]=std::move(pending);pending=json::array();
    }
    return data.dump();
}
inline void Game::receive(const std::string &data){
    auto guard=[](int depth,json::parse_event_t,const json&){addons::require(depth<15);return true;};
    auto msg=json::parse(data,guard);
    auto &ptr=msg.at("pointer");peerX=ptr.at(0).get<float>();peerY=ptr.at(1).get<float>();
    addons::require(peerX>=0&&peerX<=1280&&peerY>=0&&peerY<=720);
    peerHere=ptr.at(2).get<bool>();
    if(role==2){
        auto state=cpe::State::parse(msg.at("world"));
        addons::require(state.infinite);
        build=msg.at("build").get<bool>();paused=msg.at("paused").get<bool>();
        world.state=std::move(state);
        if(!build||!world.state.pieces.count(anchor))anchor=0;
        if(!build&&selection>=cpe::Wheel)selection=0;
        world.vortex=addons::number(msg,"vortex",0,3,0);
        world.remaining=addons::number(msg,"time",0,30,0);
        world.vaultX=msg.at("vault").get<double>();addons::require(std::abs(world.vaultX)<1.01e12);
        if(msg.contains("pack")){
            shared=addons::Pack::parse(msg.at("pack"));
            item=addons::integer(msg,"item",0,15,0);event=addons::integer(msg,"event",0,15,0);
        }else shared={};
        if(!shape())jewel=false;
        return;
    }
    const auto &commands=msg.at("edits");
    addons::require(commands.is_array()&&commands.size()<=32);
    for(auto &cmd:commands){
        addons::require(cmd.is_array()&&(cmd.size()==7||cmd.size()==8));
        for(int n:{0,3,4,5})addons::require(cmd[n].is_number_integer()&&cmd[n]>=0&&cmd[n]<=15);
        int button=cmd[0],tool=cmd[3],tint=cmd[4],turn=cmd[5];
        float x=cmd[1],y=cmd[2];bool extra=cmd[6].get<bool>();
        addons::require(button<=4&&tool<=int(cpe::Buggy)&&tint<=5&&(!extra||tool==0));
        int endpoint=0;
        if(cmd.size()==8){
            addons::require(button==0&&(tool==cpe::StringTool||tool==cpe::AxleTool)&&
                            cmd[7].is_number_integer()&&cmd[7]>0&&cmd[7]<=100000000);
            endpoint=cmd[7].get<int>();
            auto it=world.state.pieces.find(endpoint);
            if(it==world.state.pieces.end()||std::abs(it->second.x-world.state.camera)>17)continue;
        }
        if(button==4){world.second={};guestX=-1e14;continue;}
        if(page!=Play||!(x>=0&&x<1280&&y>=74&&y<620)||(y<146&&(x<282||x>858)))continue;
        // Reuse the normal editor and its undo history, keeping each hand independent.
        std::swap(world.hand,world.second);
        std::swap(anchor,endpoint);
        std::swap(guestX,prevCellX);std::swap(guestY,prevCellY);
        std::swap(mx,x);std::swap(my,y);std::swap(selection,tool);
        std::swap(color,tint);std::swap(rotation,turn);std::swap(jewel,extra);
        int oldFocus=focus;
        if(button==3){
            if(build&&prevCellX!=-1e14)place(false,false);
            else if(!build)world.drag(wx(),wy());
        }else if(button==0||button==1){
            int id=world.at(wx(),wy());
            if(!build&&button==0&&id&&!paused&&selection!=cpe::Eraser)world.grab(id,wx(),wy());
            else place(button==1,true);
        }
        focus=oldFocus;
        std::swap(anchor,endpoint);
        std::swap(mx,x);std::swap(my,y);std::swap(selection,tool);
        std::swap(color,tint);std::swap(rotation,turn);std::swap(jewel,extra);
        std::swap(guestX,prevCellX);std::swap(guestY,prevCellY);
        std::swap(world.hand,world.second);
    }
}
}
