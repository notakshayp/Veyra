#pragma once
// x86-64 Windows ABI. No platform headers or redistributable runtime required.
using Handle=void*;
using Word=unsigned short;
using DWord=unsigned;
using IP=long long;
using UP=unsigned long long;
struct Point { int x,y; };
struct Rect { int left,top,right,bottom; };
struct ScreenInfo { DWord size; Rect bounds,work; DWord flags; };
struct WindowClass {
    DWord size,style;
    IP (*wndProc)(Handle,DWord,UP,IP);
    int classBytes,windowBytes;
    Handle instance,icon,cursor,background;
    const char *menuName,*className;
    Handle smallIcon;
};
struct Message { Handle hwnd; DWord msg; UP w; IP l; DWord ms; Point pt; DWord flags; };
struct PixelFormat {
    Word size,version;
    DWord flags;
    unsigned char type,color,red,rShift,green,gShift,blue,bShift,alpha,aShift,
        accum,accR,accG,accB,accA,depth,stencil,aux,layer,reserved;
    DWord layerMask,visibleMask,damageMask;
};
struct RawDevice { Word page,usage; DWord flags; Handle hwnd; };
struct RawHeader { DWord type,size; Handle device; UP wparam; };
struct MousePacket {
    RawHeader header;
    Word flags,pad;
    DWord buttons,rawButtons;
    int dx,dy;
    DWord extra;
};
#pragma pack(push,1)
struct PCMFormat {
    Word encoding,channels;
    DWord rate,bytesPerSecond;
    Word align,bits,extra;
};
#pragma pack(pop)
struct WaveHeader {
    char* buffer;
    DWord bytes,recorded;
    UP tag;
    volatile DWord flags;
    DWord loops;
    WaveHeader* next;
    UP reserved;
};
static_assert(sizeof(Handle)==8 && sizeof(WindowClass)==80 && sizeof(Message)==48);
static_assert(sizeof(PixelFormat)==40 && sizeof(ScreenInfo)==40 && sizeof(MousePacket)==48);
static_assert(sizeof(PCMFormat)==18 && sizeof(WaveHeader)==48);

#define IMPORT(dll,ret,fn,args) extern "C" __declspec(dllimport) ret fn args;
IMPORT(kernel32,Handle,GetModuleHandleA,(const char*))
IMPORT(kernel32,Handle,GetProcAddress,(Handle,const char*))
IMPORT(kernel32,DWord,GetEnvironmentVariableW,(const wchar_t*,wchar_t*,DWord))
IMPORT(kernel32,int,QueryPerformanceCounter,(IP*))
IMPORT(kernel32,int,QueryPerformanceFrequency,(IP*))
IMPORT(kernel32,void,ExitProcess,(DWord))
IMPORT(kernel32,void,Sleep,(DWord))
IMPORT(kernel32,Handle,CreateEventA,(void*,int,int,const char*))
IMPORT(kernel32,Handle,CreateThread,(void*,UP,DWord(*)(void*),void*,DWord,DWord*))
IMPORT(kernel32,DWord,WaitForSingleObject,(Handle,DWord))
IMPORT(kernel32,DWord,WaitForMultipleObjects,(DWord,const Handle*,int,DWord))
IMPORT(kernel32,int,SetEvent,(Handle))
IMPORT(kernel32,int,CloseHandle,(Handle))
IMPORT(user32,Word,RegisterClassExA,(const WindowClass*))
IMPORT(user32,Handle,CreateWindowExA,(DWord,const char*,const char*,DWord,int,int,int,int,Handle,Handle,Handle,void*))
IMPORT(user32,int,DestroyWindow,(Handle))
IMPORT(user32,int,ShowWindow,(Handle,int))
IMPORT(user32,int,UpdateWindow,(Handle))
IMPORT(user32,int,SetWindowTextA,(Handle,const char*))
IMPORT(user32,int,SetProcessDPIAware,())
IMPORT(user32,int,AdjustWindowRect,(Rect*,DWord,int))
IMPORT(user32,int,SetWindowPos,(Handle,Handle,int,int,int,int,DWord))
IMPORT(user32,IP,SetWindowLongPtrA,(Handle,int,IP))
IMPORT(user32,IP,GetWindowLongPtrA,(Handle,int))
IMPORT(user32,Handle,MonitorFromWindow,(Handle,DWord))
IMPORT(user32,int,GetMonitorInfoA,(Handle,ScreenInfo*))
IMPORT(user32,int,GetWindowRect,(Handle,Rect*))
IMPORT(user32,int,GetClientRect,(Handle,Rect*))
IMPORT(user32,int,ClientToScreen,(Handle,Point*))
IMPORT(user32,Handle,LoadCursorA,(Handle,const char*))
IMPORT(user32,Handle,SetCursor,(Handle))
IMPORT(user32,int,ClipCursor,(const Rect*))
IMPORT(user32,int,GetCursorPos,(Point*))
IMPORT(user32,int,SetCursorPos,(int,int))
IMPORT(user32,int,RegisterRawInputDevices,(const RawDevice*,DWord,DWord))
IMPORT(user32,DWord,GetRawInputData,(Handle,DWord,void*,DWord*,DWord))
IMPORT(user32,int,PeekMessageA,(Message*,Handle,DWord,DWord,DWord))
IMPORT(user32,int,TranslateMessage,(const Message*))
IMPORT(user32,IP,DispatchMessageA,(const Message*))
IMPORT(user32,IP,DefWindowProcA,(Handle,DWord,UP,IP))
IMPORT(user32,int,IsIconic,(Handle))
IMPORT(user32,int,GetSystemMetrics,(int))
IMPORT(user32,Handle,GetDC,(Handle))
IMPORT(user32,int,ReleaseDC,(Handle,Handle))
IMPORT(user32,int,MessageBoxA,(Handle,const char*,const char*,DWord))
IMPORT(gdi32,int,ChoosePixelFormat,(Handle,const PixelFormat*))
IMPORT(gdi32,int,SetPixelFormat,(Handle,int,const PixelFormat*))
IMPORT(gdi32,int,SwapBuffers,(Handle))
IMPORT(opengl32,Handle,wglGetProcAddress,(const char*))
IMPORT(opengl32,Handle,wglCreateContext,(Handle))
IMPORT(opengl32,int,wglDeleteContext,(Handle))
IMPORT(opengl32,int,wglMakeCurrent,(Handle,Handle))
IMPORT(winmm,DWord,waveOutOpen,(Handle*,DWord,const PCMFormat*,UP,UP,DWord))
IMPORT(winmm,DWord,waveOutPrepareHeader,(Handle,WaveHeader*,DWord))
IMPORT(winmm,DWord,waveOutUnprepareHeader,(Handle,WaveHeader*,DWord))
IMPORT(winmm,DWord,waveOutWrite,(Handle,WaveHeader*,DWord))
IMPORT(winmm,DWord,waveOutReset,(Handle))
IMPORT(winmm,DWord,waveOutClose,(Handle))
IMPORT(msvcrt,void*,_wfopen,(const wchar_t*,const wchar_t*))
#undef IMPORT
