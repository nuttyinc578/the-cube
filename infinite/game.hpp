#pragma once
#include "art.hpp"
#include "account.hpp"
#include <deque>
#include <mmsystem.h>

namespace game {
using namespace art;
using cpe::Kind;
enum Page { Intro, Home, Play, Pause, Help, Account, Clear, Load, Custom };
enum Action { Skip=1, Start, Construct, Movie, Login, Info, Quit, Infinity, GoBack, Connect, Cancel,
              Remember, Open, SignOut, Switch, VerifyAgain, Continue, Menu, Restart, Save, Restore, Mute,
              Mode, Run, Undo, Redo, Center, Gravity, Confirm, EditConfig, Vault, Tool=100, ColorPick=200 };
struct Hit{
    Action action;
    float x,y,w,h;
    bool contains(float a,float b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}
};
struct Tone {
    std::vector<unsigned char> wav;
    bool muted=false,testing=false;
    void stop(){if(!testing)PlaySoundW(nullptr,nullptr,0);wav.clear();}
    ~Tone(){stop();}
    void play(float note,bool cinematic=false){
        if(muted||testing)return;
        stop();
        int n=cinematic?22050*11:3500;
        wav.resize(44+n*2);
        auto put=[&](int i,int v,int size){for(int j=0;j<size;j++)wav[i+j]=(v>>(8*j))&255;};
        memcpy(wav.data(),"RIFF....WAVEfmt ",16);put(4,n*2+36,4);put(16,16,4);put(20,1,2);
        put(22,1,2);put(24,22050,4);put(28,44100,4);put(32,2,2);put(34,16,2);
        memcpy(wav.data()+36,"data",4);put(40,n*2,4);
        for(int i=0;i<n;i++){
            double t=i/22050.,v=0;
            if(cinematic){
                auto pulse=[t](double start,double hz,double decay){
                    double d=t-start;
                    return d<0?0.:std::sin(6.2831853*hz*d)*std::min(1.,d*30)*std::exp(-d*decay);
                };
                v=.55*pulse(0,98,.56)+.35*pulse(.4,147,.65)+.35*pulse(1,293.66,1.4);
                for(int k=0;k<11;k++)v+=.3*pulse(2.35+k*.052,56+k*k*6,6.8);
                v+=.6*pulse(2.6,49,.7)+.32*pulse(4.4,220,.43)+.35*pulse(4.75,330,.5);
                const double chords[]={392,493.88,587.33,739.99,880,1174.66};
                for(int k=0;k<6;k++)v+=.21*pulse(5.2+k*.48,chords[k],.93);
            }else v=std::sin(2*pi*note*t)*std::exp(-33*t)*.46;
            put(44+i*2,int(std::clamp(v,-1.,1.)*8700*std::min(1.,(n-i)/1400.)),2);
        }
        PlaySoundW((LPCWSTR)wav.data(),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
    }
};
struct Game {
    cpe::World world;
    loader::Loader loader;
    fs::path dir;
    account::Session github;
    Tone sound;
    std::unique_ptr<Bitmap> scenery;
    int background=-1;
    Page page=Intro,back=Home;
    bool quit=false,build=false,paused=false,ready=false,paintDown=false,panDown=false;
    bool left=false,right=false,shift=false,savedIntro=false;
    double clock=0,start=0,accum=0,noticeEnd=0,prevCellX=-1e14;
    float mx=0,my=0,prevCellY=-1,prevPan=0;
    int selection=0,rotation=0,color=0,focus=0;
    std::wstring notice;
    std::deque<cpe::State> undo,redo;
    std::vector<Hit> targets;
    Game(fs::path install,fs::path folder,bool test=false):loader(install,folder),dir(folder){
        sound.testing=test;world.springSpeed=loader.cfg.spring;
        bool inf=loader.cfg.infinite;
        if(!test){
            try{
                auto prefs=loader::read(dir/"settings.json",4096);
                savedIntro=prefs.value("intro",false);
                sound.muted=prefs.value("muted",false);
                if(!loader.custom)inf=prefs.value("infinite",inf);
            }catch(...){}
            if(loader.intact)github.start(true);
        }
        world.starter(inf);
        if(savedIntro)page=Home;
        else sound.play(0,true);
    }
    void message(wstring s){notice=std::move(s);noticeEnd=clock+2.6;}
    void prefs(){
        if(sound.testing)return;
        try{loader::write(dir/"settings.json",{{"intro",savedIntro},{"muted",sound.muted},{"infinite",world.state.infinite}});}
        catch(...){message(L"Could not save preferences");}
    }
    void release(){world.release();paintDown=panDown=false;left=right=shift=false;prevCellX=-1e14;}
    void change(Page next){release();page=next;targets.clear();accum=0;}
    void finishIntro(){sound.stop();savedIntro=true;change(Home);prefs();}
    void snapshot(){
        if(undo.size()==32)undo.pop_front();
        undo.push_back(world.state);redo.clear();
    }
    void history(bool forward){
        auto &from=forward?redo:undo,&to=forward?undo:redo;
        if(from.empty()){message(forward?L"Nothing to redo":L"Nothing to undo");return;}
        release();to.push_back(world.state);world.reset(std::move(from.back()));from.pop_back();
        message(forward?L"Redone":L"Undone");
    }
    void save(){
        try{
            auto file=dir/"workshop.json";
            if(fs::exists(file)){
                auto previous=loader::read(file);
                cpe::State::parse(previous);
                loader::write(dir/"previous.json",previous);
            }
            loader::write(file,world.state.dump());message(L"Workshop saved on this PC");
        }catch(...){message(L"Save failed. Previous file preserved.");}
    }
    void load(){
        try{
            auto state=cpe::State::parse(loader::read(dir/"workshop.json"));
            snapshot();world.reset(std::move(state));paused=true;build=false;ready=true;
            change(Play);message(L"Workshop restored   /   Space to play");
        }catch(...){message(L"No readable workshop. Current world kept.");}
    }
    double wx()const{return world.state.camera+(mx-640)/40.;}
    float wy()const{return my/40;}
    void place(bool erase,bool first){
        if(my<74||my>=620||mx<0||mx>=1280)return;
        if(my<146&&(mx<282||mx>858))return;
        int id=world.at(wx(),wy());
        if(erase||selection==cpe::Eraser){
            if(id){if(first||prevCellX==-1e14)snapshot();prevCellX=wx();world.erase(id);world.burst(wx(),wy(),color,7);}
            return;
        }
        Kind kind=Kind(selection);
        auto s=cpe::shapes[kind];
        if(!build&&s.fixed){message(L"Press B to place fixed parts");return;}
        double x=build?std::round(wx()*2)/2:wx();
        float y=build?std::round(wy()*2)/2:wy();
        if(first)prevCellX=-1e14;
        if(!first&&std::abs(x-prevCellX)<s.w-.01&&std::abs(y-prevCellY)<s.h-.01)return;
        if(build&&world.at(x,y))return;
        if(first||prevCellX==-1e14)snapshot();
        prevCellX=x;prevCellY=y;
        float a=(kind==cpe::Ramp?-.392699f:0)+rotation*pi/8;
        int made=world.add({kind,x,y,a,0,0,0,color});
        if(!made){message(L"Workshop full. Erase some pieces.");return;}
        focus=made;world.burst(x,y,color,5);
        if(first)sound.play(510+color*39);
    }
    void click(float x,float y,int button){
        mx=x;my=y;
        if(button==0)for(auto h:targets)if(h.contains(x,y)){act(h.action);return;}
        if(page!=Play||my>=620||my<74)return;
        if(button==2){panDown=true;prevPan=mx;world.follow=0;return;}
        int id=world.at(wx(),wy());
        if(button==1){place(true,true);return;}
        if(!build&&id){
            focus=id;
            if(!paused)world.grab(id,wx(),wy());
            return;
        }
        paintDown=build;place(false,true);
    }
    void move(float x,float y){
        mx=x;my=y;
        if(page!=Play)return;
        if(panDown){world.pan(world.state.camera+(prevPan-mx)/40);prevPan=mx;}
        else if(paintDown)place(false,false);
        else if(world.heldId)world.drag(wx(),wy());
    }
    void up(){world.release();paintDown=panDown=false;prevCellX=-1e14;}
    void act(Action a){
        if(a>=ColorPick){color=int(a)-ColorPick;return;}
        if(a>=Tool){
            selection=int(a)-Tool;
            if(selection>=cpe::Deck&&!build){build=true;world.release();world.follow=0;}
            rotation=0;return;
        }
        if(a!=Movie&&a!=Skip&&a!=Mute)sound.play(630);
        switch(a){
        case Skip:finishIntro();break;
        case Start:case Construct:
            ready=true;build=a==Construct;paused=false;
            if(!build&&selection>=cpe::Deck)selection=0;
            change(Play);break;
        case Movie:change(Intro);start=clock;sound.play(0,true);break;
        case Quit:quit=true;break;
        case Info:back=page;change(Help);break;
        case Login:back=page;change(Account);break;
        case GoBack:if(page==Account&&github.task)github.cancel();change(back);break;
        case Connect:if(loader.intact&&!github.task&&!github.saved)github.start();break;
        case VerifyAgain:if(loader.intact&&!github.task)github.start(true);break;
        case Remember:if(!github.task)github.remember=!github.remember;break;
        case Open:if(!github.code.empty())ShellExecuteW(nullptr,L"open",L"https://github.com/login/device",nullptr,nullptr,SW_SHOWNORMAL);break;
        case Cancel:github.cancel();break;
        case SignOut:github.signout();break;
        case Switch:if(github.signout())github.start();break;
        case Continue:change(Play);break;
        case Menu:change(Home);break;
        case Restart:back=page;change(Clear);break;
        case Restore:back=page;change(Load);break;
        case EditConfig:back=page;change(Custom);break;
        case Confirm:
            if(page==Load)load();
            else if(page==Custom){
                try{loader.configure(!loader.custom);world.springSpeed=loader.cfg.spring;
                    world.mode(loader.cfg.infinite);change(back);message(loader.custom?L"Custom physics loaded":L"Bundled physics restored");}
                catch(...){message(L"Profile invalid or unavailable. Kept current settings.");}
            }else if(page==Clear){
                snapshot();cpe::State empty;empty.infinite=world.state.infinite;empty.camera=world.state.camera;
                world.reset(empty);change(Play);build=true;paused=false;ready=true;message(L"Empty workshop   /   Ctrl+Z to undo");
            }
            break;
        case Vault:
            if(build||paused)message(L"Press Space to start the simulation");
            else if(world.state.infinite){world.vault();sound.play(220);}
            else message(L"Enable Infinite physics to open the vault");
            break;
        case Save:save();break;
        case Mute:sound.stop();sound.muted=!sound.muted;prefs();break;
        case Infinity:
            release();world.mode(!world.state.infinite);prefs();
            message(world.state.infinite?L"CPE Infinite enabled   /   A and D to explore":L"Home arena   /   Distant parts kept");break;
        case Mode:build=!build;up();world.follow=0;
            if(!build){paused=false;if(selection>=cpe::Deck)selection=0;}
            break;
        case Run:up();if(build){build=false;paused=false;if(selection>=cpe::Deck)selection=0;}else paused=!paused;break;
        case Undo:history(false);break;
        case Redo:history(true);break;
        case Center:world.follow=0;world.pan(16);break;
        case Gravity:world.gravity(world.state.gravity>0?0:world.state.gravity==0?-13:20);break;
        default:break;
        }
    }
    void key(int k,bool ctrl=false){
        if(page==Intro){if(k==VK_ESCAPE||k==VK_RETURN||k==VK_SPACE)act(Skip);return;}
        if(k=='M'){act(Mute);return;}
        if(k==VK_ESCAPE){
            if(page==Play)change(Pause);
            else if(page==Pause)act(Continue);
            else if(page!=Home)act(GoBack);
            return;
        }
        if(page==Home){
            if(k==VK_RETURN)act(Start);
            if(k=='B')act(Construct);
            if(k=='I')act(Infinity);
            if(k=='G')act(Login);
            if(k=='H')act(Info);
            if(k=='L')act(Restore);
            return;
        }
        if(page!=Play)return;
        if(ctrl){if(k=='S')act(Save);if(k=='L')act(Restore);if(k=='Z')act(Undo);if(k=='Y')act(Redo);return;}
        if(k>='1'&&k<='7'){act(Action(Tool+k-'1'));return;}
        if(k=='B')act(Mode);
        if(k==VK_SPACE)act(Run);
        if(k=='I')act(Infinity);
        if(k=='V')act(Vault);
        if(k=='G')act(Gravity);
        if(k=='R')rotation=(rotation+1)%16;
        if(k=='C')color=(color+1)%6;
        if(k=='A'||k==VK_LEFT)left=true;
        if(k=='D'||k==VK_RIGHT)right=true;
        if(k==VK_SHIFT)shift=true;
        if(k==VK_HOME)act(Center);
        if(k=='H'||k==VK_F1)act(Info);
        if(k=='F'){
            if(!world.state.infinite)act(Infinity);
            int id=world.at(wx(),wy()); if(!id)id=focus;
            if(world.follow)world.follow=0;
            else if(world.state.pieces.count(id)&&!cpe::shapes[world.state.pieces.at(id).kind].fixed){
                world.follow=id;world.pan(world.state.pieces.at(id).x);
            }else message(L"Point at a moving part to follow it");
        }
        if(k=='E'||k=='Q'){
            if(build||paused){message(L"Press Space to start the simulation");return;}
            world.pulse(wx(),wy(),k=='Q');sound.play(k=='E'?273:180);
        }
    }
    void tick(double dt){
        clock+=dt;github.update();
        if(page==Intro&&clock-start>=11)finishIntro();
        if(page!=Play)return;
        if(right!=left){
            world.follow=0;
            if(world.state.infinite)world.pan(world.state.camera+(right?1:-1)*dt*(shift?46:13));
            else message(L"Press I to travel beyond the arena");
            if(world.heldId)world.drag(wx(),wy());
        }
        if(build||paused)return;
        accum+=std::min(dt,.08);
        auto before=world.hits;
        while(accum>=1./120){world.step();accum-=1./120;}
        if(before!=world.hits)sound.play(825);
    }
    void render(Draw &d);
    void cinematic(Draw &d,float t);
    void home(Draw &d,float t);
    void sandbox(Draw &d,float t);
    void panel(Draw &d);
    void button(Draw &d,Action a,float x,float y,float w,float h,const wstring &s,C c=deep,C fg=paper,float size=17);
    void artboard(Draw &d,int which);
};
}
