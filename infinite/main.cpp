#include "qa.hpp"
#include "coop.hpp"

using game::Game;
static ULONG_PTR token=0;
#define API extern "C" __declspec(dllexport)

API int startup(cpe::Solver solver,int size){
    if(size!=sizeof(cpe::Body))return 0;
    cpe::solve=solver;
    Gdiplus::GdiplusStartupInput input;
    return Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok;
}
API void shutdown_game(){Gdiplus::GdiplusShutdown(token);}
API int test_game(const wchar_t *folder){
    try{return game::qa(folder);}catch(...){return 1;}
}
API Game *create_game(const wchar_t *test,int studio){
    try{return new Game(loader::root(),test?fs::path(test):loader::profile(),test!=nullptr,studio!=0);}
    catch(...){return nullptr;}
}
API void destroy_game(Game *g){delete g;}
API int drop_project(Game *g,const wchar_t *file){
    try{if(!file)return 0;g->openProject(fs::path(file));return 1;}
    catch(...){return 0;}
}
API int input_game(Game *g,int type,int key,float x,float y){
    try{
        switch(type){
        case 0:g->key(key,x!=0);break;
        case 1:
            if(key=='A'||key==VK_LEFT)g->left=false;
            if(key=='D'||key==VK_RIGHT)g->right=false;
            if(key==VK_SHIFT)g->shift=false;
            break;
        case 2:g->click(x,y,key);break;
        case 3:g->move(x,y);break;
        case 4:g->up();break;
        case 5:g->release();break;
        case 6:if(g->page==game::Studio&&g->linkedAccount())g->draft.character(key);break;
        }
        return 1;
    }catch(...){return 0;}
}
API int draw_game(Game *g,double dt,BYTE *buffer){
    try{
        g->tick(dt);
        Gdiplus::Bitmap frame(1280,720,1280*4,PixelFormat32bppPARGB,buffer);
        if(frame.GetLastStatus()!=Gdiplus::Ok)return 0;
        art::Draw d(frame);g->render(d);return 1;
    }catch(...){return 0;}
}
API int game_flags(Game *g){
    return g->quit|(g->full<<1)|(g->slow<<2)|((g->page==game::Lobby&&!g->waiting)<<3)|
        (g->request<<4)|(g->role<<8)|(g->editor<<10)|((g->page==game::Account)<<11)|(g->loader.intact<<12);
}
API const char *room_code(Game *g){return g->code.c_str();}
API int room_update(Game *g,int action,const char *data){
    try{
        g->request=0;
        switch(action){
        case 0:g->code=data;break;
        case 1:case 2:g->online=g->code.rfind("C4-",0)==0;g->connect(action);g->code.clear();break;
        case 3:g->code.clear();g->disconnect();break;
        case 4:g->waiting=true;g->status=data;break;
        case 5:g->waiting=false;g->status=data;break;
        case 6:g->receive(data);break;
        }
        return 1;
    }catch(...){return 0;}
}
API const char *room_send(Game *g){
    try{g->output=g->transmit();return g->output.c_str();}catch(...){return nullptr;}
}
API const char *world_view(Game *g){
    try{g->output=g->world.state.dump(true).dump();return g->output.c_str();}catch(...){return nullptr;}
}
