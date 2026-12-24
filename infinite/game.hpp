#pragma once
#include "art.hpp"
#include "account.hpp"
#include "addons.hpp"
#include "hardware.hpp"
#include "studios.hpp"
#include "script_editor.hpp"
#include <deque>
#include <functional>
#include <mmsystem.h>

namespace game {
using namespace art;
using cpe::Kind;
enum Page { Intro, Home, Play, Pause, Help, Account, Clear, Load, Custom, Settings, Packs, Lobby, Compatibility, Studio };
enum Action { Skip=1, Start, Construct, Movie, Login, Info, Quit, Infinity, GoBack, Connect, Cancel,
              Remember, Open, SignOut, Switch, VerifyAgain, Continue, Menu, Restart, Save, Restore, Mute,
              Mode, Run, Undo, Redo, Center, Gravity, Confirm, EditConfig, Vault, Options, Mods, Multi, Host, Join, Leave, NetHost, CopyInvite, FindRoom, Display, Calm, Limit,
              TogglePack, NextPack, NextItem, NextEvent, Reload, Folder, Jewel, Weather, Drive, Water,
              Create, ProjectName, PrevSlot, NextSlot, ReadProject, WriteProject, TryProject, ProjectFolder, West, East,
              ImportProject, NextType, BrowseProject, ApplyFile,
              TabSelect=70, Adjust=80, EditScript=90, RunScript, Tool=100, ColorPick=200 };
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
    std::unique_ptr<Bitmap> scenery,previous;
    double changedAt=0;
    int background=-1;
    bool calm=true,full=false,slow=false,enabled=true,jewel=false;
    fs::path root;
    addons::Library library;
    addons::Pack shared;
    size_t pack=0,item=0,event=0;
    int role=0,request=0;
    bool waiting=false,peerHere=false,online=false;
    float peerX=0,peerY=0;
    std::string code,status,output;
    json pending=json::array();
    cpe::State solo;
    bool wasReady=false;
    size_t soloItem=0,soloEvent=0;
    double guestX=-1e14;
    float guestY=-1;
    addons::Pack* current(){
        if(role==2)return shared.name.empty()?nullptr:&shared;
        return !enabled||pack>=library.packs.size()?nullptr:&library.packs[pack];
    }
    const cpe::Gem* shape(){
        auto p=current();
        return p&&item<p->items.size()?&p->items[item].gem:nullptr;
    }
    void reload(){
        library.reload(root,dir);
        item=event=pack=0;jewel=temporaryPack=false;
    }
    Page page=Intro,back=Home;
    Page beforeWarning=Home;
    Action requested=Infinity;
    Hardware hardware;
    studios::Draft draft;
    std::unique_ptr<studios::Project> incoming;
    std::function<fs::path()> projectPicker;
    bool temporaryPack=false;
    const bool editor;
    fs::path settingsFile()const{return dir/(editor?"studios-settings.json":"settings.json");}
    bool linkedAccount()const{return loader.intact&&!github.user.empty();}
    void studioAction(Action a);
    void studioScreen(Draw &d);
    bool reviewed=false,askOnStart=false;
    int anchor=0;
    bool linking()const{return selection==cpe::StringTool||selection==cpe::AxleTool;}
    bool quit=false,build=false,paused=false,ready=false,paintDown=false,panDown=false;
    bool left=false,right=false,shift=false,savedIntro=false;
    double clock=0,start=0,accum=0,noticeEnd=0,prevCellX=-1e14;
    float mx=0,my=0,prevCellY=-1,prevPan=0;
    int selection=0,rotation=0,color=0,focus=0;
    std::wstring notice;
    std::deque<cpe::State> undo,redo;
    std::vector<Hit> targets;
    Game(fs::path install,fs::path folder,bool test=false,bool studiosApp=false):
        loader(install,folder),dir(folder),root(install),editor(studiosApp){
        reload();
        sound.testing=test;world.springSpeed=loader.cfg.spring;
        bool inf=loader.cfg.infinite;
        if(!test){
            try{
                auto prefs=loader::read(settingsFile(),4096);
                savedIntro=prefs.value("intro",false);
                sound.muted=prefs.value("muted",false);
                calm=prefs.value("calm",true);full=prefs.value("full",false);slow=prefs.value("slow",false);
                enabled=prefs.value("enabled",true);
                reviewed=prefs.value("infiniteReviewed",false);
                for(size_t i=0;i<library.packs.size();i++)if(library.packs[i].name==prefs.value("pack",""))pack=i;
                if(!library.packs.empty()){
                    auto &p=library.packs[pack];
                    item=prefs.value("item",0u)%std::max(size_t(1),p.items.size());
                    event=prefs.value("event",0u)%std::max(size_t(1),p.events.size());
                }
                if(!loader.custom)inf=prefs.value("infinite",inf);
            }catch(...){}
            if(loader.intact)github.start(true);
        }
        if(editor){
            page=back=Account;
            return;
        }
        if(!test)projectPicker=studios::chooseProject;
        askOnStart=inf&&!reviewed;
        world.starter(inf&&reviewed);
        if(savedIntro){page=Home;if(askOnStart)warning(Infinity);}
        else sound.play(0,true);
    }
    void message(wstring s){notice=std::move(s);noticeEnd=clock+2.6;}
    void prefs(){
        if(sound.testing)return;
        try{loader::write(settingsFile(),{{"intro",savedIntro},{"muted",sound.muted},{"infinite",role?solo.infinite:world.state.infinite},
            {"infiniteReviewed",reviewed},{"calm",calm},{"full",full},{"slow",slow},{"enabled",enabled},{"item",role==2?soloItem:item},{"event",role==2?soloEvent:event},
            {"pack",pack<library.packs.size()?library.packs[pack].name:""}});}
        catch(...){message(L"Could not save preferences");}
    }
    void release(){up();paintDown=panDown=false;left=right=shift=false;prevCellX=-1e14;}
    void change(Page next){release();anchor=0;world.second={};page=next;targets.clear();accum=0;}
    void warning(Action intent){
        hardware=inspectHardware(root);
        requested=intent;beforeWarning=page;askOnStart=false;noticeEnd=0;
        change(Compatibility);
    }
    void finishIntro(){sound.stop();savedIntro=true;change(Home);prefs();if(askOnStart)warning(Infinity);}
    void snapshot(){
        if(undo.size()==32)undo.pop_front();
        undo.push_back(world.state);redo.clear();
    }
    void history(bool forward){
        auto &from=forward?redo:undo,&to=forward?undo:redo;
        if(from.empty()){message(forward?L"Nothing to redo":L"Nothing to undo");return;}
        release();anchor=0;to.push_back(world.state);world.reset(std::move(from.back()));from.pop_back();
        if(role==1||editor)world.mode(true);
        if(!world.state.infinite&&selection>=cpe::Wheel)selection=0;
        message(forward?L"Redone":L"Undone");
    }
    void save(){
        if(editor){draft.tab=studios::Maps;act(Create);return;}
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
            if(editor)state.infinite=true;
            if(state.infinite&&!reviewed){warning(Confirm);return;}
            snapshot();world.reset(std::move(state));paused=true;build=false;ready=true;
            selection=0;jewel=false;
            change(Play);message(editor?L"Workshop copied   /   Save as a map to keep your edits":L"Workshop restored   /   Space to play");
        }catch(...){message(L"No readable workshop. Current world kept.");}
    }
    bool acceptsProject()const{
        return !editor&&!role&&(page==Home||page==Play||page==Load||page==Pause);
    }
    void applyFile(){
        if(!incoming||!acceptsProject())return;
        auto p=std::move(incoming);
        bool addon=p->tab==studios::Addons;
        if(addon){
            auto imported=p->part.pack(p->name);
            if(temporaryPack)library.packs.back()=std::move(imported);
            else library.packs.push_back(std::move(imported));
            temporaryPack=enabled=true;pack=library.packs.size()-1;item=event=0;
        }else{
            snapshot();
            if(p->tab==studios::Maps)world.reset(std::move(p->map));
            else{
                world.mode(true);
                if(p->tab==studios::Themes)world.state.theme=p->theme;
                if(p->tab==studios::Terrain){world.reshape(p->land);world.pan(double(p->center));}
            }
        }
        build=ready=true;paused=false;jewel=addon;selection=rotation=0;
        change(Play);
        message(account::wide(p->name)+(addon?L"   /   Session add-on   /   Click to place":L"   /   Ctrl+Z to undo"));
    }
    void openProject(const fs::path &path,bool localSlot=false){
        if(!acceptsProject()){
            message(editor?L"Choose Import project in The Cube Infinite.":L"Import from the main menu or a solo workshop.");
            return;
        }
        if(path.empty())return;
        try{
            auto p=std::make_unique<studios::Project>(studios::Project::read(path));
            if(localSlot)addons::require(p->tab==draft.tab);
            incoming=std::move(p);
            if(!world.state.infinite&&incoming->tab!=studios::Addons){warning(ApplyFile);return;}
            applyFile();
        }catch(...){incoming.reset();message(L"Invalid Studio project. Choose a project JSON up to 4 MB.");}
    }
    double wx()const{return world.state.camera+(mx-640)/40.;}
    float wy()const{return my/40;}
    void linkPart(int id){
        auto &s=world.state;
        if(!id){message(L"Click a part to connect it");return;}
        if(!anchor||!s.pieces.count(anchor)){anchor=id;return;}
        int first=anchor;
        anchor=0;
        if(first==id)return;
        if(!s.canJoin(first,id)){message(L"Pick two unconnected parts, at least one movable");return;}
        bool axle=selection==cpe::AxleTool;
        auto l=s.joint(first,id,axle);
        float gap=std::hypot(l.u,l.v);
        if(gap<.05f||gap>(axle?3.f:12.f)){
            message(axle?L"Move the parts within 3 m":L"Strings reach up to 12 m");return;
        }
        snapshot();s.links.push_back(l);
    }
    void buggy(double x,float y){
        auto &s=world.state;
        if(!world.roomFor(3)||s.links.size()+2>cpe::maxObjects){
            message(L"Not enough room for a buggy");return;
        }
        y=std::min(y,std::min(s.floorAt(x-1),s.floorAt(x+1))-1.5f);
        if(world.at(x,y)||world.at(x-1,y+.75f)||world.at(x+1,y+.75f)){
            message(L"Choose an open spot for the buggy");return;
        }
        snapshot();
        focus=world.add({cpe::Beam,x,y,0,0,0,0,color});
        for(int side:{-1,1}){
            int wheel=world.add({cpe::Wheel,x+side,y+.75f,0,0,0,0,color});
            s.links.push_back(s.joint(focus,wheel,true));
        }
        message(L"Space to run    /    W to drive    /    F to follow");
    }
    void place(bool erase,bool first){
        if(my<74||my>=620||mx<0||mx>=1280)return;
        if(world.state.infinite&&build&&my<146)return;
        if(my<146&&(mx<282||mx>858))return;
        int id=world.at(wx(),wy());
        if(erase||selection==cpe::Eraser){
            anchor=0;
            if(id){if(first||prevCellX==-1e14)snapshot();prevCellX=wx();world.erase(id);world.burst(wx(),wy(),color,7);}
            else if(int i=world.linkAt(wx(),wy());i>=0){
                if(first||prevCellX==-1e14)snapshot();
                prevCellX=wx();world.state.links.erase(world.state.links.begin()+i);
            }
            return;
        }
        if(selection>=cpe::Wheel&&(!world.state.infinite||!build))return;
        if(linking()){if(first)linkPart(id);return;}
        if(selection==cpe::Buggy){if(first)buggy(std::round(wx()*2)/2,std::round(wy()*2)/2);return;}
        Kind kind=Kind(selection);
        auto s=cpe::shapes[kind];
        if(jewel&&shape())s.w=s.h=shape()->radius*2;
        if(!build&&s.fixed){message(L"Press B to place fixed parts");return;}
        double x=build?std::round(wx()*2)/2:wx();
        float y=build?std::round(wy()*2)/2:wy();
        if(first)prevCellX=-1e14;
        if(!first&&std::abs(x-prevCellX)<s.w-.01&&std::abs(y-prevCellY)<s.h-.01)return;
        if(build&&world.at(x,y))return;
        if(first||prevCellX==-1e14)snapshot();
        prevCellX=x;prevCellY=y;
        float a=(kind==cpe::Ramp?-.392699f:0)+rotation*pi/8;
        int made=world.add({kind,x,y,a,0,0,0,color,jewel&&shape()?*shape():cpe::Gem{}});
        if(!made){message(L"Workshop full. Erase some pieces.");return;}
        focus=made;world.burst(x,y,color,5);
        if(first)sound.play(510+color*39);
    }
    void click(float x,float y,int button){
        mx=x;my=y;
        if(button==0)for(auto h:targets)if(h.contains(x,y)){act(h.action);return;}
        if(page==Studio&&linkedAccount()&&draft.canvas(x,y)&&button!=2){
            draft.typing=draft.overwrite=false;draft.sculpting=true;draft.erase=button==1;
            if(!draft.sculpt(x,y))message(L"512 terrain points in use. Right-click to reset points.");
            return;
        }
        if(page!=Play||my>=620||my<74)return;
        if(world.state.infinite&&build&&my<146)return;
        if(role==2){
            if(button==2)return;
            if(linking()&&button==0){
                int id=world.at(wx(),wy());
                if(!id||!anchor||anchor==id){anchor=anchor==id?0:id;return;}
                sendEdit(0);anchor=0;return;
            }
            anchor=0;
            paintDown=true;sendEdit(button);return;
        }
        if(button==2){panDown=true;prevPan=mx;world.follow=0;return;}
        int id=world.at(wx(),wy());
        if(button==1){place(true,true);return;}
        if(!build&&id&&selection!=cpe::Eraser){
            focus=id;
            if(!paused)world.grab(id,wx(),wy());
            return;
        }
        paintDown=build&&!linking()&&selection!=cpe::Buggy;place(false,true);
    }
    void move(float x,float y){
        mx=x;my=y;
        if(page==Studio&&draft.sculpting&&linkedAccount())draft.sculpt(x,y);
        if(page!=Play)return;
        if(role==2){if(paintDown)sendEdit(3);return;}
        if(panDown){world.pan(world.state.camera+(prevPan-mx)/40);prevPan=mx;}
        else if(paintDown)place(false,false);
        else if(world.hand.id)world.drag(wx(),wy());
    }
    void up(){
        draft.sculpting=false;
        if(role==2&&paintDown)sendEdit(4);
        world.release();paintDown=panDown=false;prevCellX=-1e14;}
    addons::Playback playback;
    void weather(){
        auto p=current();
        if(!p||event>=p->events.size())return;
        if(build||paused){message(L"Press Space to run first");return;}
        auto &v=p->events[event];
        if(world.remaining>0){message(L"An event is already running");return;}
        snapshot();playback.start(world,v.stages,shape()?*shape():cpe::Gem{});
        message(account::wide(v.name));
    }
    void sendEdit(int button);
    void connect(int side);
    void disconnect();
    std::string transmit();
    void receive(const std::string &data);
    void act(Action a,bool confirmed=false){
        if(page==Compatibility){
            if(a==GoBack){incoming.reset();change(beforeWarning);return;}
            if(a!=Confirm)return;
            reviewed=true;change(beforeWarning);prefs();act(requested,true);return;
        }
        if(a==ApplyFile&&confirmed){applyFile();return;}
        if(a==BrowseProject){
            if(!acceptsProject()||!projectPicker)return;
            release();
            try{openProject(projectPicker());}
            catch(...){message(L"File picker unavailable. Drop a project here instead.");}
            return;
        }
        if(editor){
            if(page==Account&&a==GoBack){github.cancel();quit=true;return;}
            if(page!=Account&&!linkedAccount()){change(Account);return;}
            if(a==Infinity||a==Multi||a==Movie||a==EditConfig)return;
            if(a==Menu)a=Create;
        }
        if(page==Studio){studioAction(a);return;}
        if(a==Create){
            if(!editor||!linkedAccount()||role)return;
            if(!reviewed&&!confirmed){warning(Create);return;}
            world.mode(true);draft.start(world.state);draft.inspect(dir);
            change(Studio);return;
        }
        if(page==Load&&!editor&&!role){
            if(a==NextType){
                draft.tab=draft.tab==studios::Maps?studios::Themes:
                          draft.tab==studios::Themes?studios::Terrain:studios::Maps;
                draft.inspect(dir);return;
            }
            if(a==PrevSlot||a==NextSlot){draft.shiftSlot(dir,a==NextSlot);return;}
            if(a==ImportProject){openProject(draft.path(dir),true);return;}
        }
        if(role&&a==Menu){request=3;return;}
        if(role&&(a==Infinity||a==Restore||a==Restart||a==Mods||a==Options||a==EditConfig)){
            message(L"Leave multiplayer to change the workshop setup");return;
        }
        if(role==2&&(a==Mode||a==Run||a==Gravity||a==Undo||a==Redo||a==Center||a==Vault||a==Save||a==Weather||a==Drive||a==Water)){
            message(L"The host controls the simulation and saves");return;
        }
        if((a==Infinity&&!world.state.infinite&&!confirmed)||
           (!reviewed&&(a==Host||a==Join||a==NetHost))){
            warning(a);return;
        }
        if(a==Jewel){
            anchor=0;
            if(shape()){selection=0;jewel=true;rotation=0;}
            return;
        }
        if(a>=ColorPick){color=int(a)-ColorPick;return;}
        if(a>=Tool){
            if(int(a)-Tool>=cpe::Wheel&&(!world.state.infinite||(role==2&&!build))){
                message(role==2?L"Ask the host to enter Build mode":L"Enable Infinite Mode in Settings first");return;
            }
            anchor=0;jewel=false;selection=int(a)-Tool;
            if(role!=2&&selection>=cpe::Deck&&!build){build=true;world.release();world.follow=0;}
            rotation=0;return;
        }
        if(a!=Movie&&a!=Skip&&a!=Mute)sound.play(630);
        switch(a){
        case Multi:back=page;code.clear();status.clear();change(Lobby);break;
        case Host:case Join:if(!waiting)request=a==Host?1:2;break;
        case NetHost:if(!waiting)request=4;break;
        case CopyInvite:if(waiting&&!code.empty())request=5;break;
        case FindRoom:if(!waiting)request=6;break;
        case Leave:request=3;break;
        case Options:back=page;change(Settings);break;
        case Mods:back=page;change(Packs);break;
        case Display:full=!full;prefs();break;
        case Calm:calm=!calm;prefs();break;
        case Limit:slow=!slow;prefs();break;
        case TogglePack:enabled=!enabled;jewel=false;prefs();break;
        case NextPack:
            if(!library.packs.empty())pack=(pack+1)%library.packs.size();
            item=event=0;jewel=false;enabled=true;prefs();break;
        case NextItem:
            if(auto p=current();p&&!p->items.empty())item=(item+1)%p->items.size();
            prefs();break;
        case NextEvent:
            if(auto p=current();p&&!p->events.empty())event=(event+1)%p->events.size();
            prefs();break;
        case Reload:reload();prefs();message(L"Add-ons refreshed");break;
        case Folder:
            try{
                auto path=dir/"addons";fs::create_directories(path);
                if(!sound.testing&&!loader::linked(path))ShellExecuteW(nullptr,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
            }catch(...){message(L"Could not open the add-ons folder");}
            break;
        case Weather:weather();break;
        case Skip:finishIntro();break;
        case Start:case Construct:
            ready=true;build=a==Construct;paused=false;
            if(!build&&selection>=cpe::Deck)selection=0;
            change(Play);break;
        case Movie:change(Intro);start=clock;sound.play(0,true);break;
        case Quit:quit=true;break;
        case Info:back=page;change(Help);break;
        case Login:back=page;change(Account);break;
        case GoBack:if(page==Lobby&&waiting){request=3;break;}if(page==Account&&github.task)github.cancel();change(back);break;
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
        case Restore:
            if(!editor){draft.tab=studios::Maps;draft.inspect(dir);}
            back=page;change(Load);break;
        case EditConfig:back=page;change(Custom);break;
        case Confirm:
            if(page==Load)load();
            else if(page==Custom){
                try{
                    if(!loader.custom&&!reviewed){
                        auto file=dir/"physics.json";
                        if(!fs::exists(file)||loader::parse(loader::read(file,4096)).infinite){warning(Confirm);return;}
                    }
                    loader.configure(!loader.custom);world.springSpeed=loader.cfg.spring;
                    selection=0;anchor=0;
                    world.mode(loader.cfg.infinite);change(back);message(loader.custom?L"Custom physics loaded":L"Bundled physics restored");}
                catch(...){message(L"Profile invalid or unavailable. Kept current settings.");}
            }else if(page==Clear){
                snapshot();cpe::State empty;empty.infinite=world.state.infinite;empty.camera=world.state.camera;
                empty.theme=world.state.theme;empty.terrain=world.state.terrain;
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
            release();anchor=0;if(selection>=cpe::Wheel)selection=0;
            world.mode(!world.state.infinite);prefs();
            message(world.state.infinite?L"Infinite Mode on    /    B to build    /    A and D to explore":L"Home arena   /   Distant parts kept");break;
        case Drive:
            if(world.state.infinite)world.state.drive=world.state.drive==0?1:world.state.drive==1?-1:0;
            break;
        case Water:
            if(world.state.infinite){
                snapshot();
                auto &depth=world.state.terrain.depth;
                depth=depth>=8?0:(depth/2+1)*2;
            }else message(L"Enable Infinite Mode for water physics");
            break;
        case Mode:anchor=0;world.second={};build=!build;up();world.follow=0;
            if(!build){paused=false;if(selection>=cpe::Deck)selection=0;}
            break;
        case Run:anchor=0;world.second={};up();if(build){build=false;paused=false;if(selection>=cpe::Deck)selection=0;}else paused=!paused;break;
        case Undo:history(false);break;
        case Redo:history(true);break;
        case Center:world.follow=0;world.pan(16);break;
        case Gravity:world.gravity(world.state.gravity>0?0:world.state.gravity==0?-13:20);break;
        default:break;
        }
    }
    void key(int k,bool ctrl=false){
        if(ctrl&&k=='O'){act(BrowseProject);return;}
        if(page==Studio){
            if(draft.typing){
                if(k==VK_ESCAPE||k==VK_RETURN)draft.typing=false;
                if(k==VK_BACK){
                    auto &name=draft.names[draft.tab];
                    if(draft.replace)name.clear();
                    else if(!name.empty())name.pop_back();
                    draft.replace=false;
                }
            }else if(k==VK_ESCAPE)act(GoBack);
            else if(ctrl&&k=='S')act(WriteProject);
            return;
        }
        if(page==Compatibility){
            if(k==VK_ESCAPE)act(GoBack);
            if(k==VK_RETURN)act(Confirm);
            return;
        }
        if(page==Intro){if(k==VK_ESCAPE||k==VK_RETURN||k==VK_SPACE)act(Skip);return;}
        if(editor&&page==Account&&linkedAccount()&&k==VK_RETURN){act(Create);return;}
        if(k==VK_F11){act(Display);return;}
        if(page==Lobby&&ctrl&&k=='C'){act(CopyInvite);return;}
        if(page==Lobby&&k==VK_RETURN){act(Join);return;}
        if(k=='M'){act(Mute);return;}
        if(k==VK_ESCAPE){
            if(page==Play&&anchor){anchor=0;return;}
            if(page==Play&&editor){act(Create);return;}
            if(page==Play)change(Pause);
            else if(page==Pause)act(Continue);
            else if(page!=Home)act(GoBack);
            return;
        }
        if(page==Home){
            if(k==VK_RETURN)act(Start);
            if(k=='B')act(Construct);
            if(k=='P')act(Multi);
            if(k=='S')act(Options);
            if(k=='A')act(Mods);
            if(k=='I')act(Infinity);
            if(k=='G')act(Login);
            if(k=='H')act(Info);
            if(k=='L')act(Restore);
            return;
        }
        if(page!=Play)return;
        if(ctrl){if(k=='S')act(Save);if(k=='L')act(Restore);if(k=='Z')act(Undo);if(k=='Y')act(Redo);return;}
        if(k>='1'&&k<='7'){act(Action(Tool+k-'1'));return;}
        if(k=='8')act(Jewel);
        if(k=='9')act(Action(Tool+int(cpe::Wheel)));
        if(k=='J')act(Action(Tool+int(cpe::StringTool)));
        if(k=='K')act(Action(Tool+int(cpe::AxleTool)));
        if(k=='L')act(Action(Tool+int(cpe::Buggy)));
        if(k=='W')act(Drive);
        if(k=='U')act(Water);
        if(k=='T')act(Weather);
        if(k=='B')act(Mode);
        if(k==VK_SPACE)act(Run);
        if(k=='I')act(Infinity);
        if(k=='V')act(Vault);
        if(k=='G')act(Gravity);
        if(k=='R')rotation=(rotation+1)%16;
        if(k=='C')color=(color+1)%6;
        if(role==2){if(k=='H'||k==VK_F1)act(Info);return;}
        if(k=='A'||k==VK_LEFT)left=true;
        if(k=='D'||k==VK_RIGHT)right=true;
        if(k==VK_SHIFT)shift=true;
        if(k==VK_HOME)act(Center);
        if(k=='H'||k==VK_F1)act(Info);
        if(k=='F'){
            if(!world.state.infinite){act(Infinity);return;}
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
        if(editor&&page!=Account&&!linkedAccount())change(Account);
        if(page==Studio&&draft.preview){
            draft.elapsed+=std::min(dt,.08);
            while(draft.elapsed>=1./120){
                draft.playback.step(*draft.preview);draft.elapsed-=1./120;
                if(draft.preview->remaining<=0){draft.preview.reset();break;}
            }
        }
        if(page==Intro&&clock-start>=11)finishIntro();
        if(page!=Play)return;
        if(role==2)return;
        if(right!=left){
            world.follow=0;
            if(world.state.infinite)world.pan(world.state.camera+(right?1:-1)*dt*(shift?46:13));
            else message(L"Press I to travel beyond the arena");
            if(world.hand.id)world.drag(wx(),wy());
        }
        if(build||paused)return;
        accum+=std::min(dt,.08);
        auto before=world.hits;
        while(accum>=1./120){playback.step(world);accum-=1./120;}
        if(before!=world.hits)sound.play(825);
    }
    void render(Draw &d);
    void cinematic(Draw &d,float t);
    void home(Draw &d,float t);
    void sandbox(Draw &d,float t);
    void panel(Draw &d);
    void button(Draw &d,Action a,float x,float y,float w,float h,const wstring &s,C c=deep,C fg=paper,float size=17);
    void artboard(Draw &d,int which,cpe::Theme theme={});
};

inline void Game::studioAction(Action a){
    using namespace studios;
    if(!editor||!linkedAccount()||role){change(Account);return;}
    if(a==GoBack){quit=true;return;}
    if(a==Login){change(Account);return;}
    auto &s=draft;
    bool stop=s.preview&&a==RunScript;
    s.preview.reset();
    if(stop)return;
    if(s.tab==Addons&&(a==EditScript||a==RunScript)){
        if(a==EditScript){
            if(sound.testing)return;
            auto result=DialogBoxParamW(module(),MAKEINTRESOURCEW(201),GetActiveWindow(),scriptDialog,LPARAM(&s.part.script));
            if(result==-1)message(L"Could not open the script editor");
            if(result!=IDOK)return;
        }
        auto eventPack=s.part.pack("Preview");
        s.preview=std::make_unique<cpe::World>();
        s.preview->state.infinite=true;s.preview->state.camera=52;
        s.preview->state.terrain=s.land;s.preview->state.theme=s.theme;
        s.elapsed=0;
        s.playback.start(*s.preview,eventPack.events.front().stages,s.part.gem());
        return;
    }
    if(a!=WriteProject)s.overwrite=false;
    s.typing=a==ProjectName;
    if(s.typing){s.replace=true;return;}
    if(a>=TabSelect&&a<TabSelect+4){
        s.tab=Tab(a-TabSelect);s.inspect(dir);return;
    }
    if(a>=Adjust&&a<Adjust+10){s.adjust((a-Adjust)/2,(a-Adjust)%2?1:-1);return;}
    if(a==PrevSlot||a==NextSlot){
        s.shiftSlot(dir,a==NextSlot);return;
    }
    if(a==West||a==East){
        s.center=std::clamp<int64_t>(s.center+(a==West?-16:16),-1000000000000LL,1000000000000LL);
        return;
    }
    auto path=s.path(dir);
    try{
        if(a==ProjectFolder){
            auto folder=path.parent_path();
            fs::create_directories(folder);
            addons::require(!loader::linked(folder));
            if(!sound.testing)ShellExecuteW(nullptr,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
            return;
        }
        if(a==ReadProject){
            if(!fs::exists(path)){message(L"Empty slot. Save a project here first.");return;}
            auto f=s.file(dir);
            auto &data=f.at("content");
            if(s.tab==Themes)s.theme=cpe::Theme::parse(data);
            if(s.tab==Terrain){
                auto land=cpe::Terrain::parse(data);
                auto center=data.value("center",int64_t(52));
                addons::require(center>=-1000000000000LL&&center<=1000000000000LL&&center%2==0);
                s.land=std::move(land);s.center=center;
            }
            if(s.tab==Addons)s.part=Shape::parse(data);
            if(s.tab==Maps){
                auto next=cpe::State::parse(data);addons::require(next.infinite);
                snapshot();world.reset(std::move(next));
            }
            s.names[s.tab]=addons::title(f);
            if(s.tab!=Maps){message(L"Project loaded into preview");return;}
        }else if(a==WriteProject){
            auto &name=s.names[s.tab];
            while(!name.empty()&&name.back()==' ')name.pop_back();
            if(name.empty()){message(L"Give your project a name");return;}
            std::string previous;
            if(fs::exists(path)){
                previous=addons::title(s.file(dir));
                if(!s.overwrite||previous!=s.saved){
                    s.saved=previous;s.overwrite=true;return;
                }
            }
            s.overwrite=false;
            if(s.tab==Addons){
                for(auto &p:library.packs)if(name==p.name&&name!=previous){
                    message(L"An add-on already uses that name");return;
                }
            }
            auto f=s.project(world.state);
            if(f.dump().size()>4194304){message(L"This map exceeds the 4 MB project limit");return;}
            loader::write(path,f);
            s.saved=name;
            if(s.tab==Addons){
                reload();
                while(pack<library.packs.size()&&library.packs[pack].name!=name)pack++;
                if(pack==library.packs.size()){
                    pack=0;message(L"Saved. Check the add-ons folder and pack limit.");return;
                }
                enabled=true;prefs();
            }
        }else if(a!=TryProject||s.tab==Addons)return;
        if(s.tab==Themes){snapshot();world.state.theme=s.theme;}
        if(s.tab==Terrain){snapshot();world.reshape(s.land);world.pan(double(s.center));}
        ready=build=true;paused=false;selection=0;rotation=0;
        jewel=s.tab==Addons;
        change(Play);
        message(s.tab==Maps&&a==ReadProject?L"Map opened   /   Ctrl+Z to undo":
                jewel?L"Pack active   /   Click to place   /   Space then T for event":
                a==WriteProject?L"Project saved   /   Esc to return to the editor":
                L"Build mode   /   Esc to return to the editor");
    }catch(...){message(L"Could not read or write this project. Check the slot.");}
}
}
