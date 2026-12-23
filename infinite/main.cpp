#include "qa.hpp"
#include <windowsx.h>
#include <shellapi.h>
using namespace game;
namespace {
Game *gameWindow=nullptr;
std::unique_ptr<Bitmap> image;
RECT viewport(HWND window){
    RECT r{};GetClientRect(window,&r);
    int w=std::min(r.right,r.bottom*16/9),h=w*9/16;
    return {(r.right-w)/2,(r.bottom-h)/2,(r.right+w)/2,(r.bottom+h)/2};
}
void fullscreen(HWND h){
    static WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
    auto style=GetWindowLongW(h,GWL_STYLE);
    if(style&WS_OVERLAPPEDWINDOW){
        MONITORINFO monitor{sizeof(MONITORINFO)};
        if(GetWindowPlacement(h,&saved)&&GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&monitor)){
            auto r=monitor.rcMonitor;
            SetWindowLongW(h,GWL_STYLE,style&~WS_OVERLAPPEDWINDOW);
            SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
        }
    }else{
        SetWindowLongW(h,GWL_STYLE,style|WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(h,&saved);
        SetWindowPos(h,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    }
}
LRESULT CALLBACK handler(HWND h,UINT m,WPARAM w,LPARAM l){
    if(!gameWindow)return DefWindowProcW(h,m,w,l);
    auto &app=*gameWindow;
    RECT r=viewport(h);
    float x=(GET_X_LPARAM(l)-r.left)*1280.f/std::max(1L,r.right-r.left);
    float y=(GET_Y_LPARAM(l)-r.top)*720.f/std::max(1L,r.bottom-r.top);
    switch(m){
    case WM_ERASEBKGND:return 1;
    case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize=POINT{800,480};return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);
        if(image){
            Graphics g(dc);g.Clear(rgb(deep));g.SetInterpolationMode(InterpolationModeBilinear);
            g.DrawImage(image.get(),INT(r.left),INT(r.top),INT(r.right-r.left),INT(r.bottom-r.top));
        }
        EndPaint(h,&ps);return 0;
    }
    case WM_LBUTTONDOWN:case WM_MBUTTONDOWN:case WM_RBUTTONDOWN:
        SetCapture(h);app.click(x,y,m==WM_LBUTTONDOWN?0:m==WM_RBUTTONDOWN?1:2);return 0;
    case WM_LBUTTONUP:case WM_MBUTTONUP:case WM_RBUTTONUP:
        app.up();ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:app.up();return 0;
    case WM_MOUSEMOVE:app.move(x,y);return 0;
    case WM_KEYDOWN:
        if(!(l&(1u<<30))){
            if(w==VK_F11)fullscreen(h);
            else app.key(int(w),(GetKeyState(VK_CONTROL)&0x8000)!=0);
        }
        return 0;
    case WM_KEYUP:
        if(w=='A'||w==VK_LEFT)app.left=false;
        if(w=='D'||w==VK_RIGHT)app.right=false;
        if(w==VK_SHIFT)app.shift=false;
        return 0;
    case WM_KILLFOCUS:
        app.release();if(app.page==Play)app.change(Pause);return 0;
    case WM_CLOSE:app.quit=true;return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
int run(HINSTANCE instance){
    int argc=0;auto args=CommandLineToArgvW(GetCommandLineW(),&argc);
    bool test=argc==3&&wstring(args[1])==L"--self-test";
    fs::path out=test?fs::path(args[2]):fs::path{};
    LocalFree(args);
    if(test)return qa(out);
    SetProcessDPIAware();
    WNDCLASSW wc{};wc.lpfnWndProc=handler;wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"CubeInfinite7";
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    if(!RegisterClassW(&wc))return 1;
    RECT area{};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int w=std::min(1280L,std::min(area.right-area.left-40,(area.bottom-area.top-74)*16/9));
    RECT size{0,0,w,w*9/16};AdjustWindowRect(&size,WS_OVERLAPPEDWINDOW,FALSE);
    Game app(loader::root(),loader::profile());gameWindow=&app;
    HWND h=CreateWindowW(wc.lpszClassName,L"The Cube Infinite  |  Spring Update 7.0.0-nightly.1",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,size.right-size.left,size.bottom-size.top,
        nullptr,nullptr,instance,nullptr);
    if(!h)return 1;
    image=std::make_unique<Bitmap>(1280,720,PixelFormat32bppPARGB);
    ShowWindow(h,SW_SHOW);
    using namespace std::chrono;
    auto prev=steady_clock::now();
    while(!app.quit){
        auto begin=steady_clock::now();MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)app.quit=true;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(app.quit)break;
        if(IsIconic(h)){Sleep(70);prev=steady_clock::now();continue;}
        app.tick(std::min(.1,duration<double>(begin-prev).count()));prev=begin;
        {Draw d(*image);app.render(d);}
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
        std::this_thread::sleep_until(begin+microseconds(16667));
    }
    DestroyWindow(h);gameWindow=nullptr;image.reset();return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    GdiplusStartupInput input;ULONG_PTR token;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    int result=1;
    try{result=run(instance);}
    catch(...){image.reset();MessageBoxW(nullptr,L"The game could not start or load its data. Check the installation and your local profile.",L"The Cube Infinite",MB_ICONERROR);}
    GdiplusShutdown(token);return result;
}
