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
inline void infiniteTests(const fs::path &dir,std::ofstream &report){
    Game g(loader::root(),dir/"studio-data",true);
    auto &w=g.world;
    g.key(VK_ESCAPE);g.key('S');
    picture(g,dir,L"mode.png");
    g.click(550,470,0);
    check(g.page==Compatibility&&!w.state.infinite,"Warning before settings toggle");
    g.key(VK_ESCAPE);
    check(g.page==Settings&&!w.state.infinite,"Cancel from settings");
    g.act(Infinity);g.act(Confirm);
    check(g.page==Settings&&w.state.infinite,"Confirm from settings");
    g.act(GoBack);g.act(Construct);
    cpe::State blank;blank.infinite=true;w.reset(blank);
    auto click=[&](int x,int y){g.click(float(x),float(y),0);g.up();};
    g.key('L');click(440,380);
    check(w.state.pieces.size()==3&&w.state.links.size()==2,"Buggy assembly");
    int chassis=g.focus;
    g.key('4');click(920,200);
    g.key('2');click(1040,360);
    g.key('J');click(920,200);click(1040,360);
    check(w.state.links.size()==3&&w.state.links.back().u==5,"String construction");
    g.key('9');click(240,360);g.key('3');click(200,300);
    g.key('K');click(240,360);click(200,300);
    check(w.state.links.size()==4&&w.state.links.back().axle,"Manual axle");
    g.click(240,360,1);
    check(w.state.links.size()==3,"Orphan link after erase");
    g.history(false);check(w.state.links.size()==4,"Undo restored links");
    g.noticeEnd=0;g.move(0,0);picture(g,dir,L"contraptions.png");
    g.key(VK_SPACE);
    for(int i=0;i<210;i++)w.step();
    auto &orb=w.state.pieces.at(5);
    check(std::hypot(orb.x-23,orb.y-5)<5.12&&orb.y>9,"String constraint");
    g.key('W');w.follow=chassis;
    for(int i=0;i<160;i++)w.step();
    auto &body=w.state.pieces.at(chassis);
    check(body.x>16,"Wheel drive");
    for(int id:{2,3}){
        auto &wheel=w.state.pieces.at(id);
        check(std::abs(std::hypot(body.x-wheel.x,body.y-wheel.y)-1.25)<.08,"Wheel pivot separation");
    }
    g.save();auto saved=w.state.dump();w.reset(blank);g.load();
    check(saved==w.state.dump(),"Rig round trip");
    auto bad=saved;bad["links"][0][1]=2000;
    bool denied=false;
    try{cpe::State::parse(bad);}catch(...){denied=true;}
    check(denied,"Invalid endpoint");
    auto old=blank.dump();
    for(auto key:{"terrain","theme","links","drive"})old.erase(key);
    check(cpe::State::parse(old).terrain.depth==0,"Legacy dry saves");
    w.reset(blank);w.pan(-3080000048.25);
    auto x=w.state.camera;float ground=w.state.floorAt(x);
    check(ground<15.5&&w.state.floorAt(x+6)!=ground,"Terrain variation");
    int id=w.add({cpe::Wheel,x,5});
    for(int i=0;i<210;i++)w.step();
    auto &wheel=w.state.pieces.at(id);
    check(std::abs(wheel.y+.75-w.state.floorAt(wheel.x))<.13,"Terrain contact");
    w.pan(2e8);w.step();w.pan(x);
    check(w.state.floorAt(x)==ground,"Terrain changed on return");
    w.reset(blank);g.key('U');g.key('U');
    w.state.terrain.flow=2;
    int light=w.add({cpe::Cube,7,7});
    int heavy=w.add({cpe::Cube,23,7,0,0,0,0,0,{6,.6f,3,0x6677dd}});
    for(int i=0;i<480;i++)w.step();
    auto &floating=w.state.pieces.at(light);
    check(std::abs(floating.y-11.625)<.2&&floating.x>10,"Water buoyancy and current");
    check(w.state.pieces.at(heavy).y>14.5,"Dense shape should sink");
    w.mode(false);w.step();
    check(w.state.pieces.at(light).vy>0,"Water in classic mode");
    w.mode(true);w.pan(47);g.act(Construct);
    g.key('L');click(420,300);g.key('4');click(880,214);
    g.key('2');click(960,396);g.key('J');click(880,220);click(960,400);
    g.noticeEnd=0;g.move(0,0);picture(g,dir,L"water.png");
    report<<"PASS compatibility, wheels, axles, strings, erase, driving, terrain streaming and WPE\n";

    g.key(VK_F2);g.act(Create);check(g.page==Play,"Game opened Studios");
    g.act(Menu);g.key(VK_F2);check(g.page==Home,"F2 bound to game menu");
    g.save();
}
inline void studioTests(const fs::path &dir,std::ofstream &report){
    Game g(loader::root(),dir/"studio-data",true,true);
    auto &w=g.world;
    auto original=loader::read(g.dir/"workshop.json");
    auto click=[&](int x,int y){g.click(float(x),float(y),0);g.up();};
    cpe::State blank;blank.infinite=true;
    check(g.editor&&g.page==Account,"Wrong editor entry point");
    g.act(Create);check(g.page==Account,"Guest accessed Studios");
    // Simulate the verified account callback only in this isolated test profile.
    g.loader.intact=true;
    auto identity=std::make_shared<account::Flow>();
    identity->login="TestPlayer";identity->finish("Connected");
    g.github.task=identity;g.tick(.01);
    g.key(VK_RETURN);check(g.page==Compatibility,"No editor hardware review");
    g.act(Confirm);check(g.page==Studio,"Could not enter Studios");
    g.act(Action(TabSelect+3));g.act(TryProject);g.act(Restore);g.act(Confirm);
    check(original==w.state.dump(),"Editor did not import a workshop copy");
    g.key(VK_ESCAPE);g.act(TabSelect);
    g.act(Action(Adjust+1));g.act(Action(Adjust+5));g.act(Action(Adjust+7));
    g.noticeEnd=0;picture(g,dir,L"themes.png");
    g.act(WriteProject);check(g.page==Play&&w.state.theme.grass==1,"Theme apply");
    g.key(VK_ESCAPE);g.act(Action(Adjust+1));g.act(ReadProject);
    check(g.draft.theme.sky==1,"Theme load");
    g.act(Action(TabSelect+1));g.act(Action(Adjust+1));
    g.act(Action(Adjust+3));g.act(Action(Adjust+5));g.act(Action(Adjust+7));
    g.act(West);g.act(East);
    g.click(843,418,0);g.move(893,394);g.up();
    check(g.draft.land.edits.size()==2,"Terrain stroke");
    g.click(893,394,1);g.up();
    check(g.draft.land.edits.size()==1,"Terrain point reset");
    g.noticeEnd=0;picture(g,dir,L"terrain.png");g.act(WriteProject);
    check(w.state.terrain.seed==1&&w.state.terrain.depth==5,"Terrain apply");
    g.key(VK_ESCAPE);g.act(Action(Adjust+1));g.act(ReadProject);
    check(g.draft.land.seed==1&&g.draft.land.node(g.draft.center)==10.5,"Terrain load");
    check(w.state.floorAt(w.state.camera)==10.5,"Sculpted surface");
    g.act(Action(TabSelect+2));g.act(Action(Adjust+1));g.act(Action(Adjust+9));
    g.act(ProjectName);for(char c:std::string("Super Nova"))g.draft.character(c);g.key(VK_RETURN);
    g.noticeEnd=0;picture(g,dir,L"studio-pack.png");g.act(WriteProject);
    check(g.page==Play&&g.jewel&&g.shape()&&g.shape()->sides==7&&g.current()->name=="Super Nova"&&
          g.current()->events[0].count==20,"Add-on export and selection");
    click(585,270);g.key(VK_ESCAPE);g.act(Action(Adjust+1));g.act(ReadProject);
    check(g.draft.part.cut==5,"Pack read");
    for(auto bad:{"spawn 33","wind 9999","spawn 1.5","wait 31","wait 30\nspawn 1","gravity nan","exec file","spawn 20\nwait 1\nspawn 13"}){
        bool rejected=false;
        try{addons::compileScript(bad);}catch(...){rejected=true;}
        check(rejected,"Invalid script accepted");
    }
    std::string savedScript;
    auto dialog=CreateDialogParamW(studios::module(),MAKEINTRESOURCEW(201),nullptr,
                                  studios::scriptDialog,LPARAM(&savedScript));
    check(dialog!=nullptr,"Missing script editor");
    wchar_t feedback[256]{};
    studios::setSource(dialog,"spawn 2\nwind 9999");
    SendMessageW(dialog,WM_COMMAND,204,0);
    GetDlgItemTextW(dialog,203,feedback,256);
    check(std::wstring(feedback).find(L"Line 2")==0,"Missing script error line");
    SendMessageW(dialog,WM_COMMAND,205,0);
    SendMessageW(dialog,WM_COMMAND,204,0);
    GetDlgItemTextW(dialog,203,feedback,256);
    DestroyWindow(dialog);
    check(std::wstring(feedback).find(L"Stages: 2")!=std::wstring::npos&&savedScript.empty(),"Script example or Check changed draft");
    auto untouched=w.state.dump();
    g.draft.part.script=studios::example;g.act(RunScript);
    check(g.draft.preview&&g.draft.preview->state.pieces.size()==8,"Script preview spawn");
    for(int i=0;i<40;i++)g.tick(.08);
    check(g.draft.preview&&g.draft.preview->state.pieces.size()==13&&g.draft.preview->wind==-650,"Script second stage");
    g.noticeEnd=0;picture(g,dir,L"script-preview.png");
    g.act(RunScript);check(!g.draft.preview&&w.state.dump()==untouched,"Script preview changed map");
    g.act(WriteProject);g.act(WriteProject);
    check(g.page==Play&&g.current()->events[0].stages.size()==2,"Saved script not active");
    g.key(VK_ESCAPE);g.draft.part.script.clear();g.act(ReadProject);
    check(g.draft.part.script==studios::example,"Script did not round trip");
    g.act(Action(TabSelect+3));
    g.noticeEnd=0;picture(g,dir,L"maps.png");
    for(auto &hit:g.targets)check(hit.action!=BrowseProject,"Studios has a file import button");
    auto map=w.state.dump();g.act(WriteProject);w.reset(blank);
    g.key(VK_ESCAPE);g.act(ReadProject);
    check(g.page==Play&&map==w.state.dump(),"Map load");
    g.key('S',true);g.act(WriteProject);
    check(g.page==Studio&&g.draft.overwrite,"Missing overwrite prompt");
    g.act(NextSlot);g.act(ReadProject);
    check(g.page==Studio&&w.state.dump()==map,"Empty slot modified workshop");
    auto source=g.dir/"studios"/"studio-map-1.json";
    auto external=dir/L"River crossing \u2605.JSON";
    fs::copy_file(source,external);
    auto digest=loader::digest(external);
    auto addon=g.dir/"addons"/"studio-addon-1.json";
    int picks=0;
    auto picker=[&](){++picks;return external;};
    g.projectPicker=picker;
    w.reset(blank);
    auto unchanged=w.state.dump();
    g.key('O',true);g.openProject(external);
    check(!g.acceptsProject()&&!picks&&g.page==Studio&&w.state.dump()==unchanged,"Editor accepted a project file");
    g.act(TryProject);
    auto preview=w.state.dump();
    g.key('O',true);g.openProject(addon);
    check(g.page==Play&&!g.acceptsProject()&&!picks&&!g.temporaryPack&&w.state.dump()==preview,"Studio preview imported a file");
    g.key(VK_ESCAPE);
    g.github.signout();g.act(WriteProject);
    g.openProject(external);check(g.page==Account&&!g.incoming,"Guest imported into editor");
    check(!fs::exists(g.draft.path(g.dir))&&g.page!=Studio,"Signed out player saved project");
    check(loader::read(g.dir/"workshop.json")==original,"Editor replaced game save");
    Game player(loader::root(),g.dir,true);
    player.key(VK_ESCAPE);picture(player,dir,L"import-menu.png");
    auto initial=player.world.state.dump();
    player.projectPicker=picker;
    player.click(610,590,0);player.up();
    check(picks==1&&player.page==Compatibility&&player.incoming,"Game menu did not open the project picker");
    player.key(VK_ESCAPE);
    check(player.page==Home&&!player.incoming&&player.world.state.dump()==initial,"Cancel from home changed workshop");
    player.act(Restore);picture(player,dir,L"projects.png");
    player.key('O',true);
    check(picks==2&&player.page==Compatibility,"Ctrl+O did not open the game picker");
    player.key(VK_ESCAPE);
    check(player.page==Load&&!player.incoming&&player.world.state.dump()==initial,"Cancel changed workshop");
    player.act(ImportProject);check(player.page==Compatibility,"No mode review for maps");
    player.act(Confirm);
    check(player.page==Play&&player.world.state.dump()==map,"Game cannot read exported map");
    player.act(Undo);player.act(Restore);player.act(NextType);player.act(ImportProject);
    player.act(Confirm);
    check(player.world.state.theme.sky==1,"Game cannot apply theme");
    player.act(Restore);player.act(NextType);player.act(NextType);player.act(ImportProject);
    check(player.world.state.terrain.seed==1,"Game cannot apply terrain");
    player.openProject(g.dir/"studios"/"studio-theme-1.json");
    check(player.world.state.theme.grass==1,"Game cannot import theme file");
    player.openProject(g.dir/"studios"/"studio-terrain-1.json");
    check(player.world.state.terrain.seed==1,"Game cannot import terrain file");
    player.openProject(addon);
    check(player.jewel&&player.current()->name=="Super Nova"&&player.shape()->sides==7,"Guest pack import");
    auto parts=player.world.state.pieces.size();
    player.key(VK_SPACE);player.key('T');
    check(player.world.state.pieces.size()==parts+8&&player.world.scale==.5,"Script trigger");
    for(int i=0;i<40;i++)player.tick(.08);
    check(player.world.wind==-650&&player.world.state.pieces.size()==parts+13,"Imported script timing");
    player.act(Undo);check(player.world.remaining==0&&player.world.state.pieces.size()==parts,"Script undo");
    report<<"PASS Script preview, save, game import, timed phases, limits and undo\n";
    auto corrupt=loader::read(source);corrupt["content"]["pieces"][0][1]=99;
    auto before=player.world.state.dump();auto previous=player.undo.size();
    auto bad=dir/"invalid.json";loader::write(bad,corrupt);player.openProject(bad);
    loader::write(bad,{{"type","theme"},{"studio",1},{"content",json::object()},{"name","Incomplete"}});
    player.openProject(bad);
    {std::ofstream out(bad);out<<std::string(128,'[')<<std::string(128,']');}
    player.openProject(bad);
    {std::ofstream out(bad);out<<std::string(4194305,' ');}
    player.openProject(bad);
    player.role=1;player.key('O',true);player.openProject(external);player.role=0;
    check(picks==2,"File picker opened in multiplayer");
    check(before==player.world.state.dump()&&previous==player.undo.size(),"Rejected project changed state");
    player.openProject(external);
    check(player.world.state.dump()==map,"External map not applied");
    player.act(Undo);
    check(before==player.world.state.dump()&&loader::read(g.dir/"workshop.json")==original&&loader::digest(external)==digest,"Import undo");
    report<<"PASS Game menu import and Ctrl+O, no file imports in Studios or multiplayer\n";
    report<<"PASS Studio file imports, safe cancellation, isolation and undo\n";
    report<<"PASS Studios sign-in gate, four editors, pack activation, map restoration and game imports\n";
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
        game.key('I');check(game.page==Compatibility&&!w.state.infinite,"Warning on shortcut");
        picture(game,dir,L"compatibility.png");
        game.key(VK_RETURN);check(w.state.infinite,"Infinite enabled");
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
        infiniteTests(dir,report);
        studioTests(dir,report);
        report<<"PASS 7.0.0-nightly.6\n";return 0;
    }catch(const std::exception &e){report<<"FAIL "<<e.what()<<'\n';return 1;}
}
}
