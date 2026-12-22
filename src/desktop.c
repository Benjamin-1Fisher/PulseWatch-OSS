#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <stdio.h>
#include <math.h>
#include "memory.h"
#include "metric.h"

#define TRAY (WM_APP + 1)
#define CLASS_NAME L"PulseWatch.Native.1"
enum { LANG, PAUSE, LESS, MORE, SLIDER, NCONTROLS };
enum { WIDTH = 860, HEIGHT = 606, COUNT = 60 };
static const COLORREF bg=RGB(9,16,27), card=RGB(19,31,48), edge=RGB(39,56,75),
    text=RGB(240,247,255), muted=RGB(166,186,209), mint=RGB(88,232,194), amber=RGB(255,180,100);
static const RECT controls[] = {
    {558,20,666,60}, {678,20,832,60}, {380,469,422,511},
    {790,469,824,511}, {436,469,776,511}
};
static Memory sample;
static double history[COUNT];
static int count, threshold=80, focus=-1;
static bool hebrew, paused, valid, dragging, trayPresent;
static SYSTEMTIME stamp;
static NOTIFYICONDATAW tray;
static UINT taskbarCreated;
#define T(en,he) (hebrew ? L##he : L##en)

static bool warning(void) {
    if (!valid || !count) return false;
    Metric ram={"RAM",history[count-1],threshold};
    return getStatus(&ram)==STATUS_WARNING;
}

// The shell owns its copy. Keep just one application-owned icon between updates.
static HICON meterIcon;
static int lastMeter=-1;
static void updateMeter(void) {
    int percent=valid?(int)round(history[count-1]):-1;
    int state=percent+1+(paused?200:warning()?400:600);
    if(state==lastMeter) return;
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc) return;
    BITMAPINFO info={0};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=64;
    info.bmiHeader.biHeight=-64;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    HBITMAP mask=CreateBitmap(64,64,1,1,NULL);
    if(image && mask && pixels){
        HGDIOBJ old=SelectObject(dc,image);
        SelectObject(dc,GetStockObject(DC_BRUSH));
        SelectObject(dc,GetStockObject(NULL_PEN));
        SetDCBrushColor(dc,paused?muted:warning()||!valid?amber:mint);
        PatBlt(dc,0,0,64,64,BLACKNESS);
        RoundRect(dc,0,0,64,64,19,19);
        HFONT font=CreateFontW(percent==100?-34:-48,0,0,0,800,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,
            DEFAULT_PITCH,L"Segoe UI");
        HGDIOBJ previous=SelectObject(dc,font);
        SetTextColor(dc,bg);
        SetBkMode(dc,TRANSPARENT);
        RECT rect={0,-2,64,62};
        wchar_t number[8];
        if(valid) swprintf(number,8,L"%d",percent);
        else lstrcpyW(number,L"?");
        DrawTextW(dc,number,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(dc,previous); DeleteObject(font);
        GdiFlush();
        for(int i=0;i<4096;i++) if(pixels[i]) pixels[i]|=0xff000000u;
        SelectObject(dc,mask);
        PatBlt(dc,0,0,64,64,BLACKNESS);
        SelectObject(dc,old);
        ICONINFO icon={TRUE,0,0,mask,image};
        HICON next=CreateIconIndirect(&icon);
        if(next){
            if(meterIcon) DestroyIcon(meterIcon);
            tray.hIcon=meterIcon=next;
            lastMeter=state;
        }
    }
    if(image) DeleteObject(image);
    if(mask) DeleteObject(mask);
    DeleteDC(dc);
}


static void refresh(HWND window) {
    updateMeter();
    wchar_t title[160];
    if (valid && count)
        swprintf(title,160,L"PulseWatch  |  RAM %.1f%%  |  %ls %d%%  |  %ls  |  %02u:%02u:%02u",
            history[count-1],T("Limit","סף"),threshold,
            paused?T("Paused","מושהה"):warning()?T("Alert","התראה"):T("Live","פעיל"),
            stamp.wHour,stamp.wMinute,stamp.wSecond);
    else lstrcpyW(title,T("PulseWatch - Reading unavailable","PulseWatch - אין נתונים"));
    SetWindowTextW(window,title);
    lstrcpynW(tray.szTip,title,128);
    if (trayPresent && !Shell_NotifyIconW(NIM_MODIFY,&tray)) {
        trayPresent=Shell_NotifyIconW(NIM_ADD,&tray)!=0;
        if(!trayPresent && !IsWindowVisible(window)) ShowWindow(window,SW_RESTORE);
    }
    InvalidateRect(window,NULL,FALSE);
}

static void tick(HWND window) {
    double value;
    valid=collect(&sample) && percentage(&sample,&value);
    if (valid) {
        if (count==COUNT) {
            memmove(history,history+1,(COUNT-1)*sizeof *history);
            count--;
        }
        history[count++]=value;
        GetLocalTime(&stamp);
    }
    refresh(window);
}

static void box(HDC dc,RECT r,int radius,COLORREF fill,COLORREF border) {
    SetDCPenColor(dc,border);
    SetDCBrushColor(dc,fill);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
}

static void line(HDC dc,int x,int y,int x2,int y2,int width,COLORREF color) {
    HPEN pen=CreatePen(PS_SOLID,width,color);
    HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x,y,NULL);
    LineTo(dc,x2,y2);
    SelectObject(dc,old);
    DeleteObject(pen);
}

static void label(HDC dc,int x,int y,int width,int size,int weight,COLORREF color,
                  UINT align,const wchar_t *value) {
    HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ old=SelectObject(dc,font);
    RECT r={x,y,x+width,y+size+8};
    SetTextColor(dc,color);
    DrawTextW(dc,value,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|align);
    SelectObject(dc,old);
    DeleteObject(font);
}

static void button(HDC dc,int id,const wchar_t *value,bool primary) {
    RECT r=controls[id];
    box(dc,r,18,primary?mint:RGB(28,45,66),focus==id?text:primary?mint:edge);
    label(dc,r.left,r.top+7,r.right-r.left,17,600,primary?bg:text,DT_CENTER,value);
}

static void graph(HDC dc,COLORREF accent) {
    if (!count) return;
    double lo=100,hi=0,sum=0;
    wchar_t buf[64];
    for(int i=0;i<count;i++){
        lo=fmin(lo,history[i]); hi=fmax(hi,history[i]); sum+=history[i];
    }
    double lower=fmax(0,floor(lo-2)),upper=fmin(100,ceil(hi+2));
    for(int i=0;i<5;i++){
        int y=161+i*39;
        swprintf(buf,64,L"%.1f%%",upper-i*(upper-lower)/4);
        label(dc,348,y-11,57,13,400,muted,DT_RIGHT,buf);
        line(dc,417,y,803,y,1,edge);
    }
    POINT points[COUNT+2];
    for(int i=0;i<count;i++){
        points[i].x=803-(count-1-i)*386/(COUNT-1);
        points[i].y=161+(int)round((upper-history[i])*156/(upper-lower));
    }
    POINT last=points[count-1];
    if(count>1){
        points[count]=(POINT){803,317}; points[count+1]=(POINT){points[0].x,317};
        COLORREF shade=warning()?RGB(66,52,44):RGB(23,65,70);
        SetDCBrushColor(dc,shade); SetDCPenColor(dc,shade);
        Polygon(dc,points,count+2);
        HPEN pen=CreatePen(PS_SOLID,3,accent);
        HGDIOBJ old=SelectObject(dc,pen);
        Polyline(dc,points,count);
        SelectObject(dc,old); DeleteObject(pen);
    }
    SetDCBrushColor(dc,accent); SetDCPenColor(dc,accent);
    Ellipse(dc,last.x-5,last.y-5,last.x+5,last.y+5);
    const double stats[]={lo,sum/count,hi};
    const wchar_t *names[]={T("Minimum","מינימום"),T("Average","ממוצע"),T("Maximum","מקסימום")};
    for(int i=0;i<3;i++){
        int x=357+(hebrew?2-i:i)*151;
        swprintf(buf,64,L"%.1f%%",stats[i]);
        label(dc,x,344,150,15,400,muted,DT_CENTER,names[i]);
        label(dc,x,366,150,24,600,text,DT_CENTER,buf);
    }
}

static void draw(HDC dc) {
    wchar_t buf[120];
    bool alert=warning();
    COLORREF accent=alert || !valid ? amber : mint;
    SetBkMode(dc,TRANSPARENT);
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(DC_PEN));
    SetDCBrushColor(dc,bg);
    RECT all={0,0,WIDTH,HEIGHT};
    FillRect(dc,&all,GetStockObject(DC_BRUSH));
    box(dc,(RECT){28,21,68,61},18,mint,mint);
    POINT logo[]={{34,42},{41,42},{45,31},{51,50},{55,40},{62,40}};
    for(int i=1;i<6;i++) line(dc,logo[i-1].x,logo[i-1].y,logo[i].x,logo[i].y,3,bg);
    label(dc,80,23,164,24,700,text,0,L"PulseWatch");
    const wchar_t *status=!valid?T("Unavailable","אין נתונים"):paused?T("Paused","מושהה"):
        alert?T("High usage","שימוש גבוה"):T("Live","פעיל");
    label(dc,244,29,130,16,600,paused?muted:accent,0,status);
    if(valid){
        swprintf(buf,120,L"%02u:%02u:%02u",stamp.wHour,stamp.wMinute,stamp.wSecond);
        label(dc,389,29,145,16,400,muted,DT_RIGHT,buf);
    }
    button(dc,LANG,T("עברית","English"),false);
    button(dc,PAUSE,paused?T("Resume","המשך"):T("Pause","השהיה"),true);
    box(dc,(RECT){28,84,321,427},32,card,edge);
    box(dc,(RECT){337,84,832,427},32,card,edge);
    label(dc,49,102,250,18,600,text,hebrew?DT_RIGHT:0,T("Physical memory","זיכרון פיזי"));
    label(dc,359,102,450,18,600,text,hebrew?DT_RIGHT:0,T("Usage history","היסטוריית שימוש"));
    label(dc,359,104,450,14,400,muted,hebrew?0:DT_RIGHT,T("Last 60 samples","60 מדידות אחרונות"));
    double pct=valid?history[count-1]:0;
    for(int i=0;i<120;i++){
        double a=i*6.28318530718/120;
        line(dc,174+(int)round(68*sin(a)),218-(int)round(68*cos(a)),
             174+(int)round(77*sin(a)),218-(int)round(77*cos(a)),3,i<pct*1.2?accent:edge);
    }
    if(valid) swprintf(buf,120,L"%.1f%%",pct); else lstrcpyW(buf,L"—");
    label(dc,55,191,238,33,700,text,DT_CENTER,buf);
    label(dc,55,230,238,15,400,muted,DT_CENTER,T("In use","בשימוש"));
    const wchar_t *names[]={T("In use","בשימוש"),T("Available","זמין"),T("Total","סך הכול")};
    const uint64_t bytes[]={sample.total-sample.available,sample.available,sample.total};
    for(int i=0;i<3;i++){
        if(valid) swprintf(buf,120,L"%.2f GiB",(double)bytes[i]/1073741824.0); else lstrcpyW(buf,L"—");
        label(dc,50,309+32*i,248,16,400,muted,hebrew?DT_RIGHT:0,names[i]);
        label(dc,50,309+32*i,248,16,600,text,hebrew?0:DT_RIGHT,buf);
    }
    graph(dc,accent);
    box(dc,(RECT){28,443,832,538},30,card,alert?amber:edge);
    label(dc,52,459,196,18,600,text,hebrew?DT_RIGHT:0,T("Memory alert","התראת זיכרון"));
    label(dc,52,487,196,15,500,accent,hebrew?DT_RIGHT:0,!valid?T("Reading unavailable","אין מדידה"):
          alert?T("Threshold reached","הסף נחצה"):T("Below threshold","מתחת לסף"));
    swprintf(buf,120,L"%d%%",threshold);
    label(dc,268,471,100,26,650,accent,DT_CENTER,buf);
    button(dc,LESS,L"−",false); button(dc,MORE,L"+",false);
    int knob=436+threshold*340/100;
    line(dc,436,490,776,490,6,edge);
    line(dc,436,490,knob,490,6,accent);
    SetDCBrushColor(dc,accent); SetDCPenColor(dc,focus==SLIDER?text:accent);
    Ellipse(dc,knob-10,480,knob+10,500);
    label(dc,30,554,360,14,400,muted,0,L"Windows   /   GlobalMemoryStatusEx");
    if(valid){
        swprintf(buf,120,L"%ls   \u200e%llud  %02lluh  %02llum",T("System uptime","זמן פעילות"),
            (unsigned long long)sample.uptime/86400,(unsigned long long)sample.uptime/3600%24,
            (unsigned long long)sample.uptime/60%60);
        label(dc,395,554,435,14,400,muted,DT_RIGHT,buf);
    }
}

// Draw a complete frame off-screen before copying it to the window.
static RECT viewport(const RECT *r) {
    double scale=fmin((double)r->right/WIDTH,(double)r->bottom/HEIGHT);
    int w=(int)round(WIDTH*scale), h=(int)round(HEIGHT*scale);
    int x=(r->right-w)/2, y=(r->bottom-h)/2;
    return (RECT){x,y,x+w,y+h};
}

static void paint(HWND window,HDC target) {
    RECT r;
    GetClientRect(window,&r);
    if(!r.right || !r.bottom) return;
    HDC dc=CreateCompatibleDC(target);
    HBITMAP bmp=CreateCompatibleBitmap(target,WIDTH*2,HEIGHT*2);
    if(dc && bmp){
        HGDIOBJ old=SelectObject(dc,bmp);
        SetMapMode(dc,MM_ANISOTROPIC);
        SetWindowExtEx(dc,WIDTH,HEIGHT,NULL);
        SetViewportExtEx(dc,WIDTH*2,HEIGHT*2,NULL);
        draw(dc);
        SetMapMode(dc,MM_TEXT);
        SetStretchBltMode(target,HALFTONE);
        SetBrushOrgEx(target,0,0,NULL);
        RECT view=viewport(&r);
        if(view.left || view.top){
            int saved=SaveDC(target);
            ExcludeClipRect(target,view.left,view.top,view.right,view.bottom);
            SetDCBrushColor(target,bg);
            FillRect(target,&r,GetStockObject(DC_BRUSH));
            RestoreDC(target,saved);
        }
        StretchBlt(target,view.left,view.top,view.right-view.left,view.bottom-view.top,dc,0,0,WIDTH*2,HEIGHT*2,SRCCOPY);
        SelectObject(dc,old);
    }
    if(bmp) DeleteObject(bmp);
    if(dc) DeleteDC(dc);
}

static void activate(HWND w,int id,int x) {
    if(id==LANG) hebrew=!hebrew;
    if(id==PAUSE){
        paused=!paused;
        if(!paused){tick(w);return;}
    }
    if(id==LESS) threshold--;
    if(id==MORE) threshold++;
    if(id==SLIDER) threshold=((x-436)*100+170)/340;
    if(threshold<0) threshold=0;
    if(threshold>100) threshold=100;
    refresh(w);
}

static POINT logical(HWND w,LPARAM lp) {
    RECT r; GetClientRect(w,&r);
    RECT v=viewport(&r);
    return (POINT){MulDiv(GET_X_LPARAM(lp)-v.left,WIDTH,v.right-v.left),
                   MulDiv(GET_Y_LPARAM(lp)-v.top,HEIGHT,v.bottom-v.top)};
}

static void restore(HWND w) {
    ShowWindow(w,SW_RESTORE);
    SetForegroundWindow(w);
}

static LRESULT CALLBACK dispatch(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(taskbarCreated && msg==taskbarCreated){
        trayPresent=Shell_NotifyIconW(NIM_ADD,&tray)!=0;
        if(!trayPresent) restore(w);
        return 0;
    }
    switch(msg){
    case WM_CREATE: {
        BOOL dark=TRUE;
        DwmSetWindowAttribute(w,20,&dark,sizeof dark);
        tray.cbSize=sizeof tray; tray.hWnd=w; tray.uID=1;
        tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP; tray.uCallbackMessage=TRAY;
        tray.hIcon=(HICON)GetClassLongPtrW(w,GCLP_HICON);
        tick(w);
        trayPresent=Shell_NotifyIconW(NIM_ADD,&tray)!=0;
        return SetTimer(w,1,1000,NULL)?0:-1;
    }
    case WM_TIMER: if(!paused) tick(w); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps); paint(w,dc); EndPaint(w,&ps); return 0;
    }
    case WM_PRINTCLIENT: paint(w,(HDC)wp); return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize=(POINT){656,494};return 0;
    case WM_SIZE:
        if(wp==SIZE_MINIMIZED && trayPresent) ShowWindow(w,SW_HIDE);
        return 0;
    case WM_DPICHANGED: {
        RECT *r=(RECT*)lp;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER);
        return 0;
    }
    case TRAY:
        if(lp==WM_LBUTTONUP){
            if(IsWindowVisible(w) && !IsIconic(w)) ShowWindow(w,SW_HIDE);
            else restore(w);
        }
        if(lp==WM_RBUTTONUP){
            POINT p; GetCursorPos(&p);
            HMENU menu=CreatePopupMenu();
            AppendMenuW(menu,MF_STRING,1,T("Open PulseWatch","פתיחת PulseWatch"));
            AppendMenuW(menu,MF_STRING,2,paused?T("Resume","המשך"):T("Pause","השהיה"));
            AppendMenuW(menu,MF_SEPARATOR,0,NULL);
            AppendMenuW(menu,MF_STRING,3,T("Exit","יציאה"));
            SetForegroundWindow(w);
            int action=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,w,NULL);
            DestroyMenu(menu);
            PostMessageW(w,WM_NULL,0,0);
            if(action==1) restore(w);
            if(action==2) activate(w,PAUSE,0);
            if(action==3) DestroyWindow(w);
        }
        return 0;
    case WM_LBUTTONDOWN: {
        POINT p=logical(w,lp);
        for(int i=0;i<NCONTROLS;i++) if(PtInRect(&controls[i],p)){
            focus=i;
            if(i==SLIDER){ dragging=true;SetCapture(w); }
            activate(w,i,p.x);
            break;
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if(dragging) activate(w,SLIDER,logical(w,lp).x);
        return 0;
    case WM_LBUTTONUP: if(dragging) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: dragging=false;return 0;
    case WM_KEYDOWN:
        if(wp==VK_TAB){
            focus=(focus+((GetKeyState(VK_SHIFT)&0x8000)?NCONTROLS-1:1))%NCONTROLS;
            InvalidateRect(w,NULL,FALSE);
        } else if(wp==VK_LEFT || wp==VK_DOWN) activate(w,LESS,0);
        else if(wp==VK_RIGHT || wp==VK_UP) activate(w,MORE,0);
        else if(wp==VK_HOME) activate(w,SLIDER,436);
        else if(wp==VK_END) activate(w,SLIDER,776);
        else if(wp=='L') activate(w,LANG,0);
        else if(wp=='P') activate(w,PAUSE,0);
        else if(wp==VK_SPACE || wp==VK_RETURN)
            activate(w,focus<0?PAUSE:focus,436+threshold*340/100);
        return 0;
    case WM_DESTROY:
        KillTimer(w,1);
        if(trayPresent) Shell_NotifyIconW(NIM_DELETE,&tray);
        if(meterIcon) DestroyIcon(meterIcon);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

int main(void) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HWND prior=FindWindowW(CLASS_NAME,NULL);
    if(prior){restore(prior);return 0;}
    hebrew=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_HEBREW;
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW cls={0};
    cls.hInstance=GetModuleHandleW(NULL);
    cls.hIcon=LoadIconW(cls.hInstance,MAKEINTRESOURCEW(101));
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW);
    cls.style=CS_HREDRAW|CS_VREDRAW;
    cls.lpszClassName=CLASS_NAME;
    cls.lpfnWndProc=dispatch;
    if(!RegisterClassW(&cls)) return 1;
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    double scale=fmin(GetDpiForSystem()/96.0,fmin((area.right-area.left-40)/860.0,(area.bottom-area.top-80)/606.0));
    RECT rect={0,0,(LONG)(WIDTH*scale),(LONG)(HEIGHT*scale)};
    AdjustWindowRectExForDpi(&rect,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForSystem());
    int width=rect.right-rect.left,height=rect.bottom-rect.top;
    HWND w=CreateWindowW(CLASS_NAME,L"PulseWatch",WS_OVERLAPPEDWINDOW,
        (area.left+area.right-width)/2,(area.top+area.bottom-height)/2,
        width,height,NULL,NULL,cls.hInstance,NULL);
    if(!w) return 1;
    ShowWindow(w,SW_SHOW);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
