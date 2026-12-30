// Veyra's Win64 front end. Build with python3 build_windows.py.
#include "windows_api.h"
#include "windows_gl.h"
#include "world.h"

// The game passes a single stable slot name. Open its actual path as UTF-16
// even on PCs whose user profile names cannot be encoded in the ANSI code page.
static wchar_t slotPath[32768];
static void initSlot() {
    DWord n=GetEnvironmentVariableW(L"LOCALAPPDATA",slotPath,32740);
    if(!n||n>=32740) n=GetEnvironmentVariableW(L"TEMP",slotPath,32740);
    if(!n||n>=32740) { slotPath[0]='.';n=1; }
    const wchar_t suffix[]=L"\\Veyra-walk.sav";
    for(int i=0;i<int(sizeof(suffix)/sizeof(wchar_t));++i)slotPath[n+i]=suffix[i];
}
static void* openSlot(const char*,const char* mode) {
    return _wfopen(slotPath,mode[0]=='r'?L"rb":L"wb");
}
#define fopen openSlot
#include "game.h"
#undef fopen

static Handle window,dc,context,cursor;
static bool focused,rawInput,captured,started;
static Point center;
static bool fullscreen;
static Rect savedBounds;
static IP savedStyle;
static void releaseMouse(){
    if(!captured)return;
    captured=false;
    ClipCursor(nullptr);
    SetCursor(cursor);
}
void fail(const char *text){
    releaseMouse();
    MessageBoxA(window,text,"Veyra - startup error",0x10);
    ExitProcess(1);
}
static Handle glAddress(const char *name){
    Handle p=wglGetProcAddress(name);
    if(!p||IP(p)==-1||UP(p)<=3) p=GetProcAddress(GetModuleHandleA("opengl32.dll"),name);
    return p;
}
static bool swapSync;
static void setupGL(){
    dc=GetDC(window);
    PixelFormat p={};
    p.size=sizeof(p);p.version=1;p.flags=0x25; // Draw to window, GL, double buffered
    p.color=32;p.alpha=8;p.depth=24;p.stencil=8;
    int index=ChoosePixelFormat(dc,&p);
    if(!index||!SetPixelFormat(dc,index,&p))fail("No compatible double-buffered graphics surface.");
    Handle temporary=wglCreateContext(dc);
    if(!temporary||!wglMakeCurrent(dc,temporary))fail("Windows could not initialize OpenGL.");
    const char *err="Veyra needs an OpenGL 4.1 graphics driver. Install the current graphics driver from the GPU manufacturer.";
    using CreateCore=Handle(*)(Handle,Handle,const int*);
    auto create=(CreateCore)glAddress("wglCreateContextAttribsARB");
    if(!create)fail(err);
    const int core[]={0x2091,4,0x2092,1,0x9126,1,0}; // WGL_ARB_create_context / profile
    context=create(dc,nullptr,core);
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(temporary);
    if(!context||!wglMakeCurrent(dc,context))fail(err);
#define LOAD_GL(result,name,args) name=(decltype(name))glAddress(#name);if(!name)fail("OpenGL 4.1 driver unavailable. Missing " #name);
    VEYRA_GL_LIST(LOAD_GL)
#undef LOAD_GL
    using SwapInterval=int(*)(int);
    auto setSwap=(SwapInterval)glAddress("wglSwapIntervalEXT");
    swapSync=setSwap&&setSwap(1);
}

static Handle stopAudio,audioThread;
static DWord audioLoop(void*) {
    constexpr DWord frames=640,blocks=6;
    static short samples[blocks][frames*2];
    static WaveHeader headers[blocks];
    const PCMFormat fmt={1,2,48000,192000,4,16,0};
    Handle device=nullptr,ready=CreateEventA(nullptr,0,0,nullptr);
    if(!ready)return 1;
    if(waveOutOpen(&device,0xffffffff,&fmt,UP(ready),0,0x50000)) { CloseHandle(ready);return 1; }
    DWord count=0;
    for(;count<blocks;count++){
        auto &h=headers[count];h.buffer=(char*)samples[count];h.bytes=sizeof(samples[count]);
        if(waveOutPrepareHeader(device,&h,sizeof h))break;
    }
    Handle events[]={stopAudio,ready};
    DWord next=0;
    bool ok=count==blocks;
    while(ok){
        while(!(headers[next].flags&0x10)){ // WHDR_INQUEUE
            sound(samples[next],frames);
            if(waveOutWrite(device,&headers[next],sizeof(WaveHeader))){ok=false;break;}
            next=(next+1)%blocks;
        }
        if(!ok||WaitForMultipleObjects(2,events,0,0xffffffff)!=1)break;
    }
    waveOutReset(device);
    for(DWord i=0;i<count;i++)waveOutUnprepareHeader(device,&headers[i],sizeof(WaveHeader));
    waveOutClose(device);CloseHandle(ready);
    return ok?0:1;
}
static void startAudio(){
    stopAudio=CreateEventA(nullptr,1,0,nullptr);
    if(stopAudio)audioThread=CreateThread(nullptr,0,audioLoop,nullptr,0,nullptr);
}
static void finishAudio(){
    if(audioThread){SetEvent(stopAudio);WaitForSingleObject(audioThread,2500);CloseHandle(audioThread);}
    if(stopAudio)CloseHandle(stopAudio);
}
static void toggleScreen(){
    releaseMouse();
    Rect r;
    if(!fullscreen){
        ScreenInfo info={};info.size=sizeof info;
        if(!GetMonitorInfoA(MonitorFromWindow(window,2),&info)||!GetWindowRect(window,&savedBounds))return;
        savedStyle=GetWindowLongPtrA(window,-16);
        SetWindowLongPtrA(window,-16,(savedStyle&~0xcf0000LL)|0x80000000LL);
        r=info.bounds;
    }else{
        SetWindowLongPtrA(window,-16,savedStyle);
        r=savedBounds;
    }
    fullscreen=!fullscreen;
    SetWindowPos(window,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,0x0034);
}
static void trackMouse(){
    if(!focused||menu||showMap||quitGame){releaseMouse();return;}
    if(!captured){
        Point a{0,0},b{width,height};
        if(!ClientToScreen(window,&a)||!ClientToScreen(window,&b))return;
        Rect bounds{a.x,a.y,b.x,b.y};
        center={(a.x+b.x)/2,(a.y+b.y)/2};
        SetCursorPos(center.x,center.y);
        ClipCursor(&bounds);SetCursor(nullptr);captured=true;
    }else if(!rawInput){
        Point p;
        if(GetCursorPos(&p)&&(p.x!=center.x||p.y!=center.y)){
            look(float(p.x-center.x),float(p.y-center.y));
            SetCursorPos(center.x,center.y);
        }
    }
}
static IP handleWindow(Handle wnd,DWord msg,UP w,IP l){
    switch(msg){
        case 0x0003: // WM_MOVE
        case 0x0005: // WM_SIZE
            releaseMouse();break;
        case 0x0007: focused=true;break;
        case 0x0008:
            focused=false;releaseMouse();
            if(started){
                for(int k=0;k<256;k++)keys[k]=false;
                walkMode=0;
                if(!showMap&&!menu){menu=1;sel=0;}
                syncSound(0.1f,true);saveGame();
            }
            break;
        case 0x0010: quitGame=true;return 0;
        case 0x0020: if(captured){SetCursor(nullptr);return 1;}break;
        case 0x00ff: // WM_INPUT, relative coordinates bypass pointer acceleration
            if(captured&&rawInput&&w==0){
                MousePacket p={};DWord bytes=sizeof p;
                if(GetRawInputData((Handle)l,0x10000003,&p,&bytes,sizeof(RawHeader))==sizeof p&&p.header.type==0){
                    if(p.flags&1)rawInput=false; // absolute / remote desktop
                    else look(float(p.dx),float(p.dy));
                }
            }
            break;
        case 0x0104: // WM_SYSKEYDOWN
            if(w==13&&(l&(1LL<<29))){if(!(l&(1LL<<30)))toggleScreen();return 0;}
            break; // leave Alt+F4 to DefWindowProc
        case 0x0100:
            if(!(l&(1LL<<30))){
                if(w==0x7a)toggleScreen(); // F11
                else if(w<256)keyEvent(int(w),true);
            }
            return 0;
        case 0x0101: if(w<256)keyEvent(int(w),false);return 0;
    }
    return DefWindowProcA(wnd,msg,w,l);
}
static void createWindow(){
    SetProcessDPIAware();
    Handle instance=GetModuleHandleA(nullptr);
    cursor=LoadCursorA(nullptr,(const char*)32512);
    WindowClass wc={};wc.size=sizeof wc;wc.style=0x20;wc.wndProc=handleWindow;
    wc.instance=instance;wc.cursor=cursor;wc.className="VeyraIsland";
    if(!RegisterClassExA(&wc))fail("Could not register the window class.");
    const int sx=GetSystemMetrics(0),sy=GetSystemMetrics(1);
    int w=int(mn(1460,mn(sx*.91f,sy*.8f*1.66f)));
    Rect bounds={0,0,w,int(w/1.66f)};
    constexpr DWord style=0xcf0000;
    AdjustWindowRect(&bounds,style,0);
    w=bounds.right-bounds.left;int h=bounds.bottom-bounds.top;
    window=CreateWindowExA(0,wc.className,"Veyra - Generating the island...",style,(sx-w)/2,(sy-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if(!window)fail("Could not open the game window.");
    ShowWindow(window,5);UpdateWindow(window);
    RawDevice mouse={1,2,0,window};rawInput=RegisterRawInputDevices(&mouse,1,sizeof mouse);
    setupGL();
    glClearColor(.11f,.19f,.17f,1.f);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);
}
extern "C" void startVeyra(){
    createWindow();
    initSlot();
    boot("Veyra-walk.sav");
    started=true;
    SetWindowTextA(window,"Veyra");
    startAudio();
    IP hz,previous,now;
    QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&previous);
    bool first=true;
    while(!quitGame){
        Message event;
        while(PeekMessageA(&event,nullptr,0,0,1)){
            if(event.msg==0x12){quitGame=true;break;}
            TranslateMessage(&event);DispatchMessageA(&event);
        }
        if(quitGame)break;
        Rect bounds={};
        if((!focused&&!first)||IsIconic(window)||!GetClientRect(window,&bounds)||bounds.right<2||bounds.bottom<2){
            Sleep(40);QueryPerformanceCounter(&previous);continue;
        }
        width=bounds.right;height=bounds.bottom;trackMouse();
        QueryPerformanceCounter(&now);
        float dt=float(double(now-previous)/double(hz));
        previous=now;
        tick(first?1.f/60.f:dt);
        display();SwapBuffers(dc);first=false;
        if(!swapSync){
            QueryPerformanceCounter(&now);
            int wait=int(1000./90.-1000.*double(now-previous)/double(hz));
            if(wait>0)Sleep(wait);
        }
    }
    started=false;releaseMouse();finishAudio();saveGame();
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);
    ReleaseDC(window,dc);DestroyWindow(window);ExitProcess(0);
}
