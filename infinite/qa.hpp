#pragma once
#include "screens.hpp"
namespace game {
inline void check(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
inline void picture(Game &game,const fs::path &dir,const wchar_t *name){
    Bitmap bmp(1280,720,PixelFormat32bppPARGB);
    {Draw d(bmp);game.render(d);}
    CLSID encoder{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    auto file=dir/name;
    check(bmp.Save(file.c_str(),&encoder,nullptr)==Ok && fs::file_size(file)>8000,"Scene render failed");
}
inline int qa(const fs::path &dir){
    if(fs::exists(dir))return 2;
    fs::create_directories(dir);
    std::ofstream report(dir/"report.txt");
    try{
        Game game(loader::root(),dir/"data",true);
        auto &w=game.world;
        for(auto stage:{std::pair{1.f,L"cube.png"},std::pair{3.5f,L"fracture.png"},std::pair{6.8f,L"vault.png"}}){
            game.clock=stage.first;picture(game,dir,stage.second);
        }
        game.key(VK_ESCAPE);check(game.page==Home,"Skip");
        picture(game,dir,L"home.png");
        game.key('S');check(game.page==Settings&&game.calm,"Reduced effects default");
        picture(game,dir,L"settings.png");game.act(Calm);game.act(Limit);
        check(!game.calm&&game.slow,"Settings");game.act(Calm);game.act(GoBack);
        game.key('P');picture(game,dir,L"multiplayer.png");game.act(GoBack);
        game.key('A');picture(game,dir,L"addons.png");
        if(game.loader.intact){
            check(game.library.packs.size()==3&&game.shape(),"Bundled add-ons");
            game.act(NextPack);game.act(NextPack);game.act(NextPack);
            game.act(TogglePack);check(!game.current(),"Disable packs");game.act(TogglePack);
            game.act(GoBack);game.act(Construct);game.key('8');game.click(450,238,0);game.up();
            check(w.state.pieces.rbegin()->second.gem.sides==6,"Ruby shape");
            game.save();game.load();check(w.state.pieces.rbegin()->second.gem.sides==6,"Restore gem");
            game.key(VK_SPACE);game.key('T');w.step();check(w.remaining>0,"Weather");
            picture(game,dir,L"orchard.png");
            w.starter(false);game.act(Menu);game.key('A');game.jewel=false;
        }
        game.act(GoBack);game.act(Login);
        picture(game,dir,L"account.png");game.act(GoBack);
        game.act(Info);picture(game,dir,L"help.png");game.act(GoBack);
        game.act(Movie);game.tick(11.1);check(game.page==Home,"Intro did not finish");
        game.key(VK_RETURN);game.tick(.03);picture(game,dir,L"play.png");
        check(!w.state.infinite && game.page==Play,"Classic mode");
        for(int i=0;i<210;i++)w.step();
        check(w.hits>0,"Spring failed to launch orb");
        game.key('B');game.key('5');game.key('R');game.click(580,220,0);game.up();
        auto count=w.state.pieces.size();auto frozen=w.state.dump();
        game.tick(.25);check(w.state.dump()==frozen,"Physics advanced in build mode");
        game.key('Z',true);check(w.state.pieces.size()==count-1,"Undo");
        game.key('Y',true);check(w.state.pieces.size()==count,"Redo");
        game.click(580,220,1);check(w.state.pieces.size()==count-1,"Eraser");
        game.key('1');game.click(540,260,0);game.move(580,260);game.up();
        check(w.state.pieces.size()==count+1,"Paint");
        game.noticeEnd=0;picture(game,dir,L"build.png");game.key(VK_SPACE);
        check(!game.build&&!game.paused,"Run");
        game.click(540,260,0);check(w.hand.id!=0,"Grab");game.move(610,322);
        for(int i=0;i<15;i++)w.step();
        game.up();check(!w.hand.id,"Release");
        game.key('I');check(w.state.infinite,"Infinite enabled");
        int id=w.add({cpe::Cube,30,4,0,19,0,0,0});
        w.gravity(0);w.follow=id;for(int i=0;i<360;i++)w.step();
        check(w.state.camera>82,"Follow across sectors");
        w.follow=0;w.pan(-80000000.5);
        int placed=w.add({cpe::Deck,-80000000.5,7,0,0,0,0,2});
        check(w.at(-80000000.5,7)==placed,"Floating origin");
        w.pan(80000000.5);check(!w.active(),"Far objects not suspended");
        game.save();w.starter(false);game.load();
        check(w.state.infinite&&w.state.camera==80000000.5,"Restore distant builds");
        w.pan(-80000000.5);check(w.at(-80000000.5,7)==placed,"Lost build");
        w.pan(16);game.noticeEnd=0;game.key(VK_SPACE);game.key('V');
        int probe=w.add({cpe::Orb,19.5f,7});
        w.step();check(w.vortex>0 && w.state.pieces.at(probe).vy<0,"Crystal vortex");
        picture(game,dir,L"infinite.png");
        w.mode(false);check(!w.at(-80000000.5,7),"Inactive sector leaked into arena");
        w.mode(true);w.pan(-80000000.5);check(w.at(-80000000.5,7)==placed,"Mode lost build");
        w.pan(16);
        auto safe=w.state.dump();loader::write(dir/"data"/"workshop.json",{{"schema",0}});
        game.load();check(safe==w.state.dump(),"Damaged save replaced world");
        auto bad=safe;bad["pieces"][0][1]=90;
        bool rejected=false;
        try{cpe::State::parse(bad);}catch(...){rejected=true;}check(rejected,"Invalid part accepted");
        w.starter(false);w.gravity(0);int moving=w.add({cpe::Orb,28,6,0,15,0});
        for(int i=0;i<360;i++)w.step();
        check(w.state.pieces.at(moving).x<=32,"Arena wall");
        w.pulse(28,6);w.gravity(-10);w.step();check(!w.sparks.empty(),"Blast");
        report<<"Physics, build, streaming, serialization, controls and scene renders passed\n";
        auto start=json{{"user_code","ABCD-EFGH"},{"device_code","test-device"},
                        {"verification_uri","https://github.com/login/device"},{"interval",2},{"expires_in",900}};
        account::Flow flow;int polls=0;std::vector<int> waits;
        account::authenticate(flow,false,[&](account::Endpoint e,const std::string &)->json{
            if(e==account::Device)return start;
            if(e==account::Identity)return {{"login","TestPlayer"}};
            ++polls;
            if(polls==1)return {{"error","authorization_pending"}};
            if(polls==2)return {{"error","slow_down"}};
            return {{"access_token","test_session_only"},{"scope",""}};
        },[&](int t){waits.push_back(t);return true;});
        check(flow.done &&flow.login=="TestPlayer"&&waits==std::vector<int>{5,5,10},"Device flow");
        for(auto result:{json{{"scope","repo"},{"access_token","unused_test_secret"}},json{{"error","access_denied"}},json{{"error","expired_token"}}}){
            account::Flow denied;
            account::authenticate(denied,false,[&](auto e,auto){return e==account::Device?start:result;},[](int){return true;});
            check(denied.done&&denied.login.empty()&&denied.token.data.empty(),"Login rejection");
        }
        account::Flow cancelled;
        account::authenticate(cancelled,false,[&](auto,auto){return start;},[](int){return false;});
        check(cancelled.login.empty()&&!cancelled.done,"Cancellation");
        game.act(Login);game.act(Remember);check(game.github.remember,"Remember option");
        game.act(Remember);
        auto old=std::make_shared<account::Flow>();
        game.github.task=old;game.act(Cancel);old->login="Cancelled";old->finish("stale");
        game.github.update();check(game.github.user.empty(),"Cancelled login restored");
        auto signedIn=std::make_shared<account::Flow>();
        signedIn->login="TestPlayer";signedIn->finish("Connected to GitHub");
        game.github.task=signedIn;game.github.update();
        check(!game.github.saved&&game.github.user=="TestPlayer","Session login");
        game.act(SignOut);check(game.github.user.empty(),"Session signout");
        report<<"GitHub simulated flow, polling, limits, cancellation, account controls and error paths passed\n";
        if(game.loader.intact){
            game.loader.configure(true);check(game.loader.custom&&game.loader.cfg.spring==23,"Profile");
            game.loader.configure(false);check(!game.loader.custom&&game.loader.cfg.spring==17,"Lock");
            report<<"CPELoader 3.0 verified and profile round trip passed\n";
        }
        report<<"PASS 7.0.0-nightly.2\n";return 0;
    }catch(const std::exception &e){report<<"FAIL "<<e.what()<<'\n';return 1;}
}
}
