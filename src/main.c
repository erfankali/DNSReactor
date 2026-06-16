#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* ---------- CONSTANTS ---------- */
#define BUTTON_BASE 1000
#define MAX_DNS 256
#define MAX_NAME 128
#define MAX_IP 32

#define BTN_W 260
#define BTN_H 30
#define BTN_SP 10

#define ID_ADD_DNS 9000
#define ID_RESET_DNS 9005
#define ID_SAVE    9001
#define ID_CANCEL  9002

#define ID_NAME    9101
#define ID_DNS1    9102
#define ID_DNS2    9103

#define WIN_W 500
#define TOP_MARGIN 60
#define MIN_HEIGHT 140
#define DELETE_BASE 2000
#define DEL_W 90

/* ---------- STRUCT ---------- */
typedef struct {
    char name[MAX_NAME];
    char d1[MAX_IP];
    char d2[MAX_IP];
} DNS;

/* ---------- GLOBALS ---------- */
DNS dns_list[MAX_DNS];
int dns_count = 0;

HWND g_main;
HINSTANCE g_inst;
char g_iface[256];
char g_dns_path[MAX_PATH];

/* ---------- UTILS ---------- */
void get_dns_file_path(void) {
    GetModuleFileNameA(NULL, g_dns_path, MAX_PATH);
    char *p = strrchr(g_dns_path, '\\');
    if (p) *(p + 1) = 0;
    strcat(g_dns_path, "dns_list.txt");
}

int is_admin(void) {
    return system("net session >nul 2>&1") == 0;
}

int get_active_interface(char *out, size_t sz) {
    FILE *fp = _popen(
        "powershell -Command \"Get-NetAdapter | "
        "Where {$_.Status -eq 'Up' -and $_.HardwareInterface} | "
        "Select -First 1 -ExpandProperty Name\"",
        "r"
    );
    if (!fp) return 0;
    fgets(out, (int)sz, fp);
    _pclose(fp);
    out[strcspn(out, "\r\n")] = 0;
    return strlen(out) > 0;
}

/* ---------- PROCESS ---------- */
void run_cmd(const char *cmd) {
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi = {0};
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    if (CreateProcessA(NULL, (LPSTR)cmd, NULL, NULL, FALSE,
        CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

void set_dns(const char *iface, const char *d1, const char *d2) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd),
        "powershell -Command \"Set-DnsClientServerAddress "
        "-InterfaceAlias '%s' -ServerAddresses '%s','%s'\"",
        iface, d1, d2);
    run_cmd(cmd);
}

/* ---------- RESET DNS ---------- */
void reset_dns(const char *iface)
{
    char cmd[512];
    snprintf(cmd, sizeof(cmd),
        "powershell -Command \"Set-DnsClientServerAddress -InterfaceAlias '%s' -ResetServerAddresses\"",
        iface);

    run_cmd(cmd);
}

/* ---------- VALIDATION ---------- */
int valid_ip(const char *ip) {
    int a,b,c,d;
    return sscanf(ip,"%d.%d.%d.%d",&a,&b,&c,&d)==4 &&
           a>=0&&a<=255 && b>=0&&b<=255 &&
           c>=0&&c<=255 && d>=0&&d<=255;
}

int valid_name_en(const char *s) {
    if (!*s) return 0;
    while (*s) {
        if (!( (*s>='A'&&*s<='Z') || (*s>='a'&&*s<='z') ||
               (*s>='0'&&*s<='9') || *s==' ' || *s=='_' || *s=='-' ))
            return 0;
        s++;
    }
    return 1;
}

/* ---------- FILE I/O ---------- */
void load_dns(void) {
    FILE *f = fopen(g_dns_path, "r");
    dns_count = 0;
    if (!f) return;

    char line[256];
    while (fgets(line,sizeof(line),f) && dns_count<MAX_DNS) {
        line[strcspn(line,"\r\n")] = 0;
        char *n=strtok(line,",");
        char *d1=strtok(NULL,",");
        char *d2=strtok(NULL,",");

        if (!n) continue;

        strncpy(dns_list[dns_count].name,n,MAX_NAME);
        if (d1) strncpy(dns_list[dns_count].d1,d1,MAX_IP);
        if (d2) strncpy(dns_list[dns_count].d2,d2,MAX_IP);

        dns_count++;
    }
    fclose(f);
}

void save_dns(const DNS *d) {
    FILE *f = fopen(g_dns_path,"a");
    if (!f) return;
    fprintf(f,"%s,%s,%s\n",d->name,d->d1,d->d2);
    fclose(f);
}

void delete_dns(int index)
{
    if(index < 0 || index >= dns_count)
        return;

    FILE *f = fopen(g_dns_path, "w");
    if(!f) return;

    for(int i = 0; i < dns_count; i++)
    {
        if(i == index) continue;

        fprintf(f,"%s,%s,%s\n",
            dns_list[i].name,
            dns_list[i].d1,
            dns_list[i].d2);
    }

    fclose(f);
}

/* ---------- UI ---------- */
void resize_main_window(void) {
    int height = TOP_MARGIN + dns_count * (BTN_H + BTN_SP) + BTN_SP + BTN_H + 10;
    if (height < MIN_HEIGHT) height = MIN_HEIGHT;

    SetWindowPos(g_main,NULL,0,0,WIN_W,height,SWP_NOMOVE|SWP_NOZORDER);
}

void refresh_buttons(void)
{
    for(int i=0;i<MAX_DNS;i++)
    {
        HWND h1 = GetDlgItem(g_main,BUTTON_BASE+i);
        if(h1) DestroyWindow(h1);

        HWND h2 = GetDlgItem(g_main,DELETE_BASE+i);
        if(h2) DestroyWindow(h2);
    }

    load_dns();

    int y = TOP_MARGIN;

    for(int i=0;i<dns_count;i++)
    {
        CreateWindowA(
            "BUTTON",
            dns_list[i].name,
            WS_CHILD|WS_VISIBLE,
            20,y,260,BTN_H,
            g_main,
            (HMENU)(INT_PTR)(BUTTON_BASE+i),
            g_inst,
            NULL);

        CreateWindowA(
            "BUTTON",
            "Delete",
            WS_CHILD|WS_VISIBLE,
            290,y,90,BTN_H,
            g_main,
            (HMENU)(INT_PTR)(DELETE_BASE+i),
            g_inst,
            NULL);

        y += BTN_H + BTN_SP;
    }

    resize_main_window();
}

/* ---------- ADD WINDOW ---------- */
LRESULT CALLBACK AddWndProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    if (m==WM_COMMAND && LOWORD(w)==ID_SAVE) {
        DNS d;
        GetWindowTextA(GetDlgItem(h,ID_NAME),d.name,MAX_NAME);
        GetWindowTextA(GetDlgItem(h,ID_DNS1),d.d1,MAX_IP);
        GetWindowTextA(GetDlgItem(h,ID_DNS2),d.d2,MAX_IP);

        if (!*d.name || !valid_name_en(d.name))
            return MessageBoxA(h,"Invalid Name","Error",0),0;
        if (!*d.d1 || !valid_ip(d.d1))
            return MessageBoxA(h,"Invalid DNS1","Error",0),0;
        if (*d.d2 && !valid_ip(d.d2))
            return MessageBoxA(h,"Invalid DNS2","Error",0),0;

        save_dns(&d);
        refresh_buttons();
        DestroyWindow(h);
    }

    if (m==WM_CLOSE)
        DestroyWindow(h);

    return DefWindowProcA(h,m,w,l);
}

void show_add_dns(void) {
    HWND w=CreateWindowExA(WS_EX_DLGMODALFRAME,
        "STATIC","Add DNS",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,
        500,300,300,220,
        g_main,NULL,g_inst,NULL);

    SetWindowLongPtrA(w,GWLP_WNDPROC,(LONG_PTR)AddWndProc);

    CreateWindowA("STATIC","Name:",WS_CHILD|WS_VISIBLE,20,20,60,20,w,0,g_inst,0);
    CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,90,20,170,20,w,(HMENU)ID_NAME,g_inst,0);

    CreateWindowA("STATIC","DNS 1:",WS_CHILD|WS_VISIBLE,20,60,60,20,w,0,g_inst,0);
    CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,90,60,170,20,w,(HMENU)ID_DNS1,g_inst,0);

    CreateWindowA("STATIC","DNS 2:",WS_CHILD|WS_VISIBLE,20,100,60,20,w,0,g_inst,0);
    CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER,90,100,170,20,w,(HMENU)ID_DNS2,g_inst,0);

    CreateWindowA("BUTTON","Save",WS_CHILD|WS_VISIBLE,50,150,80,30,w,(HMENU)ID_SAVE,g_inst,0);

    ShowWindow(w,SW_SHOW);
}

/* ---------- MAIN ---------- */
LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l)
{
    if (m == WM_COMMAND)
    {
        int id = LOWORD(w);

        if (id == ID_ADD_DNS)
        {
            show_add_dns();
            return 0;
        }

        if (id == ID_RESET_DNS)
        {
            reset_dns(g_iface);
            MessageBoxA(h,"DNS Reset to Default","OK",MB_OK);
            return 0;
        }

        if (id >= BUTTON_BASE && id < BUTTON_BASE + dns_count)
        {
            DNS *d = &dns_list[id - BUTTON_BASE];
            set_dns(g_iface, d->d1, d->d2);
            MessageBoxA(h,"DNS Applied","OK",MB_OK);
            return 0;
        }

        if (id >= DELETE_BASE && id < DELETE_BASE + dns_count)
        {
            int idx = id - DELETE_BASE;

            if (MessageBoxA(h,"Delete this DNS?","Confirm",
                MB_YESNO|MB_ICONQUESTION) == IDYES)
            {
                delete_dns(idx);
                refresh_buttons();
            }
            return 0;
        }
    }

    if (m == WM_DESTROY)
        PostQuitMessage(0);

    return DefWindowProcA(h,m,w,l);
}

/* ---------- ENTRY ---------- */
int WINAPI WinMain(HINSTANCE hInst,HINSTANCE,LPSTR,int n)
{
    g_inst=hInst;
    get_dns_file_path();

    if(!is_admin()) return 0;
    if(!get_active_interface(g_iface,sizeof(g_iface))) return 0;

    WNDCLASSA wc={0};
    wc.lpfnWndProc=WndProc;
    wc.hInstance=hInst;
    wc.lpszClassName="DNSChanger";
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);

    RegisterClassA(&wc);

    g_main=CreateWindowA("DNSChanger","DNS Changer",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,
        400,200,WIN_W,MIN_HEIGHT,
        NULL,NULL,hInst,NULL);

    CreateWindowA("BUTTON","Add DNS",
        WS_CHILD|WS_VISIBLE,
        20,20,100,30,
        g_main,(HMENU)ID_ADD_DNS,hInst,NULL);

    /* NEW BUTTON */
    CreateWindowA("BUTTON","Reset DNS",
        WS_CHILD|WS_VISIBLE,
        140,20,120,30,
        g_main,(HMENU)ID_RESET_DNS,hInst,NULL);

    refresh_buttons();
    ShowWindow(g_main,n);

    MSG msg;
    while (GetMessage(&msg,NULL,0,0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
