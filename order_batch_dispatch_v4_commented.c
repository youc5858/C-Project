// 停用 MSVC 對部分傳統 C 函式的安全性警告。
#define _CRT_SECURE_NO_WARNINGS
// 啟用 Unicode 版本的 Windows API。
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
// 引入 Windows API、控制項、檔案對話框及 C 標準函式庫。
#include <windows.h>
#include <stdarg.h>
#include <limits.h>
#include <commctrl.h>
#include <commdlg.h>
#include <wchar.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

// 指定連結時需要使用的 Windows 函式庫。
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")

// 設定客戶、訂單、車輛、紀錄的最大筆數及字串容量。
#define MAX_CUSTOMERS 200
#define MAX_ORDERS    500 // 最大訂單筆數
#define MAX_VEHICLES  100 // 最大車輛筆數
#define MAX_RECORDS   1000 // 最大配送紀錄筆數
#define MAX_LEN       64 // 字串緩衝區容量（位元組）

/* 控制項 ID */
enum {
    ID_NAV_ORDERS = 101,
    ID_NAV_VEHICLES,
    ID_NAV_DISPATCH,
    ID_NAV_ANALYTICS,
    ID_NAV_TIMES,
    ID_BTN_EDIT_CUST = 601, ID_BTN_DELETE_CUST, ID_BTN_IMPORT_CUST,
    ID_BTN_FIND_ORDER, ID_BTN_FIND_CUST, ID_BTN_FIND_VEH, ID_LIST_TIMES, ID_BTN_FIND_TIME,
    ID_BTN_EDIT_TIME, ID_LBL_FILTER, ID_LBL_CUSTOMERS, ID_LBL_TIMES,
    ID_LIST_DISPATCH_ORD, ID_LIST_DISPATCH_VEH, ID_BTN_MAINT_CONFIG, ID_BTN_AUTO_DISPATCH, ID_BTN_DEPART, ID_BTN_DELETE_ORD,

    /* 客戶與訂單區 */
    ID_BTN_ADD_CUST = 201,
    ID_BTN_ADD_ORD,
    ID_BTN_EDIT_ORD,
    ID_BTN_CANCEL_ORD,
    ID_BTN_ORD_STATUS,
    ID_CMB_ORD_FILTER,
    ID_LIST_ORDERS,
    ID_LIST_CUSTOMERS,

    /* 車輛與人員區 */
    ID_BTN_ADD_VEH = 301,
    ID_BTN_EDIT_VEH,
    ID_BTN_ASSIGN_DRV,
    ID_BTN_VEH_STATUS,
    ID_CHK_ONLY_AVAIL,
    ID_LIST_VEHICLES,

    /* 分配與智慧排程區 */
    ID_BTN_MANUAL_ASSIGN = 401,
    ID_BTN_UNASSIGN_ORD,
    ID_CMB_STRATEGY,
    ID_BTN_SMART_DISPATCH,
    ID_BTN_MANIFEST,
    ID_BTN_COMPLETE_ORD,
    ID_TXT_LOG,

    /* 效率分析區 */
    ID_BTN_REFRESH_STATS = 501,
    ID_TXT_STATS,
    ID_LIST_RECORDS
};

// 訂單狀態列舉，供狀態判斷與介面顯示使用。
typedef enum {
    ORD_PENDING = 0, // 待配送
    ORD_DELIVERING = 1, // 配送中
    ORD_DELIVERED = 2, // 已送達
    ORD_FAILED = 3, // 配送失敗
    ORD_CANCELLED = 4, // 已取消
    ORD_STAGED = 5 // 已指派、等待出發
} OrderStatus;

// 車輛狀態列舉。
typedef enum {
    VEH_AVAILABLE = 0, // 可用
    VEH_BUSY = 1, // 忙碌或配送中
    VEH_MAINTENANCE = 2 // 維修中
} VehicleStatus;

// 最早版本的客戶資料結構，供舊檔案相容使用。
typedef struct {
    char id[MAX_LEN]; // 客戶編號
    char name[MAX_LEN]; // 客戶姓名
    char region[MAX_LEN]; // 出貨縣市
    char address[MAX_LEN]; // 出貨詳細地址
    int active; // 資料是否有效
} CustomerLegacy;
// 第一版含送達縣市的客戶資料結構。
typedef struct { char id[MAX_LEN], name[MAX_LEN], region[MAX_LEN], address[MAX_LEN]; int active; char destination[MAX_LEN]; } CustomerV1;
// 目前版本的客戶資料，包含出貨與送達詳細地址。
typedef struct { char id[MAX_LEN], name[MAX_LEN], region[MAX_LEN], address[MAX_LEN]; int active; char destination[MAX_LEN], destination_address[MAX_LEN]; } Customer;

// 訂單資料結構，保存貨品、重量、期限、優先度及指派資訊。
typedef struct {
    char order_id[MAX_LEN]; // 訂單編號
    char customer_id[MAX_LEN]; // 對應客戶編號
    char cargo_type[MAX_LEN]; // 貨物種類
    double weight; // 貨物重量（kg）
    double distance; // 配送距離（km）
    int deadline_hours; // 配送期限（小時）
    int elapsed_hours; // 已耗時間（整數小時）
    int priority; /* 1=最高 ~ 5=最低 */
    OrderStatus status; // 目前訂單狀態
    char assigned_vehicle_id[MAX_LEN]; // 指派車輛編號
    int active; // 資料是否有效
} Order;

// 車輛資料結構，保存車況、載重、位置、人員與累計統計。
typedef struct {
    char vehicle_id[MAX_LEN]; // 車輛編號
    char vehicle_type[MAX_LEN]; // 車輛類型
    double max_load; // 最大載重（kg）
    double current_load; // 目前載重（kg）
    char region[MAX_LEN]; // 車輛目前所在縣市
    char driver_name[MAX_LEN]; // 配送人員姓名
    VehicleStatus status; // 車輛狀態
    int total_trips; // 累計配送趟次
    double total_loaded_weight; // 累計載重重量
    int active; // 資料是否有效
} Vehicle;

// 配送歷史紀錄結構，用於結算及效率分析。
typedef struct {
    char record_id[MAX_LEN]; // 歷史紀錄編號
    char order_id[MAX_LEN]; // 對應訂單編號
    char vehicle_id[MAX_LEN]; // 配送車輛編號
    char driver_name[MAX_LEN]; // 配送人員
    double weight; // 貨物重量
    double distance; // 配送距離
    int delivery_hours; // 配送耗時（小時）
    int deadline_hours; // 訂單期限（小時）
    int success; // 配送是否成功
    int on_time; // 是否準時
    time_t timestamp; // 紀錄建立時間
} DeliveryRecord;

/* 全域資料 */
static Customer g_customers[MAX_CUSTOMERS]; // 客戶資料陣列
static int g_customer_count = 0; // 目前客戶筆數

static Order g_orders[MAX_ORDERS]; // 訂單資料陣列
static int g_order_count = 0; // 目前訂單筆數

static Vehicle g_vehicles[MAX_VEHICLES]; // 車輛資料陣列
static int g_vehicle_count = 0; // 目前車輛筆數

static DeliveryRecord g_records[MAX_RECORDS]; // 配送紀錄陣列
static int g_record_count = 0; // 目前配送紀錄筆數

/* GUI 狀態與控制項 Handles */
static HINSTANCE g_hInst = NULL; // 應用程式執行個體控制代碼
static HWND g_hMainWnd = NULL; // 主視窗控制代碼
static HFONT g_hFontUI = NULL; // 一般介面字型
static HFONT g_hFontBold = NULL; // 粗體介面字型
static HFONT g_hFontMono = NULL; // 等寬字型
static HBRUSH g_hBrushBg = NULL; // 背景筆刷
static HBRUSH g_hBrushCard = NULL; // 卡片背景筆刷
static int g_current_tab = 0; /* 0:訂單/客戶, 1:車輛/人員, 2:分配/排程, 3:效率/異常 */

static HWND g_navButtons[5] = {0}; // 五個導覽按鈕
static HWND g_pageCtrls[64] = {0}; // 各頁面控制項陣列
static int g_pageCtrlCount = 0; // 已登記控制項數量
/* 時間資料獨立儲存，維持舊版 orders.dat 的結構。 */
typedef struct { char id[MAX_LEN]; time_t placed, dispatched, arrived; int notified; } OrderTimes;
static OrderTimes g_times[MAX_ORDERS]; // 各筆訂單時間資料
static int g_overdue_count = 0; // 逾期訂單數量
/* 保養設定獨立儲存，不改動 vehicles.dat 結構。 */
typedef struct { char id[MAX_LEN]; int base_trips; time_t serviced; } MaintenanceBase;
static MaintenanceBase g_maintenance[MAX_VEHICLES]; // 各車輛保養基準資料
static int g_maint_trips=0, g_maint_hours=0, g_auto_dispatch=0; // 保養趟次、時間門檻及自動分配開關
// 每次集貨後的等待秒數。
#define BATCH_WAIT_SECONDS 60
// 各車輛開始等待集貨的時間。
static time_t g_batch_since[MAX_VEHICLES];
// 各批次是否已計入車輛趟次。
static int g_batch_counted[MAX_VEHICLES];
// 各車輛批次記錄的目的地。
static char g_batch_destination[MAX_VEHICLES][MAX_LEN];
static void depart_batches(int force);
static void save_maintenance(void);
static void load_maintenance(void);
static int check_maintenance(void);
static void action_smart_dispatch(int automatic);
static void automation_tick(void);
static time_t g_cancelled_at[MAX_ORDERS]; // 各訂單取消時間
static time_t g_last_close, g_opened_at; // 上次關閉及本次開啟時間
static int selected_id(int target,char *id);
static int require_selection(int target,char *id);


static void action_cancel_order(void);
static void action_delete_order(void);
static void action_complete_order(void);
static void complete_selected_order(const char *id,int preset);
static void update_alert_button(void);
static void format_elapsed(int i,char *buf,size_t cap);
// 各表格排序欄位與升降冪設定。
static int g_sort_col[5] = {0,-1,-1,-1,0};
static int g_sort_desc[5] = {0};
static int g_search_target = 0;
// 各表格的搜尋欄位、比對模式及搜尋文字。
static int g_find_col[5]={0},g_find_mode[5]={0};
static char g_find_text[5][MAX_LEN];
// 搜尋及排序功能對應的表格控制項與欄數。
static const int g_list_ids[5] = {ID_LIST_ORDERS, ID_LIST_CUSTOMERS, ID_LIST_VEHICLES, ID_LIST_RECORDS, ID_LIST_TIMES};
static const int g_list_cols[5] = {10,6,9,8,7};
// 各表格的中文欄位名稱。
static const wchar_t *g_column_names[5][10] = {
    {L"訂單編號",L"客戶編號",L"出貨縣市",L"貨品",L"重量",L"距離",L"已耗/期限",L"優先度",L"狀態",L"指派車輛"},
    {L"客戶編號",L"客戶姓名",L"出貨縣市",L"出貨詳細地址",L"送達縣市",L"送達詳細地址"},
    {L"車輛編號",L"車輛類型",L"目前所在縣市",L"配送人員",L"目前/最大載重",L"車輛狀態",L"累計趟次",L"保養後趟次",L"保養後小時"},
    {L"紀錄編號",L"訂單編號",L"車輛編號",L"人員",L"重量",L"耗時/期限",L"結果",L"準時"},
    {L"訂單編號",L"下訂時間",L"派送時間",L"送達時間",L"配送期限",L"已耗時間",L"狀態"}
};
static void save_times(void);
static void load_times(void);
static void update_elapsed(void);
static int is_overdue(int i);
static void refresh_times_panel(void);
static void apply_sort(int target);
static void check_overdue(void);
static void layout_pages(void);


/* 對話框輸入暫存 */
typedef struct {
    int mode; /* 1:新增客戶, 2:新增訂單, 3:修改訂單, 4:新增車輛, 5:修改車輛, 6:指派司機, 7:手動指派, 8:結算訂單, 9:改訂單狀態, 10:改車輛狀態 */
    char f1[MAX_LEN];
    char f2[MAX_LEN];
    char f3[MAX_LEN];
    char f4[MAX_LEN];
    char f5[MAX_LEN];
    char f6[MAX_LEN];
    int cancelled;
} DialogInput;

/* 前置宣告 */
void save_all_data(void);
void load_all_data(void);
void sync_data_consistency(void);
void refresh_current_view(void);
static void switch_tab(int tab_idx);
static void append_log(const char *msg);
int find_customer_index(const char *id);
int find_order_index(const char *id);
int find_vehicle_index(const char *id);
static int can_assign_order_to_vehicle(int o_idx, int v_idx, char *err_buf, size_t err_sz);

/* 字串轉換輔助（UTF-8 <-> UTF-16） */
// 將 UTF-8 字串轉成 Windows 使用的 UTF-16 寬字元字串
static void utf8_to_wide(const char *src, wchar_t *dst, int dst_chars) {
    if (!src || dst_chars <= 0) {
        if (dst && dst_chars > 0) dst[0] = L'\0';
        return;
    }
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, -1, dst, dst_chars)) dst[0] = L'\0';
}

// 將 UTF-16 寬字元字串轉回 UTF-8
static void wide_to_utf8(const wchar_t *src, char *dst, int dst_bytes) {
    if (!src || dst_bytes <= 0) {
        if (dst && dst_bytes > 0) dst[0] = '\0';
        return;
    }
    if (!WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, dst_bytes, NULL, NULL)) dst[0]=0;
}

// 轉換文字編碼並設定視窗控制項的文字
static void set_wnd_text_utf8(HWND hWnd, const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    wchar_t *wbuf = n > 0 ? malloc((size_t)n * sizeof(wchar_t)) : NULL;
    if (wbuf) { utf8_to_wide(text, wbuf, n); SetWindowTextW(hWnd, wbuf); free(wbuf); }
}

// 讀取控制項文字並轉成 UTF-8，檢查緩衝區容量
static int get_wnd_text_utf8(HWND hWnd, char *buf, int buf_sz) {
    wchar_t wbuf[512];
    GetWindowTextW(hWnd, wbuf, 512);
    if (GetWindowTextLengthW(hWnd) >= 512) return 0;
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wbuf, -1, buf, buf_sz, NULL, NULL) != 0;
}

// 轉換訊息與標題後顯示 Windows 訊息視窗
static int msgbox_utf8(HWND hOwner, const char *text, const char *title, UINT flags) {
    wchar_t wtext[1024], wtitle[256];
    utf8_to_wide(text, wtext, 1024);
    utf8_to_wide(title, wtitle, 256);
    return MessageBoxW(hOwner, wtext, wtitle, flags);
}

// 將訂單狀態列舉值轉換為中文文字
static const char* order_status_str(OrderStatus s) {
    switch (s) {
        case ORD_PENDING:    return "待配送";
        case ORD_DELIVERING: return "配送中";
        case ORD_DELIVERED:  return "已送達";
        case ORD_FAILED:     return "配送失敗";
        case ORD_CANCELLED: return "已取消";
        case ORD_STAGED: return "已指派，待出發";
        default:             return "未知";
    }
}

// 將車輛狀態列舉值轉換為中文文字
static const char* vehicle_status_str(VehicleStatus s) {
    switch (s) {
        case VEH_AVAILABLE:   return "可用";
        case VEH_BUSY:        return "配送中";
        case VEH_MAINTENANCE: return "維修中";
        default:              return "未知";
    }
}

/* 取得 .exe 同層目錄檔案路徑 */
// 組合執行檔所在目錄與資料檔名稱
static void build_exe_file_path(const char *filename,wchar_t *out_path,size_t chars) {
    wchar_t exe_path[MAX_PATH],name[MAX_PATH];
    utf8_to_wide(filename,name,MAX_PATH);
    DWORD len=GetModuleFileNameW(NULL,exe_path,MAX_PATH);
    if(len>0 && len<MAX_PATH) {
        wchar_t *slash=wcsrchr(exe_path,L'\\');
        if(slash) {*(slash+1)=0; if(wcslen(exe_path)+wcslen(name)<chars){wcscpy(out_path,exe_path);wcscat(out_path,name);return;}}
    }
    if(wcslen(name)<chars)wcscpy(out_path,name);else out_path[0]=0;
}

/* =========================================================
 * 6. 檔案儲存、載入與關聯一致性維護
 * ========================================================= */
typedef struct { char id[MAX_LEN]; time_t cancelled; } CancelClock;
// 儲存程式關閉時間與各訂單取消時間
static void save_clock(void) {
    wchar_t path[MAX_PATH];
    build_exe_file_path("order_clock.dat",path,MAX_PATH);
    FILE *fp=_wfopen(path,L"wb");
    if(!fp)return;
    // 先寫入上次關閉時間，再逐筆保存取消時間。
    fwrite(&g_last_close,sizeof(time_t),1,fp);
    for(int i=0;i<g_order_count;i++){
        CancelClock c={0};strcpy(c.id,g_orders[i].order_id);c.cancelled=g_cancelled_at[i];
        fwrite(&c,sizeof(c),1,fp);
    }
    fclose(fp);
}
// 載入關閉時間及取消時間，依訂單編號核對資料
static void load_clock(void) {
    wchar_t path[MAX_PATH];build_exe_file_path("order_clock.dat",path,MAX_PATH);
    g_opened_at=time(NULL);g_last_close=0;
    memset(g_cancelled_at,0,sizeof(g_cancelled_at));
    FILE *fp=_wfopen(path,L"rb");
    if(fp){
        if(fread(&g_last_close,sizeof(time_t),1,fp)!=1)g_last_close=0;
        CancelClock c;
        for(int i=0;i<g_order_count && fread(&c,sizeof(c),1,fp)==1;i++){
            c.id[MAX_LEN-1]=0;
            if(!strcmp(c.id,g_orders[i].order_id))g_cancelled_at[i]=c.cancelled;
        }
        fclose(fp);
    }
    /* Absolute placed time includes both running time and the closed interval.
       Do not add the closed interval again. */
}
// 將訂單時間陣列寫入二進位檔案
static void save_times(void) {
    wchar_t path[MAX_PATH];
    build_exe_file_path("order_times.dat", path, sizeof(path)/sizeof(path[0]));
    FILE *fp = _wfopen(path, L"wb");
    if (fp) { fwrite(g_times, sizeof(OrderTimes), (size_t)g_order_count, fp); fclose(fp); }
}
// 載入訂單時間並補足舊版資料缺少的下訂時間
static void load_times(void) {
    wchar_t path[MAX_PATH];
    build_exe_file_path("order_times.dat", path, sizeof(path)/sizeof(path[0]));
    memset(g_times, 0, sizeof(g_times));
    FILE *fp = _wfopen(path, L"rb");
    if (fp) { size_t count=fread(g_times, sizeof(OrderTimes), (size_t)g_order_count, fp); fclose(fp); if(count<(size_t)g_order_count) memset(g_times+count,0,((size_t)g_order_count-count)*sizeof(OrderTimes)); }
    // 核對時間資料與訂單編號，避免錯誤對應。
    for (int i=0; i<g_order_count; ++i) {
        g_times[i].id[MAX_LEN-1]=0;
        if (strcmp(g_times[i].id,g_orders[i].order_id)) memset(&g_times[i],0,sizeof(g_times[i]));
        strcpy(g_times[i].id,g_orders[i].order_id);
        /* 舊訂單沒有實際時間，未完成者依累積耗時推估起點。 */
        if (!g_times[i].placed && g_orders[i].active && g_orders[i].status != ORD_DELIVERED && g_orders[i].status != ORD_CANCELLED)
            g_times[i].placed = time(NULL) - (time_t)g_orders[i].elapsed_hours * 3600;
    }
}
// 依訂單狀態選擇結束時間，計算精確已耗小時數
static double elapsed_exact(int i) {
    if (g_times[i].placed) {
        // 已送達採送達時間，已取消採取消時間，其餘採目前時間。
        time_t end = g_orders[i].status==ORD_DELIVERED ? g_times[i].arrived : g_orders[i].status==ORD_CANCELLED ? g_cancelled_at[i] : time(NULL);
        if(end) { double h=difftime(end,g_times[i].placed)/3600.0; return h>0?h:0; }
    }
    return g_orders[i].elapsed_hours;
}
// 更新有效訂單的整數已耗小時數
static void update_elapsed(void) {
    for(int i=0;i<g_order_count;i++) if(g_orders[i].active) {
        double h=elapsed_exact(i);
        if(h>=0 && h<=INT_MAX) g_orders[i].elapsed_hours=(int)h;
    }
}
// 將已耗時間格式化為時:分:秒
static void format_elapsed(int i,char *buf,size_t cap) {
    double seconds=elapsed_exact(i)*3600.0;
    long long n=(long long)(seconds+0.0001);
    snprintf(buf,cap,"%lld:%02lld:%02lld",n/3600,(n/60)%60,n%60);
}
// 判斷有效且未送達、未取消的訂單是否逾期
static int is_overdue(int i) {
    return i>=0 && i<g_order_count && g_orders[i].active && g_orders[i].status!=ORD_DELIVERED && g_orders[i].status!=ORD_CANCELLED && (g_times[i].notified || elapsed_exact(i)>=(double)g_orders[i].deadline_hours);
}
// 將時間戳記轉為本地日期時間文字
static void format_time_value(time_t t, char *buf, size_t cap) {
    struct tm *lt=t?localtime(&t):NULL;
    if(!lt || !strftime(buf,cap,"%Y-%m-%d %H:%M:%S",lt)) snprintf(buf,cap,"未記錄");
}
// 解析輸入日期時間並檢查日期與時間是否合法
static int parse_time_value(const char *s, time_t *out) {
    // 準備日期時間各部分及轉換用結構。
    int y,m,d,h,mi,sec=0; char extra; struct tm t={0};
    if(!s[0]) { *out=0; return 1; }
    int n=sscanf(s,"%d-%d-%d %d:%d:%d %c",&y,&m,&d,&h,&mi,&sec,&extra);
    if(n!=6 && !(n==5 && sscanf(s,"%d-%d-%d %d:%d %c",&y,&m,&d,&h,&mi,&extra)==5)) return 0;
    if(y<1970||y>2099||m<1||m>12||d<1||d>31||h<0||h>23||mi<0||mi>59||sec<0||sec>59) return 0;
    // tm 結構的年份以 1900 為基準，月份從 0 開始。
    t.tm_year=y-1900;t.tm_mon=m-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=mi;t.tm_sec=sec;t.tm_isdst=-1;
    time_t v=mktime(&t);
    if(v==(time_t)-1||t.tm_year!=y-1900||t.tm_mon!=m-1||t.tm_mday!=d||t.tm_hour!=h||t.tm_min!=mi) return 0;
    *out=v;return 1;
}
// 儲存各車輛的集貨時間、計趟狀態及目的地
static void save_batch_state(void) {
    wchar_t path[MAX_PATH]; build_exe_file_path("dispatch_batches.dat",path,MAX_PATH);
    FILE *fp=_wfopen(path,L"wb"); if(!fp)return;
    fwrite(g_batch_since,sizeof(time_t),MAX_VEHICLES,fp);
    fwrite(g_batch_counted,sizeof(int),MAX_VEHICLES,fp);
    fwrite(g_batch_destination,sizeof(g_batch_destination[0]),MAX_VEHICLES,fp); fclose(fp);
}
// 載入集貨批次資料，讀取失敗時清除相關陣列
static void load_batch_state(void) {
    wchar_t path[MAX_PATH]; build_exe_file_path("dispatch_batches.dat",path,MAX_PATH);
    FILE *fp=_wfopen(path,L"rb");
    if(fp){if(fread(g_batch_since,sizeof(time_t),MAX_VEHICLES,fp)!=MAX_VEHICLES || fread(g_batch_counted,sizeof(int),MAX_VEHICLES,fp)!=MAX_VEHICLES){memset(g_batch_since,0,sizeof(g_batch_since));memset(g_batch_counted,0,sizeof(g_batch_counted));}else if(fread(g_batch_destination,sizeof(g_batch_destination[0]),MAX_VEHICLES,fp)!=MAX_VEHICLES)memset(g_batch_destination,0,sizeof(g_batch_destination));fclose(fp);}
}
// 儲存保養門檻、自動分配設定及車輛保養基準
static void save_maintenance(void) {
    wchar_t path[MAX_PATH]; build_exe_file_path("maintenance.dat",path,MAX_PATH);
    FILE *fp=_wfopen(path,L"wb"); if(!fp)return;
    int settings[3]={g_maint_trips,g_maint_hours,g_auto_dispatch};
    fwrite(settings,sizeof(int),3,fp); fwrite(g_maintenance,sizeof(MaintenanceBase),MAX_VEHICLES,fp); fclose(fp);
}
// 以目前趟次與時間重新建立車輛保養基準
static void reset_maintenance(int v) {
    strcpy(g_maintenance[v].id,g_vehicles[v].vehicle_id);
    g_maintenance[v].base_trips=g_vehicles[v].total_trips;
    g_maintenance[v].serviced=time(NULL);
}
// 載入保養設定並核對車輛編號
static void load_maintenance(void) {
    wchar_t path[MAX_PATH]; build_exe_file_path("maintenance.dat",path,MAX_PATH);
    FILE *fp=_wfopen(path,L"rb"); int settings[3]={0};
    if(fp){ if(fread(settings,sizeof(int),3,fp)==3 && fread(g_maintenance,sizeof(MaintenanceBase),MAX_VEHICLES,fp)==MAX_VEHICLES){
        g_maint_trips=settings[0]>=0?settings[0]:0; g_maint_hours=settings[1]>=0?settings[1]:0; g_auto_dispatch=settings[2]==1;
    } else memset(g_maintenance,0,sizeof(g_maintenance)); fclose(fp); }
    for(int v=0;v<g_vehicle_count;v++){g_maintenance[v].id[MAX_LEN-1]=0;
        if(strcmp(g_maintenance[v].id,g_vehicles[v].vehicle_id)||!g_maintenance[v].serviced){reset_maintenance(v);g_maintenance[v].base_trips=0;}}
}
// 判斷是否達到已啟用的趟次或時間保養門檻
static int maintenance_due(int v) {
    return (g_maint_trips>0 && g_vehicles[v].total_trips-g_maintenance[v].base_trips>=g_maint_trips) ||
        (g_maint_hours>0 && difftime(time(NULL),g_maintenance[v].serviced)>=3600.0*g_maint_hours);
}
// 檢查可用車輛是否應轉為維修中並記錄訊息
static int check_maintenance(void) {
    int changed=0;
    for(int v=0;v<g_vehicle_count;v++) if(g_vehicles[v].active && g_vehicles[v].status==VEH_AVAILABLE && maintenance_due(v)) {
        g_vehicles[v].status=VEH_MAINTENANCE; changed=1;
        char line[256]; snprintf(line,sizeof(line),"[自動保養] 車輛 %s 已達趟次或時間門檻，轉為維修中。",g_vehicles[v].vehicle_id); append_log(line);
    }
    return changed;
}
// 同步時間資料並將所有主要資料及設定寫入檔案
void save_all_data(void) {
    save_maintenance();
    save_batch_state();
    update_elapsed();
    save_times();
    save_clock();
    wchar_t path[MAX_PATH];
    FILE *fp;

    build_exe_file_path("customers.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"wb");
    if (fp) {
        fwrite(&g_customer_count, sizeof(int), 1, fp);
        fwrite(g_customers, sizeof(Customer), (size_t)g_customer_count, fp);
        fclose(fp);
    }

    build_exe_file_path("orders.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"wb");
    if (fp) {
        fwrite(&g_order_count, sizeof(int), 1, fp);
        fwrite(g_orders, sizeof(Order), (size_t)g_order_count, fp);
        fclose(fp);
    }

    build_exe_file_path("vehicles.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"wb");
    if (fp) {
        fwrite(&g_vehicle_count, sizeof(int), 1, fp);
        fwrite(g_vehicles, sizeof(Vehicle), (size_t)g_vehicle_count, fp);
        fclose(fp);
    }

    build_exe_file_path("records.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"wb");
    if (fp) {
        fwrite(&g_record_count, sizeof(int), 1, fp);
        fwrite(g_records, sizeof(DeliveryRecord), (size_t)g_record_count, fp);
        fclose(fp);
    }
}

// 載入各類資料檔，檢查筆數並相容舊版客戶結構
void load_all_data(void) {
    wchar_t path[MAX_PATH];
    FILE *fp;

    g_customer_count = 0;
    g_order_count = 0;
    g_vehicle_count = 0;
    g_record_count = 0;

    build_exe_file_path("customers.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"rb");
    if (fp) {
        if (fread(&g_customer_count, sizeof(int), 1, fp) == 1 &&
            g_customer_count >= 0 && g_customer_count <= MAX_CUSTOMERS) {
            // 依檔案剩餘大小判斷客戶資料結構版本。
            long start=ftell(fp); fseek(fp,0,SEEK_END); long bytes=ftell(fp)-start; fseek(fp,start,SEEK_SET);
            if(bytes==(long)(sizeof(CustomerLegacy)*g_customer_count)) {
                for(int i=0;i<g_customer_count;i++){ CustomerLegacy old; if(fread(&old,sizeof(old),1,fp)!=1){g_customer_count=0;break;} memset(&g_customers[i],0,sizeof(Customer)); memcpy(&g_customers[i],&old,sizeof(old)); }
            } else if(bytes==(long)(sizeof(CustomerV1)*g_customer_count)) {
                for(int i=0;i<g_customer_count;i++){ CustomerV1 old; if(fread(&old,sizeof(old),1,fp)!=1){g_customer_count=0;break;} memset(&g_customers[i],0,sizeof(Customer)); memcpy(&g_customers[i],&old,sizeof(old)); }
            } else if(bytes!=(long)(sizeof(Customer)*g_customer_count) || fread(g_customers,sizeof(Customer),(size_t)g_customer_count,fp)!=(size_t)g_customer_count) g_customer_count=0;
        } else {
            g_customer_count = 0;
        }
        fclose(fp);
    }

    build_exe_file_path("orders.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"rb");
    if (fp) {
        if (fread(&g_order_count, sizeof(int), 1, fp) == 1 &&
            g_order_count >= 0 && g_order_count <= MAX_ORDERS) {
            if (fread(g_orders, sizeof(Order), (size_t)g_order_count, fp) != (size_t)g_order_count) g_order_count = 0;
        } else {
            g_order_count = 0;
        }
        fclose(fp);
    }

    build_exe_file_path("vehicles.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"rb");
    if (fp) {
        if (fread(&g_vehicle_count, sizeof(int), 1, fp) == 1 &&
            g_vehicle_count >= 0 && g_vehicle_count <= MAX_VEHICLES) {
            if (fread(g_vehicles, sizeof(Vehicle), (size_t)g_vehicle_count, fp) != (size_t)g_vehicle_count) g_vehicle_count = 0;
        } else {
            g_vehicle_count = 0;
        }
        fclose(fp);
    }

    build_exe_file_path("records.dat", path, sizeof(path)/sizeof(path[0]));
    fp = _wfopen(path, L"rb");
    if (fp) {
        if (fread(&g_record_count, sizeof(int), 1, fp) == 1 &&
            g_record_count >= 0 && g_record_count <= MAX_RECORDS) {
            if (fread(g_records, sizeof(DeliveryRecord), (size_t)g_record_count, fp) != (size_t)g_record_count) g_record_count = 0;
        } else {
            g_record_count = 0;
        }
        fclose(fp);
    }

    // 載入獨立儲存的時間、保養及批次資料後重新同步。
    load_times();
    load_clock();
    load_maintenance();
    load_batch_state();
    update_elapsed();
    sync_data_consistency();
}

// 依客戶編號搜尋有效客戶，找不到回傳 -1
int find_customer_index(const char *id) {
    for (int i = 0; i < g_customer_count; i++) {
        if (g_customers[i].active && strcmp(g_customers[i].id, id) == 0) return i;
    }
    return -1;
}

// 依訂單編號搜尋有效訂單，找不到回傳 -1
int find_order_index(const char *id) {
    for (int i = 0; i < g_order_count; i++) {
        if (g_orders[i].active && strcmp(g_orders[i].order_id, id) == 0) return i;
    }
    return -1;
}

// 依車輛編號搜尋有效車輛，找不到回傳 -1
int find_vehicle_index(const char *id) {
    for (int i = 0; i < g_vehicle_count; i++) {
        if (g_vehicles[i].active && strcmp(g_vehicles[i].vehicle_id, id) == 0) return i;
    }
    return -1;
}

// 同步訂單指派關係、車輛載重、狀態及批次資料
void sync_data_consistency(void) {
    // 先清理無效或已結束訂單的車輛指派。
    for (int o = 0; o < g_order_count; o++) {
        if (!g_orders[o].active) continue;
        if (g_orders[o].status == ORD_DELIVERED || g_orders[o].status == ORD_FAILED || g_orders[o].status == ORD_CANCELLED || find_vehicle_index(g_orders[o].assigned_vehicle_id) < 0) {
            g_orders[o].assigned_vehicle_id[0] = 0;
            if (g_orders[o].status == ORD_DELIVERING || g_orders[o].status == ORD_STAGED) g_orders[o].status = ORD_PENDING;
        }
    }
    // 逐輛車重新累計尚未結束的指派訂單。
    for (int v = 0; v < g_vehicle_count; v++) {
        if (!g_vehicles[v].active) continue;
        double load = 0.0;
        int active_cnt = 0;

        for (int o = 0; o < g_order_count; o++) {
            if (!g_orders[o].active) continue;
            if (g_orders[o].assigned_vehicle_id[0] != '\0') {
                if (find_vehicle_index(g_orders[o].assigned_vehicle_id) == -1) {
                    g_orders[o].assigned_vehicle_id[0] = '\0';
                    if (g_orders[o].status == ORD_DELIVERING || g_orders[o].status == ORD_STAGED) {
                        g_orders[o].status = ORD_PENDING;
                    }
                }
            }
            if (strcmp(g_orders[o].assigned_vehicle_id, g_vehicles[v].vehicle_id) == 0 &&
                (g_orders[o].status == ORD_PENDING || g_orders[o].status == ORD_DELIVERING || g_orders[o].status == ORD_STAGED)) {
                load += g_orders[o].weight;
                active_cnt++;
            }
        }
        // 以重新統計的重量覆蓋目前載重。
        g_vehicles[v].current_load = load;
        if(!active_cnt){
            if(g_batch_destination[v][0])strcpy(g_vehicles[v].region,g_batch_destination[v]);
            g_batch_destination[v][0]=0;g_batch_since[v]=0;g_batch_counted[v]=0;
        }
        if (g_vehicles[v].status != VEH_MAINTENANCE) {
            g_vehicles[v].status = (active_cnt > 0) ? VEH_BUSY : VEH_AVAILABLE;
        }
    }
}

/* =========================================================
 * 通用輸入對話框（純 Win32 建立）
 * ========================================================= */
typedef struct {
    HWND hLbl[6];
    HWND hEdit[6];
    DialogInput *data;
    int field_count;
} InputDlgCtx;

// 依操作模式設定輸入對話框欄位、標籤及預設值
static void configure_dialog_fields(InputDlgCtx *ctx, DialogInput *d) {
    const char *labels[6] = {"","","","","",""};
    const char *defaults[6] = {d->f1, d->f2, d->f3, d->f4, d->f5, d->f6};
    int n = 2;

    // 依操作模式決定需要顯示的欄位。
    switch (d->mode) {
        case 1: /* 新增客戶 */
            n = 6;
            labels[0] = "客戶編號"; labels[1] = "客戶姓名";
            labels[2] = "出貨縣市"; labels[3] = "出貨詳細地址"; labels[4]="送達縣市"; labels[5]="送達詳細地址";
            break;
        case 2: /* 新增訂單 */
            n = 6;
            labels[0] = "訂單編號"; labels[1] = "客戶編號";
            labels[2] = "貨物種類"; labels[3] = "重量(kg) / 距離(km) 逗號隔開";
            labels[4] = "配送期限 (小時，已耗時間自動計算)"; labels[5] = "優先度 (1最高~5最低)";
            break;
        case 3: /* 修改訂單 */
            n = 4;
            labels[0] = "目標訂單編號"; labels[1] = "新貨物種類";
            labels[2] = "新重量(kg), 新距離(km)"; labels[3] = "新期限(h), 新優先度(1~5)";
            break;
        case 4: /* 新增車輛 */
            n = 5;
            labels[0] = "車輛編號"; labels[1] = "車輛類型";
            labels[2] = "最大載重 (kg)"; labels[3] = "目前所在縣市";
            labels[4] = "配送人員姓名";
            break;
        case 5: /* 修改車輛 */
            n = 4;
            labels[0] = "目標車輛編號"; labels[1] = "新車輛類型";
            labels[2] = "新最大載重(kg)"; labels[3]="目前所在縣市";
            break;
        case 6: /* 指派司機 */
            n = 2;
            labels[0] = "車輛編號"; labels[1] = "配送人員姓名";
            break;
        case 7: /* 手動指派 */
            n = 2;
            labels[0] = "訂單編號"; labels[1] = "目標車輛編號";
            break;
        case 8: /* 結算訂單 */
            n = 2;
            labels[0] = "訂單編號"; labels[1] = "結果 (1=已送達, 2=配送失敗)";
            labels[2] = "本次配送回報耗時 (小時)";
            break;
        case 9: /* 改訂單狀態 */
            n = 2;
            labels[0] = "訂單編號";
            labels[1] = "狀態：0 待配送、1 配送中、2 已送達\r\n3 配送失敗、4 已取消、5 已指派（待出發）";
            break;
        case 13: n=6; labels[0]="客戶編號（不可變更）"; labels[1]="姓名"; labels[2]="出貨縣市"; labels[3]="出貨詳細地址"; labels[4]="送達縣市"; labels[5]="送達詳細地址"; break;
        case 14: n=1; labels[0]="客戶編號"; break;
        case 15: n=3; labels[0]="搜尋欄位"; labels[1]="比對方式"; labels[2]="搜尋文字"; break;
        case 16: n=4; labels[0]="訂單編號（不可變更）"; labels[1]="下訂時間 YYYY-MM-DD HH:MM:SS"; labels[2]="派送時間（空白表示未記錄）"; labels[3]="送達時間（空白表示未記錄）"; break;
        case 18: n=2; labels[0]="保養趟次門檻（0=停用）"; labels[1]="保養時間門檻（小時，0=停用）"; break;
        case 17: n = 1; labels[0] = "選擇配送中訂單"; break;
        case 11: n = 1; labels[0] = "訂單編號"; break;
        case 12: n = 1; labels[0] = "車輛編號"; break;
        case 10: /* 改車輛狀態 */
            n = 2;
            labels[0] = "車輛編號"; labels[1] = "狀態 (0:可用 1:配送中 2:維修中)";
            break;
    }

    // 顯示使用中的欄位並隱藏其餘欄位。
    ctx->field_count = n;
    for (int i = 0; i < 6; i++) {
        if (i < n) {
            set_wnd_text_utf8(ctx->hLbl[i], labels[i]);
            if (!((d->mode==15 && i<2)||(d->mode==7 && i<2)||((d->mode==11||d->mode==12||d->mode==17)&&i==0))) set_wnd_text_utf8(ctx->hEdit[i], defaults[i]);
            ShowWindow(ctx->hLbl[i], SW_SHOW);
            ShowWindow(ctx->hEdit[i], SW_SHOW);
        } else {
            ShowWindow(ctx->hLbl[i], SW_HIDE);
            ShowWindow(ctx->hEdit[i], SW_HIDE);
        }
    }
}

// 處理輸入對話框的建立、確認、取消與關閉訊息
static LRESULT CALLBACK InputDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    InputDlgCtx *ctx = (InputDlgCtx*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTW *cs = (CREATESTRUCTW*)lParam;
            ctx = (InputDlgCtx*)cs->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)ctx);

            // 建立最多六組標籤與輸入控制項。
            for (int i = 0; i < 6; i++) {
                int y = 18 + i * 52;
                /* 訂單狀態說明使用兩行，避免文字被截斷。 */
                int label_height = (ctx->data->mode == 9 && i == 1) ? 48 : 20;
                ctx->hLbl[i] = CreateWindowExW(0, L"STATIC", L"",
                    WS_CHILD | WS_VISIBLE | SS_LEFT, 20, y, 360, label_height, hwnd, NULL, g_hInst, NULL);
                int mode=ctx->data->mode;
                int picker=(mode==7 && i<2)||((mode==11||mode==12||mode==17)&&i==0);
                int combo = (mode==15 && i<2)||picker;
                ctx->hEdit[i] = CreateWindowExW(WS_EX_CLIENTEDGE, combo?L"COMBOBOX":L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | (combo?CBS_DROPDOWNLIST:(WS_BORDER | ES_AUTOHSCROLL)),
                    20, y + label_height + 2, 360, combo?200:24, hwnd, (HMENU)(INT_PTR)(1000 + i), g_hInst, NULL);
                // 依操作模式填入可選擇的車輛或訂單。
                if(picker) {
                    wchar_t value[MAX_LEN];
                    int vehicle=(mode==12 || (mode==7 && i==1));
                    if(vehicle) {
                        for(int k=0;k<g_vehicle_count;k++) if(g_vehicles[k].active && (mode!=7 || g_vehicles[k].status!=VEH_MAINTENANCE)) {
                            utf8_to_wide(g_vehicles[k].vehicle_id,value,MAX_LEN);
                            SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)value);
                        }
                    } else {
                        for(int k=0;k<g_order_count;k++) if(g_orders[k].active && g_orders[k].status!=ORD_DELIVERED && g_orders[k].status!=ORD_CANCELLED && ((mode!=11 && mode!=17) || ((g_orders[k].status==ORD_DELIVERING || (mode==11 && g_orders[k].status==ORD_STAGED)) && g_orders[k].assigned_vehicle_id[0]))) {
                            utf8_to_wide(g_orders[k].order_id,value,MAX_LEN);
                            SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)value);
                        }
                    }
                    /* Require an explicit choice; do not silently select a record. */
                    SendMessageW(ctx->hEdit[i],CB_SETCURSEL,(WPARAM)-1,0);
                } else if(combo) {
                    if(i==0) {
                        SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)L"所有欄位");
                        for(int k=0;k<g_list_cols[g_search_target];k++) SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)g_column_names[g_search_target][k]);
                    } else {
                        SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)L"包含文字（不分大小寫）");
                        SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)L"完整相符（不分大小寫）");
                        SendMessageW(ctx->hEdit[i],CB_ADDSTRING,0,(LPARAM)L"包含文字（區分大小寫）");
                    }
                    SendMessageW(ctx->hEdit[i],CB_SETCURSEL,(WPARAM)(i==0?g_find_col[g_search_target]:g_find_mode[g_search_target]),0);
                }
                SendMessageW(ctx->hLbl[i], WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
                SendMessageW(ctx->hEdit[i], WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
            }

            HWND hOk = CreateWindowExW(0, L"BUTTON", ctx->data->mode==15?L"找下一筆":L"確定",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                195, 345, 85, 32, hwnd, (HMENU)IDOK, g_hInst, NULL);
            HWND hCancel = CreateWindowExW(0, L"BUTTON", L"取消",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                295, 345, 85, 32, hwnd, (HMENU)IDCANCEL, g_hInst, NULL);
            SendMessageW(hOk, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);

            configure_dialog_fields(ctx, ctx->data);
            int mode=ctx->data->mode;
            if(mode==3||mode==5||mode==6||mode==8||mode==9||mode==10||mode==13||mode==16)
                SendMessageW(ctx->hEdit[0],EM_SETREADONLY,TRUE,0);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK && ctx) {
                char *outs[6] = {
                    ctx->data->f1, ctx->data->f2, ctx->data->f3,
                    ctx->data->f4, ctx->data->f5, ctx->data->f6
                };
                // 將每個輸入欄位的值存回對話框資料結構。
                for (int i = 0; i < ctx->field_count; i++) {
                    if(ctx->data->mode==15 && i<2) { snprintf(outs[i],MAX_LEN,"%d",(int)SendMessageW(ctx->hEdit[i],CB_GETCURSEL,0,0)); continue; }
                    int mode=ctx->data->mode;
                    if((mode==7 && i<2)||((mode==11||mode==12||mode==17)&&i==0)) {
                        LRESULT sel=SendMessageW(ctx->hEdit[i],CB_GETCURSEL,0,0);
                        wchar_t value[MAX_LEN];
                        if(sel==CB_ERR || SendMessageW(ctx->hEdit[i],CB_GETLBTEXTLEN,sel,0)>=MAX_LEN) {
                            msgbox_utf8(hwnd,"請先選擇有效資料。","提示",MB_ICONWARNING);return 0;
                        }
                        SendMessageW(ctx->hEdit[i],CB_GETLBTEXT,sel,(LPARAM)value);
                        wide_to_utf8(value,outs[i],MAX_LEN);continue;
                    }
                    if (!get_wnd_text_utf8(ctx->hEdit[i], outs[i], MAX_LEN)) {
                        msgbox_utf8(hwnd, "欄位文字過長，請縮短後再試。", "輸入錯誤", MB_ICONWARNING);
                        return 0;
                    }
                }
                ctx->data->cancelled = 0;
                DestroyWindow(hwnd);
                return 0;
            } else if (LOWORD(wParam) == IDCANCEL && ctx) {
                ctx->data->cancelled = 1;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            if (ctx) ctx->data->cancelled = 1;
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// 建立模態輸入視窗並處理訊息及 Tab 焦點切換
static int run_input_dialog(const char *title, DialogInput *d) {
    static int registered = 0;
    if (!registered) {
        WNDCLASSEXW wc = {0};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = InputDlgProc;
        wc.hInstance = g_hInst;
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"LogisticsInputDlgClass";
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        RegisterClassExW(&wc);
        registered = 1;
    }

    d->cancelled = 1;
    InputDlgCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.data = d;

    wchar_t wtitle[128];
    utf8_to_wide(title, wtitle, 128);

    RECT rc;
    GetWindowRect(g_hMainWnd, &rc);
    int x = rc.left + ((rc.right - rc.left) - 410) / 2;
    int y = rc.top + ((rc.bottom - rc.top) - 430) / 2;

    // 停用主視窗，避免輸入期間操作主畫面。
    EnableWindow(g_hMainWnd, FALSE);
    HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"LogisticsInputDlgClass", wtitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, 410, 430,
        g_hMainWnd, NULL, g_hInst, &ctx);
    if (!hDlg) { EnableWindow(g_hMainWnd, TRUE); return 0; }
    ShowWindow(hDlg, SW_SHOW);
    SetFocus((d->mode==3||d->mode==5||d->mode==6||d->mode==8||d->mode==9||d->mode==10||d->mode==13||d->mode==16)?ctx.hEdit[1]:ctx.hEdit[0]);

    // 執行對話框自己的訊息迴圈。
    MSG msg;
    while (IsWindow(hDlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_TAB && (msg.hwnd==hDlg || IsChild(hDlg,msg.hwnd))) {
            HWND nextWnd=GetNextDlgTabItem(hDlg,GetFocus(),(GetKeyState(VK_SHIFT)&0x8000)!=0);
            if(nextWnd) SetFocus(nextWnd);
            continue;
        }
        if (!IsDialogMessageW(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g_hMainWnd, TRUE);
    SetForegroundWindow(g_hMainWnd);
    return !d->cancelled;
}

/* =========================================================
 * 業務邏輯處理
 * ========================================================= */
// 將訊息附加到排程紀錄文字區末端
static void append_log(const char *msg) {
    HWND hLog = GetDlgItem(g_hMainWnd, ID_TXT_LOG);
    if (!hLog || !IsWindow(hLog)) return;
    int len = GetWindowTextLengthW(hLog);
    SendMessageW(hLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);

    int n = MultiByteToWideChar(CP_UTF8, 0, msg, -1, NULL, 0);
    wchar_t *wline = n > 0 ? malloc((size_t)n * sizeof(wchar_t)) : NULL;
    if (wline) {
        utf8_to_wide(msg, wline, n);
        SendMessageW(hLog, EM_REPLACESEL, FALSE, (LPARAM)wline);
        SendMessageW(hLog, EM_REPLACESEL, FALSE, (LPARAM)L"\r\n");
        free(wline);
    }
}

/* 縣市代表點近似距離，非道路里程。 */
static const struct {const char *name; double lat,lon;} cities[]={
{"台北",25.04,121.56},{"新北",25.01,121.46},{"基隆",25.13,121.74},{"桃園",24.99,121.31},{"新竹市",24.80,120.97},{"新竹縣",24.84,121.01},{"苗栗",24.56,120.82},{"台中",24.15,120.67},{"彰化",24.08,120.54},{"南投",23.91,120.69},{"雲林",23.71,120.54},{"嘉義市",23.48,120.45},{"嘉義縣",23.46,120.29},{"台南",22.99,120.20},{"高雄",22.63,120.30},{"屏東",22.67,120.49},{"宜蘭",24.75,121.75},{"花蓮",23.99,121.61},{"台東",22.76,121.14},{"澎湖",23.57,119.57},{"金門",24.43,118.32},{"連江",26.16,119.95}};
// 統一臺與台的寫法並搜尋縣市代表點索引
static int city_index(const char *s){char buf[MAX_LEN];snprintf(buf,sizeof(buf),"%s",s);if(!strncmp(buf,"臺",3))memcpy(buf,"台",3);for(int i=0;i<(int)(sizeof(cities)/sizeof(cities[0]));i++){size_t n=strlen(cities[i].name);if(!strncmp(buf,cities[i].name,n)&&(!buf[n]||!strcmp(buf+n,"市")||!strcmp(buf+n,"縣")))return i;}return -1;}
// 利用縣市代表點經緯度估算平面距離，單位為公里
static double city_distance(const char *a,const char *b){int x=city_index(a),y=city_index(b);if(x<0||y<0)return 1e9;double dy=(cities[x].lat-cities[y].lat)*111.0,dx=(cities[x].lon-cities[y].lon)*101.0;return sqrt(dx*dx+dy*dy);}
// 檢查車況、載重、地址與集貨條件是否允許指派
static int can_assign_order_to_vehicle(int o_idx, int v_idx, char *err_buf, size_t err_sz) {
    // 先檢查陣列索引及資料有效性。
    if (o_idx < 0 || o_idx >= g_order_count || v_idx < 0 || v_idx >= g_vehicle_count || !g_orders[o_idx].active || !g_vehicles[v_idx].active) {
        if (err_buf) snprintf(err_buf, err_sz, "訂單或車輛無效。");
        return 0;
    }
    // 排除維修中或已達保養門檻的車輛。
    if (g_vehicles[v_idx].status == VEH_MAINTENANCE || maintenance_due(v_idx)) {
        if (err_buf) snprintf(err_buf, err_sz, "車輛 [%s] 處於維修狀態，無法指派。", g_vehicles[v_idx].vehicle_id);
        return 0;
    }
    // 確認加入訂單後不會超過最大載重。
    if (g_vehicles[v_idx].current_load + g_orders[o_idx].weight > g_vehicles[v_idx].max_load + 1e-6) {
        if (err_buf) {
            snprintf(err_buf, err_sz, "超過車輛 [%s] 最大載重 (%.1f + %.1f > %.1f kg)。",
                     g_vehicles[v_idx].vehicle_id, g_vehicles[v_idx].current_load,
                     g_orders[o_idx].weight, g_vehicles[v_idx].max_load);
        }
        return 0;
    }
    // 取得客戶索引並檢查配送所需地址。
    int c_idx = find_customer_index(g_orders[o_idx].customer_id);
    if(c_idx<0 || city_index(g_customers[c_idx].region)<0 || city_index(g_customers[c_idx].destination)<0 || !g_customers[c_idx].destination_address[0] || city_index(g_vehicles[v_idx].region)<0){if(err_buf)snprintf(err_buf,err_sz,"請先補齊出貨與送達地址及車輛所在縣市。");return 0;}
    /* 同一出貨縣市的貨物可併車，送達縣市不限；出發後不追加。 */
    if(g_vehicles[v_idx].status==VEH_BUSY){
        int found=0;
        for(int k=0;k<g_order_count;k++) {
            if(k==o_idx || !g_orders[k].active || strcmp(g_orders[k].assigned_vehicle_id,g_vehicles[v_idx].vehicle_id))continue;
            if(g_orders[k].status!=ORD_STAGED){if(err_buf)snprintf(err_buf,err_sz,"車輛已出發，不可追加貨物。");return 0;}
            int ci=find_customer_index(g_orders[k].customer_id);
            if(ci<0 || city_index(g_customers[ci].region)!=city_index(g_customers[c_idx].region)){
                if(err_buf)snprintf(err_buf,err_sz,"出貨縣市不同，不可併入目前集貨批次。");
                return 0;
            }
            found=1;
        }
        if(!found){if(err_buf)snprintf(err_buf,err_sz,"車輛忙碌，沒有可合併的集貨批次。");return 0;}
    } else if(g_vehicles[v_idx].status!=VEH_AVAILABLE){if(err_buf)snprintf(err_buf,err_sz,"車況不可用。");return 0;}
    return 1;
}

// 設定訂單為已指派待出發並重新開始集貨等待
static void stage_order(int o,int v) {
    strcpy(g_orders[o].assigned_vehicle_id,g_vehicles[v].vehicle_id);
    g_orders[o].status=ORD_STAGED;
    g_times[o].dispatched=0;
    /* 每次成功併貨重新開始集貨等待，避免下一筆剛輸入就出發。 */
    g_batch_since[v]=time(NULL);
    sync_data_consistency();
}
/* 每批貨物一次出發；已出發的車輛不再接受新貨物。 */
// 檢查集貨等待時間或強制出發，更新批次訂單與車輛趟次
static void depart_batches(int force) {
    int changed=0;time_t now=time(NULL);
    // 逐輛車檢查是否存在等待出發的訂單。
    for(int v=0;v<g_vehicle_count;v++) {
        if(!g_vehicles[v].active || g_vehicles[v].status==VEH_MAINTENANCE)continue;
        int count=0;
        for(int o=0;o<g_order_count;o++)if(g_orders[o].active && g_orders[o].status==ORD_STAGED && !strcmp(g_orders[o].assigned_vehicle_id,g_vehicles[v].vehicle_id))count++;
        if(!count)continue;
        if(!g_batch_since[v])g_batch_since[v]=now;
        // 非強制出發時須達到集貨等待時間。
        if(!force && difftime(now,g_batch_since[v])<BATCH_WAIT_SECONDS)continue;
        for(int o=0;o<g_order_count;o++)if(g_orders[o].active && g_orders[o].status==ORD_STAGED && !strcmp(g_orders[o].assigned_vehicle_id,g_vehicles[v].vehicle_id)){
            g_orders[o].status=ORD_DELIVERING;g_times[o].dispatched=now;
        }
        // 每個批次只增加一次車輛趟次。
        g_vehicles[v].total_trips++;g_batch_counted[v]=1;g_batch_since[v]=0;changed=1;
        char note[256];snprintf(note,sizeof(note),"[批次出發] 車輛 %s，共 %d 筆訂單，總載重 %.1f kg。",g_vehicles[v].vehicle_id,count,g_vehicles[v].current_load);append_log(note);
    }
    if(changed){sync_data_consistency();save_all_data();refresh_current_view();}
}

// 接收並驗證新客戶資料後儲存
static void action_add_customer(void) {
    if (g_customer_count >= MAX_CUSTOMERS) {
        msgbox_utf8(g_hMainWnd, "已達客戶上限。", "提示", MB_ICONWARNING);
        return;
    }
    DialogInput d = {0};
    d.mode = 1;
    strcpy(d.f3, "台北");
    strcpy(d.f5,"新北");
    if (!run_input_dialog("新增客戶資料", &d)) return;

    if (d.f1[0] == '\0' || find_customer_index(d.f1) != -1) {
        msgbox_utf8(g_hMainWnd, "客戶編號不可為空或重複。", "錯誤", MB_ICONERROR);
        return;
    }
    if(city_index(d.f3)<0||city_index(d.f5)<0||!d.f4[0]||!d.f6[0]){msgbox_utf8(g_hMainWnd,"請填寫有效出貨、送達縣市及詳細地址。","錯誤",MB_ICONWARNING);return;}
    Customer c = {0};
    strcpy(c.destination,d.f5); strcpy(c.destination_address,d.f6);
    strcpy(c.id, d.f1);
    strcpy(c.name, d.f2[0] ? d.f2 : "未命名客戶");
    strcpy(c.region, d.f3[0] ? d.f3 : "North");
    strcpy(c.address, d.f4[0] ? d.f4 : "未填地址");
    c.active = 1;

    g_customers[g_customer_count++] = c;
    save_all_data();
    refresh_current_view();
}

// 接收新訂單資料、驗證數值並初始化下訂時間
static void action_add_order(void) {
    if (g_order_count >= MAX_ORDERS) {
        msgbox_utf8(g_hMainWnd, "已達訂單上限。", "提示", MB_ICONWARNING);
        return;
    }
    DialogInput d = {0};
    d.mode = 2;
    strcpy(d.f4, "15.0, 12.0");
    strcpy(d.f5, "8");
    strcpy(d.f6, "2");
    if (!run_input_dialog("新增配送訂單", &d)) return;

    if (d.f1[0] == '\0' || find_order_index(d.f1) != -1) {
        msgbox_utf8(g_hMainWnd, "訂單編號不可為空或重複。", "錯誤", MB_ICONERROR);
        return;
    }
    if (find_customer_index(d.f2) == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該客戶編號，請先新增客戶。", "錯誤", MB_ICONERROR);
        return;
    }

    // 解析重量、距離、期限與優先度，並檢查數值範圍。
    double w=0,dist=0; int dl=0,el=0,prio=0; char extra;
    if(sscanf(d.f4,"%lf , %lf %c",&w,&dist,&extra)!=2 || !isfinite(w)||!isfinite(dist)||w<=0||w>5000||dist<=0||dist>1000 ||
       sscanf(d.f5,"%d %c",&dl,&extra)!=1 || dl<1||dl>8760 ||
       sscanf(d.f6,"%d %c",&prio,&extra)!=1||prio<1||prio>5) {
        msgbox_utf8(g_hMainWnd,"請輸入有效重量、距離、期限、已耗時及優先度。","輸入錯誤",MB_ICONWARNING);return;
    }

    Order o = {0};
    strcpy(o.order_id, d.f1);
    strcpy(o.customer_id, d.f2);
    strcpy(o.cargo_type, d.f3[0] ? d.f3 : "一般包裹");
    o.weight = (w > 0) ? w : 1.0;
    o.distance = (dist > 0) ? dist : 1.0;
    o.deadline_hours = (dl > 0) ? dl : 12;
    o.elapsed_hours = (el >= 0) ? el : 0;
    o.priority = prio;
    o.status = ORD_PENDING;
    o.active = 1;

    // 初始化新訂單的時間紀錄及取消時間。
    memset(&g_times[g_order_count],0,sizeof(OrderTimes));
    strcpy(g_times[g_order_count].id,o.order_id);
    g_times[g_order_count].placed=time(NULL);
    g_cancelled_at[g_order_count]=0;
    g_orders[g_order_count++] = o;
    save_all_data();
    refresh_current_view();
}

// 讀取選取訂單並修改貨物及配送相關資料
static void action_edit_order(void) {
    DialogInput d = {0};
    d.mode = 3;
    if(!require_selection(0,d.f1))return;
    int selected=find_order_index(d.f1); if(selected<0)return;
    Order *current=&g_orders[selected];
    strcpy(d.f2,current->cargo_type);
    snprintf(d.f3,MAX_LEN,"%.10g, %.10g",current->weight,current->distance);
    snprintf(d.f4,MAX_LEN,"%d, %d",current->deadline_hours,current->priority);
    if (!run_input_dialog("修改訂單資料", &d)) return;

    int idx = find_order_index(d.f1);
    if (idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到指定訂單。", "錯誤", MB_ICONERROR);
        return;
    }
    if (g_orders[idx].status == ORD_DELIVERED || g_orders[idx].status == ORD_CANCELLED) {
        msgbox_utf8(g_hMainWnd, "已送達訂單無法修改。", "提示", MB_ICONINFORMATION);
        return;
    }
    Order previous = g_orders[idx];
    if (d.f2[0] != '\0') strcpy(g_orders[idx].cargo_type, d.f2);
    double w = g_orders[idx].weight, dist = g_orders[idx].distance;
    char extra;
    if(d.f3[0] && (sscanf(d.f3,"%lf , %lf %c",&w,&dist,&extra)!=2||!isfinite(w)||!isfinite(dist)||w<=0||w>5000||dist<=0||dist>1000)) {
        g_orders[idx]=previous;msgbox_utf8(g_hMainWnd,"請輸入有效重量與距離，或留空不修改。","輸入錯誤",MB_ICONWARNING);return;
    }
    g_orders[idx].weight=w;g_orders[idx].distance=dist;

    int dl = g_orders[idx].deadline_hours, prio = g_orders[idx].priority;
    if(d.f4[0] && (sscanf(d.f4,"%d , %d %c",&dl,&prio,&extra)!=2||dl<1||dl>8760||prio<1||prio>5)) {
        g_orders[idx]=previous;msgbox_utf8(g_hMainWnd,"請輸入有效期限與優先度，或留空不修改。","輸入錯誤",MB_ICONWARNING);return;
    }
    g_orders[idx].deadline_hours=dl;g_orders[idx].priority=prio;
    int v = find_vehicle_index(previous.assigned_vehicle_id);
    if (v >= 0 && g_vehicles[v].current_load - previous.weight + g_orders[idx].weight > g_vehicles[v].max_load + 1e-6) {
        g_orders[idx] = previous;
        msgbox_utf8(g_hMainWnd, "修改後會超過車輛最大載重。", "錯誤", MB_ICONERROR);
        return;
    }

    sync_data_consistency();
    save_all_data();
    refresh_current_view();
}

// 取消指定訂單並記錄取消時間
static void action_cancel_order(void) {
    char id[MAX_LEN];
    if(!require_selection(0,id))return;
    int idx=find_order_index(id);
    if(idx<0)return;
    if(g_orders[idx].status==ORD_DELIVERED || g_orders[idx].status==ORD_CANCELLED){
        msgbox_utf8(g_hMainWnd,"已送達或已取消的訂單不可再次取消。","提示",MB_ICONINFORMATION);return;
    }
    char text[256];snprintf(text,sizeof(text),"確定取消訂單 %s？將保留訂單紀錄並釋放車輛。",id);
    if(msgbox_utf8(g_hMainWnd,text,"確認取消訂單",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    update_elapsed();
    g_cancelled_at[idx]=time(NULL);
    g_orders[idx].status=ORD_CANCELLED;
    g_orders[idx].assigned_vehicle_id[0]=0;
    g_times[idx].notified=0;
    sync_data_consistency();save_all_data();refresh_current_view();check_overdue();
}

/* 依原始資料索引一次壓縮三個同步陣列，避免逐筆刪除時索引位移。 */
// 移除指定訂單並整理相關資料陣列
static int remove_selected_orders(const int *remove_order) {
    int keep=0, removed_records=0;
    for(int r=0;r<g_record_count;r++) {
        int idx=find_order_index(g_records[r].order_id);
        if(idx>=0 && remove_order[idx]) { removed_records++; continue; }
        g_records[keep++]=g_records[r];
    }
    memset(g_records+keep,0,(size_t)(g_record_count-keep)*sizeof(g_records[0]));
    g_record_count=keep;
    keep=0;
    for(int i=0;i<g_order_count;i++) {
        if(remove_order[i])continue;
        g_orders[keep]=g_orders[i];
        g_times[keep]=g_times[i];
        g_cancelled_at[keep]=g_cancelled_at[i];
        keep++;
    }
    memset(g_orders+keep,0,(size_t)(g_order_count-keep)*sizeof(g_orders[0]));
    memset(g_times+keep,0,(size_t)(g_order_count-keep)*sizeof(g_times[0]));
    memset(g_cancelled_at+keep,0,(size_t)(g_order_count-keep)*sizeof(g_cancelled_at[0]));
    g_order_count=keep;
    return removed_records;
}

// 取得選取訂單並執行多筆刪除操作
static void action_delete_order(void) {
    HWND list=GetDlgItem(g_hMainWnd,ID_LIST_ORDERS);
    if(!list)return;
    int remove_order[MAX_ORDERS]={0}, count=0, records=0, blocked=0;
    for(int row=ListView_GetNextItem(list,-1,LVNI_SELECTED);row>=0;row=ListView_GetNextItem(list,row,LVNI_SELECTED)) {
        wchar_t wid[MAX_LEN];char id[MAX_LEN];
        ListView_GetItemText(list,row,0,wid,MAX_LEN);wide_to_utf8(wid,id,MAX_LEN);
        int idx=find_order_index(id);
        if(idx<0||remove_order[idx])continue;
        remove_order[idx]=1;count++;
        if(g_orders[idx].status==ORD_DELIVERING)blocked++;
    }
    if(!count){msgbox_utf8(g_hMainWnd,"請先選取欲刪除的訂單（可使用 Ctrl、Shift 或 Ctrl+A 多選）。","提示",MB_ICONINFORMATION);return;}
    char text[512];
    if(blocked){snprintf(text,sizeof(text),"選取的 %d 筆訂單中有 %d 筆配送中。為避免誤刪，本次不刪除任何訂單；請先結算、取消或取消選取這些訂單。",count,blocked);msgbox_utf8(g_hMainWnd,text,"無法批次刪除",MB_ICONWARNING);return;}
    for(int r=0;r<g_record_count;r++){
        int idx=find_order_index(g_records[r].order_id);
        if(idx>=0 && remove_order[idx])records++;
    }
    snprintf(text,sizeof(text),"確定永久刪除選取的 %d 筆訂單？將同步刪除 %d 筆相關配送紀錄、訂單時間及警示；無法復原。車輛累計趟次不變。",count,records);
    if(msgbox_utf8(g_hMainWnd,text,"確認批次刪除訂單",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
    records=remove_selected_orders(remove_order);
    sync_data_consistency();check_maintenance();save_all_data();refresh_current_view();check_overdue();
    snprintf(text,sizeof(text),"[批次刪除] 已刪除 %d 筆訂單及 %d 筆相關配送紀錄。",count,records);append_log(text);
    msgbox_utf8(g_hMainWnd,text,"刪除完成",MB_ICONINFORMATION);
}

// 依使用者輸入更新訂單狀態
static void action_set_order_status(void) {
    DialogInput d={0};d.mode=9;
    if(!require_selection(0,d.f1))return;
    int idx=find_order_index(d.f1);if(idx<0)return;
    snprintf(d.f2,MAX_LEN,"%d",(int)g_orders[idx].status);
    if(!run_input_dialog("更新訂單狀態",&d))return;
    if(strlen(d.f2)!=1||d.f2[0]<'0'||d.f2[0]>'5'){
        msgbox_utf8(g_hMainWnd,"請輸入 0 至 5。","錯誤",MB_ICONWARNING);return;
    }
    int st=d.f2[0]-'0';
    if(st==(int)g_orders[idx].status)return;
    if(st==ORD_STAGED){msgbox_utf8(g_hMainWnd,"待出發狀態由指派功能建立。","提示",MB_ICONINFORMATION);return;}
    if(st==ORD_DELIVERING && g_orders[idx].status==ORD_STAGED){msgbox_utf8(g_hMainWnd,"請至分配與排程使用立即出發，或等待自動出發。","提示",MB_ICONINFORMATION);return;}
    if(st==ORD_CANCELLED){action_cancel_order();return;}
    if(g_orders[idx].status==ORD_CANCELLED||g_orders[idx].status==ORD_DELIVERED){
        msgbox_utf8(g_hMainWnd,"已取消或已送達訂單不可重新開啟。","提示",MB_ICONWARNING);return;
    }
    if(st==ORD_DELIVERED||st==ORD_FAILED){
        complete_selected_order(d.f1,st==ORD_DELIVERED?1:2);return;
    }
    if(st==ORD_DELIVERING&&find_vehicle_index(g_orders[idx].assigned_vehicle_id)<0){
        msgbox_utf8(g_hMainWnd,"請先指派車輛。","提示",MB_ICONWARNING);return;
    }
    g_orders[idx].status=(OrderStatus)st;
    if(st==ORD_PENDING){g_orders[idx].assigned_vehicle_id[0]=0;g_times[idx].dispatched=0;}
    sync_data_consistency();save_all_data();refresh_current_view();check_overdue();
}

// 新增車輛並初始化車輛資料
static void action_add_vehicle(void) {
    if (g_vehicle_count >= MAX_VEHICLES) {
        msgbox_utf8(g_hMainWnd, "已達車輛上限。", "提示", MB_ICONWARNING);
        return;
    }
    DialogInput d = {0};
    d.mode = 4;
    strcpy(d.f2, "貨車");
    strcpy(d.f3, "500");
    strcpy(d.f4, "台北");
    if (!run_input_dialog("新增配送車輛", &d)) return;

    if (d.f1[0] == '\0' || find_vehicle_index(d.f1) != -1) {
        msgbox_utf8(g_hMainWnd, "車輛編號不可為空或重複。", "錯誤", MB_ICONERROR);
        return;
    }
    double max_l = atof(d.f3);
    if(city_index(d.f4)<0){msgbox_utf8(g_hMainWnd,"請輸入有效所在縣市。","錯誤",MB_ICONWARNING);return;}
    Vehicle v = {0};
    strcpy(v.vehicle_id, d.f1);
    strcpy(v.vehicle_type, d.f2[0] ? d.f2 : "貨車");
    v.max_load = (max_l > 0) ? max_l : 100.0;
    strcpy(v.region, d.f4[0] ? d.f4 : "North");
    strcpy(v.driver_name, d.f5[0] ? d.f5 : "未指派");
    v.status = VEH_AVAILABLE;
    v.active = 1;

    g_vehicles[g_vehicle_count] = v;
    reset_maintenance(g_vehicle_count);
    g_vehicle_count++;
    save_all_data();
    refresh_current_view();
}

// 修改選取車輛的類型、載重及所在地
static void action_edit_vehicle(void) {
    DialogInput d = {0};
    d.mode = 5;
    if(!require_selection(2,d.f1))return;
    int selected=find_vehicle_index(d.f1);if(selected<0)return;
    strcpy(d.f2,g_vehicles[selected].vehicle_type);
    /* separate region field avoids truncating a combined UTF-8 value */
    snprintf(d.f3,MAX_LEN,"%.10g",g_vehicles[selected].max_load);
    strcpy(d.f4,g_vehicles[selected].region);
    if (!run_input_dialog("修改車輛資料", &d)) return;

    int idx = find_vehicle_index(d.f1);
    if (idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該車輛。", "錯誤", MB_ICONERROR);
        return;
    }


    double new_max;char extra;
    char new_reg[MAX_LEN];strcpy(new_reg,d.f4);
    if(sscanf(d.f3,"%lf %c",&new_max,&extra)!=1||!isfinite(new_max)||new_max<=0){
        msgbox_utf8(g_hMainWnd,"請輸入有效載重。","錯誤",MB_ICONWARNING);return;
    }

    if (new_max < g_vehicles[idx].current_load) {
        msgbox_utf8(g_hMainWnd, "新最大載重小於目前載重，修改失敗。", "錯誤", MB_ICONERROR);
        return;
    }
    if (new_reg[0] && strcmp(new_reg, g_vehicles[idx].region) != 0 && g_vehicles[idx].current_load > 0) {
        msgbox_utf8(g_hMainWnd, "尚有指派訂單，不可變更區域。", "錯誤", MB_ICONERROR);
        return;
    }
    if (d.f2[0]) strcpy(g_vehicles[idx].vehicle_type, d.f2);
    if (new_max > 0) g_vehicles[idx].max_load = new_max;
    if (new_reg[0] != '\0') strcpy(g_vehicles[idx].region, new_reg);

    save_all_data();
    refresh_current_view();
}

// 更新指定車輛的配送人員
static void action_assign_driver(void) {
    DialogInput d = {0};
    d.mode = 6;
    if(!require_selection(2,d.f1))return;
    int selected=find_vehicle_index(d.f1);if(selected<0)return;
    strcpy(d.f2,g_vehicles[selected].driver_name);
    if (!run_input_dialog("指派配送人員", &d)) return;

    int idx = find_vehicle_index(d.f1);
    if (idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該車輛。", "錯誤", MB_ICONERROR);
        return;
    }
    strcpy(g_vehicles[idx].driver_name, d.f2[0] ? d.f2 : "未指派");
    save_all_data();
    refresh_current_view();
}

// 依輸入更新指定車輛狀態
static void action_set_vehicle_status(void) {
    DialogInput d = {0};
    d.mode = 10;
    if(!require_selection(2,d.f1))return;
    int selected=find_vehicle_index(d.f1);if(selected<0)return;
    snprintf(d.f2,MAX_LEN,"%d",(int)g_vehicles[selected].status);
    if (!run_input_dialog("更新車輛狀態", &d)) return;

    int idx = find_vehicle_index(d.f1);
    if (idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該車輛。", "錯誤", MB_ICONERROR);
        return;
    }
    int st = atoi(d.f2);
    if (st == VEH_MAINTENANCE && g_vehicles[idx].current_load > 0.001) {
        msgbox_utf8(g_hMainWnd, "車輛尚有載重與指派訂單，無法直接進入維修。", "提示", MB_ICONWARNING);
        return;
    }
    if (strlen(d.f2)!=1 || st<0 || st>2 || d.f2[0]<'0' || d.f2[0]>'2') {msgbox_utf8(g_hMainWnd,"請輸入 0、1 或 2。","輸入錯誤",MB_ICONWARNING);return;}
    if(g_vehicles[idx].status==VEH_MAINTENANCE && st==VEH_BUSY){msgbox_utf8(g_hMainWnd,"請先確認完成保養並設為可用。","提示",MB_ICONWARNING);return;}
    if(st==VEH_AVAILABLE && g_vehicles[idx].status==VEH_MAINTENANCE){
        if(msgbox_utf8(g_hMainWnd,"確認保養已完成？將重新計算保養趟次及時間。","完成保養",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
        reset_maintenance(idx);
    }
    g_vehicles[idx].status = (VehicleStatus)st;
    sync_data_consistency();
    save_all_data();
    refresh_current_view();
}

// 透過對話框選擇訂單與車輛並檢查指派條件
static void action_manual_assign(void) {
    if(check_maintenance()){save_all_data();refresh_current_view();}
    DialogInput d = {0};
    d.mode=7; if(!run_input_dialog("手動指派（選擇訂單與車輛）",&d))return;
    char confirm[256];snprintf(confirm,sizeof(confirm),"確定將訂單 %s 指派至車輛 %s？",d.f1,d.f2);
    if(msgbox_utf8(g_hMainWnd,confirm,"確認指派",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;

    int o_idx = find_order_index(d.f1);
    int v_idx = find_vehicle_index(d.f2);
    if (o_idx == -1 || v_idx == -1) {
        msgbox_utf8(g_hMainWnd, "訂單或車輛編號不存在。", "錯誤", MB_ICONERROR);
        return;
    }
    if (g_orders[o_idx].status == ORD_DELIVERED || g_orders[o_idx].status == ORD_CANCELLED) {
        msgbox_utf8(g_hMainWnd, "已送達訂單無法重新指派。", "提示", MB_ICONINFORMATION);
        return;
    }

    if(g_orders[o_idx].status==ORD_DELIVERING){msgbox_utf8(g_hMainWnd,"車輛已出發，不可重新指派。","提示",MB_ICONWARNING);return;}
    Order previous = g_orders[o_idx];
    int previous_v=find_vehicle_index(previous.assigned_vehicle_id);
    time_t previous_since=previous_v>=0?g_batch_since[previous_v]:0;
    g_orders[o_idx].assigned_vehicle_id[0] = '\0';
    sync_data_consistency();

    char err[256];
    if (!can_assign_order_to_vehicle(o_idx, v_idx, err, sizeof(err))) {
        msgbox_utf8(g_hMainWnd, err, "指派檢核未通過", MB_ICONWARNING);
        append_log(err);
        g_orders[o_idx] = previous;
        if(previous_v>=0)g_batch_since[previous_v]=previous_since;
        sync_data_consistency();
        return;
    }

    stage_order(o_idx,v_idx);
    if(previous_v==v_idx && previous_since)g_batch_since[v_idx]=previous_since;
    save_all_data();

    char log_msg[256];
    snprintf(log_msg, sizeof(log_msg), "[手動指派] 訂單 %s -> 車輛 %s (%s)",
             g_orders[o_idx].order_id, g_vehicles[v_idx].vehicle_id, g_vehicles[v_idx].driver_name);
    append_log(log_msg);
    refresh_current_view();
}

// 解除訂單與車輛的指派關係
static void action_unassign_order(void) {
    DialogInput d = {0};
    d.mode=11; if(!run_input_dialog("選擇要取消指派的訂單",&d))return;
    if(msgbox_utf8(g_hMainWnd,"確定取消選取訂單的車輛指派？","確認",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;

    int o_idx = find_order_index(d.f1);
    if (o_idx == -1 || g_orders[o_idx].assigned_vehicle_id[0] == '\0') {
        msgbox_utf8(g_hMainWnd, "找不到訂單或該訂單尚未指派車輛。", "提示", MB_ICONINFORMATION);
        return;
    }
    if (g_orders[o_idx].status == ORD_DELIVERED) {
        msgbox_utf8(g_hMainWnd, "已送達訂單無法取消指派。", "提示", MB_ICONINFORMATION);
        return;
    }

    g_orders[o_idx].assigned_vehicle_id[0] = '\0';
    g_orders[o_idx].status = ORD_PENDING;
    g_times[o_idx].dispatched=0;
    sync_data_consistency();
    save_all_data();

    char log_msg[256];
    snprintf(log_msg, sizeof(log_msg), "[取消指派] 訂單 %s 已恢復為待配送", g_orders[o_idx].order_id);
    append_log(log_msg);
    refresh_current_view();
}

/* 手動執行智慧分配、全自動分配共用最近車輛選擇。 */
// 尋找符合指派條件且接貨距離最短的車輛，同距離優先集貨中的車輛
static int nearest_eligible_vehicle(int o, double *distance) {
    int best=-1, ci=find_customer_index(g_orders[o].customer_id);
    *distance=1e9;
    if(ci<0) return -1;
    for(int v=0;v<g_vehicle_count;v++) {
        if(!can_assign_order_to_vehicle(o,v,NULL,0)) continue;
        double d=city_distance(g_vehicles[v].region,g_customers[ci].region);
        if(best<0 || d<*distance-1e-6 ||
           (fabs(d-*distance)<=1e-6 && g_vehicles[v].status==VEH_BUSY && g_vehicles[best].status==VEH_AVAILABLE)) {
            best=v; *distance=d;
        }
    }
    return best;
}
/* 僅在改派較遠車輛時列出更近車輛被排除的原因。 */
// 記錄距離更近但不符合指派條件的車輛及原因
static void log_nearer_excluded(int o,int chosen,double distance) {
    int ci=find_customer_index(g_orders[o].customer_id);
    if(ci<0)return;
    for(int v=0;v<g_vehicle_count;v++) {
        if(v==chosen || !g_vehicles[v].active)continue;
        double d=city_distance(g_vehicles[v].region,g_customers[ci].region);
        if(d>=distance-1e-6)continue;
        char reason[256]={0},line[512];
        if(!can_assign_order_to_vehicle(o,v,reason,sizeof(reason))) {
            snprintf(line,sizeof(line),"[較近車輛未選] 訂單 %s：車輛 %s (%.1f km)，%s",g_orders[o].order_id,g_vehicles[v].vehicle_id,d,reason[0]?reason:"不符合指派條件。");
            append_log(line);
        }
    }
}
// 依策略排列待配送訂單，逐筆選擇最近的合格車輛
static void action_smart_dispatch(int automatic) {
    if(check_maintenance()){save_all_data();refresh_current_view();}

    HWND hCmb = GetDlgItem(g_hMainWnd, ID_CMB_STRATEGY);
    int strategy = (int)SendMessageW(hCmb, CB_GETCURSEL, 0, 0);
    if (strategy < 0) strategy = 0;

    // 收集有效且尚未指派的待配送訂單索引。
    int p_idx[MAX_ORDERS], p_cnt = 0;
    for (int i = 0; i < g_order_count; i++) {
        if (g_orders[i].active && g_orders[i].status == ORD_PENDING && g_orders[i].assigned_vehicle_id[0] == '\0') {
            p_idx[p_cnt++] = i;
        }
    }
    if (p_cnt == 0) {
        if(!automatic) msgbox_utf8(g_hMainWnd, "目前沒有可智慧分配的待配送訂單。", "提示", MB_ICONINFORMATION);
        return;
    }

    // 策略二先計算每筆訂單最近的可指派車輛距離。
    double pickup[MAX_ORDERS]={0};
    if(strategy==1) for(int i=0;i<p_cnt;i++) nearest_eligible_vehicle(p_idx[i],&pickup[p_idx[i]]);
    if (strategy == 0 || strategy == 1) {
        for (int i = 0; i < p_cnt - 1; i++) {
            for (int j = i + 1; j < p_cnt; j++) {
                int a = p_idx[i], b = p_idx[j], need_swap = 0;
                // 策略一依優先度排序，同優先度比較配送期限。
                if (strategy == 0) {
                    if (g_orders[b].priority < g_orders[a].priority ||
                        (g_orders[b].priority == g_orders[a].priority && g_orders[b].deadline_hours < g_orders[a].deadline_hours))
                        need_swap = 1;
                } else {
                    // 策略二依接貨距離排序，同距離再比較訂單距離。
                    if (pickup[b]<pickup[a]-1e-6 || (fabs(pickup[b]-pickup[a])<=1e-6 && g_orders[b].distance<g_orders[a].distance))
                        need_swap = 1;
                }
                // 交換訂單索引，保留原始訂單陣列順序。
                if (need_swap) {
                    int t = p_idx[i]; p_idx[i] = p_idx[j]; p_idx[j] = t;
                }
            }
        }
    } else {
        int ordered[MAX_ORDERS], used[MAX_ORDERS] = {0};
        // 第三種策略以訂單距離數值的差異建立處理順序。
        double cur_d = 0.0;
        for (int s = 0; s < p_cnt; s++) {
            int best_k = -1;
            double best_diff = 1e18;
            for (int k = 0; k < p_cnt; k++) {
                if (used[k]) continue;
                double diff = fabs(g_orders[p_idx[k]].distance - cur_d);
                if (diff < best_diff) {
                    best_diff = diff;
                    best_k = k;
                }
            }
            if (best_k < 0) return;
            used[best_k] = 1;
            ordered[s] = p_idx[best_k];
            cur_d = g_orders[p_idx[best_k]].distance;
        }
        for (int i = 0; i < p_cnt; i++) p_idx[i] = ordered[i];
    }

    int assigned = 0;
    if(!automatic) append_log("===== 開始執行智慧訂單分配與路徑規劃 =====");
    // 逐筆重新搜尋合格車輛，讓前一筆指派後的載重納入判斷。
    for (int i = 0; i < p_cnt; i++) {
        int o_idx = p_idx[i];
        double pickup_distance;
        int best_v=nearest_eligible_vehicle(o_idx,&pickup_distance);

        char line[256];
        // 找到合格車輛後記錄原因並加入集貨批次。
        if (best_v != -1) {
            log_nearer_excluded(o_idx,best_v,pickup_distance);
            stage_order(o_idx,best_v);
            assigned++;
            snprintf(line, sizeof(line), "集貨指派 #%d: 訂單 %s (優先%d, %.1fkg, %.1fkm) -> 車輛 %s [接貨近似距離 %.1f km]",
                     assigned, g_orders[o_idx].order_id, g_orders[o_idx].priority,
                     g_orders[o_idx].weight, g_orders[o_idx].distance,
                     g_vehicles[best_v].vehicle_id, pickup_distance);
        } else {
            if(automatic)continue;
            snprintf(line, sizeof(line), "未指派: 訂單 %s (%.1fkg, %.1fkm) 無符合條件之可用車輛",
                     g_orders[o_idx].order_id, g_orders[o_idx].weight, g_orders[o_idx].distance);
        }
        append_log(line);
    }

    if(assigned || !automatic){save_all_data();refresh_current_view();}
}

// 在指定緩衝區位置附加格式化文字並回傳新位置
static int append_format(char *buf, size_t cap, int pos, const char *fmt, ...) {
    if (pos < 0 || (size_t)pos >= cap - 1) return (int)cap - 1;
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf + pos, cap - (size_t)pos, fmt, args);
    va_end(args);
    if (n < 0 || (size_t)n >= cap - (size_t)pos) { buf[pos] = 0; return (int)cap - 1; }
    return pos + n;
}

// 產生指定車輛的配送清單並輸出至紀錄區
static void action_generate_manifest(void) {
    DialogInput d = {0};
    d.mode=12; if(!run_input_dialog("選擇車輛配送清單",&d))return;

    int v_idx = find_vehicle_index(d.f1);
    if (v_idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該車輛。", "錯誤", MB_ICONERROR);
        return;
    }

    static char buf[MAX_ORDERS * 512 + 1024];
    int pos = snprintf(buf, sizeof(buf),
        "=== 配送清單 | 車輛 %s (%s) | 區域 %s | 載重 %.1f/%.1f kg ===\r\n",
        g_vehicles[v_idx].vehicle_id, g_vehicles[v_idx].driver_name, g_vehicles[v_idx].region,
        g_vehicles[v_idx].current_load, g_vehicles[v_idx].max_load);

    int cnt = 0;
    for (int i = 0; i < g_order_count; i++) {
        if (!g_orders[i].active) continue;
        if (strcmp(g_orders[i].assigned_vehicle_id, g_vehicles[v_idx].vehicle_id) == 0 &&
            (g_orders[i].status == ORD_PENDING || g_orders[i].status == ORD_DELIVERING || g_orders[i].status == ORD_STAGED)) {
            int c_idx = find_customer_index(g_orders[i].customer_id);
            const char *cname = (c_idx != -1) ? g_customers[c_idx].name : "未知";
            const char *addr = (c_idx != -1) ? g_customers[c_idx].address : "未知";
            pos = append_format(buf, sizeof(buf), pos,
                "%d. 單號:%s | 客戶:%s | 出貨地址:%s | 送達縣市:%s | 送達詳細地址:%s | 貨品:%s | %.1fkg | 優先:%d | %s\r\n",
                ++cnt, g_orders[i].order_id, cname, addr, c_idx>=0?g_customers[c_idx].destination:"未知", c_idx>=0&&g_customers[c_idx].destination_address[0]?g_customers[c_idx].destination_address:"待補填", g_orders[i].cargo_type,
                g_orders[i].weight, g_orders[i].priority, order_status_str(g_orders[i].status));
        }
    }
    if (cnt == 0) append_format(buf, sizeof(buf), pos, "目前無待執行訂單。\r\n");

    append_log(buf);
    msgbox_utf8(g_hMainWnd, "配送清單已顯示於排程紀錄區。", "車輛配送清單", MB_ICONINFORMATION);
}

// 選擇配送中訂單並進入結算流程
static void action_complete_order(void) {
    DialogInput d={0}; d.mode=17; if(!run_input_dialog("選擇要結算的訂單",&d))return;
    complete_selected_order(d.f1,1);
}
// 更新配送結果、建立歷史紀錄並同步車輛資料
static void complete_selected_order(const char *id,int preset) {
    DialogInput d={0};d.mode=8;strcpy(d.f1,id);
    snprintf(d.f2,MAX_LEN,"%d",preset);
    if (!run_input_dialog("結算 / 更新配送結果", &d)) return;

    int o_idx = find_order_index(d.f1);
    if (o_idx == -1) {
        msgbox_utf8(g_hMainWnd, "找不到該訂單。", "錯誤", MB_ICONERROR);
        return;
    }
    if (g_orders[o_idx].status == ORD_DELIVERED) {
        msgbox_utf8(g_hMainWnd, "該訂單已送達。", "提示", MB_ICONINFORMATION);
        return;
    }

    if (g_orders[o_idx].status != ORD_DELIVERING || find_vehicle_index(g_orders[o_idx].assigned_vehicle_id) < 0 || g_record_count >= MAX_RECORDS) {
        msgbox_utf8(g_hMainWnd, "訂單須已指派並配送中，且紀錄未達上限。", "錯誤", MB_ICONERROR);
        return;
    }
    int res = (atoi(d.f2) == 2) ? 0 : 1;
    if(strcmp(d.f2,"1")&&strcmp(d.f2,"2")){
        msgbox_utf8(g_hMainWnd,"請輸入 1 或 2。","錯誤",MB_ICONWARNING);return;
    }
    int destination_customer=find_customer_index(g_orders[o_idx].customer_id);
    if(res && (destination_customer<0 || city_index(g_customers[destination_customer].destination)<0)){msgbox_utf8(g_hMainWnd,"請先補填客戶送達縣市。","錯誤",MB_ICONWARNING);return;}
    update_elapsed();
    double duration=g_times[o_idx].dispatched?difftime(time(NULL),g_times[o_idx].dispatched)/3600.0:elapsed_exact(o_idx);
    // 將實際配送耗時限制在可表示的非負整數範圍。
    int hrs=(int)fmin((double)INT_MAX,fmax(0.0,duration));
    g_orders[o_idx].status = res ? ORD_DELIVERED : ORD_FAILED;
    if(res) g_times[o_idx].arrived=time(NULL);

    int v_idx = -1;
    if (g_orders[o_idx].assigned_vehicle_id[0] != '\0') {
        v_idx = find_vehicle_index(g_orders[o_idx].assigned_vehicle_id);
    }

    // 在紀錄容量允許時建立配送歷史資料。
    if (g_record_count < MAX_RECORDS) {
        DeliveryRecord rec = {0};
        /* 刪除歷史紀錄後仍須避免現有紀錄編號重複。 */
        for(int serial=1;serial<=MAX_RECORDS+1;serial++) {
            int used=0;snprintf(rec.record_id,sizeof(rec.record_id),"R%04d",serial);
            for(int r=0;r<g_record_count;r++)if(!strcmp(g_records[r].record_id,rec.record_id)){used=1;break;}
            if(!used)break;
        }
        strcpy(rec.order_id, g_orders[o_idx].order_id);
        strcpy(rec.vehicle_id, (v_idx != -1) ? g_vehicles[v_idx].vehicle_id : "NONE");
        strcpy(rec.driver_name, (v_idx != -1) ? g_vehicles[v_idx].driver_name : "N/A");
        rec.weight = g_orders[o_idx].weight;
        rec.distance = g_orders[o_idx].distance;
        rec.delivery_hours = hrs;
        rec.deadline_hours = g_orders[o_idx].deadline_hours;
        rec.success = res;
        rec.on_time = (res && elapsed_exact(o_idx) <= g_orders[o_idx].deadline_hours) ? 1 : 0;
        rec.timestamp = time(NULL);
        g_records[g_record_count++] = rec;
    }

    if (v_idx != -1) {
        /* 舊版已出發訂單尚未計趟；新版已於批次出發時計趟。 */
        if(!g_batch_counted[v_idx]) {g_vehicles[v_idx].total_trips++;g_batch_counted[v_idx]=1;}
        if (res) {g_vehicles[v_idx].total_loaded_weight += g_orders[o_idx].weight;
            int ci=find_customer_index(g_orders[o_idx].customer_id);
            if(ci>=0 && city_index(g_customers[ci].destination)>=0) {
                strcpy(g_batch_destination[v_idx],g_customers[ci].destination);
                strcpy(g_vehicles[v_idx].region,g_customers[ci].destination); /* 依實際結算順序更新最近成功送達地 */
            }
        }
        g_orders[o_idx].assigned_vehicle_id[0] = '\0';
    }

    sync_data_consistency();
    check_maintenance();
    save_all_data();

    char log_msg[256];
    snprintf(log_msg, sizeof(log_msg), "[結算完成] 訂單 %s -> %s (耗時 %d 小時)",
             g_orders[o_idx].order_id, order_status_str(g_orders[o_idx].status), hrs);
    append_log(log_msg);
    if(v_idx>=0 && g_vehicles[v_idx].current_load<=0.000001){char note[256];snprintf(note,sizeof(note),"[車輛位置] %s 現在位於 %s",g_vehicles[v_idx].vehicle_id,g_vehicles[v_idx].region);append_log(note);
        for(int i=0;i<g_order_count;i++){int ci=find_customer_index(g_orders[i].customer_id);if(g_orders[i].active && g_orders[i].status==ORD_PENDING && !g_orders[i].assigned_vehicle_id[0] && ci>=0 && city_distance(g_customers[ci].region,g_vehicles[v_idx].region)==0 && can_assign_order_to_vehicle(i,v_idx,NULL,0)){snprintf(note,sizeof(note),"[可安排配送] %s 尚有貨物（訂單 %s），車輛 %s 可安排配送。",g_vehicles[v_idx].region,g_orders[i].order_id,g_vehicles[v_idx].vehicle_id);append_log(note);}}
    }
    refresh_current_view();check_overdue();
    automation_tick();
}

/* =========================================================
 * 清單檢視（ListView）與效率分析更新
 * ========================================================= */
// 建立 ListView 表格欄位及設定欄寬
static void lv_add_col(HWND hList, int col, const char *title, int width) {
    LVCOLUMNW lvc = {0};
    wchar_t wtitle[64];
    utf8_to_wide(title, wtitle, 64);
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    lvc.cx = width;
    lvc.pszText = wtitle;
    lvc.iSubItem = col;
    ListView_InsertColumn(hList, col, &lvc);
}

// 新增 ListView 資料列並填入各欄文字
static void lv_add_row(HWND hList, int row, int cols, const char **texts) {
    LVITEMW lvi = {0};
    wchar_t wbuf[128];
    utf8_to_wide(texts[0], wbuf, 128);
    lvi.mask = LVIF_TEXT | LVIF_PARAM;
    lvi.lParam = row;
    lvi.iItem = row;
    lvi.iSubItem = 0;
    lvi.pszText = wbuf;
    ListView_InsertItem(hList, &lvi);

    for (int c = 1; c < cols; c++) {
        utf8_to_wide(texts[c], wbuf, 128);
        ListView_SetItemText(hList, row, c, wbuf);
    }
}

// 初始化各頁面表格的欄位設定
static void init_listviews_columns(void) {
    HWND hOrd = GetDlgItem(g_hMainWnd, ID_LIST_ORDERS);
    if (hOrd) {
        ListView_SetExtendedListViewStyle(hOrd, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        lv_add_col(hOrd, 0, "訂單編號", 90);
        lv_add_col(hOrd, 1, "客戶編號", 85);
        lv_add_col(hOrd, 2, "出貨縣市", 90);
        lv_add_col(hOrd, 3, "貨品", 95);
        lv_add_col(hOrd, 4, "重量(kg)", 75);
        lv_add_col(hOrd, 5, "距離(km)", 75);
        lv_add_col(hOrd, 6, "已耗/期限", 145);
        lv_add_col(hOrd, 7, "優先度", 65);
        lv_add_col(hOrd, 8, "狀態", 80);
        lv_add_col(hOrd, 9, "指派車輛", 95);
    }

    HWND hCust = GetDlgItem(g_hMainWnd, ID_LIST_CUSTOMERS);
    if (hCust) {
        ListView_SetExtendedListViewStyle(hCust, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        lv_add_col(hCust, 0, "客戶編號", 95);
        lv_add_col(hCust, 1, "客戶姓名", 110);
        lv_add_col(hCust, 2, "出貨縣市", 90);
        lv_add_col(hCust, 3, "出貨詳細地址", 260);
        lv_add_col(hCust, 4, "送達縣市", 100);
        lv_add_col(hCust, 5, "送達詳細地址", 260);
    }

    HWND hVeh = GetDlgItem(g_hMainWnd, ID_LIST_VEHICLES);
    if (hVeh) {
        ListView_SetExtendedListViewStyle(hVeh, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        lv_add_col(hVeh, 0, "車輛編號", 95);
        lv_add_col(hVeh, 1, "車輛類型", 100);
        lv_add_col(hVeh, 2, "目前所在縣市", 115);
        lv_add_col(hVeh, 3, "配送人員", 110);
        lv_add_col(hVeh, 4, "目前/最大載重", 130);
        lv_add_col(hVeh, 5, "車輛狀態", 90);
        lv_add_col(hVeh, 6, "累計趟次", 85);
        lv_add_col(hVeh,7,"保養後趟次",105);
        lv_add_col(hVeh,8,"保養後小時",115);
    }

    HWND hRec = GetDlgItem(g_hMainWnd, ID_LIST_RECORDS);
    if (hRec) {
        ListView_SetExtendedListViewStyle(hRec, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        lv_add_col(hRec, 0, "紀錄編號", 85);
        lv_add_col(hRec, 1, "訂單編號", 85);
        lv_add_col(hRec, 2, "車輛編號", 85);
        lv_add_col(hRec, 3, "人員", 95);
        lv_add_col(hRec, 4, "重量(kg)", 80);
        lv_add_col(hRec, 5, "耗時/期限", 85);
        lv_add_col(hRec, 6, "結果", 75);
        lv_add_col(hRec, 7, "準時", 70);
    }
}

// 重新統計配送效率並更新紀錄表格
static void refresh_analytics_panel(void) {
    HWND hStats = GetDlgItem(g_hMainWnd, ID_TXT_STATS);
    HWND hRec = GetDlgItem(g_hMainWnd, ID_LIST_RECORDS);

    int total = g_record_count, succ = 0, ontime = 0;
    double sum_h = 0.0;
    for (int i = 0; i < total; i++) {
        sum_h += g_records[i].delivery_hours;
        if (g_records[i].success) succ++;
        if (g_records[i].on_time) ontime++;
    }

    double avg_h = (total > 0) ? sum_h / total : 0.0;
    double succ_r = (total > 0) ? (succ * 100.0 / total) : 0.0;
    double ontime_r = (total > 0) ? (ontime * 100.0 / total) : 0.0;

    double util_sum = 0.0;
    int v_cnt = 0;
    for (int v = 0; v < g_vehicle_count; v++) {
        if (!g_vehicles[v].active) continue;
        v_cnt++;
        double ref_l = (g_vehicles[v].total_trips > 0)
                     ? (g_vehicles[v].total_loaded_weight / g_vehicles[v].total_trips)
                     : g_vehicles[v].current_load;
        double u = (g_vehicles[v].max_load > 0) ? (ref_l / g_vehicles[v].max_load) * 100.0 : 0.0;
        if (u > 100.0) u = 100.0;
        util_sum += u;
    }
    double avg_u = (v_cnt > 0) ? util_sum / v_cnt : 0.0;
    int anomalies = total - ontime;

    static char report[MAX_ORDERS * 512 + MAX_VEHICLES * MAX_VEHICLES * 256 + 2048];
    int pos = snprintf(report, sizeof(report),
        "【配送效率指標】  平均耗時: %.2f hr  |  成功率: %.1f%%  |  準時率: %.1f%%  |  平均載重率: %.1f%%  |  歷史異常: %d 次\r\n"
        "【異常偵測結果】\r\n",
        avg_h, succ_r, ontime_r, avg_u, anomalies);

    int alert_cnt = 0;
    for (int i = 0; i < g_order_count; i++) {
        if (!g_orders[i].active) continue;
        if (g_orders[i].status != ORD_DELIVERED && g_orders[i].status != ORD_CANCELLED) {
            int rem = g_orders[i].deadline_hours - g_orders[i].elapsed_hours;
            if (is_overdue(i)) {
                pos = append_format(report, sizeof(report), pos,
                    "  * [逾期待處理] 訂單 %s 已耗 %.1f / %d 小時，超時警示保留至送達或取消。\r\n",
                    g_orders[i].order_id, elapsed_exact(i), g_orders[i].deadline_hours);
                alert_cnt++;
            } else if (rem <= 2) {
                pos = append_format(report, sizeof(report), pos,
                    "  * [即將逾期] 訂單 %s 剩餘 %d 小時 (%d/%dh)\r\n",
                    g_orders[i].order_id, rem, g_orders[i].elapsed_hours, g_orders[i].deadline_hours);
                alert_cnt++;
            }
            if (g_orders[i].elapsed_hours >= 12) {
                pos = append_format(report, sizeof(report), pos,
                    "  * [長時間未完成] 訂單 %s 已耗時 %d 小時，狀態: %s\r\n",
                    g_orders[i].order_id, g_orders[i].elapsed_hours, order_status_str(g_orders[i].status));
                alert_cnt++;
            }
        }
    }

    for (int i = 0; i < g_vehicle_count; i++) {
        if (!g_vehicles[i].active || g_vehicles[i].status == VEH_MAINTENANCE) continue;
        double ui = (g_vehicles[i].max_load > 0) ? (g_vehicles[i].current_load / g_vehicles[i].max_load) * 100.0 : 0.0;
        for (int j = i + 1; j < g_vehicle_count; j++) {
            if (!g_vehicles[j].active || g_vehicles[j].status == VEH_MAINTENANCE) continue;
            if (strcmp(g_vehicles[i].region, g_vehicles[j].region) == 0) {
                double uj = (g_vehicles[j].max_load > 0) ? (g_vehicles[j].current_load / g_vehicles[j].max_load) * 100.0 : 0.0;
                if (fabs(ui - uj) >= 50.0) {
                    pos = append_format(report, sizeof(report), pos,
                        "  * [負載不均] 區域 %s 車輛 %s (%.1f%%) 與 %s (%.1f%%) 差距 %.1f%%\r\n",
                        g_vehicles[i].region, g_vehicles[i].vehicle_id, ui,
                        g_vehicles[j].vehicle_id, uj, fabs(ui - uj));
                    alert_cnt++;
                }
            }
        }
    }

    if (alert_cnt == 0) {
        append_format(report, sizeof(report), pos, "  * 目前無逾期、長時間未完成或負載不均異常。\r\n");
    }

    if (hStats) set_wnd_text_utf8(hStats, report);

    if (hRec) {
        ListView_DeleteAllItems(hRec);
        int r_idx = 0;
        for (int i = 0; i < g_record_count; i++) {
            char b_w[32], b_h[32];
            snprintf(b_w, sizeof(b_w), "%.1f", g_records[i].weight);
            snprintf(b_h, sizeof(b_h), "%d/%dh", g_records[i].delivery_hours, g_records[i].deadline_hours);
            const char *cols[8] = {
                g_records[i].record_id, g_records[i].order_id, g_records[i].vehicle_id,
                g_records[i].driver_name, b_w, b_h,
                (find_order_index(g_records[i].order_id)>=0 && g_orders[find_order_index(g_records[i].order_id)].status==ORD_CANCELLED) ? "已取消" : (g_records[i].success ? "成功" : "失敗"),
                (find_order_index(g_records[i].order_id)>=0 && g_orders[find_order_index(g_records[i].order_id)].status==ORD_CANCELLED) ? "已取消" : (g_records[i].on_time ? "是" : "否")
            };
            lv_add_row(hRec, r_idx++, 8, cols);
        }
        apply_sort(3);
    }
}

// 依目前資料更新各頁表格與畫面內容
void refresh_current_view(void) {
    HWND hOrd = GetDlgItem(g_hMainWnd, ID_LIST_ORDERS);
    wchar_t selected_orders[MAX_ORDERS][MAX_LEN];
    wchar_t focused_order[MAX_LEN]=L"", anchor_order[MAX_LEN]=L"";
    int selected_count=0;
    if (hOrd) {
        /* 自動分配或保養刷新時，保留多選、焦點與 Shift 選取起點。 */
        for(int r=ListView_GetNextItem(hOrd,-1,LVNI_SELECTED);r>=0 && selected_count<MAX_ORDERS;r=ListView_GetNextItem(hOrd,r,LVNI_SELECTED))
            ListView_GetItemText(hOrd,r,0,selected_orders[selected_count++],MAX_LEN);
        int focus=ListView_GetNextItem(hOrd,-1,LVNI_FOCUSED);
        int anchor=ListView_GetSelectionMark(hOrd);
        if(focus>=0)ListView_GetItemText(hOrd,focus,0,focused_order,MAX_LEN);
        if(anchor>=0)ListView_GetItemText(hOrd,anchor,0,anchor_order,MAX_LEN);
        HWND hFilter = GetDlgItem(g_hMainWnd, ID_CMB_ORD_FILTER);
        int sel = hFilter ? (int)SendMessageW(hFilter, CB_GETCURSEL, 0, 0) : 0;
        ListView_DeleteAllItems(hOrd);
        int row = 0;
        for (int i = 0; i < g_order_count; i++) {
            if (!g_orders[i].active) continue;
            if (sel >= 1 && sel <= 6 && (int)g_orders[i].status != (sel - 1)) continue;

            int c_idx = find_customer_index(g_orders[i].customer_id);
            const char *reg = (c_idx != -1) ? g_customers[c_idx].region : "未知";
            char b_w[32], b_d[32], b_t[32], b_p[16];
            snprintf(b_w, sizeof(b_w), "%.1f", g_orders[i].weight);
            snprintf(b_d, sizeof(b_d), "%.1f", g_orders[i].distance);
            char duration[24];format_elapsed(i,duration,sizeof(duration));
            snprintf(b_t,sizeof(b_t),"%s / %dh",duration,g_orders[i].deadline_hours);
            snprintf(b_p, sizeof(b_p), "P%d", g_orders[i].priority);

            const char *cols[10] = {
                g_orders[i].order_id, g_orders[i].customer_id, reg, g_orders[i].cargo_type,
                b_w, b_d, b_t, b_p, order_status_str(g_orders[i].status),
                g_orders[i].assigned_vehicle_id[0] ? g_orders[i].assigned_vehicle_id : "未指派"
            };
            lv_add_row(hOrd, row++, 10, cols);
        }
    }

    HWND hCust = GetDlgItem(g_hMainWnd, ID_LIST_CUSTOMERS);
    if (hCust) {
        ListView_DeleteAllItems(hCust);
        int row = 0;
        for (int i = 0; i < g_customer_count; i++) {
            if (!g_customers[i].active) continue;
            const char *cols[6] = {
                g_customers[i].id, g_customers[i].name, g_customers[i].region, g_customers[i].address, g_customers[i].destination[0]?g_customers[i].destination:"待補填", g_customers[i].destination_address[0]?g_customers[i].destination_address:"待補填"
            };
            lv_add_row(hCust, row++, 6, cols);
        }
    }

    HWND hVeh = GetDlgItem(g_hMainWnd, ID_LIST_VEHICLES);
    if (hVeh) {
        HWND hChk = GetDlgItem(g_hMainWnd, ID_CHK_ONLY_AVAIL);
        int only_av = hChk ? (SendMessageW(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED) : 0;
        ListView_DeleteAllItems(hVeh);
        int row = 0;
        for (int i = 0; i < g_vehicle_count; i++) {
            if (!g_vehicles[i].active) continue;
            if (only_av && g_vehicles[i].status != VEH_AVAILABLE) continue;

            char b_load[64], b_trips[32];
            snprintf(b_load, sizeof(b_load), "%.1f / %.1f kg", g_vehicles[i].current_load, g_vehicles[i].max_load);
            snprintf(b_trips, sizeof(b_trips), "%d", g_vehicles[i].total_trips);
            char mt[32], mh[32]; snprintf(mt,sizeof(mt),"%d",g_vehicles[i].total_trips-g_maintenance[i].base_trips);
            snprintf(mh,sizeof(mh),"%.2f",fmax(0.0,difftime(time(NULL),g_maintenance[i].serviced)/3600.0));
            const char *cols[9] = {
                g_vehicles[i].vehicle_id, g_vehicles[i].vehicle_type, g_vehicles[i].region,
                g_vehicles[i].driver_name, b_load, vehicle_status_str(g_vehicles[i].status), b_trips, mt, mh
            };
            lv_add_row(hVeh, row++, 9, cols);
        }
    }

    refresh_analytics_panel();
    refresh_times_panel();

    for(int k=0;k<3;k++) apply_sort(k);
    if(hOrd){
        int anchor=-1;
        for(int r=0;r<ListView_GetItemCount(hOrd);r++){
            wchar_t id[MAX_LEN];ListView_GetItemText(hOrd,r,0,id,MAX_LEN);
            for(int k=0;k<selected_count;k++)if(!wcscmp(id,selected_orders[k])){
                ListView_SetItemState(hOrd,r,LVIS_SELECTED,LVIS_SELECTED);break;
            }
            if(focused_order[0]&&!wcscmp(id,focused_order))ListView_SetItemState(hOrd,r,LVIS_FOCUSED,LVIS_FOCUSED);
            if(anchor_order[0]&&!wcscmp(id,anchor_order))anchor=r;
        }
        ListView_SetSelectionMark(hOrd,anchor);
    }
}

/* =========================================================
 * 分頁建立與切換
 * ========================================================= */
// 登記頁面控制項以便統一管理顯示狀態
static HWND reg_ctrl(HWND h) {
    if (g_pageCtrlCount < (int)(sizeof(g_pageCtrls)/sizeof(g_pageCtrls[0]))) g_pageCtrls[g_pageCtrlCount++] = h;
    SendMessageW(h, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    return h;
}

// 建立按鈕並設定字型
static HWND make_btn(int id, const char *text, int x, int y, int w, int h, int bold) {
    wchar_t wtext[128];
    utf8_to_wide(text, wtext, 128);
    HWND btn = CreateWindowExW(0, L"BUTTON", wtext,
        WS_CHILD | BS_PUSHBUTTON, x, y, w, h,
        g_hMainWnd, (HMENU)(INT_PTR)id, g_hInst, NULL);
    reg_ctrl(btn);
    if (bold) SendMessageW(btn, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
    return btn;
}

// 建立各功能頁的按鈕、表格與其他控制項
static void create_all_page_controls(void) {
    int x0 = 200, y0 = 24;

    /* Tab 0: 客戶與訂單管理 */
    make_btn(ID_BTN_DELETE_ORD, "刪除訂單", x0+460, y0, 105, 32, 0);
    make_btn(ID_BTN_ADD_CUST, "新增客戶", x0+120, y0+318, 100, 28, 1);
    make_btn(ID_BTN_ADD_ORD, "新增訂單", x0, y0, 105, 32, 1);
    make_btn(ID_BTN_EDIT_ORD, "修改訂單", x0 + 115, y0, 105, 32, 0);
    make_btn(ID_BTN_CANCEL_ORD, "取消訂單", x0 + 230, y0, 105, 32, 0);
    make_btn(ID_BTN_ORD_STATUS, "更新狀態", x0 + 345, y0, 105, 32, 0);

    HWND hLblF = CreateWindowExW(0, L"STATIC", L"狀態篩選:", WS_CHILD,
        x0, y0 + 47, 75, 22, g_hMainWnd, (HMENU)ID_LBL_FILTER, g_hInst, NULL);
    reg_ctrl(hLblF);

    HWND hCmbF = CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | CBS_DROPDOWNLIST, x0 + 80, y0 + 44, 170, 180,
        g_hMainWnd, (HMENU)ID_CMB_ORD_FILTER, g_hInst, NULL);
    reg_ctrl(hCmbF);
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"全部訂單");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"待配送");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"配送中");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"已送達");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"配送失敗");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"已取消");
    SendMessageW(hCmbF, CB_ADDSTRING, 0, (LPARAM)L"已指派，待出發");
    SendMessageW(hCmbF, CB_SETCURSEL, 0, 0);

    HWND hOrdList = CreateWindowExW(WS_EX_CLIENTEDGE, L"SysListView32", L"",
        WS_CHILD | LVS_REPORT | LVS_SHOWSELALWAYS, x0, y0 + 44, 795, 265,
        g_hMainWnd, (HMENU)ID_LIST_ORDERS, g_hInst, NULL);
    reg_ctrl(hOrdList);

    HWND hLblC = CreateWindowExW(0, L"STATIC", L"客戶資料總覽", WS_CHILD,
        x0, y0 + 318, 200, 22, g_hMainWnd, (HMENU)ID_LBL_CUSTOMERS, g_hInst, NULL);
    reg_ctrl(hLblC);
    SendMessageW(hLblC, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

    HWND hCustList = CreateWindowExW(WS_EX_CLIENTEDGE, L"SysListView32", L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, x0, y0 + 342, 795, 195,
        g_hMainWnd, (HMENU)ID_LIST_CUSTOMERS, g_hInst, NULL);
    reg_ctrl(hCustList);
    make_btn(ID_BTN_FIND_ORDER,"搜尋訂單",x0+575,y0,105,32,0);
    make_btn(ID_BTN_EDIT_CUST,"修改客戶",x0+205,y0+318,100,28,0);
    make_btn(ID_BTN_DELETE_CUST,"刪除客戶",x0+315,y0+318,100,28,0);
    make_btn(ID_BTN_IMPORT_CUST,"匯入 CSV",x0+425,y0+318,105,28,0);
    make_btn(ID_BTN_FIND_CUST,"搜尋客戶",x0+540,y0+318,100,28,0);

    /* Tab 1: 車輛與人員管理 */
    make_btn(ID_BTN_ADD_VEH, "新增車輛", x0, y0, 110, 32, 1);
    make_btn(ID_BTN_EDIT_VEH, "修改車輛", x0 + 120, y0, 110, 32, 0);
    make_btn(ID_BTN_ASSIGN_DRV, "指派人員", x0 + 240, y0, 110, 32, 0);
    make_btn(ID_BTN_VEH_STATUS, "更新車況", x0 + 360, y0, 110, 32, 0);

    HWND hChkAv = CreateWindowExW(0, L"BUTTON", L"僅顯示可用車輛",
        WS_CHILD | BS_AUTOCHECKBOX, x0 + 490, y0 + 5, 180, 24,
        g_hMainWnd, (HMENU)ID_CHK_ONLY_AVAIL, g_hInst, NULL);
    reg_ctrl(hChkAv);

    HWND hVehList = CreateWindowExW(WS_EX_CLIENTEDGE, L"SysListView32", L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, x0, y0 + 44, 795, 493,
        g_hMainWnd, (HMENU)ID_LIST_VEHICLES, g_hInst, NULL);
    reg_ctrl(hVehList);
    make_btn(ID_BTN_FIND_VEH,"搜尋車輛",x0+680,y0,105,32,0);
    make_btn(ID_BTN_MAINT_CONFIG,"自動保養設定",x0,y0+42,155,30,0);

    /* Tab 2: 訂單分配與智慧排程 */
    make_btn(ID_BTN_MANUAL_ASSIGN, "手動指派", x0, y0, 110, 32, 1);
    make_btn(ID_BTN_UNASSIGN_ORD, "取消指派", x0 + 120, y0, 110, 32, 0);
    make_btn(ID_BTN_MANIFEST, "配送清單", x0 + 240, y0, 110, 32, 0);
    make_btn(ID_BTN_COMPLETE_ORD, "結算訂單", x0 + 360, y0, 110, 32, 1);
    make_btn(ID_BTN_DEPART,"立即出發（全部集貨）",x0+480,y0,205,32,1);

    HWND hCmbS = CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | CBS_DROPDOWNLIST, x0, y0 + 44, 330, 150,
        g_hMainWnd, (HMENU)ID_CMB_STRATEGY, g_hInst, NULL);
    reg_ctrl(hCmbS);
    SendMessageW(hCmbS, CB_ADDSTRING, 0, (LPARAM)L"策略 1：優先級排程 (Priority Scheduling)");
    SendMessageW(hCmbS, CB_ADDSTRING, 0, (LPARAM)L"策略 2：最近接貨距離優先");
    SendMessageW(hCmbS, CB_ADDSTRING, 0, (LPARAM)L"策略 3：距離差近似排序");
    SendMessageW(hCmbS, CB_SETCURSEL, 0, 0);

    make_btn(ID_BTN_SMART_DISPATCH, "執行智慧分配與路徑規劃", x0 + 345, y0 + 42, 230, 32, 1);
    make_btn(ID_BTN_AUTO_DISPATCH,g_auto_dispatch?"停止全自動分配":"啟動全自動分配",x0+585,y0+42,190,32,1);

    HWND hLog = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
        x0, y0 + 86, 795, 451, g_hMainWnd, (HMENU)ID_TXT_LOG, g_hInst, NULL);
    reg_ctrl(hLog);
    SendMessageW(hLog, EM_SETLIMITTEXT, 0x7FFFFFFE, 0);
    SendMessageW(hLog, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

    /* Tab 3: 效率分析與異常偵測 */
    make_btn(ID_BTN_REFRESH_STATS, "重新分析與偵測", x0, y0, 165, 32, 1);

    HWND hStats = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
        x0, y0 + 44, 795, 195, g_hMainWnd, (HMENU)ID_TXT_STATS, g_hInst, NULL);
    reg_ctrl(hStats);
    SendMessageW(hStats, EM_SETLIMITTEXT, 0x7FFFFFFE, 0);
    SendMessageW(hStats, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

    HWND hRecList = CreateWindowExW(WS_EX_CLIENTEDGE, L"SysListView32", L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, x0, y0 + 250, 795, 287,
        g_hMainWnd, (HMENU)ID_LIST_RECORDS, g_hInst, NULL);
    reg_ctrl(hRecList);

    make_btn(ID_BTN_FIND_TIME,"搜尋時間",x0,y0,105,32,0);
    make_btn(ID_BTN_EDIT_TIME,"修改時間",x0+115,y0,105,32,0);
    HWND timeList=CreateWindowExW(WS_EX_CLIENTEDGE,WC_LISTVIEWW,L"",WS_CHILD|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,x0,y0+44,795,493,g_hMainWnd,(HMENU)ID_LIST_TIMES,g_hInst,NULL);
    reg_ctrl(timeList);
    ListView_SetExtendedListViewStyle(timeList,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
    const char *headers[]={"訂單編號","下訂時間","派送時間","送達時間","配送期限","已耗時間","狀態"};
    int widths[]={100,165,165,165,165,90,90};
    for(int i=0;i<7;i++) lv_add_col(timeList,i,headers[i],widths[i]);
    init_listviews_columns();
}

// 切換功能頁面及顯示對應控制項
static void switch_tab(int tab_idx) {
    g_current_tab=tab_idx;
    const int ids[5][18]={
        {ID_BTN_ADD_CUST,ID_BTN_ADD_ORD,ID_BTN_EDIT_ORD,ID_BTN_CANCEL_ORD,ID_BTN_ORD_STATUS,ID_CMB_ORD_FILTER,ID_LIST_ORDERS,ID_LIST_CUSTOMERS,ID_LBL_FILTER,ID_LBL_CUSTOMERS,ID_BTN_FIND_ORDER,ID_BTN_EDIT_CUST,ID_BTN_DELETE_CUST,ID_BTN_IMPORT_CUST,ID_BTN_FIND_CUST,ID_BTN_DELETE_ORD,0},
        {ID_BTN_ADD_VEH,ID_BTN_EDIT_VEH,ID_BTN_ASSIGN_DRV,ID_BTN_VEH_STATUS,ID_CHK_ONLY_AVAIL,ID_LIST_VEHICLES,ID_BTN_FIND_VEH,ID_BTN_MAINT_CONFIG,0},
        {ID_BTN_MANUAL_ASSIGN,ID_BTN_UNASSIGN_ORD,ID_CMB_STRATEGY,ID_BTN_SMART_DISPATCH,ID_BTN_MANIFEST,ID_BTN_COMPLETE_ORD,ID_TXT_LOG,ID_BTN_AUTO_DISPATCH,ID_BTN_DEPART,0},
        {ID_BTN_REFRESH_STATS,ID_TXT_STATS,ID_LIST_RECORDS,0},
        {ID_BTN_FIND_TIME,ID_BTN_EDIT_TIME,ID_LBL_TIMES,ID_LIST_TIMES,0}
    };
    for(int i=0;i<g_pageCtrlCount;i++) ShowWindow(g_pageCtrls[i],SW_HIDE);
    for(int i=0;i<18 && ids[tab_idx][i];i++) ShowWindow(GetDlgItem(g_hMainWnd,ids[tab_idx][i]),SW_SHOW);
    layout_pages(); refresh_current_view();
}

/* 新增功能：客戶維護、CSV、搜尋、排序、時間及警示。 */
// 依指定位置與尺寸調整控制項
static void move_control(int id,int x,int y,int w,int h) {
    HWND c=GetDlgItem(g_hMainWnd,id); if(c) MoveWindow(c,x,y,w,h,TRUE);
}
// 依主視窗大小重新配置各頁控制項
static void layout_pages(void) {
    RECT r; if(!g_hMainWnd || !GetClientRect(g_hMainWnd,&r)) return;
    int w=r.right-220, bottom=r.bottom-20;
    if(w<790) w=790; if(bottom<520) bottom=520;
    int split=85+(bottom-85)*55/100;
    move_control(ID_LIST_ORDERS,200,100,w,split-100);
    move_control(ID_LBL_CUSTOMERS,200,split+12,120,25);
    move_control(ID_BTN_ADD_CUST,325,split+6,100,28);
    move_control(ID_BTN_EDIT_CUST,435,split+6,100,28);
    move_control(ID_BTN_DELETE_CUST,545,split+6,100,28);
    move_control(ID_BTN_IMPORT_CUST,655,split+6,105,28);
    move_control(ID_BTN_FIND_CUST,770,split+6,100,28);
    move_control(ID_LIST_CUSTOMERS,200,split+40,w,bottom-split-40);
    move_control(ID_LIST_VEHICLES,200,104,w,bottom-104);
    move_control(ID_TXT_LOG,200,110,w,bottom-110);
    int statsEnd=68+(bottom-68)*40/100;
    move_control(ID_TXT_STATS,200,68,w,statsEnd-68);
    move_control(ID_LIST_RECORDS,200,statsEnd+12,w,bottom-statsEnd-12);
    move_control(ID_LIST_TIMES,200,68,w,bottom-68);
}
// 取得指定表格中目前選取資料的編號
static int selected_id(int target,char *id) {
    HWND list=GetDlgItem(g_hMainWnd,g_list_ids[target]);
    int row=ListView_GetNextItem(list,-1,LVNI_SELECTED); wchar_t text[MAX_LEN];
    if(row<0) return 0;
    ListView_GetItemText(list,row,0,text,MAX_LEN);wide_to_utf8(text,id,MAX_LEN);return id[0]!=0;
}
// 檢查是否已選取資料，未選取時顯示提示
static int require_selection(int target,char *id) {
    HWND list=GetDlgItem(g_hMainWnd,g_list_ids[target]);
    if(list && ListView_GetSelectedCount(list)>1){
        msgbox_utf8(g_hMainWnd,"此功能一次只能處理一筆資料，請僅選取一筆。多選可使用刪除訂單。","提示",MB_ICONINFORMATION);return 0;
    }
    if(selected_id(target,id))return 1;
    msgbox_utf8(g_hMainWnd,"請先在表格中選取一筆資料。","提示",MB_ICONINFORMATION);return 0;
}
// 修改選取客戶的聯絡與配送地址資料
static void action_edit_customer(void) {
    DialogInput d={0}; d.mode=14;
    if(!require_selection(1,d.f1))return;
    int idx=find_customer_index(d.f1);
    if(idx<0) {msgbox_utf8(g_hMainWnd,"找不到客戶。","錯誤",MB_ICONERROR);return;}
    d.mode=13; Customer *c=&g_customers[idx];
    strcpy(d.f2,c->name);strcpy(d.f3,c->region);strcpy(d.f4,c->address);strcpy(d.f5,c->destination);strcpy(d.f6,c->destination_address);
    if(!run_input_dialog("修改客戶資料",&d))return;
    if(strcmp(d.f1,c->id)||!d.f2[0]||!d.f3[0]||!d.f4[0]||city_index(d.f3)<0||city_index(d.f5)<0||!d.f6[0]) {msgbox_utf8(g_hMainWnd,"編號不可修改，其他欄位不可空白。","錯誤",MB_ICONERROR);return;}
    if(strcmp(d.f3,c->region)||(c->destination[0]&&strcmp(d.f5,c->destination))||strcmp(d.f4,c->address)||(c->destination_address[0]&&strcmp(d.f6,c->destination_address))) for(int i=0;i<g_order_count;i++) {
        if(g_orders[i].active && !strcmp(g_orders[i].customer_id,c->id) && g_orders[i].assigned_vehicle_id[0]) {
            msgbox_utf8(g_hMainWnd,"客戶尚有指派訂單，請先解除指派再修改區域。","錯誤",MB_ICONERROR);return;
        }
    }
    strcpy(c->name,d.f2);strcpy(c->region,d.f3);strcpy(c->address,d.f4);strcpy(c->destination,d.f5);strcpy(c->destination_address,d.f6);save_all_data();refresh_current_view();
}
// 執行指定客戶的刪除操作
static void action_delete_customer(void) {
    DialogInput d={0};d.mode=14;
    if(!require_selection(1,d.f1))return;
    int idx=find_customer_index(d.f1);
    if(idx<0){msgbox_utf8(g_hMainWnd,"找不到客戶。","錯誤",MB_ICONERROR);return;}
    for(int i=0;i<g_order_count;i++) if(!strcmp(g_orders[i].customer_id,d.f1)) {
        msgbox_utf8(g_hMainWnd,"此客戶已有訂單紀錄，為保留歷史資料不可刪除。","提示",MB_ICONWARNING);return;
    }
    if(msgbox_utf8(g_hMainWnd,"確定刪除此客戶？","確認刪除",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    memmove(&g_customers[idx],&g_customers[idx+1],(size_t)(g_customer_count-idx-1)*sizeof(Customer));g_customer_count--;
    save_all_data();refresh_current_view();
}
/* CSV 六欄，支援雙引號、引號內逗號、雙引號跳脫及跨行欄位。 */
// 解析 CSV 資料列與欄位內容
static int csv_row(FILE *fp,char fields[6][MAX_LEN]) {
    int c,col=0,len=0,quoted=0,closed=0,invalid=0,seen=0;
    memset(fields,0,6*MAX_LEN);
    while((c=fgetc(fp))!=EOF) {
        seen=1;
        if(quoted) {
            if(c=='"') {int nextChar=fgetc(fp); if(nextChar=='"') c='"'; else {quoted=0;closed=1;if(nextChar!=EOF)ungetc(nextChar,fp);continue;}}
        } else {
            if(c=='\r'||c=='\n') {if(c=='\r'){int nextChar=fgetc(fp);if(nextChar!=EOF&&nextChar!='\n')ungetc(nextChar,fp);}break;}
            if(c==','){col++;len=0;closed=0;continue;}
            if(c=='"'&&len==0&&!closed){quoted=1;continue;}
            if(closed||c=='"')invalid=1;
        }
        if(col>=6||len>=MAX_LEN-1||c==0)invalid=1;
        else fields[col][len++]=(char)c;
    }
    if(!seen)return 0;
    if(quoted||col!=5||invalid)return -1;
    for(int i=0;i<6;i++) if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,fields[i],-1,NULL,0))return -1;
    return 1;
}
// 選擇 CSV 檔案並匯入客戶資料
static void action_import_csv(void) {
    wchar_t path[32768]={0}; OPENFILENAMEW ofn={0};
    ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=g_hMainWnd;ofn.lpstrFile=path;ofn.nMaxFile=32768;
    ofn.lpstrFilter=L"CSV 檔案 (*.csv)\0*.csv\0所有檔案\0*.*\0";ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&ofn))return;
    FILE *fp=_wfopen(path,L"rb");if(!fp){msgbox_utf8(g_hMainWnd,"無法開啟 CSV。","錯誤",MB_ICONERROR);return;}
    unsigned char bom[3];if(fread(bom,1,3,fp)!=3||memcmp(bom,"\xEF\xBB\xBF",3))rewind(fp);
    int added=0,skipped=0,n,first=1;char f[6][MAX_LEN];
    while((n=csv_row(fp,f))!=0){
        if(first){first=0;if(n==1&&(!strcmp(f[0],"客戶編號")||!_stricmp(f[0],"id")||!_stricmp(f[0],"customer_id")))continue;}
        if(n<0||!f[0][0]||!f[1][0]||!f[2][0]||!f[3][0]||city_index(f[2])<0||city_index(f[4])<0||!f[5][0]||find_customer_index(f[0])>=0||g_customer_count>=MAX_CUSTOMERS){skipped++;continue;}
        Customer c={0};strcpy(c.id,f[0]);strcpy(c.name,f[1]);strcpy(c.region,f[2]);strcpy(c.address,f[3]);strcpy(c.destination,f[4]);strcpy(c.destination_address,f[5]);c.active=1;g_customers[g_customer_count++]=c;added++;
    }
    fclose(fp);save_all_data();refresh_current_view();char message[200];snprintf(message,sizeof(message),"匯入完成：新增 %d 筆，略過 %d 筆（重複、格式錯誤或超過上限）。",added,skipped);msgbox_utf8(g_hMainWnd,message,"CSV 匯入結果",MB_ICONINFORMATION);
}
/* 排序使用快照及穩定的 lParam，不在排序回呼讀取變動中的控制項。 */
/* 自然排序：逐段比較數字長度與數字內容，不轉成整數，避免溢位。 */
// 判斷寬字元是否為 ASCII 數字
static int id_digit(wchar_t c){return c>=L'0' && c<=L'9';}
// 以自然順序比較編號，避免 10 排在 2 前面
static int natural_id_compare(const wchar_t *x,const wchar_t *y){
    const wchar_t *original_x=x,*original_y=y;
    while(*x && *y){
        if(id_digit(*x)&&id_digit(*y)){
            const wchar_t *xe=x,*ye=y,*xs=x,*ys=y;
            while(id_digit(*xe))xe++;
            while(id_digit(*ye))ye++;
            while(xs<xe && *xs==L'0')xs++;
            while(ys<ye && *ys==L'0')ys++;
            size_t xn=(size_t)(xe-xs),yn=(size_t)(ye-ys);
            if(xn!=yn)return xn<yn?-1:1;
            int cmp=wcsncmp(xs,ys,xn);
            if(cmp)return cmp<0?-1:1;
            x=xe;y=ye;
        }else{
            wchar_t a=*x,b=*y;
            if(a>=L'A'&&a<=L'Z')a+=L'a'-L'A';
            if(b>=L'A'&&b<=L'Z')b+=L'a'-L'A';
            if(a!=b)return a<b?-1:1;
            x++;y++;
        }
    }
    if(*x||*y)return *x?1:-1;
    /* 數值相同時以原字串決定順序，例如 01 與 1。 */
    int cmp=wcscmp(original_x,original_y);
    return (cmp>0)-(cmp<0);
}
typedef struct { wchar_t (*keys)[256]; int numeric,desc,duration,identifier; } SortCtx;
// 依目前排序欄位及方向比較表格資料列
static int CALLBACK compare_rows(LPARAM a,LPARAM b,LPARAM param) {
    SortCtx *ctx=(SortCtx*)param;const wchar_t *x=ctx->keys[a],*y=ctx->keys[b];int result;
    if(ctx->duration){long long h1=0,h2=0;int m1=0,m2=0,s1=0,s2=0;swscanf(x,L"%lld:%d:%d",&h1,&m1,&s1);swscanf(y,L"%lld:%d:%d",&h2,&m2,&s2);long long a1=h1*3600+m1*60+s1,a2=h2*3600+m2*60+s2;result=(a1>a2)-(a1<a2);}
    else if(ctx->identifier){result=natural_id_compare(x,y);}
    else if(ctx->numeric){if(*x==L'P')x++;if(*y==L'P')y++;double m=wcstod(x,NULL),n=wcstod(y,NULL);result=(m>n)-(m<n);}
    else { int cmp=_wcsicmp(x,y);result=(cmp>0)-(cmp<0); }
    if(result==0)result=(a>b)-(a<b);
    return ctx->desc?-result:result;
}
// 將指定表格套用目前排序設定
static void apply_sort(int target) {
    int col=g_sort_col[target];if(col<0||col>=g_list_cols[target])return;
    HWND list=GetDlgItem(g_hMainWnd,g_list_ids[target]);if(!list)return;
    HWND header=ListView_GetHeader(list);
    for(int k=0;k<g_list_cols[target];k++){HDITEMW hd={0};hd.mask=HDI_FORMAT;if(Header_GetItem(header,k,&hd)){hd.fmt&=~(HDF_SORTUP|HDF_SORTDOWN);if(k==col)hd.fmt|=g_sort_desc[target]?HDF_SORTDOWN:HDF_SORTUP;Header_SetItem(header,k,&hd);}}
    int count=ListView_GetItemCount(list);if(count<2)return;
    SortCtx ctx={0};ctx.keys=calloc((size_t)count,sizeof(*ctx.keys));if(!ctx.keys)return;
    ctx.identifier=(col==0)||(target==0&&(col==1||col==9))||(target==3&&(col==1||col==2));
    ctx.desc=g_sort_desc[target];ctx.duration=(target==0&&col==6)||(target==4&&col==5);ctx.numeric=(target==0&&col>=4&&col<=7)||(target==2&&(col==4||col>=6))||(target==3&&(col==4||col==5))||(target==4&&col==5);
    for(int i=0;i<count;i++){LVITEMW item={0};item.mask=LVIF_PARAM;item.iItem=i;item.lParam=i;ListView_SetItem(list,&item);ListView_GetItemText(list,i,col,ctx.keys[i],256);}
    ListView_SortItems(list,compare_rows,(LPARAM)&ctx);free(ctx.keys);
}
// 依指定比對模式判斷文字是否相符
static int search_match(const wchar_t *text,const wchar_t *needle,int mode) {
    if(mode==1)return !_wcsicmp(text,needle);
    if(mode==2)return wcsstr(text,needle)!=NULL;
    size_t len=wcslen(needle);for(;*text;text++)if(!_wcsnicmp(text,needle,len))return 1;return 0;
}
// 設定搜尋條件並在指定表格尋找下一筆相符資料
static void action_search(int target) {
    g_search_target=target;DialogInput d={0};d.mode=15;strcpy(d.f3,g_find_text[target]);
    const char *titles[]={"搜尋訂單","搜尋客戶資料","搜尋車輛","搜尋配送紀錄","搜尋訂單時間"};
    if(!run_input_dialog(titles[target],&d)||!d.f3[0])return;
    g_find_col[target]=atoi(d.f1);g_find_mode[target]=atoi(d.f2);strcpy(g_find_text[target],d.f3);
    int col=g_find_col[target]-1,mode=g_find_mode[target];wchar_t needle[MAX_LEN];utf8_to_wide(d.f3,needle,MAX_LEN);
    HWND list=GetDlgItem(g_hMainWnd,g_list_ids[target]);int count=ListView_GetItemCount(list),start=ListView_GetNextItem(list,-1,LVNI_SELECTED);
    for(int k=1;k<=count;k++) {int row=(start+k)%count;
        for(int c=0;c<g_list_cols[target];c++) if(col<0||col==c){wchar_t text[256];ListView_GetItemText(list,row,c,text,256);
            if(search_match(text,needle,mode)){ListView_SetItemState(list,-1,0,LVIS_SELECTED|LVIS_FOCUSED);ListView_SetItemState(list,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_EnsureVisible(list,row,FALSE);SetFocus(list);return;}
        }
    }
    msgbox_utf8(g_hMainWnd,"目前顯示的資料中找不到符合項目，請確認篩選條件。","搜尋結果",MB_ICONINFORMATION);
}
// 更新訂單時間管理表格
static void refresh_times_panel(void) {
    HWND list=GetDlgItem(g_hMainWnd,ID_LIST_TIMES);if(!list)return;
    ListView_DeleteAllItems(list);int row=0;
    for(int i=0;i<g_order_count;i++)if(g_orders[i].active){char placed[40],sent[40],arrived[40],deadline[40],elapsed[40];
        format_time_value(g_times[i].placed,placed,sizeof(placed));format_time_value(g_times[i].dispatched,sent,sizeof(sent));format_time_value(g_times[i].arrived,arrived,sizeof(arrived));
        format_time_value(g_times[i].placed?g_times[i].placed+(time_t)g_orders[i].deadline_hours*3600:0,deadline,sizeof(deadline));format_elapsed(i,elapsed,sizeof(elapsed));
        const char *cols[]={g_orders[i].order_id,placed,sent,arrived,deadline,elapsed,order_status_str(g_orders[i].status)};lv_add_row(list,row++,7,cols);
    }
    apply_sort(4);
}
// 修改選取訂單的時間紀錄並驗證輸入
static void action_edit_times(void) {
    DialogInput d={0};d.mode=11;
    if(!require_selection(4,d.f1))return;
    int idx=find_order_index(d.f1);if(idx<0){msgbox_utf8(g_hMainWnd,"找不到訂單。","錯誤",MB_ICONERROR);return;}
    if(g_orders[idx].status==ORD_CANCELLED){msgbox_utf8(g_hMainWnd,"已取消訂單時間已凍結。","提示",MB_ICONINFORMATION);return;}
    d.mode=16;OrderTimes *t=&g_times[idx];if(t->placed)format_time_value(t->placed,d.f2,MAX_LEN);if(t->dispatched)format_time_value(t->dispatched,d.f3,MAX_LEN);if(t->arrived)format_time_value(t->arrived,d.f4,MAX_LEN);
    if(!run_input_dialog("修改訂單時間",&d))return;
    time_t a,b,c;time_t now=time(NULL);
    if(strcmp(d.f1,g_orders[idx].order_id)||!parse_time_value(d.f2,&a)||!parse_time_value(d.f3,&b)||!parse_time_value(d.f4,&c)||!a||a>now||(b&&(b<a||b>now))||(c&&(!b||c<b||c>now))||(c&&g_orders[idx].status!=ORD_DELIVERED)||(g_orders[idx].status==ORD_DELIVERED&&!c)||(g_orders[idx].status==ORD_DELIVERING&&!b)||(g_orders[idx].status==ORD_STAGED&&b)){
        msgbox_utf8(g_hMainWnd,"時間格式、先後順序或訂單狀態不符；送達時間僅限已送達訂單。","錯誤",MB_ICONERROR);return;
    }
    t->placed=a;t->dispatched=b;t->arrived=c;g_orders[idx].elapsed_hours=(int)(difftime(c?c:now,a)/3600.0);
    if(c) for(int k=g_record_count-1;k>=0;k--) if(g_records[k].success && !strcmp(g_records[k].order_id,g_orders[idx].order_id)) {
        g_records[k].timestamp=c;g_records[k].on_time=(difftime(c,a)/3600.0<=g_records[k].deadline_hours);break;
    }
    save_all_data();refresh_current_view();check_overdue();
}
// 依逾期狀態更新效率與異常按鈕
static void update_alert_button(void) {
    HWND b=g_navButtons[3];if(!b)return;
    LONG_PTR style=GetWindowLongPtrW(b,GWL_STYLE);
    LONG_PTR type=g_overdue_count?BS_OWNERDRAW:BS_PUSHBUTTON;
    if((style&BS_TYPEMASK)!=type){
        SendMessageW(b,BM_SETSTYLE,(WPARAM)type,TRUE);
        RedrawWindow(b,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_FRAME|RDW_UPDATENOW);
    }
}
// 檢查逾期訂單並更新通知及畫面狀態
static void check_overdue(void) {
    static int previous_hours[MAX_ORDERS]={0};int changed=0,new_alerts=0,count=0;
    update_elapsed();
    for(int i=0;i<g_order_count;i++){
        if(previous_hours[i]!=g_orders[i].elapsed_hours){previous_hours[i]=g_orders[i].elapsed_hours;changed=1;}
        if(is_overdue(i)){count++;if(!g_times[i].notified){g_times[i].notified=1;new_alerts++;}}
        else if(g_times[i].notified){g_times[i].notified=0;changed=1;}
    }
    if(count!=g_overdue_count){g_overdue_count=count;changed=1;update_alert_button();}
    static int ticks=0; int minute_tick=(++ticks>=60); if(minute_tick)ticks=0;
    { /* update visible elapsed cells every second without rebuilding rows */
        for(int target=0;target<=4;target+=4) {
            HWND list=GetDlgItem(g_hMainWnd,g_list_ids[target]);
            int countRows=ListView_GetItemCount(list);
            for(int row=0;row<countRows;row++) {
                wchar_t wid[MAX_LEN],value[64];char id[MAX_LEN];
                ListView_GetItemText(list,row,0,wid,MAX_LEN);wide_to_utf8(wid,id,MAX_LEN);
                int idx=find_order_index(id);if(idx<0)continue;
                char duration[40],display[64];format_elapsed(idx,duration,sizeof(duration));
                if(target==0)snprintf(display,sizeof(display),"%s / %dh",duration,g_orders[idx].deadline_hours);
                else snprintf(display,sizeof(display),"%s",duration);
                utf8_to_wide(display,value,64);
                ListView_SetItemText(list,row,target==0?6:5,value);
            }
            if((changed||minute_tick) && g_sort_col[target]==(target==0?6:5))apply_sort(target);
            if(changed||new_alerts)InvalidateRect(list,NULL,TRUE);
        }
        if(changed||minute_tick)refresh_analytics_panel();

    }
    if(changed||new_alerts||minute_tick)save_all_data();
    if(new_alerts){char msg[200];snprintf(msg,sizeof(msg),"效率與異常區有 %d 筆新逾期訂單（目前共 %d 筆）。按確定查看。",new_alerts,count);msgbox_utf8(g_hMainWnd,msg,"配送逾期通知",MB_OK|MB_ICONWARNING);switch_tab(3);}
}

/* =========================================================
 * 主視窗程序
 * ========================================================= */
// 設定車輛保養趟次與時間門檻
static void action_maintenance_config(void) {
    DialogInput d={0}; d.mode=18;
    snprintf(d.f1,MAX_LEN,"%d",g_maint_trips); snprintf(d.f2,MAX_LEN,"%d",g_maint_hours);
    if(!run_input_dialog("自動保養設定（全車隊）",&d))return;
    char extra;int trips,hours;
    if(sscanf(d.f1,"%d %c",&trips,&extra)!=1 || sscanf(d.f2,"%d %c",&hours,&extra)!=1 || trips<0 || hours<0 || trips>1000000 || hours>1000000){
        msgbox_utf8(g_hMainWnd,"請輸入 0 至 1000000 的整數。","輸入錯誤",MB_ICONWARNING);return;}
    g_maint_trips=trips;g_maint_hours=hours;
    check_maintenance();save_all_data();refresh_current_view();
}
// 執行定時自動化工作，包含集貨、保養與分配檢查
static void automation_tick(void) {
    HWND list=GetDlgItem(g_hMainWnd,ID_LIST_VEHICLES);
    if(list && g_current_tab==1)for(int row=0;row<ListView_GetItemCount(list);row++){
        wchar_t idw[MAX_LEN],value[40]; char id[MAX_LEN],buf[40];
        ListView_GetItemText(list,row,0,idw,MAX_LEN);wide_to_utf8(idw,id,MAX_LEN);int v=find_vehicle_index(id);
        if(v>=0){snprintf(buf,sizeof(buf),"%.2f",fmax(0.0,difftime(time(NULL),g_maintenance[v].serviced)/3600.0));utf8_to_wide(buf,value,40);ListView_SetItemText(list,row,8,value);}
    }
    if(check_maintenance()){save_all_data();refresh_current_view();}
    if(g_auto_dispatch)action_smart_dispatch(1);
    if(g_auto_dispatch)depart_batches(0);
}
// 切換全自動智慧分配設定
static void action_toggle_auto(void) {
    g_auto_dispatch=!g_auto_dispatch;
    set_wnd_text_utf8(GetDlgItem(g_hMainWnd,ID_BTN_AUTO_DISPATCH),g_auto_dispatch?"停止全自動分配":"啟動全自動分配");
    append_log(g_auto_dispatch?"[全自動] 已啟動，同出貨縣市可併車，最後一次集貨 60 秒後自動出發。":"[全自動] 已停止，既有指派不變。");
    save_all_data();automation_tick();
}
// 主視窗訊息處理函式，負責操作事件、繪製與資源釋放
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hMainWnd = hwnd;
            g_hFontUI = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft JhengHei UI");
            g_hFontBold = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft JhengHei UI");
            g_hFontMono = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, FIXED_PITCH | FF_DONTCARE, L"Consolas");

            g_hBrushBg = CreateSolidBrush(RGB(241, 245, 249));
            g_hBrushCard = CreateSolidBrush(RGB(255, 255, 255));

            HWND hTitle = CreateWindowExW(0, L"STATIC", L"物流配送系統",
                WS_CHILD | WS_VISIBLE, 18, 22, 150, 28, hwnd, NULL, g_hInst, NULL);
            SendMessageW(hTitle, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

            const char *nav_labels[5] = {
                "客戶與訂單", "車輛與人員", "分配與排程", "效率與異常", "訂單時間管理"
            };
            int nav_ids[5] = {
                ID_NAV_ORDERS, ID_NAV_VEHICLES, ID_NAV_DISPATCH, ID_NAV_ANALYTICS, ID_NAV_TIMES
            };
            for (int i = 0; i < 5; i++) {
                wchar_t wlab[64];
                utf8_to_wide(nav_labels[i], wlab, 64);
                g_navButtons[i] = CreateWindowExW(0, L"BUTTON", wlab,
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    18, 68 + i * 48, 156, 38, hwnd, (HMENU)(INT_PTR)nav_ids[i], g_hInst, NULL);
                SendMessageW(g_navButtons[i], WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            }

            create_all_page_controls();
            switch_tab(0);
            // 設定視窗定時器，週期為一秒。
            SetTimer(hwnd,1,1000,NULL);
            append_log("系統啟動完成，已載入並同步持久化資料。");
            if(g_last_close && g_opened_at>=g_last_close){
                char log[256];snprintf(log,sizeof(log),"上次關閉至本次開啟間隔：%.0f 秒；未完成訂單已依實際時間更新。",difftime(g_opened_at,g_last_close));append_log(log);
            }
            return 0;
        }

        // 設定主視窗可縮放的最小尺寸。
        case WM_GETMINMAXINFO: {
            MINMAXINFO *mi=(MINMAXINFO*)lParam; mi->ptMinTrackSize.x=1025; mi->ptMinTrackSize.y=620; return 0;
        }
        case WM_SIZE: if(wParam!=SIZE_MINIMIZED) layout_pages(); return 0;
        // 定時執行自動化工作及逾期檢查。
        case WM_TIMER: if(wParam==1 && IsWindowEnabled(hwnd)) {automation_tick();check_overdue();} return 0;
        // 自訂繪製異常提醒按鈕。
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *di=(DRAWITEMSTRUCT*)lParam;
            if(di->CtlID==ID_NAV_ANALYTICS) {
                RECT face=di->rcItem;
                DrawEdge(di->hDC,&face,(di->itemState&ODS_SELECTED)?EDGE_SUNKEN:EDGE_RAISED,BF_RECT|BF_ADJUST);
                HBRUSH brush=CreateSolidBrush(RGB(185,28,28));
                FillRect(di->hDC,&face,brush);DeleteObject(brush);
                SetBkMode(di->hDC,TRANSPARENT); SetTextColor(di->hDC,g_overdue_count?RGB(255,255,255):RGB(30,41,59));
                HFONT old=(HFONT)SelectObject(di->hDC,g_hFontBold);
                RECT r=face; DrawTextW(di->hDC,L"效率與異常",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                SelectObject(di->hDC,old); if(di->itemState&ODS_FOCUS) DrawFocusRect(di->hDC,&r); return TRUE;
            } break;
        }
        // 處理表格欄位點擊與自訂繪製通知。
        case WM_NOTIFY: {
            NMHDR *nm=(NMHDR*)lParam; int target=-1;
            for(int k=0;k<5;k++) if(nm->idFrom==(UINT_PTR)g_list_ids[k]) target=k;
            if(target>=0 && nm->code==LVN_COLUMNCLICK) {
                int col=((NMLISTVIEW*)lParam)->iSubItem;
                if(g_sort_col[target]==col) g_sort_desc[target]=!g_sort_desc[target];
                else {g_sort_col[target]=col;g_sort_desc[target]=0;}
                apply_sort(target); return 0;
            }
            if((target==0||target==4) && nm->code==NM_CUSTOMDRAW) {
                NMLVCUSTOMDRAW *cd=(NMLVCUSTOMDRAW*)lParam;
                if(cd->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if(cd->nmcd.dwDrawStage==CDDS_ITEMPREPAINT || cd->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM)) {
                    wchar_t wid[MAX_LEN]; char id[MAX_LEN];
                    ListView_GetItemText(nm->hwndFrom,(int)cd->nmcd.dwItemSpec,0,wid,MAX_LEN);
                    wide_to_utf8(wid,id,MAX_LEN);
                    if(is_overdue(find_order_index(id))) {cd->clrTextBk=RGB(255,190,190);cd->clrText=RGB(135,0,0);}
                    return cd->nmcd.dwDrawStage==CDDS_ITEMPREPAINT ? CDRF_NOTIFYSUBITEMDRAW : CDRF_NEWFONT;
                }
            } break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, RGB(241, 245, 249));
            SetTextColor(hdc, RGB(30, 41, 59));
            return (LRESULT)g_hBrushBg;
        }

        case WM_COMMAND: {
            // 取得觸發操作的控制項 ID。
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == ID_NAV_ORDERS) switch_tab(0);
            else if (id == ID_NAV_VEHICLES) switch_tab(1);
            else if (id == ID_NAV_DISPATCH) switch_tab(2);
            else if (id == ID_NAV_ANALYTICS) switch_tab(3);
            else if (id == ID_NAV_TIMES) switch_tab(4);
            else if (id == ID_BTN_EDIT_CUST) action_edit_customer();
            else if (id == ID_BTN_DELETE_CUST) action_delete_customer();
            else if (id == ID_BTN_IMPORT_CUST) action_import_csv();
            else if (id == ID_BTN_FIND_ORDER) action_search(0);
            else if (id == ID_BTN_FIND_CUST) action_search(1);
            else if (id == ID_BTN_FIND_VEH) action_search(2);
            else if (id == ID_BTN_FIND_TIME) action_search(4);
            else if (id == ID_BTN_EDIT_TIME) action_edit_times();
            else if (id == ID_BTN_ADD_CUST) action_add_customer();
            else if (id == ID_BTN_ADD_ORD) action_add_order();
            else if (id == ID_BTN_EDIT_ORD) action_edit_order();
            else if (id == ID_BTN_CANCEL_ORD) action_cancel_order();
            else if (id == ID_BTN_DELETE_ORD) action_delete_order();
            else if (id == ID_BTN_ORD_STATUS) action_set_order_status();
            else if (id == ID_CMB_ORD_FILTER && code == CBN_SELCHANGE) refresh_current_view();
            else if (id == ID_BTN_ADD_VEH) action_add_vehicle();
            else if (id == ID_BTN_EDIT_VEH) action_edit_vehicle();
            else if (id == ID_BTN_ASSIGN_DRV) action_assign_driver();
            else if (id == ID_BTN_VEH_STATUS) action_set_vehicle_status();
            else if (id == ID_CHK_ONLY_AVAIL) refresh_current_view();
            else if (id == ID_BTN_MANUAL_ASSIGN) action_manual_assign();
            else if (id == ID_BTN_UNASSIGN_ORD) action_unassign_order();
            else if (id == ID_BTN_SMART_DISPATCH) action_smart_dispatch(0);
            else if (id == ID_BTN_AUTO_DISPATCH) action_toggle_auto();
            else if (id == ID_BTN_DEPART) depart_batches(1);
            else if (id == ID_BTN_MAINT_CONFIG) action_maintenance_config();
            else if (id == ID_BTN_MANIFEST) action_generate_manifest();
            else if (id == ID_BTN_COMPLETE_ORD) action_complete_order();
            else if (id == ID_BTN_REFRESH_STATS) refresh_analytics_panel();
            return 0;
        }

        // 系統結束工作階段時保存資料。
        case WM_ENDSESSION:
            if(wParam){g_last_close=time(NULL);save_all_data();}return 0;
        // 停止定時器、保存資料並釋放介面資源。
        case WM_DESTROY:
            KillTimer(hwnd,1);
            g_last_close=time(NULL);
            update_elapsed();
            sync_data_consistency();
            save_all_data();
            if (g_hFontUI) DeleteObject(g_hFontUI);
            if (g_hFontBold) DeleteObject(g_hFontBold);
            if (g_hFontMono) DeleteObject(g_hFontMono);
            if (g_hBrushBg) DeleteObject(g_hBrushBg);
            if (g_hBrushCard) DeleteObject(g_hBrushCard);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// Windows 程式進入點，初始化資料與視窗並執行訊息迴圈
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)pCmdLine;
    g_hInst = hInstance;

    // 初始化 Windows 共用控制項。
    INITCOMMONCONTROLSEX icc = {0};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icc);

    load_all_data();

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = CreateSolidBrush(RGB(241, 245, 249));
    wc.lpszClassName = L"LogisticsMainGuiClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    if (!RegisterClassExW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, L"LogisticsMainGuiClass",
        L"物流配送與訂單管理系統 (C / Win32 API)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1130, 730,
        NULL, NULL, hInstance, NULL);

    if (!hwnd) return 1;
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {0};
    // 持續讀取並分派 Windows 訊息，直到程式結束。
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        // 在訂單表格使用 Ctrl+A 選取全部資料。
        if(msg.message==WM_KEYDOWN && msg.wParam=='A' && (GetKeyState(VK_CONTROL)&0x8000) && g_current_tab==0 && GetFocus()==GetDlgItem(hwnd,ID_LIST_ORDERS)){
            HWND list=GetDlgItem(hwnd,ID_LIST_ORDERS);
            ListView_SetItemState(list,-1,LVIS_SELECTED,LVIS_SELECTED);
            continue;
        }
        // 依目前頁面及焦點決定 Ctrl+F 的搜尋目標。
        if(msg.message==WM_KEYDOWN && msg.wParam=='F' && (GetKeyState(VK_CONTROL)&0x8000)) {
            if(g_current_tab==0) action_search(GetFocus()==GetDlgItem(hwnd,ID_LIST_CUSTOMERS)?1:0);
            else if(g_current_tab==1) action_search(2);
            else if(g_current_tab==3) action_search(3);
            else if(g_current_tab==4) action_search(4);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}