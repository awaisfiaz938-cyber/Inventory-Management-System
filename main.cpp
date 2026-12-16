// ============================================================
//   INVENTORY MANAGEMENT SYSTEM  -  Win32 GUI Version
//   Developed by: Muhammad Owais, Ali Hamza,
//                 Shahzaman Amir, Shehbaaz Ali
//
//   Code::Blocks (MinGW):
//     - Project type: "Win32 GUI project"  (ya linker flag -mwindows)
//     - Linker libraries: comctl32  gdi32
//     - Compiler: C++11 ya upar (-std=c++11)
// ============================================================

#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <windows.h>
#include <commctrl.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <cctype>
#include <cstdlib>

// purane MinGW headers ke liye
#ifndef LVM_SORTITEMSEX
#define LVM_SORTITEMSEX (LVM_FIRST + 81)
#endif
#ifndef LVS_EX_DOUBLEBUFFER
#define LVS_EX_DOUBLEBUFFER 0x00010000
#endif
#ifndef ODS_NOFOCUSRECT
#define ODS_NOFOCUSRECT 0x0200
#endif
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif

using namespace std;

// ============================================================
//                      HELPER FUNCTIONS
// ============================================================

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool toInt(const string& str, int& out) {
    string s = trim(str);
    if (s.empty()) return false;
    try {
        size_t pos;
        long long v = stoll(s, &pos);
        if (pos != s.size() || v < -2000000000LL || v > 2000000000LL) return false;
        out = (int)v;
        return true;
    } catch (...) {
        return false;
    }
}

bool toDouble(const string& str, double& out) {
    string s = trim(str);
    if (s.empty()) return false;
    try {
        size_t pos;
        double v = stod(s, &pos);
        if (pos != s.size() || !(v >= 0 && v <= 1e12)) return false;   // nan/inf bhi reject
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

string getDate() {
    time_t now = time(0);
    tm* t = localtime(&now);
    stringstream ss;
    ss << 1900 + t->tm_year << "-"
       << setw(2) << setfill('0') << t->tm_mon + 1 << "-"
       << setw(2) << setfill('0') << t->tm_mday;
    return ss.str();
}

string money(double v) {
    stringstream ss;
    ss << fixed << setprecision(2) << v;
    return ss.str();
}

string lowerStr(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

bool valid(const string& s) {
    return !s.empty() && s.find('|') == string::npos;
}

// ============================================================
//                    BUSINESS PROFILE
// ============================================================

class Business {
private:
    string name, category, address;

public:
    void load() {
        ifstream file("business.txt");
        if (file.is_open()) {
            getline(file, name);
            getline(file, category);
            getline(file, address);
            name = trim(name);
            category = trim(category);
            address = trim(address);
        }
    }

    void save() {
        ofstream file("business.txt");
        file << name << "\n" << category << "\n" << address << "\n";
    }

    bool setInfo(const string& n, const string& c, const string& a) {
        if (!valid(n) || !valid(c) || !valid(a)) return false;
        name = n;
        category = c;
        address = a;
        save();
        return true;
    }

    string getName() const { return name; }
    string getCategory() const { return category; }
    string getAddress() const { return address; }
    bool isRegistered() const { return !name.empty(); }
};

// ============================================================
//                      PRODUCT CLASS
// ============================================================

class Product {
private:
    int id;
    string name, category, unit;
    double price;
    int quantity, reorderLevel;
    int totalReceived, totalIssued;

public:
    Product() {
        id = 0; price = 0; quantity = 0; reorderLevel = 0;
        totalReceived = 0; totalIssued = 0;
    }

    Product(int i, string n, string c, string u,
            double p, int q, int r, int received, int issued) {
        id = i; name = n; category = c; unit = u; price = p;
        quantity = q; reorderLevel = r;
        totalReceived = received; totalIssued = issued;
    }

    int getID() const { return id; }
    string getName() const { return name; }
    string getCategory() const { return category; }
    string getUnit() const { return unit; }
    double getPrice() const { return price; }
    int getQuantity() const { return quantity; }
    int getReorder() const { return reorderLevel; }
    int getReceived() const { return totalReceived; }
    int getIssued() const { return totalIssued; }

    void update(string n, string c, string u, double p, int q, int r) {
        name = n; category = c; unit = u; price = p;
        quantity = q; reorderLevel = r;
    }

    void receive(int q) {
        quantity += q;
        totalReceived += q;
    }

    bool issue(int q) {
        if (q > quantity || q <= 0) return false;
        quantity -= q;
        totalIssued += q;
        return true;
    }
};

// ============================================================
//                     INVENTORY CLASS
// ============================================================

class Inventory {
private:
    vector<Product> products;

    void recordHistory(int id, const string& name, const string& type, int qty) {
        ofstream file("stock_history.txt", ios::app);
        file << id << "|" << name << "|" << type << "|"
             << qty << "|" << getDate() << "\n";
    }

public:
    Inventory() { loadProducts(); }
    ~Inventory() { saveProducts(); }

    const vector<Product>& getAll() const { return products; }

    int findProduct(int id) const {
        for (int i = 0; i < (int)products.size(); i++)
            if (products[i].getID() == id) return i;
        return -1;
    }

    void saveProducts() {
        ofstream file("products.txt");
        for (size_t i = 0; i < products.size(); i++) {
            const Product& p = products[i];
            file << p.getID() << "|" << p.getName() << "|"
                 << p.getCategory() << "|" << p.getUnit() << "|"
                 << fixed << setprecision(2) << p.getPrice() << "|"
                 << p.getQuantity() << "|" << p.getReorder() << "|"
                 << p.getReceived() << "|" << p.getIssued() << "\n";
        }
    }

    void loadProducts() {
        products.clear();
        ifstream file("products.txt");
        string row;

        while (getline(file, row)) {
            stringstream ss(row);
            string id, name, category, unit, price, quantity, reorder, received, issued;

            if (!getline(ss, id, '|') || !getline(ss, name, '|') ||
                !getline(ss, category, '|') || !getline(ss, unit, '|') ||
                !getline(ss, price, '|') || !getline(ss, quantity, '|') ||
                !getline(ss, reorder, '|') || !getline(ss, received, '|') ||
                !getline(ss, issued))
                continue;

            try {
                products.push_back(Product(stoi(id), name, category, unit,
                                           stod(price), stoi(quantity),
                                           stoi(reorder), stoi(received),
                                           stoi(issued)));
            } catch (...) {
                // kharab record skip
            }
        }
    }

    bool addProduct(int id, const string& name, const string& category,
                    const string& unit, double price, int quantity,
                    int reorder, string& msg) {
        if (id <= 0) { msg = "Product ID must be greater than 0."; return false; }
        if (findProduct(id) != -1) { msg = "Product ID already exists!"; return false; }
        if (!valid(name) || !valid(category) || !valid(unit) ||
            quantity < 0 || reorder < 0) {
            msg = "Invalid product details!\n(Fields cannot be empty or contain '|')";
            return false;
        }

        products.push_back(Product(id, name, category, unit, price,
                                   quantity, reorder, quantity, 0));
        saveProducts();
        recordHistory(id, name, "OPENING STOCK", quantity);
        msg = "Product registered successfully!";
        return true;
    }

    bool updateProduct(int id, const string& n, const string& c,
                       const string& u, double p, int q, int r, string& msg) {
        int i = findProduct(id);
        if (i == -1) { msg = "Product not found!"; return false; }
        if (!valid(n) || !valid(c) || !valid(u) || q < 0 || r < 0) {
            msg = "Invalid details!\n(Fields cannot be empty or contain '|')";
            return false;
        }

        int oldQuantity = products[i].getQuantity();
        products[i].update(n, c, u, p, q, r);

        if (oldQuantity != q)
            recordHistory(id, n, "MANUAL ADJUSTMENT", q - oldQuantity);

        saveProducts();
        msg = "Product updated successfully!";
        return true;
    }

    bool deleteProduct(int id, string& msg) {
        int i = findProduct(id);
        if (i == -1) { msg = "Product not found!"; return false; }
        products.erase(products.begin() + i);
        saveProducts();
        msg = "Product deleted successfully!";
        return true;
    }

    bool stockIn(int id, int qty, string& msg) {
        int i = findProduct(id);
        if (i == -1) { msg = "Product not found!"; return false; }
        if (qty <= 0 || qty > 1000000000 - products[i].getQuantity()) {
            msg = "Invalid quantity!";
            return false;
        }

        products[i].receive(qty);
        recordHistory(id, products[i].getName(), "STOCK IN", qty);
        saveProducts();

        msg = "Stock received successfully!\nNew Available Stock: " +
              to_string(products[i].getQuantity());
        return true;
    }

    bool stockOut(int id, int qty, string& msg) {
        int i = findProduct(id);
        if (i == -1) { msg = "Product not found!"; return false; }

        if (!products[i].issue(qty)) {
            msg = "Invalid quantity or insufficient stock!\nAvailable: " +
                  to_string(products[i].getQuantity());
            return false;
        }

        recordHistory(id, products[i].getName(), "STOCK OUT", qty);
        saveProducts();

        msg = "Goods issued successfully!\nRemaining Stock: " +
              to_string(products[i].getQuantity());
        return true;
    }

    string inventoryReport() const {
        int totalProducts = 0, totalUnits = 0, totalReceived = 0;
        int totalIssued = 0, low = 0;
        double value = 0;

        for (size_t k = 0; k < products.size(); k++) {
            const Product& p = products[k];
            totalProducts++;
            totalUnits += p.getQuantity();
            totalReceived += p.getReceived();
            totalIssued += p.getIssued();
            value += p.getQuantity() * p.getPrice();
            if (p.getQuantity() <= p.getReorder()) low++;
        }

        ostringstream o;
        o << "      COMPLETE INVENTORY REPORT\r\n"
          << "      ------------------------------------\r\n\r\n"
          << "      Total Products           : " << totalProducts << "\r\n"
          << "      Current Available Units  : " << totalUnits << "\r\n"
          << "      Total Goods Received     : " << totalReceived << "\r\n"
          << "      Total Goods Issued       : " << totalIssued << "\r\n"
          << "      Low Stock Products       : " << low << "\r\n"
          << "      Current Stock Value      : Rs. " << money(value) << "\r\n";
        return o.str();
    }

    string productReport(int id) const {
        int i = findProduct(id);
        if (i == -1) return "Product not found!";
        const Product& p = products[i];

        ostringstream o;
        o << "      PRODUCT-WISE STOCK REPORT\r\n"
          << "      ------------------------------------\r\n\r\n"
          << "      Product          : " << p.getName() << "\r\n"
          << "      Category         : " << p.getCategory() << "\r\n"
          << "      Total Received   : " << p.getReceived() << "\r\n"
          << "      Total Issued     : " << p.getIssued() << "\r\n"
          << "      Remaining Stock  : " << p.getQuantity() << "\r\n"
          << "      Stock Unit       : " << p.getUnit() << "\r\n"
          << "      Current Value    : Rs. " << money(p.getQuantity() * p.getPrice()) << "\r\n";
        return o.str();
    }
};

// ============================================================
//                     GLOBAL OBJECTS
// ============================================================

Business business;
Inventory inventory;

// ============================================================
//                       GUI IDS
// ============================================================

enum {
    ID_LV_PROD = 101, ID_E_PID, ID_E_PNAME, ID_E_PCAT, ID_E_PUNIT,
    ID_E_PPRICE, ID_E_PQTY, ID_E_PALERT,
    ID_B_ADD, ID_B_UPDATE, ID_B_DELETE, ID_B_SEARCH, ID_B_CLEAR,

    ID_E_SID, ID_E_SQTY, ID_B_STOCKIN, ID_B_STOCKOUT,
    ID_B_LOW, ID_B_ALL, ID_LV_STOCK,

    ID_E_RID, ID_B_REPINV, ID_B_REPPROD, ID_E_REPORT,

    ID_B_HISTREF, ID_LV_HIST,

    ID_E_SUPID, ID_E_SUPNAME, ID_E_SUPCONTACT, ID_B_SUPADD, ID_LV_SUP,

    ID_E_BNAME, ID_E_BCAT, ID_E_BADDR, ID_B_BSAVE,

    ID_B_LOGIN, ID_B_SIGNUP, ID_B_EXIT, ID_B_LOGOUT, ID_E_LUSER, ID_E_LPASS,

    ID_E_FIND,

    ID_NAV0 = 300
};

enum {
    PAGE_DASH, PAGE_PRODUCTS, PAGE_STOCK, PAGE_REPORTS,
    PAGE_HISTORY, PAGE_SUPPLIERS, PAGE_BUSINESS, PAGE_COUNT
};

// ============================================================
//                      THEME (COLOURS)
// ============================================================

const COLORREF C_BG        = RGB(244, 242, 238);  // warm ivory background
const COLORREF C_CARD      = RGB(255, 255, 255);
const COLORREF C_INK       = RGB(28, 31, 38);
const COLORREF C_MUTED     = RGB(107, 112, 122);
const COLORREF C_BORDER    = RGB(228, 224, 216);
const COLORREF C_SOFT      = RGB(249, 247, 243);
const COLORREF C_SIDE      = RGB(24, 27, 34);     // graphite
const COLORREF C_SIDE_ON   = RGB(39, 43, 53);
const COLORREF C_SIDE_TXT  = RGB(166, 171, 182);
const COLORREF C_BRONZE    = RGB(164, 117, 62);
const COLORREF C_BRONZE_LT = RGB(214, 178, 128);
const COLORREF C_GREEN     = RGB(58, 118, 88);
const COLORREF C_RED       = RGB(163, 72, 66);
const COLORREF C_BLUE      = RGB(62, 92, 118);
const COLORREF C_AMBER     = RGB(176, 118, 40);
const COLORREF C_SELECT    = RGB(238, 228, 212);
const COLORREF C_LOW_BG    = RGB(250, 236, 233);

// ============================================================
//                     GLOBAL GUI STATE
// ============================================================

// Logical sizes (96 DPI); S() inko screen DPI ke hisaab se scale karta hai
const int BASE_W = 1120, BASE_H = 620;
const int SIDE_W = 230;

int uiScale = 100;
int S(int v) { return MulDiv(v, uiScale, 100); }
int U(int v) { return MulDiv(v, 100, uiScale); }

RECT box(int x, int y, int w, int h) {
    RECT r = { S(x), S(y), S(x + w), S(y + h) };
    return r;
}

HINSTANCE hInst;
HWND hMain;
HWND lvProd, lvStock, lvHist, lvSup;
HWND eReport;
HWND navBtn[PAGE_COUNT];
HWND hLogoutBtn = NULL;
int curPage = PAGE_DASH;
string loggedUser;
bool logoutRequested = false;
HWND hLogin = NULL;
bool loginOk = false;
string loginUser;
vector<HWND> pages[PAGE_COUNT];
bool refreshing = false;
int minWinW = 0, minWinH = 0;

HFONT fText, fBold, fSmall, fSmallBold, fH1, fH2, fNum, fBrand, fMono, fRow;
HBRUSH brCard, brBg;
WNDPROC oldListProc = NULL;

// Page ki sajawat: cards, field labels aur input boxes
struct Card  { RECT r; string title, sub; };
struct Text  { int x, y, w; string s; };
struct Field { RECT r; HWND edit; };
vector<Card>  cards[PAGE_COUNT];
vector<Text>  texts[PAGE_COUNT];
vector<Field> fields[PAGE_COUNT];
vector<Field> loginFields;

const char* PAGE_TITLE[PAGE_COUNT] = {
    "Dashboard", "Products", "Stock Control", "Reports",
    "Stock History", "Suppliers", "Business Profile"
};
const char* PAGE_SUB[PAGE_COUNT] = {
    "A live overview of your inventory",
    "Register, update and find products",
    "Receive and issue goods, and monitor stock levels",
    "Generate inventory and product-wise summaries",
    "Every stock movement, in one place",
    "Manage your supplier directory",
    "Details that identify your business"
};

// ============================================================
//                     DRAWING HELPERS
// ============================================================

COLORREF shade(COLORREF c, double f) {
    int r = (int)(GetRValue(c) * f), g = (int)(GetGValue(c) * f), b = (int)(GetBValue(c) * f);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return RGB(r, g, b);
}

void fill(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void roundBox(HDC dc, const RECT& r, int radius, COLORREF face, COLORREF edge) {
    HBRUSH b = CreateSolidBrush(face);
    HPEN p = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ ob = SelectObject(dc, b);
    HGDIOBJ op = SelectObject(dc, p);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, S(radius), S(radius));
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(p);
}

void textIn(HDC dc, const string& s, RECT r, HFONT font, COLORREF color,
            UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextA(dc, s.c_str(), -1, &r, flags | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}

void say(HDC dc, const string& s, int x, int y, int w, int h, HFONT font, COLORREF color,
         UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    textIn(dc, s, box(x, y, w, h), font, color, flags);
}

void line(HDC dc, int x1, int y1, int x2, int y2) {
    MoveToEx(dc, S(x1), S(y1), NULL);
    LineTo(dc, S(x2), S(y2));
}

// Brand mark: isometric stock box
void drawMark(HDC dc, int x, int y, int size) {
    int h = size / 2, q = size / 4;
    POINT top[4]   = { { S(x + h), S(y) },     { S(x + size), S(y + q) }, { S(x + h), S(y + h) },     { S(x), S(y + q) } };
    POINT left[4]  = { { S(x), S(y + q) },     { S(x + h), S(y + h) },    { S(x + h), S(y + size) },  { S(x), S(y + size - q) } };
    POINT right[4] = { { S(x + h), S(y + h) }, { S(x + size), S(y + q) }, { S(x + size), S(y + size - q) }, { S(x + h), S(y + size) } };
    POINT* faces[3] = { top, left, right };
    COLORREF col[3] = { C_BRONZE_LT, C_BRONZE, shade(C_BRONZE, 0.70) };
    for (int i = 0; i < 3; i++) {
        HBRUSH b = CreateSolidBrush(col[i]);
        HPEN p = CreatePen(PS_SOLID, 1, col[i]);
        HGDIOBJ ob = SelectObject(dc, b);
        HGDIOBJ op = SelectObject(dc, p);
        Polygon(dc, faces[i], 4);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(b);
        DeleteObject(p);
    }
}

// Sidebar ke chhote line icons (16 x 16)
void drawIcon(HDC dc, int type, int x, int y, COLORREF c) {
    HPEN p = CreatePen(PS_SOLID, S(2) > 1 ? S(2) : 1, c);
    HGDIOBJ op = SelectObject(dc, p);
    HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    switch (type) {
    case PAGE_DASH:
        for (int i = 0; i < 4; i++) {
            RECT r = box(x + (i % 2) * 9, y + (i / 2) * 9, 7, 7);
            Rectangle(dc, r.left, r.top, r.right, r.bottom);
        }
        break;
    case PAGE_PRODUCTS: {
        RECT r = box(x + 1, y + 3, 15, 13);
        Rectangle(dc, r.left, r.top, r.right, r.bottom);
        line(dc, x + 1, y + 7, x + 15, y + 7);
        line(dc, x + 6, y + 11, x + 11, y + 11);
        break;
    }
    case PAGE_STOCK:
        line(dc, x + 4, y + 15, x + 4, y + 2); line(dc, x + 4, y + 2, x + 1, y + 6); line(dc, x + 4, y + 2, x + 8, y + 6);
        line(dc, x + 12, y + 2, x + 12, y + 15); line(dc, x + 12, y + 15, x + 8, y + 11); line(dc, x + 12, y + 15, x + 16, y + 11);
        break;
    case PAGE_REPORTS:
        line(dc, x + 2, y + 15, x + 2, y + 9); line(dc, x + 8, y + 15, x + 8, y + 2); line(dc, x + 14, y + 15, x + 14, y + 6);
        break;
    case PAGE_HISTORY: {
        RECT r = box(x, y, 17, 17);
        Ellipse(dc, r.left, r.top, r.right, r.bottom);
        line(dc, x + 8, y + 4, x + 8, y + 8); line(dc, x + 8, y + 8, x + 12, y + 10);
        break;
    }
    case PAGE_SUPPLIERS: {
        RECT a = box(x + 4, y, 9, 9), b = box(x + 1, y + 10, 15, 8);
        Ellipse(dc, a.left, a.top, a.right, a.bottom);
        RoundRect(dc, b.left, b.top, b.right, b.bottom, S(7), S(7));
        break;
    }
    case PAGE_BUSINESS: {
        RECT r = box(x + 2, y + 1, 13, 16);
        Rectangle(dc, r.left, r.top, r.right, r.bottom);
        line(dc, x + 6, y + 5, x + 11, y + 5); line(dc, x + 6, y + 9, x + 11, y + 9); line(dc, x + 8, y + 13, x + 8, y + 16);
        break;
    }
    }
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(p);
}

// ============================================================
//                    CONTROL HELPERS
// ============================================================

HWND mk(int page, const char* cls, const char* text, DWORD style, int id) {
    HWND c = CreateWindowExA(0, cls, text, WS_CHILD | style, 0, 0, 10, 10,
                             hMain, (HMENU)(INT_PTR)id, hInst, NULL);
    pages[page].push_back(c);
    return c;
}

HWND edit(int page, int id) {
    HWND e = mk(page, "EDIT", "", ES_AUTOHSCROLL | WS_TABSTOP, id);
    SendMessageA(e, EM_SETLIMITTEXT, 120, 0);
    return e;
}

HWND button(int page, int id, const char* text) {
    return mk(page, "BUTTON", text, BS_OWNERDRAW | WS_TABSTOP, id);
}

string cellText(HWND lv, int row, int sub) {
    char buf[256] = "";
    LVITEMA it;
    ZeroMemory(&it, sizeof(it));
    it.iSubItem = sub;
    it.pszText = buf;
    it.cchTextMax = 255;
    SendMessageA(lv, LVM_GETITEMTEXTA, (WPARAM)row, (LPARAM)&it);
    return string(buf);
}

// ============================================================
//                     TABLE + SORTING
// ============================================================

struct Table { HWND lv; int col; bool asc; vector<int> weights; };
vector<Table> tables;

Table* findTable(HWND lv) {
    for (size_t i = 0; i < tables.size(); i++)
        if (tables[i].lv == lv) return &tables[i];
    return NULL;
}

// Table ka header (column titles) apne theme mein draw karta hai
LRESULT CALLBACK ListProc(HWND lv, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NOTIFY) {
        NMHDR* nm = (NMHDR*)lp;
        HWND hdr = (HWND)SendMessageA(lv, LVM_GETHEADER, 0, 0);
        if (nm->hwndFrom == hdr && nm->code == (UINT)NM_CUSTOMDRAW) {
            LPNMCUSTOMDRAW cd = (LPNMCUSTOMDRAW)lp;
            if (cd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
                HDC dc = cd->hdc;
                RECT r = cd->rc;
                int idx = (int)cd->dwItemSpec;
                fill(dc, r, C_SOFT);
                RECT b = { r.left, r.bottom - 1, r.right, r.bottom };
                fill(dc, b, C_BRONZE_LT);

                char buf[128] = "";
                HDITEMA hi;
                ZeroMemory(&hi, sizeof(hi));
                hi.mask = HDI_TEXT;
                hi.pszText = buf;
                hi.cchTextMax = 127;
                SendMessageA(hdr, HDM_GETITEMA, (WPARAM)idx, (LPARAM)&hi);

                string title = buf;
                Table* t = findTable(lv);
                if (t && t->col == idx) title += t->asc ? "   ^" : "   v";
                RECT tr = { r.left + S(8), r.top, r.right - S(4), r.bottom };
                textIn(dc, title, tr, fSmallBold, (t && t->col == idx) ? C_BRONZE : C_MUTED);
                return CDRF_SKIPDEFAULT;
            }
            return CDRF_DODEFAULT;
        }
    }
    return CallWindowProcA(oldListProc, lv, msg, wp, lp);
}

HWND makeList(int page, int id, const vector<string>& names, const vector<int>& weights) {
    HWND lv = mk(page, WC_LISTVIEWA, "",
                 LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, id);
    SendMessageA(lv, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SendMessageA(lv, LVM_SETBKCOLOR, 0, (LPARAM)C_CARD);
    SendMessageA(lv, LVM_SETTEXTBKCOLOR, 0, (LPARAM)C_CARD);

    // rows ko khula (taller) karne ke liye khali image list
    HMODULE cc = LoadLibraryA("comctl32.dll");
    if (cc) {
        typedef HANDLE (WINAPI *MakeIL)(int, int, UINT, int, int);
        MakeIL make = (MakeIL)GetProcAddress(cc, "ImageList_Create");
        if (make) SendMessageA(lv, LVM_SETIMAGELIST, LVSIL_SMALL,
                               (LPARAM)make(1, S(30), ILC_COLOR32, 1, 1));
    }

    for (size_t i = 0; i < names.size(); i++) {
        LVCOLUMNA col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (char*)names[i].c_str();
        col.cx = S(weights[i]);
        SendMessageA(lv, LVM_INSERTCOLUMNA, (WPARAM)i, (LPARAM)&col);
    }
    oldListProc = (WNDPROC)SetWindowLongPtrA(lv, GWLP_WNDPROC, (LONG_PTR)ListProc);
    Table t = { lv, -1, true, weights };
    tables.push_back(t);
    return lv;
}

// Columns ko table ki poori width mein baantta hai
void fitColumns(HWND lv) {
    Table* t = findTable(lv);
    if (!t) return;
    RECT r;
    GetWindowRect(lv, &r);
    int avail = (r.right - r.left) - GetSystemMetrics(SM_CXVSCROLL) - 4;
    int total = 0;
    for (size_t i = 0; i < t->weights.size(); i++) total += t->weights[i];
    for (size_t i = 0; i < t->weights.size(); i++)
        SendMessageA(lv, LVM_SETCOLUMNWIDTH, (WPARAM)i, MulDiv(avail, t->weights[i], total));
}

void addRow(HWND lv, const vector<string>& cells) {
    LVITEMA it;
    ZeroMemory(&it, sizeof(it));
    it.mask = LVIF_TEXT;
    it.iItem = (int)SendMessageA(lv, LVM_GETITEMCOUNT, 0, 0);
    it.pszText = (char*)cells[0].c_str();
    int idx = (int)SendMessageA(lv, LVM_INSERTITEMA, 0, (LPARAM)&it);

    for (size_t i = 1; i < cells.size(); i++) {
        LVITEMA s;
        ZeroMemory(&s, sizeof(s));
        s.iSubItem = (int)i;
        s.pszText = (char*)cells[i].c_str();
        SendMessageA(lv, LVM_SETITEMTEXTA, (WPARAM)idx, (LPARAM)&s);
    }
}

bool asNumber(const string& s, double& out) {
    if (s.empty()) return false;
    char* end;
    out = strtod(s.c_str(), &end);
    return *end == '\0';
}

// Do rows compare karta hai: number ko number ki tarah, text ko A-Z
int CALLBACK compareRows(LPARAM a, LPARAM b, LPARAM param) {
    Table* t = (Table*)param;
    string x = cellText(t->lv, (int)a, t->col);
    string y = cellText(t->lv, (int)b, t->col);
    double nx = 0, ny = 0;
    bool isX = asNumber(x, nx), isY = asNumber(y, ny);
    int r;
    if (isX && isY)      r = (nx < ny) ? -1 : (nx > ny ? 1 : 0);
    else if (isX != isY) r = isX ? -1 : 1;
    else                 r = lowerStr(x).compare(lowerStr(y));
    return t->asc ? r : -r;
}

void applySort(HWND lv) {
    Table* t = findTable(lv);
    if (t && t->col >= 0)
        SendMessageA(lv, LVM_SORTITEMSEX, (WPARAM)t, (LPARAM)compareRows);
}

void sortByColumn(HWND lv, int col) {
    Table* t = findTable(lv);
    if (!t) return;
    t->asc = (t->col == col) ? !t->asc : true;
    t->col = col;
    applySort(lv);
    InvalidateRect(lv, NULL, TRUE);
    InvalidateRect((HWND)SendMessageA(lv, LVM_GETHEADER, 0, 0), NULL, TRUE);
}

// ============================================================
//                     TEXT / MESSAGES
// ============================================================

string ctlText(HWND parent, int id) {
    HWND h = GetDlgItem(parent, id);
    int len = GetWindowTextLengthA(h);
    string s(len + 1, '\0');
    GetWindowTextA(h, &s[0], len + 1);
    s.resize(len);
    return s;
}

string getCtl(int id) { return trim(ctlText(hMain, id)); }

void setCtl(int id, const string& s) {
    SetWindowTextA(GetDlgItem(hMain, id), s.c_str());
}

void info(const string& msg) {
    MessageBoxA(GetActiveWindow(), msg.c_str(), "Inventory Management System",
                MB_OK | MB_ICONINFORMATION);
}

void warn(const string& msg) {
    MessageBoxA(GetActiveWindow(), msg.c_str(), "Inventory Management System",
                MB_OK | MB_ICONWARNING);
}

// ============================================================
//                     REFRESH FUNCTIONS
// ============================================================

void refreshProducts() {
    refreshing = true;
    SendMessageA(lvProd, LVM_DELETEALLITEMS, 0, 0);
    string key = lowerStr(getCtl(ID_E_FIND));
    const vector<Product>& all = inventory.getAll();
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        if (!key.empty() &&
            lowerStr(p.getName()).find(key) == string::npos &&
            lowerStr(p.getCategory()).find(key) == string::npos)
            continue;
        addRow(lvProd, { to_string(p.getID()), p.getName(), p.getCategory(),
                         p.getUnit(), money(p.getPrice()),
                         to_string(p.getQuantity()), to_string(p.getReorder()) });
    }
    applySort(lvProd);
    refreshing = false;
}

int refreshStock(bool lowOnly) {
    refreshing = true;
    SendMessageA(lvStock, LVM_DELETEALLITEMS, 0, 0);
    int shown = 0;
    const vector<Product>& all = inventory.getAll();
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        bool low = p.getQuantity() <= p.getReorder();
        if (lowOnly && !low) continue;
        addRow(lvStock, { to_string(p.getID()), p.getName(), p.getCategory(),
                          to_string(p.getQuantity()), p.getUnit(),
                          to_string(p.getReorder()),
                          low ? "LOW STOCK" : "In Stock" });
        shown++;
    }
    applySort(lvStock);
    refreshing = false;
    return shown;
}

void refreshHistory() {
    refreshing = true;
    SendMessageA(lvHist, LVM_DELETEALLITEMS, 0, 0);

    ifstream file("stock_history.txt");
    string row;
    while (getline(file, row)) {
        stringstream ss(row);
        string id, name, type, qty, date;
        if (getline(ss, id, '|') && getline(ss, name, '|') &&
            getline(ss, type, '|') && getline(ss, qty, '|') &&
            getline(ss, date)) {
            addRow(lvHist, { id, name, type, qty, trim(date) });
        }
    }
    applySort(lvHist);
    refreshing = false;
}

bool supplierExists(int id) {
    ifstream file("suppliers.txt");
    string row;
    while (getline(file, row)) {
        int other;
        if (toInt(row.substr(0, row.find('|')), other) && other == id) return true;
    }
    return false;
}

void refreshSuppliers() {
    refreshing = true;
    SendMessageA(lvSup, LVM_DELETEALLITEMS, 0, 0);

    ifstream file("suppliers.txt");
    string row;
    while (getline(file, row)) {
        stringstream ss(row);
        string id, name, contact;
        if (getline(ss, id, '|') && getline(ss, name, '|')) {
            getline(ss, contact);              // contact khali bhi ho sakta hai
            addRow(lvSup, { id, name, trim(contact) });
        }
    }
    applySort(lvSup);
    refreshing = false;
}

void refreshAll() {
    refreshProducts();
    refreshStock(false);
    refreshHistory();
    refreshSuppliers();
    InvalidateRect(hMain, NULL, FALSE);
}

void updateTitle() {
    string t = "Inventory Management System";
    if (business.isRegistered()) t += "  -  " + business.getName();
    SetWindowTextA(hMain, t.c_str());
    InvalidateRect(hMain, NULL, FALSE);
}

void showPage(int page) {
    for (int p = 0; p < PAGE_COUNT; p++)
        for (size_t i = 0; i < pages[p].size(); i++)
            ShowWindow(pages[p][i], p == page ? SW_SHOW : SW_HIDE);
    InvalidateRect(hMain, NULL, FALSE);
}

void clearProductFields() {
    for (int id = ID_E_PID; id <= ID_E_PALERT; id++) setCtl(id, "");
}

void fillProductFields(const Product& p) {
    setCtl(ID_E_PID, to_string(p.getID()));
    setCtl(ID_E_PNAME, p.getName());
    setCtl(ID_E_PCAT, p.getCategory());
    setCtl(ID_E_PUNIT, p.getUnit());
    setCtl(ID_E_PPRICE, money(p.getPrice()));
    setCtl(ID_E_PQTY, to_string(p.getQuantity()));
    setCtl(ID_E_PALERT, to_string(p.getReorder()));
}

// Product form se saari values parse karta hai
bool readProductForm(int& id, string& n, string& c, string& u,
                     double& price, int& qty, int& alert) {
    n = getCtl(ID_E_PNAME);
    c = getCtl(ID_E_PCAT);
    u = getCtl(ID_E_PUNIT);

    if (!toInt(getCtl(ID_E_PID), id)) {
        warn("Please enter a valid Product ID (number).");
        return false;
    }
    if (!toDouble(getCtl(ID_E_PPRICE), price)) {
        warn("Please enter a valid positive Price.");
        return false;
    }
    if (!toInt(getCtl(ID_E_PQTY), qty)) {
        warn("Please enter a valid Stock Quantity (number).");
        return false;
    }
    if (!toInt(getCtl(ID_E_PALERT), alert)) {
        warn("Please enter a valid Alert Level (number).");
        return false;
    }
    return true;
}

// ============================================================
//                         BUTTONS
// ============================================================

void drawButton(DRAWITEMSTRUCT* d) {
    int id = (int)d->CtlID;
    bool pressed = (d->itemState & ODS_SELECTED) != 0;
    bool focus = (d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT);
    HDC dc = d->hDC;
    RECT r = d->rcItem;
    char buf[128] = "";
    GetWindowTextA(d->hwndItem, buf, 127);

    // ---- Sidebar navigation ----
    if (id >= ID_NAV0 && id < ID_NAV0 + PAGE_COUNT) {
        int page = id - ID_NAV0;
        bool on = page == curPage;
        fill(dc, r, C_SIDE);
        if (on || pressed || focus) roundBox(dc, r, 10, C_SIDE_ON, focus ? C_BRONZE : C_SIDE_ON);
        if (on) {
            RECT bar = { r.left, r.top + S(9), r.left + S(3), r.bottom - S(9) };
            fill(dc, bar, C_BRONZE_LT);
        }
        drawIcon(dc, page, U(r.left) + 18, U((r.top + r.bottom) / 2) - 8, on ? C_BRONZE_LT : C_SIDE_TXT);
        RECT t = r;
        t.left += S(48);
        textIn(dc, buf, t, on ? fBold : fText, on ? RGB(255, 255, 255) : C_SIDE_TXT);
        return;
    }

    // ---- Normal buttons: solid (main action) ya outline ----
    COLORREF face = C_CARD, edge = C_BORDER, ink = C_INK, back = C_CARD;
    switch (id) {
    case ID_B_ADD: case ID_B_SUPADD: case ID_B_BSAVE: case ID_B_LOGIN: case ID_B_REPINV:
        face = edge = C_BRONZE; ink = RGB(255, 255, 255); break;
    case ID_B_STOCKIN:
        face = edge = C_GREEN; ink = RGB(255, 255, 255); break;
    case ID_B_STOCKOUT:
        face = edge = C_BLUE; ink = RGB(255, 255, 255); break;
    case ID_B_UPDATE: case ID_B_REPPROD:
        face = edge = C_INK; ink = RGB(255, 255, 255); break;
    case ID_B_DELETE:
        ink = C_RED; edge = RGB(226, 196, 192); break;
    case ID_B_LOW:
        ink = C_AMBER; edge = RGB(229, 210, 176); break;
    case ID_B_EXIT:
        ink = C_MUTED; edge = C_CARD; break;
    case ID_B_LOGOUT:
        back = C_SIDE; face = C_SIDE; edge = RGB(70, 75, 88); ink = RGB(225, 227, 232); break;
    }
    if (pressed) { face = shade(face, 0.90); edge = shade(edge, 0.90); }

    fill(dc, r, back);
    roundBox(dc, r, 10, face, edge);
    if (focus) {
        RECT f = { r.left + S(3), r.top + S(3), r.right - S(3), r.bottom - S(3) };
        HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
        HPEN p = CreatePen(PS_SOLID, 1, C_BRONZE_LT);
        HGDIOBJ op = SelectObject(dc, p);
        RoundRect(dc, f.left, f.top, f.right, f.bottom, S(7), S(7));
        SelectObject(dc, op);
        SelectObject(dc, ob);
        DeleteObject(p);
    }
    textIn(dc, buf, r, fBold, ink, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ============================================================
//                          LAYOUT
// ============================================================

void place(HWND h, int x, int y, int w, int hh) {
    SetWindowPos(h, NULL, S(x), S(y), S(w), S(hh), SWP_NOZORDER | SWP_NOACTIVATE);
}

void addCard(int page, int x, int y, int w, int h, const string& title = "", const string& sub = "") {
    Card c = { box(x, y, w, h), title, sub };
    cards[page].push_back(c);
}

// Label + bordered input box (edit control box ke andar)
void addField(int page, int id, const string& caption, int x, int y, int w) {
    if (!caption.empty()) {
        Text t = { x, y, w, caption };
        texts[page].push_back(t);
        y += 20;
    }
    HWND e = GetDlgItem(hMain, id);
    Field f = { box(x, y, w, 36), e };
    fields[page].push_back(f);
    place(e, x + 10, y + 8, w - 20, 20);
}

void layoutAll() {
    if (!hMain || !lvSup) return;

    RECT cr;
    GetClientRect(hMain, &cr);
    int W = U(cr.right), H = U(cr.bottom);
    if (W < BASE_W) W = BASE_W;
    if (H < BASE_H) H = BASE_H;

    int x = SIDE_W + 24, y = 92;
    int w = W - x - 24, bottom = H - 20;

    for (int p = 0; p < PAGE_COUNT; p++) {
        cards[p].clear();
        texts[p].clear();
        fields[p].clear();
    }

    for (int i = 0; i < PAGE_COUNT; i++)
        place(navBtn[i], 14, 100 + i * 46, SIDE_W - 28, 40);
    place(hLogoutBtn, 20, H - 56, SIDE_W - 40, 36);

    // ---- Products ----
    int formY = bottom - 174;
    addCard(PAGE_PRODUCTS, x, y, w, formY - y - 14, "Product Catalogue", "Click a column title to sort");
    Text st = { x + w - 436, y + 22, 120, "Name or category" };
    texts[PAGE_PRODUCTS].push_back(st);
    addField(PAGE_PRODUCTS, ID_E_FIND, "", x + w - 306, y + 14, 290);
    place(lvProd, x + 16, y + 62, w - 32, formY - y - 90);

    addCard(PAGE_PRODUCTS, x, formY, w, 174);
    {
        const int ids[7] = { ID_E_PID, ID_E_PNAME, ID_E_PCAT, ID_E_PUNIT, ID_E_PPRICE, ID_E_PQTY, ID_E_PALERT };
        const char* names[7] = { "Product ID", "Product Name", "Category", "Unit", "Price / Unit", "Stock Qty", "Alert Level" };
        const int wt[7] = { 80, 190, 140, 80, 95, 90, 90 };
        int avail = w - 32 - 6 * 10, fx = x + 16;
        for (int i = 0; i < 7; i++) {
            int fw = avail * wt[i] / 765;
            addField(PAGE_PRODUCTS, ids[i], names[i], fx, formY + 16, fw);
            fx += fw + 10;
        }
        int by = formY + 94;
        place(GetDlgItem(hMain, ID_B_ADD), x + 16, by, 140, 38);
        place(GetDlgItem(hMain, ID_B_UPDATE), x + 166, by, 150, 38);
        place(GetDlgItem(hMain, ID_B_DELETE), x + 326, by, 140, 38);
        place(GetDlgItem(hMain, ID_B_SEARCH), x + w - 296, by, 140, 38);
        place(GetDlgItem(hMain, ID_B_CLEAR), x + w - 146, by, 130, 38);
        Text tip = { x + 16, formY + 142, w - 32, "Select a product in the table to load its details for updating or deleting." };
        texts[PAGE_PRODUCTS].push_back(tip);
    }

    // ---- Stock ----
    addCard(PAGE_STOCK, x, y, w, 96);
    addField(PAGE_STOCK, ID_E_SID, "Product ID", x + 16, y + 20, 110);
    addField(PAGE_STOCK, ID_E_SQTY, "Quantity", x + 136, y + 20, 110);
    place(GetDlgItem(hMain, ID_B_STOCKIN), x + 260, y + 39, 140, 38);
    place(GetDlgItem(hMain, ID_B_STOCKOUT), x + 410, y + 39, 140, 38);
    place(GetDlgItem(hMain, ID_B_LOW), x + w - 276, y + 39, 130, 38);
    place(GetDlgItem(hMain, ID_B_ALL), x + w - 136, y + 39, 120, 38);
    addCard(PAGE_STOCK, x, y + 110, w, bottom - y - 110, "Stock Levels", "Highlighted rows need restocking");
    place(lvStock, x + 16, y + 168, w - 32, bottom - y - 182);

    // ---- Reports ----
    addCard(PAGE_REPORTS, x, y, w, 96);
    addField(PAGE_REPORTS, ID_E_RID, "Product ID", x + 16, y + 20, 160);
    place(GetDlgItem(hMain, ID_B_REPPROD), x + 190, y + 39, 190, 38);
    place(GetDlgItem(hMain, ID_B_REPINV), x + w - 186, y + 39, 170, 38);
    addCard(PAGE_REPORTS, x, y + 110, w, bottom - y - 110, "Report Preview", "");
    place(eReport, x + 20, y + 168, w - 40, bottom - y - 186);

    // ---- History ----
    addCard(PAGE_HISTORY, x, y, w, bottom - y, "Movement Log", "Click a column title to sort");
    place(GetDlgItem(hMain, ID_B_HISTREF), x + w - 156, y + 14, 140, 36);
    place(lvHist, x + 16, y + 62, w - 32, bottom - y - 76);

    // ---- Suppliers ----
    addCard(PAGE_SUPPLIERS, x, y, w, 96);
    addField(PAGE_SUPPLIERS, ID_E_SUPID, "Supplier ID", x + 16, y + 20, 110);
    addField(PAGE_SUPPLIERS, ID_E_SUPNAME, "Supplier Name", x + 136, y + 20, w - 566);
    addField(PAGE_SUPPLIERS, ID_E_SUPCONTACT, "Contact Number", x + w - 420, y + 20, 220);
    place(GetDlgItem(hMain, ID_B_SUPADD), x + w - 186, y + 39, 170, 38);
    addCard(PAGE_SUPPLIERS, x, y + 110, w, bottom - y - 110, "Supplier Directory", "");
    place(lvSup, x + 16, y + 168, w - 32, bottom - y - 182);

    // ---- Business ----
    int bw = 640, bx = x + (w - bw) / 2;
    addCard(PAGE_BUSINESS, bx, y + 10, bw, 400, "Business Information", "Shown across the application");
    addField(PAGE_BUSINESS, ID_E_BNAME, "Business Name", bx + 32, y + 90, bw - 64);
    addField(PAGE_BUSINESS, ID_E_BCAT, "Business Category", bx + 32, y + 168, bw - 64);
    addField(PAGE_BUSINESS, ID_E_BADDR, "Business Address", bx + 32, y + 246, bw - 64);
    place(GetDlgItem(hMain, ID_B_BSAVE), bx + 32, y + 336, 250, 42);
    Text dev = { bx, y + 428, bw, "Developed by Muhammad Owais, Ali Hamza, Shahzaman Amir and Shehbaaz Ali" };
    texts[PAGE_BUSINESS].push_back(dev);

    fitColumns(lvProd);
    fitColumns(lvStock);
    fitColumns(lvHist);
    fitColumns(lvSup);
}

// ============================================================
//                       DASHBOARD
// ============================================================

// Aaj ki total Stock In aur Stock Out (history file se)
void todayMovement(int& in, int& out) {
    in = 0; out = 0;
    string today = getDate();
    ifstream file("stock_history.txt");
    string row;
    while (getline(file, row)) {
        stringstream ss(row);
        string id, name, type, qty, date;
        if (!(getline(ss, id, '|') && getline(ss, name, '|') &&
              getline(ss, type, '|') && getline(ss, qty, '|') &&
              getline(ss, date))) continue;
        int q;
        if (trim(date) != today || !toInt(qty, q)) continue;
        if (type == "STOCK IN") in += q;
        else if (type == "STOCK OUT") out += q;
    }
}

void statCard(HDC dc, int x, int y, int w, int h, COLORREF accent,
              const string& title, const string& value, const string& note) {
    roundBox(dc, box(x, y, w, h), 14, C_CARD, C_BORDER);
    fill(dc, box(x + 20, y + 18, 28, 3), accent);
    say(dc, title, x + 20, y + 28, w - 32, 20, fSmallBold, C_MUTED);
    say(dc, value, x + 20, y + 50, w - 32, h - 80, fNum, C_INK);
    say(dc, note, x + 20, y + h - 30, w - 32, 20, fSmall, C_MUTED);
}

void paintDashboard(HDC dc, int W, int H) {
    const vector<Product>& all = inventory.getAll();
    int units = 0;
    double value = 0;
    vector<int> low;
    for (size_t i = 0; i < all.size(); i++) {
        units += all[i].getQuantity();
        value += all[i].getQuantity() * all[i].getPrice();
        if (all[i].getQuantity() <= all[i].getReorder()) low.push_back((int)i);
    }
    int in, out;
    todayMovement(in, out);

    int x = SIDE_W + 24, y = 92, w = W - x - 24, gap = 14;
    int w3 = (w - gap * 2) / 3, w2 = (w - gap) / 2;

    statCard(dc, x, y, w3, 128, C_BLUE, "TOTAL PRODUCTS",
             to_string((int)all.size()), to_string(units) + " units available");
    statCard(dc, x + w3 + gap, y, w3, 128, low.empty() ? C_GREEN : C_RED, "LOW STOCK",
             to_string((int)low.size()), low.empty() ? "All products are well stocked" : "Products need restocking");
    statCard(dc, x + (w3 + gap) * 2, y, w - (w3 + gap) * 2, 128, C_BRONZE, "TOTAL STOCK VALUE",
             "Rs. " + money(value), "Price multiplied by available stock");
    statCard(dc, x, y + 142, w2, 116, C_GREEN, "STOCK IN TODAY",
             to_string(in), "Units received on " + getDate());
    statCard(dc, x + w2 + gap, y + 142, w - w2 - gap, 116, C_AMBER, "STOCK OUT TODAY",
             to_string(out), "Units issued on " + getDate());

    // ---- Low stock watchlist ----
    int ly = y + 272, lh = H - 20 - ly;
    roundBox(dc, box(x, ly, w, lh), 14, C_CARD, C_BORDER);
    say(dc, "Low Stock Watchlist", x + 20, ly + 12, 300, 26, fH2, C_INK);

    int c1 = x + 20, c2 = x + w * 45 / 100, c3 = x + w * 70 / 100, c4 = x + w * 85 / 100;
    say(dc, "PRODUCT", c1, ly + 46, 200, 20, fSmallBold, C_MUTED);
    say(dc, "CATEGORY", c2, ly + 46, 150, 20, fSmallBold, C_MUTED);
    say(dc, "IN STOCK", c3, ly + 46, 100, 20, fSmallBold, C_MUTED);
    say(dc, "ALERT LEVEL", c4, ly + 46, 100, 20, fSmallBold, C_MUTED);
    fill(dc, box(x + 20, ly + 70, w - 40, 1), C_BRONZE_LT);

    if (low.empty()) {
        say(dc, all.empty() ? "No products yet. Add your first product from the Products page."
                            : "Everything is in order. No product is at or below its alert level.",
            x + 20, ly + 82, w - 40, 24, fText, C_MUTED);
        return;
    }
    int rows = (lh - 82) / 30;
    int shown = (int)low.size();
    if (shown > rows) shown = rows > 1 ? rows - 1 : 0;
    int ry = ly + 76;
    for (int k = 0; k < shown; k++, ry += 30) {
        const Product& p = all[low[k]];
        say(dc, p.getName(), c1, ry, c2 - c1 - 10, 28, fBold, C_INK);
        say(dc, p.getCategory(), c2, ry, c3 - c2 - 10, 28, fText, C_MUTED);
        say(dc, to_string(p.getQuantity()) + " " + p.getUnit(), c3, ry, c4 - c3 - 10, 28, fBold, C_RED);
        say(dc, to_string(p.getReorder()), c4, ry, 90, 28, fText, C_INK);
        fill(dc, box(x + 20, ry + 29, w - 40, 1), C_BORDER);
    }
    if (shown < (int)low.size())
        say(dc, "+ " + to_string((int)low.size() - shown) + " more. See Stock Control > Show Low Stock.",
            c1, ry, w - 40, 24, fSmall, C_MUTED);
}

// Login ke baad low stock warning
void lowStockAlert() {
    const vector<Product>& all = inventory.getAll();
    int count = 0;
    string list;
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        if (p.getQuantity() > p.getReorder()) continue;
        count++;
        if (count <= 10)
            list += "\n -  " + p.getName() + "  (Stock: " + to_string(p.getQuantity()) +
                    ", Alert Level: " + to_string(p.getReorder()) + ")";
    }
    if (count == 0) return;
    if (count > 10) list += "\n ... and " + to_string(count - 10) + " more";
    warn("Low stock warning: " + to_string(count) +
         (count == 1 ? " product needs" : " products need") + " restocking.\n" + list);
}

// ============================================================
//                         PAINTING
// ============================================================

void paintFields(HDC dc, const vector<Field>& list) {
    for (size_t i = 0; i < list.size(); i++) {
        bool on = GetFocus() == list[i].edit;
        roundBox(dc, list[i].r, 9, C_CARD, on ? C_BRONZE : RGB(212, 207, 197));
        if (on) {
            RECT u = { list[i].r.left + S(6), list[i].r.bottom - S(2), list[i].r.right - S(6), list[i].r.bottom };
            fill(dc, u, C_BRONZE);
        }
    }
}

void paintMain(HDC dc, const RECT& cr) {
    int W = U(cr.right), H = U(cr.bottom);
    if (W < BASE_W) W = BASE_W;
    if (H < BASE_H) H = BASE_H;
    fill(dc, cr, C_BG);

    // ---- Sidebar ----
    RECT side = { 0, 0, S(SIDE_W), cr.bottom };
    fill(dc, side, C_SIDE);
    drawMark(dc, 22, 24, 36);
    say(dc, "INVENTORY", 70, 22, 150, 22, fBrand, RGB(255, 255, 255));
    say(dc, "MANAGEMENT SYSTEM", 70, 44, 155, 18, fSmall, C_BRONZE_LT);
    fill(dc, box(20, 80, SIDE_W - 40, 1), C_SIDE_ON);
    if (H - 56 - (100 + PAGE_COUNT * 46) > 100) {
        say(dc, "SIGNED IN AS", 22, H - 112, 180, 18, fSmall, C_SIDE_TXT);
        say(dc, loggedUser, 22, H - 92, 186, 22, fBold, RGB(255, 255, 255));
    }

    // ---- Page heading ----
    int x = SIDE_W + 24;
    say(dc, PAGE_TITLE[curPage], x, 18, 420, 36, fH1, C_INK);
    say(dc, PAGE_SUB[curPage], x, 54, 460, 22, fText, C_MUTED);
    if (business.isRegistered()) {
        say(dc, business.getName(), W - 384, 24, 360, 22, fBold, C_INK, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        say(dc, business.getCategory() + "   |   " + getDate(), W - 384, 48, 360, 20, fSmall, C_MUTED,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    } else {
        say(dc, "Register your business to get started", W - 384, 36, 360, 22, fBold, C_AMBER,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    if (curPage == PAGE_DASH) { paintDashboard(dc, W, H); return; }

    for (size_t i = 0; i < cards[curPage].size(); i++) {
        const Card& c = cards[curPage][i];
        roundBox(dc, c.r, 14, C_CARD, C_BORDER);
        if (c.title.empty()) continue;
        RECT t = { c.r.left + S(18), c.r.top + S(10), c.r.left + S(330), c.r.top + S(36) };
        textIn(dc, c.title, t, fH2, C_INK);
        RECT s = { t.left, c.r.top + S(36), t.right, c.r.top + S(54) };
        textIn(dc, c.sub, s, fSmall, C_MUTED);
    }
    for (size_t i = 0; i < texts[curPage].size(); i++) {
        const Text& t = texts[curPage][i];
        say(dc, t.s, t.x, t.y, t.w, 18, fSmall, C_MUTED);
    }
    paintFields(dc, fields[curPage]);
}

// Flicker-free painting (pehle memory mein, phir screen par)
void paintBuffered(HWND hwnd, void (*painter)(HDC, const RECT&)) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    RECT cr;
    GetClientRect(hwnd, &cr);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, cr.right, cr.bottom);
    HGDIOBJ old = SelectObject(mem, bmp);
    painter(mem, cr);
    BitBlt(dc, 0, 0, cr.right, cr.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

// Input box ke andar kahin bhi click karne par cursor aa jaye
void clickField(const vector<Field>& list, LPARAM lp) {
    POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
    for (size_t i = 0; i < list.size(); i++)
        if (PtInRect(&list[i].r, pt)) SetFocus(list[i].edit);
}

LRESULT colorControl(HDC dc) {
    SetBkColor(dc, C_CARD);
    SetTextColor(dc, C_INK);
    return (LRESULT)brCard;
}

HFONT makeFont(int size, int weight, const char* face) {
    return CreateFontA(-S(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void createFonts() {
    fText      = makeFont(15, FW_NORMAL, "Segoe UI");
    fRow       = makeFont(15, FW_NORMAL, "Segoe UI");
    fBold      = makeFont(15, FW_SEMIBOLD, "Segoe UI");
    fSmall     = makeFont(12, FW_NORMAL, "Segoe UI");
    fSmallBold = makeFont(12, FW_BOLD, "Segoe UI");
    fH1        = makeFont(28, FW_SEMIBOLD, "Segoe UI");
    fH2        = makeFont(18, FW_SEMIBOLD, "Segoe UI");
    fNum       = makeFont(32, FW_SEMIBOLD, "Segoe UI");
    fBrand     = makeFont(18, FW_BOLD, "Segoe UI");
    fMono      = makeFont(16, FW_NORMAL, "Consolas");
}

BOOL CALLBACK setFontProc(HWND h, LPARAM lp) {
    SendMessageA(h, WM_SETFONT, (WPARAM)lp, TRUE);
    return TRUE;
}

// ============================================================
//                        BUILD UI
// ============================================================

void buildUI() {
    for (int i = 0; i < PAGE_COUNT; i++) pages[i].clear();
    tables.clear();
    lvProd = lvStock = lvHist = lvSup = eReport = NULL;

    const char* navNames[PAGE_COUNT] = {
        "Dashboard", "Products", "Stock Control", "Reports", "History", "Suppliers", "Business"
    };
    for (int i = 0; i < PAGE_COUNT; i++)
        navBtn[i] = CreateWindowExA(0, "BUTTON", navNames[i],
                                    WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP,
                                    0, 0, 10, 10, hMain, (HMENU)(INT_PTR)(ID_NAV0 + i), hInst, NULL);

    // ---- Products ----
    edit(PAGE_PRODUCTS, ID_E_FIND);
    lvProd = makeList(PAGE_PRODUCTS, ID_LV_PROD,
                      { "ID", "PRODUCT", "CATEGORY", "UNIT", "PRICE (Rs.)", "STOCK", "ALERT LEVEL" },
                      { 70, 220, 160, 90, 115, 90, 120 });
    for (int id = ID_E_PID; id <= ID_E_PALERT; id++) edit(PAGE_PRODUCTS, id);
    button(PAGE_PRODUCTS, ID_B_ADD, "Add Product");
    button(PAGE_PRODUCTS, ID_B_UPDATE, "Update Product");
    button(PAGE_PRODUCTS, ID_B_DELETE, "Delete Product");
    button(PAGE_PRODUCTS, ID_B_SEARCH, "Search by ID");
    button(PAGE_PRODUCTS, ID_B_CLEAR, "Clear Fields");

    // ---- Stock ----
    edit(PAGE_STOCK, ID_E_SID);
    edit(PAGE_STOCK, ID_E_SQTY);
    button(PAGE_STOCK, ID_B_STOCKIN, "Stock In");
    button(PAGE_STOCK, ID_B_STOCKOUT, "Stock Out");
    button(PAGE_STOCK, ID_B_LOW, "Show Low Stock");
    button(PAGE_STOCK, ID_B_ALL, "Show All");
    lvStock = makeList(PAGE_STOCK, ID_LV_STOCK,
                       { "ID", "PRODUCT", "CATEGORY", "AVAILABLE", "UNIT", "ALERT LEVEL", "STATUS" },
                       { 70, 220, 160, 105, 90, 120, 115 });

    // ---- Reports ----
    edit(PAGE_REPORTS, ID_E_RID);
    button(PAGE_REPORTS, ID_B_REPPROD, "Product Report");
    button(PAGE_REPORTS, ID_B_REPINV, "Inventory Report");
    eReport = mk(PAGE_REPORTS, "EDIT", "Choose a report above to display it here.",
                 ES_MULTILINE | ES_READONLY | WS_VSCROLL, ID_E_REPORT);

    // ---- History ----
    button(PAGE_HISTORY, ID_B_HISTREF, "Refresh");
    lvHist = makeList(PAGE_HISTORY, ID_LV_HIST,
                      { "ID", "PRODUCT", "MOVEMENT", "QUANTITY", "DATE" },
                      { 80, 280, 220, 130, 150 });

    // ---- Suppliers ----
    edit(PAGE_SUPPLIERS, ID_E_SUPID);
    edit(PAGE_SUPPLIERS, ID_E_SUPNAME);
    edit(PAGE_SUPPLIERS, ID_E_SUPCONTACT);
    button(PAGE_SUPPLIERS, ID_B_SUPADD, "Register Supplier");
    lvSup = makeList(PAGE_SUPPLIERS, ID_LV_SUP,
                     { "ID", "SUPPLIER NAME", "CONTACT NUMBER" }, { 100, 420, 300 });

    // ---- Business ----
    edit(PAGE_BUSINESS, ID_E_BNAME);
    edit(PAGE_BUSINESS, ID_E_BCAT);
    edit(PAGE_BUSINESS, ID_E_BADDR);
    button(PAGE_BUSINESS, ID_B_BSAVE, "Save Business Information");

    hLogoutBtn = CreateWindowExA(0, "BUTTON", "Log Out", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP,
                                 0, 0, 10, 10, hMain, (HMENU)(INT_PTR)ID_B_LOGOUT, hInst, NULL);

    EnumChildWindows(hMain, setFontProc, (LPARAM)fText);
    SendMessageA(eReport, WM_SETFONT, (WPARAM)fMono, TRUE);

    curPage = PAGE_DASH;
    layoutAll();
    showPage(PAGE_DASH);
}

void switchPage(int sel) {
    if (!business.isRegistered() && sel != PAGE_BUSINESS) {
        warn("Business registration is required.\nPlease save your details on the Business page first.");
        sel = PAGE_BUSINESS;
    }
    curPage = sel;
    if (sel == PAGE_HISTORY) refreshHistory();
    showPage(sel);
    for (int i = 0; i < PAGE_COUNT; i++)
        InvalidateRect(navBtn[i], NULL, TRUE);
}

// ============================================================
//                       WINDOW PROCEDURE
// ============================================================

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {

    case WM_CREATE:
        hMain = hwnd;
        buildUI();
        // business info form ko bhar do
        setCtl(ID_E_BNAME, business.getName());
        setCtl(ID_E_BCAT, business.getCategory());
        setCtl(ID_E_BADDR, business.getAddress());
        refreshAll();
        updateTitle();
        return 0;

    case WM_COMMAND: {
        // input box ka focus border update karo
        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS)
            InvalidateRect(hwnd, NULL, FALSE);

        // search box mein type karte hi table filter
        if (LOWORD(wp) == ID_E_FIND) {
            if (HIWORD(wp) == EN_CHANGE && lvProd) refreshProducts();
            return 0;
        }

        if (HIWORD(wp) != BN_CLICKED) break;

        if (LOWORD(wp) >= ID_NAV0 && LOWORD(wp) < ID_NAV0 + PAGE_COUNT) {
            switchPage(LOWORD(wp) - ID_NAV0);
            return 0;
        }

        string m;

        switch (LOWORD(wp)) {

        case ID_B_LOGOUT:
            if (MessageBoxA(hwnd, "Do you want to log out?", "Log Out",
                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
                logoutRequested = true;
                DestroyWindow(hwnd);
            }
            return 0;

        // ---------------- PRODUCTS ----------------
        case ID_B_ADD: {
            int id, qty, alert;
            double price;
            string n, c, u;
            if (!readProductForm(id, n, c, u, price, qty, alert)) break;

            if (inventory.addProduct(id, n, c, u, price, qty, alert, m)) {
                info(m);
                clearProductFields();
                refreshAll();
            } else warn(m);
            break;
        }

        case ID_B_UPDATE: {
            int id, qty, alert;
            double price;
            string n, c, u;
            if (!readProductForm(id, n, c, u, price, qty, alert)) break;

            if (inventory.updateProduct(id, n, c, u, price, qty, alert, m)) {
                info(m);
                refreshAll();
            } else warn(m);
            break;
        }

        case ID_B_DELETE: {
            int id;
            if (!toInt(getCtl(ID_E_PID), id)) {
                warn("Please enter a valid Product ID.");
                break;
            }
            if (inventory.findProduct(id) == -1) {
                warn("Product not found!");
                break;
            }
            if (MessageBoxA(hwnd, "Are you sure you want to delete this product?",
                            "Confirm Deletion", MB_YESNO | MB_ICONQUESTION) != IDYES)
                break;

            if (inventory.deleteProduct(id, m)) {
                info(m);
                clearProductFields();
                refreshAll();
            } else warn(m);
            break;
        }

        case ID_B_SEARCH: {
            int id;
            if (!toInt(getCtl(ID_E_PID), id)) {
                warn("Enter a valid Product ID in the 'Product ID' box, then click Search.");
                break;
            }
            int i = inventory.findProduct(id);
            if (i == -1) {
                warn("Product not found!");
                break;
            }
            const Product& p = inventory.getAll()[i];
            fillProductFields(p);

            ostringstream o;
            o << "Product: " << p.getName()
              << "\nCategory: " << p.getCategory()
              << "\nUnit: " << p.getUnit()
              << "\nPrice: " << money(p.getPrice())
              << "\nAvailable Stock: " << p.getQuantity()
              << "\nTotal Received: " << p.getReceived()
              << "\nTotal Issued: " << p.getIssued();
            info(o.str());
            break;
        }

        case ID_B_CLEAR:
            clearProductFields();
            break;

        // ---------------- STOCK ----------------
        case ID_B_STOCKIN:
        case ID_B_STOCKOUT: {
            int id, qty;
            if (!toInt(getCtl(ID_E_SID), id)) {
                warn("Please enter a valid Product ID.");
                break;
            }
            if (!toInt(getCtl(ID_E_SQTY), qty)) {
                warn("Please enter a valid Quantity.");
                break;
            }

            bool ok = (LOWORD(wp) == ID_B_STOCKIN)
                          ? inventory.stockIn(id, qty, m)
                          : inventory.stockOut(id, qty, m);
            if (ok) {
                info(m);
                setCtl(ID_E_SQTY, "");
                refreshAll();
            } else warn(m);
            break;
        }

        case ID_B_LOW:
            if (refreshStock(true) == 0)
                info("All products have sufficient stock.");
            break;

        case ID_B_ALL:
            refreshStock(false);
            break;

        // ---------------- REPORTS ----------------
        case ID_B_REPINV:
            SetWindowTextA(eReport, inventory.inventoryReport().c_str());
            break;

        case ID_B_REPPROD: {
            int id;
            if (!toInt(getCtl(ID_E_RID), id)) {
                warn("Please enter a valid Product ID.");
                break;
            }
            SetWindowTextA(eReport, inventory.productReport(id).c_str());
            break;
        }

        // ---------------- HISTORY ----------------
        case ID_B_HISTREF:
            refreshHistory();
            break;

        // ---------------- SUPPLIERS ----------------
        case ID_B_SUPADD: {
            int id;
            string name = getCtl(ID_E_SUPNAME);
            string contact = getCtl(ID_E_SUPCONTACT);

            if (!toInt(getCtl(ID_E_SUPID), id)) {
                warn("Please enter a valid Supplier ID (number).");
                break;
            }
            if (id <= 0 || supplierExists(id)) {
                warn(id <= 0 ? "Supplier ID must be greater than 0." : "Supplier ID already exists!");
                break;
            }
            if (name.empty() || name.find('|') != string::npos ||
                contact.find('|') != string::npos) {
                warn("Invalid supplier details!");
                break;
            }

            ofstream file("suppliers.txt", ios::app);
            file << id << "|" << name << "|" << contact << "\n";
            file.close();

            info("Supplier registered successfully!");
            setCtl(ID_E_SUPID, "");
            setCtl(ID_E_SUPNAME, "");
            setCtl(ID_E_SUPCONTACT, "");
            refreshSuppliers();
            break;
        }

        // ---------------- BUSINESS ----------------
        case ID_B_BSAVE: {
            if (business.setInfo(getCtl(ID_E_BNAME), getCtl(ID_E_BCAT), getCtl(ID_E_BADDR))) {
                info("Business registered successfully!");
                updateTitle();
                switchPage(PAGE_DASH);
            } else {
                warn("Invalid business information!\n(Fields cannot be empty or contain '|')");
            }
            break;
        }
        }
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR* nm = (NMHDR*)lp;

        // ---- List mein row select hui ----
        if (nm->code == LVN_ITEMCHANGED && !refreshing) {
            NMLISTVIEW* nl = (NMLISTVIEW*)lp;
            bool selectedNow = (nl->uNewState & LVIS_SELECTED) && !(nl->uOldState & LVIS_SELECTED);

            if (selectedNow) {
                int id;
                if (nm->idFrom == ID_LV_PROD) {
                    if (toInt(cellText(lvProd, nl->iItem, 0), id)) {
                        int i = inventory.findProduct(id);
                        if (i != -1) fillProductFields(inventory.getAll()[i]);
                    }
                } else if (nm->idFrom == ID_LV_STOCK) {
                    setCtl(ID_E_SID, cellText(lvStock, nl->iItem, 0));
                }
            }
            return 0;
        }

        // ---- Column header click = sorting ----
        if (nm->code == LVN_COLUMNCLICK) {
            NMLISTVIEW* nl = (NMLISTVIEW*)lp;
            refreshing = true;
            sortByColumn(nm->hwndFrom, nl->iSubItem);
            refreshing = false;
            return 0;
        }

        // ---- Table rows ka design ----
        if (nm->code == (UINT)NM_CUSTOMDRAW && findTable(nm->hwndFrom)) {
            LPNMLVCUSTOMDRAW cd = (LPNMLVCUSTOMDRAW)lp;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT)
                return CDRF_NOTIFYITEMDRAW;

            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                int row = (int)cd->nmcd.dwItemSpec;
                bool sel = (SendMessageA(nm->hwndFrom, LVM_GETITEMSTATE, (WPARAM)row, LVIS_SELECTED) & LVIS_SELECTED) != 0;

                cd->clrText = C_INK;
                cd->clrTextBk = (row % 2) ? C_SOFT : C_CARD;

                if (nm->hwndFrom == lvStock && cellText(lvStock, row, 6) == "LOW STOCK") {
                    cd->clrText = C_RED;
                    cd->clrTextBk = C_LOW_BG;
                }
                if (sel) {
                    cd->clrTextBk = C_SELECT;
                    cd->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
                }
            }
            return CDRF_DODEFAULT;
        }
        break;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* d = (DRAWITEMSTRUCT*)lp;
        if (d->CtlType == ODT_BUTTON) {
            drawButton(d);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:           // read-only report box
        return colorControl((HDC)wp);

    case WM_LBUTTONDOWN:
        clickField(fields[curPage], lp);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lp;
        mm->ptMinTrackSize.x = minWinW;
        mm->ptMinTrackSize.y = minWinH;
        return 0;
    }

    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) {
            layoutAll();
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        paintBuffered(hwnd, paintMain);
        return 0;

    case WM_DESTROY:
        inventory.saveProducts();
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

// ============================================================
//                      USERS / LOGIN SYSTEM
// ============================================================

string hashPass(const string& p) {
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < p.size(); i++) {
        h ^= (unsigned char)p[i];
        h *= 1099511628211ULL;
    }
    return to_string(h);
}

bool anyUsers() {
    ifstream f("users.txt");
    string row;
    while (getline(f, row))
        if (row.find('|') != string::npos) return true;
    return false;
}

bool userExists(const string& u) {
    ifstream f("users.txt");
    string row;
    while (getline(f, row)) {
        size_t p = row.find('|');
        if (p != string::npos && row.substr(0, p) == u) return true;
    }
    return false;
}

bool checkLogin(const string& u, const string& pass) {
    ifstream f("users.txt");
    string row;
    string h = hashPass(pass);
    while (getline(f, row)) {
        size_t p = row.find('|');
        if (p == string::npos) continue;
        if (row.substr(0, p) == u && trim(row.substr(p + 1)) == h) return true;
    }
    return false;
}

bool addUser(const string& u, const string& pass, string& msg) {
    if (u.size() < 3 || u.find('|') != string::npos || u.find(' ') != string::npos) {
        msg = "The username must be at least 3 characters, without spaces.";
        return false;
    }
    if (pass.size() < 4 || pass.find('|') != string::npos) {
        msg = "The password must be at least 4 characters.";
        return false;
    }
    if (userExists(u)) {
        msg = "This username is already taken.";
        return false;
    }
    ofstream f("users.txt", ios::app);
    f << u << "|" << hashPass(pass) << "\n";
    msg = "Account created successfully. You can now sign in.";
    return true;
}

// ============================================================
//                        LOGIN SCREEN
// ============================================================

const int LOGIN_W = 920, LOGIN_H = 600;

void paintLogin(HDC dc, const RECT& cr) {
    fill(dc, cr, C_SIDE);

    // halki si geometric sajawat
    HPEN p = CreatePen(PS_SOLID, 1, RGB(40, 44, 54));
    HGDIOBJ op = SelectObject(dc, p);
    for (int i = -LOGIN_H; i < LOGIN_W; i += 46) {
        line(dc, i, LOGIN_H, i + LOGIN_H / 2, 0);
    }
    SelectObject(dc, op);
    DeleteObject(p);

    UINT mid = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
    drawMark(dc, LOGIN_W / 2 - 24, 24, 48);
    say(dc, "INVENTORY MANAGEMENT SYSTEM", 0, 80, LOGIN_W, 28, fBrand, RGB(255, 255, 255), mid);
    say(dc, "Stock, suppliers and reports in one place", 0, 108, LOGIN_W, 20, fSmall, C_BRONZE_LT, mid);

    roundBox(dc, box(250, 142, 420, 430), 18, C_CARD, C_CARD);
    say(dc, "Sign in to your account", 286, 160, 348, 32, fH2, C_INK, mid);
    fill(dc, box(440, 198, 40, 3), C_BRONZE);
    say(dc, "Username", 286, 214, 348, 18, fSmallBold, C_MUTED);
    say(dc, "Password", 286, 284, 348, 18, fSmallBold, C_MUTED);
    paintFields(dc, loginFields);

    say(dc, anyUsers() ? "New here? Enter a username and password, then select Create Account."
                       : "First time? Enter a username and password, select Create Account, then Sign In.",
        296, 524, 328, 36, fSmall, C_MUTED, DT_CENTER | DT_WORDBREAK);
}

HWND loginControl(HWND parent, const char* cls, const char* text, DWORD style,
                  int id, int x, int y, int w, int h) {
    return CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style,
                           S(x), S(y), S(w), S(h), parent, (HMENU)(INT_PTR)id, hInst, NULL);
}

LRESULT CALLBACK LoginProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {

    case WM_CREATE: {
        hLogin = hwnd;
        HWND u = loginControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, ID_E_LUSER, 298, 244, 324, 20);
        HWND p = loginControl(hwnd, "EDIT", "", ES_AUTOHSCROLL | ES_PASSWORD, ID_E_LPASS, 298, 314, 324, 20);
        loginControl(hwnd, "BUTTON", "Sign In", BS_OWNERDRAW, ID_B_LOGIN, 286, 366, 348, 44);
        loginControl(hwnd, "BUTTON", "Create Account", BS_OWNERDRAW, ID_B_SIGNUP, 286, 420, 348, 42);
        loginControl(hwnd, "BUTTON", "Exit", BS_OWNERDRAW, ID_B_EXIT, 400, 474, 120, 34);

        loginFields.clear();
        Field a = { box(286, 236, 348, 36), u }, b = { box(286, 306, 348, 36), p };
        loginFields.push_back(a);
        loginFields.push_back(b);

        EnumChildWindows(hwnd, setFontProc, (LPARAM)fText);
        SetFocus(u);
        return 0;
    }

    case WM_COMMAND: {
        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS)
            InvalidateRect(hwnd, NULL, FALSE);
        if (HIWORD(wp) != BN_CLICKED) break;

        switch (LOWORD(wp)) {
        case ID_B_LOGIN: {
            string u = lowerStr(trim(ctlText(hwnd, ID_E_LUSER)));
            string p = ctlText(hwnd, ID_E_LPASS);

            if (u.empty() || p.empty()) {
                warn("Please enter both your username and password.");
                break;
            }
            if (checkLogin(u, p)) {
                loginOk = true;
                loginUser = u;
                DestroyWindow(hwnd);
            } else {
                warn("Incorrect username or password.");
                SetWindowTextA(GetDlgItem(hwnd, ID_E_LPASS), "");
                SetFocus(GetDlgItem(hwnd, ID_E_LPASS));
            }
            break;
        }

        case ID_B_SIGNUP: {
            string u = lowerStr(trim(ctlText(hwnd, ID_E_LUSER)));
            string p = ctlText(hwnd, ID_E_LPASS);
            string m;
            if (addUser(u, p, m)) {
                info(m);
                InvalidateRect(hwnd, NULL, FALSE);
                SetWindowTextA(GetDlgItem(hwnd, ID_E_LPASS), "");
            } else warn(m);
            break;
        }

        case ID_B_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* d = (DRAWITEMSTRUCT*)lp;
        if (d->CtlType == ODT_BUTTON) {
            drawButton(d);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLOREDIT:
        return colorControl((HDC)wp);

    case WM_LBUTTONDOWN:
        clickField(loginFields, lp);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        paintBuffered(hwnd, paintLogin);
        return 0;

    case WM_DESTROY:
        hLogin = NULL;
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

// Login window dikhata hai; kamyab login par true return karta hai
bool showLogin(HINSTANCE hInstance, string& user) {
    loginOk = false;

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, S(LOGIN_W), S(LOGIN_H) };
    AdjustWindowRect(&rc, style, FALSE);

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hw = CreateWindowExA(0, "InventoryLogin", "Sign In - Inventory Management System",
                              style, x, y, w, h, NULL, NULL, hInstance, NULL);
    ShowWindow(hw, SW_SHOW);
    UpdateWindow(hw);
    SetForegroundWindow(hw);

    MSG m;
    while (GetMessage(&m, NULL, 0, 0)) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN &&
            hLogin && IsChild(hLogin, m.hwnd)) {
            SendMessageA(hLogin, WM_COMMAND, ID_B_LOGIN, 0);
            continue;
        }
        if (hLogin && IsDialogMessage(hLogin, &m)) continue;
        TranslateMessage(&m);
        DispatchMessage(&m);
    }

    if (loginOk) user = loginUser;
    return loginOk;
}

// ============================================================
//                          WinMain
// ============================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    hInst = hInstance;

    // comctl32 ko runtime par load karte hain (linker setting ki zaroorat nahi)
    HMODULE hCC = LoadLibraryA("comctl32.dll");
    if (hCC) {
        typedef BOOL (WINAPI *InitCCEx)(const INITCOMMONCONTROLSEX*);
        InitCCEx pInit = (InitCCEx)GetProcAddress(hCC, "InitCommonControlsEx");

        INITCOMMONCONTROLSEX icc;
        icc.dwSize = sizeof(icc);
        icc.dwICC = ICC_LISTVIEW_CLASSES;
        if (pInit) pInit(&icc);
    }

    business.load();

    // HD / sharp text: Windows ko bitmap stretch karne se rokta hai
    HMODULE user32 = LoadLibraryA("user32.dll");
    if (user32) {
        typedef BOOL (WINAPI *SetAware)(void);
        SetAware aware = (SetAware)GetProcAddress(user32, "SetProcessDPIAware");
        if (aware) aware();
    }

    // screen DPI ke hisaab se scale, lekin window screen se bari na ho
    HDC screen = GetDC(NULL);
    uiScale = MulDiv(GetDeviceCaps(screen, LOGPIXELSX), 100, 96);
    ReleaseDC(NULL, screen);
    RECT work;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    int fitW = (work.right - work.left - 20) * 100 / BASE_W;
    int fitH = (work.bottom - work.top - 50) * 100 / BASE_H;
    if (uiScale > fitW) uiScale = fitW;
    if (uiScale > fitH) uiScale = fitH;
    if (uiScale < 100) uiScale = 100;

    brCard = CreateSolidBrush(C_CARD);
    brBg = CreateSolidBrush(C_BG);
    createFonts();

    // ---- Main window class ----
    WNDCLASSEXA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = brBg;
    wc.lpszClassName = "InventoryGUI";
    RegisterClassExA(&wc);

    // ---- Login window class ----
    wc.lpfnWndProc = LoginProc;
    wc.lpszClassName = "InventoryLogin";
    RegisterClassExA(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, S(BASE_W), S(BASE_H) };
    AdjustWindowRect(&rc, style, FALSE);

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    minWinW = w;
    minWinH = h;

    while (true) {
        string user;
        if (!showLogin(hInstance, user)) break;      // Exit / window band

        loggedUser = user;
        logoutRequested = false;

        HWND hwnd = CreateWindowExA(0, "InventoryGUI", "Inventory Management System",
                                    style, x, y, w, h, NULL, NULL, hInstance, NULL);
        ShowWindow(hwnd, SW_SHOWMAXIMIZED);   // full screen
        UpdateWindow(hwnd);

        if (!business.isRegistered()) {
            MessageBoxA(hwnd, "Welcome! Business registration is required.\nPlease save your details on the Business page first.",
                        "Inventory Management System", MB_OK | MB_ICONINFORMATION);
            switchPage(PAGE_BUSINESS);
        } else {
            lowStockAlert();
        }

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            if (!IsDialogMessage(hwnd, &msg)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        if (!logoutRequested) break;                 // X dabaya = program band
    }

    HFONT all[] = { fText, fRow, fBold, fSmall, fSmallBold, fH1, fH2, fNum, fBrand, fMono };
    for (int i = 0; i < 10; i++) DeleteObject(all[i]);
    DeleteObject(brCard);
    DeleteObject(brBg);
    return 0;
}
