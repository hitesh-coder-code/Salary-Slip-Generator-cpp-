// ============================================================
//  Employee Payroll System – Salary Slip Generator
//  Single-file Win32 GUI application
//  Compiler: MSVC (VS 2022) or MinGW-w64 (GCC/G++)
// ============================================================
//
//  BUILD INSTRUCTIONS:
//  -------------------
//  Visual Studio 2022:
//    1. Create new "Empty Project" (Windows Desktop)
//    2. Add this file as a .cpp source
//    3. Project Properties → Linker → System → SubSystem = Windows
//    4. Build & Run (Ctrl+F5)
//
//  VS Code / MinGW (g++):
//    g++ -std=c++17 -O2 -o PayrollSystem.exe PayrollSystem.cpp ^
//        -lcomctl32 -lgdi32 -luser32 -lcomdlg32 -mwindows
//
//  MSVC (command line):
//    cl /std:c++17 /O2 PayrollSystem.cpp /link /SUBSYSTEM:WINDOWS ^
//       comctl32.lib gdi32.lib user32.lib comdlg32.lib
// ============================================================

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

// ============================================================
//  CONSTANTS & CONFIGURATION
// ============================================================
namespace Config {
    constexpr double OT_RATE = 150.0;   // per hour
    constexpr double TAX_LOW_LIMIT = 30000.0;
    constexpr double TAX_MID_LIMIT = 60000.0;
    constexpr double TAX_LOW_RATE = 0.05;
    constexpr double TAX_MID_RATE = 0.10;
    constexpr double TAX_HIGH_RATE = 0.20;
    const     std::wstring DATA_FILE = L"payroll_data.csv";
    const     std::wstring APP_TITLE = L"PayrollPro – Salary Slip Generator";
}

// ============================================================
//  COLOR PALETTE
// ============================================================
namespace Palette {
    constexpr COLORREF BG_DARK = RGB(15, 20, 35);
    constexpr COLORREF BG_PANEL = RGB(22, 30, 50);
    constexpr COLORREF BG_CARD = RGB(30, 40, 65);
    constexpr COLORREF BG_INPUT = RGB(20, 27, 45);
    constexpr COLORREF ACCENT_BLUE = RGB(64, 156, 255);
    constexpr COLORREF ACCENT_GREEN = RGB(50, 210, 130);
    constexpr COLORREF ACCENT_RED = RGB(255, 80, 80);
    constexpr COLORREF ACCENT_GOLD = RGB(255, 195, 60);
    constexpr COLORREF TEXT_PRIMARY = RGB(230, 235, 245);
    constexpr COLORREF TEXT_SECONDARY = RGB(140, 155, 185);
    constexpr COLORREF BORDER = RGB(50, 65, 100);
    constexpr COLORREF LIST_ROW_ALT = RGB(25, 34, 56);
    constexpr COLORREF LIST_SELECT = RGB(40, 90, 160);
}

// ============================================================
//  EMPLOYEE CLASS
// ============================================================
class Employee {
private:
    int         m_id;
    std::wstring m_name;
    double      m_basicPay;
    double      m_otHours;

public:
    Employee() : m_id(0), m_basicPay(0.0), m_otHours(0.0) {}

    Employee(int id, const std::wstring& name, double basicPay, double otHours)
        : m_id(id), m_name(name), m_basicPay(basicPay), m_otHours(otHours)
    {
    }

    // Getters
    int              getId()       const { return m_id; }
    const std::wstring& getName()  const { return m_name; }
    double           getBasicPay() const { return m_basicPay; }
    double           getOtHours()  const { return m_otHours; }

    // Setters
    void setName(const std::wstring& name) { m_name = name; }
    void setBasicPay(double pay) { m_basicPay = pay; }
    void setOtHours(double hours) { m_otHours = hours; }

    // Salary computations
    double getOtAmount()  const { return m_otHours * Config::OT_RATE; }
    double getGrossPay()  const { return m_basicPay + getOtAmount(); }

    double getTaxRate() const {
        double g = getGrossPay();
        if (g < Config::TAX_LOW_LIMIT)  return Config::TAX_LOW_RATE;
        if (g < Config::TAX_MID_LIMIT)  return Config::TAX_MID_RATE;
        return Config::TAX_HIGH_RATE;
    }

    double getTaxAmount() const { return getGrossPay() * getTaxRate(); }
    double getNetPay()    const { return getGrossPay() - getTaxAmount(); }

    // CSV serialisation
    std::wstring toCsv() const {
        std::wostringstream ss;
        ss << m_id << L"," << m_name << L"," << m_basicPay << L"," << m_otHours;
        return ss.str();
    }

    static Employee fromCsv(const std::wstring& line) {
        std::wistringstream ss(line);
        std::wstring token;
        int    id = 0;
        double pay = 0.0;
        double ot = 0.0;
        std::wstring name;

        std::getline(ss, token, L','); id = std::stoi(token);
        std::getline(ss, name, L',');
        std::getline(ss, token, L','); pay = std::stod(token);
        std::getline(ss, token, L','); ot = std::stod(token);
        return Employee(id, name, pay, ot);
    }
};

// ============================================================
//  PAYROLL SYSTEM CLASS
// ============================================================
class PayrollSystem {
private:
    std::vector<Employee>   m_employees;
    std::map<int, size_t>   m_idIndex;   // id -> vector index

    void rebuildIndex() {
        m_idIndex.clear();
        for (size_t i = 0; i < m_employees.size(); ++i)
            m_idIndex[m_employees[i].getId()] = i;
    }

public:
    // ---- CRUD ----
    bool addEmployee(const Employee& emp) {
        if (m_idIndex.count(emp.getId())) return false; // duplicate
        m_employees.push_back(emp);
        m_idIndex[emp.getId()] = m_employees.size() - 1;
        return true;
    }

    bool updateOvertimeHours(int id, double hours) {
        auto it = m_idIndex.find(id);
        if (it == m_idIndex.end()) return false;
        m_employees[it->second].setOtHours(hours);
        return true;
    }

    bool deleteEmployee(int id) {
        auto it = m_idIndex.find(id);
        if (it == m_idIndex.end()) return false;
        m_employees.erase(m_employees.begin() + static_cast<ptrdiff_t>(it->second));
        rebuildIndex();
        return true;
    }

    Employee* findById(int id) {
        auto it = m_idIndex.find(id);
        if (it == m_idIndex.end()) return nullptr;
        return &m_employees[it->second];
    }

    const std::vector<Employee>& getAll() const { return m_employees; }

    // ---- Reports ----
    double totalSalaryPayout() const {
        double total = 0.0;
        for (const auto& e : m_employees) total += e.getNetPay();
        return total;
    }

    const Employee* highestPaid() const {
        if (m_employees.empty()) return nullptr;
        return &(*std::max_element(m_employees.begin(), m_employees.end(),
            [](const Employee& a, const Employee& b) { return a.getNetPay() < b.getNetPay(); }));
    }

    bool idExists(int id) const { return m_idIndex.count(id) > 0; }

    // ---- Persistence ----
    void saveToFile() const {
        std::wofstream f(Config::DATA_FILE);
        if (!f) return;
        f << L"ID,Name,BasicPay,OTHours\n";
        for (const auto& e : m_employees) f << e.toCsv() << L"\n";
    }

    void loadFromFile() {
        std::wifstream f(Config::DATA_FILE);
        if (!f) return;
        std::wstring line;
        std::getline(f, line); // skip header
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            try {
                Employee e = Employee::fromCsv(line);
                addEmployee(e);
            }
            catch (...) {}
        }
    }

    // ---- Payslip text ----
    std::wstring generatePayslip(int id) const {
        auto it = m_idIndex.find(id);
        if (it == m_idIndex.end()) return L"Employee not found.";
        const Employee& e = m_employees[it->second];

        // ----------------------------------------------------------------
        // Layout constants — every value is in *display characters*, not bytes.
        // Avoids std::setw which counts bytes (breaks on multi-byte UTF-8 chars).
        //
        // Line structure:  '|' SP label(16) ' : ' value(19) SP '|'
        //   = 1 + 1 + 16 + 3 + 19 + 1 + 1 = 42 chars total (every line)
        //
        // Sep / Title line:  '+' dash(40) '+'  = 42 chars  (INNER = 40)
        // ----------------------------------------------------------------
        constexpr int INNER = 40;   // dash count in separator / content chars in title
        constexpr int LABEL_W = 16;   // label column width
        constexpr int VALUE_W = 19;   // value column width

        // Format double to 2 decimal places
        auto Fmt2 = [](double v) -> std::wstring {
            std::wostringstream t; t << std::fixed << std::setprecision(2) << v;
            return t.str();
            };

        // Right-pad wstring to exactly N chars (truncate with '~' if over-length)
        auto PadR = [](std::wstring s, int n) -> std::wstring {
            if (static_cast<int>(s.size()) > n)
                s = s.substr(0, static_cast<size_t>(n - 1)) + L"~";
            while (static_cast<int>(s.size()) < n) s += L' ';
            return s;
            };

        // Left-pad (right-align) wstring to exactly N chars
        auto PadL = [](std::wstring s, int n) -> std::wstring {
            if (static_cast<int>(s.size()) > n)
                s = s.substr(0, static_cast<size_t>(n));
            while (static_cast<int>(s.size()) < n) s = L' ' + s;
            return s;
            };

        // Centred title:  |---  TEXT  ---|   total = INNER+2 = 42
        auto Title = [&](const std::wstring& text) -> std::wstring {
            int pad = INNER - static_cast<int>(text.size());
            int left = pad / 2;
            int right = pad - left;
            std::wstring line = L"|";
            for (int i = 0; i < left; ++i) line += L'-';
            line += text;
            for (int i = 0; i < right; ++i) line += L'-';
            line += L"|\n";
            return line;
            };

        // Separator:  +----------------------------------------+   (42 chars)
        auto Sep = [&]() -> std::wstring {
            std::wstring line = L"+";
            for (int i = 0; i < INNER; ++i) line += L'-';
            line += L"+\n";
            return line;
            };

        // Data row:  | label(16) ' : ' value(19) |
        // width = 1+1+16+3+19+1+1 = 42  ✓
        auto Row = [&](const std::wstring& label, const std::wstring& value) -> std::wstring {
            return L"|" + (L" " + PadR(label, LABEL_W) + L" : " + PadR(value, VALUE_W) + L" ") + L"|\n";
            };

        // Money row — value right-aligned, prefixed "Rs."
        // "Rs." (3) + right-aligned number (16) = 19 = VALUE_W  ✓
        auto MoneyRow = [&](const std::wstring& label, double amount) -> std::wstring {
            std::wstring val = L"Rs." + PadL(Fmt2(amount), VALUE_W - 3);
            return L"|" + (L" " + PadR(label, LABEL_W) + L" : " + val + L" ") + L"|\n";
            };

        // Centred info/blank line:  |   text   |   total = INNER+2 = 42
        auto InfoLine = [&](const std::wstring& text) -> std::wstring {
            int avail = INNER;
            std::wstring t = (static_cast<int>(text.size()) > avail)
                ? text.substr(0, static_cast<size_t>(avail)) : text;
            int pad = avail - static_cast<int>(t.size());
            int left = pad / 2;
            int right = pad - left;
            std::wstring line = L"|";
            for (int i = 0; i < left; ++i) line += L' ';
            line += t;
            for (int i = 0; i < right; ++i) line += L' ';
            line += L"|\n";
            return line;
            };

        // ------ Tax label with rate baked in ------
        std::wstring taxLabel = L"Tax (" +
            std::to_wstring(static_cast<int>(e.getTaxRate() * 100)) + L"%)";

        // ------ OT Hours formatted ------
        std::wostringstream othss;
        othss << std::fixed << std::setprecision(1) << e.getOtHours();
        std::wstring otHoursStr = othss.str() + L" hrs";

        // ------ Name: truncate if longer than VALUE_W ------
        std::wstring safeName = e.getName();
        if (static_cast<int>(safeName.size()) > VALUE_W)
            safeName = safeName.substr(0, static_cast<size_t>(VALUE_W - 1)) + L"~";

        // ------ Assemble the slip ------
        std::wstring out;
        out += Sep();
        out += Title(L"  PAYROLL PRO  -  SALARY SLIP  ");
        out += Sep();
        out += InfoLine(L"");
        out += Row(L"Employee ID", std::to_wstring(e.getId()));
        out += Row(L"Employee Name", safeName);
        out += InfoLine(L"");
        out += Sep();
        out += InfoLine(L" EARNINGS ");
        out += Sep();
        out += MoneyRow(L"Basic Pay", e.getBasicPay());
        out += Row(L"Overtime Hrs", otHoursStr);
        out += Row(L"OT Rate", L"Rs." + Fmt2(Config::OT_RATE) + L" / hr");
        out += MoneyRow(L"OT Amount", e.getOtAmount());
        out += Sep();
        out += MoneyRow(L"Gross Pay", e.getGrossPay());
        out += Sep();
        out += InfoLine(L" DEDUCTIONS ");
        out += Sep();
        out += MoneyRow(taxLabel, e.getTaxAmount());
        out += Sep();
        out += InfoLine(L"");
        out += MoneyRow(L"NET PAY", e.getNetPay());
        out += InfoLine(L"");
        out += Sep();

        return out;
    }
};

// ============================================================
//  GLOBAL APPLICATION STATE (GUI-level only, no business logic)
// ============================================================
static PayrollSystem g_payroll;

// Control IDs
enum ControlID {
    // Sidebar buttons
    ID_BTN_ADD = 101,
    ID_BTN_UPDATE_OT = 102,
    ID_BTN_DELETE = 103,
    ID_BTN_PAYSLIP = 104,
    ID_BTN_REPORTS = 105,
    ID_BTN_CLEAR = 106,

    // Input fields
    ID_EDIT_ID = 201,
    ID_EDIT_NAME = 202,
    ID_EDIT_BASIC = 203,
    ID_EDIT_OT = 204,

    // Displays
    ID_LIST_EMPLOYEES = 301,
    ID_EDIT_PAYSLIP = 302,
    ID_STATIC_STATUS = 303,
};

// Window handles
static HWND g_hMain = nullptr;
static HWND g_hListView = nullptr;
static HWND g_hPayslip = nullptr;
static HWND g_hStatus = nullptr;
static HWND g_hEditId = nullptr;
static HWND g_hEditName = nullptr;
static HWND g_hEditBasic = nullptr;
static HWND g_hEditOt = nullptr;

// Fonts & brushes
static HFONT g_hFontTitle = nullptr;
static HFONT g_hFontNormal = nullptr;
static HFONT g_hFontMono = nullptr;
static HFONT g_hFontSmall = nullptr;
static HBRUSH g_hBrushDark = nullptr;
static HBRUSH g_hBrushPanel = nullptr;
static HBRUSH g_hBrushCard = nullptr;
static HBRUSH g_hBrushInput = nullptr;

// ============================================================
//  UTILITY: WIDE STRING HELPERS
// ============================================================
static std::wstring GetEditText(HWND hEdit) {
    int len = GetWindowTextLength(hEdit) + 1;
    std::vector<wchar_t> buf(static_cast<size_t>(len));
    GetWindowTextW(hEdit, buf.data(), len);
    return std::wstring(buf.data());
}

static void SetStatus(const std::wstring& msg, COLORREF clr = Palette::TEXT_SECONDARY) {
    SetWindowTextW(g_hStatus, msg.c_str());
    // We store color in extra window bytes
    SetWindowLongPtrW(g_hStatus, GWLP_USERDATA, static_cast<LONG_PTR>(clr));
    InvalidateRect(g_hStatus, nullptr, TRUE);
}

static std::wstring FormatCurrency(double v) {
    std::wostringstream ss;
    ss << std::fixed << std::setprecision(2) << v;
    return L"₹" + ss.str();
}

// ============================================================
//  LIST VIEW POPULATION
// ============================================================
static void RefreshListView() {
    ListView_DeleteAllItems(g_hListView);
    int row = 0;
    for (const auto& e : g_payroll.getAll()) {
        LVITEM lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = row;
        lvi.iSubItem = 0;

        std::wstring sid = std::to_wstring(e.getId());
        lvi.pszText = const_cast<LPWSTR>(sid.c_str());
        ListView_InsertItem(g_hListView, &lvi);

        std::wstring nm = e.getName();
        ListView_SetItemText(g_hListView, row, 1, const_cast<LPWSTR>(nm.c_str()));

        std::wstring bp = FormatCurrency(e.getBasicPay());
        ListView_SetItemText(g_hListView, row, 2, const_cast<LPWSTR>(bp.c_str()));

        std::wostringstream oth; oth << std::fixed << std::setprecision(1) << e.getOtHours();
        std::wstring oths = oth.str();
        ListView_SetItemText(g_hListView, row, 3, const_cast<LPWSTR>(oths.c_str()));

        std::wstring gp = FormatCurrency(e.getGrossPay());
        ListView_SetItemText(g_hListView, row, 4, const_cast<LPWSTR>(gp.c_str()));

        std::wostringstream tr; tr << static_cast<int>(e.getTaxRate() * 100) << L"%";
        std::wstring trs = tr.str();
        ListView_SetItemText(g_hListView, row, 5, const_cast<LPWSTR>(trs.c_str()));

        std::wstring np = FormatCurrency(e.getNetPay());
        ListView_SetItemText(g_hListView, row, 6, const_cast<LPWSTR>(np.c_str()));

        ++row;
    }
}

static void ClearInputFields() {
    SetWindowTextW(g_hEditId, L"");
    SetWindowTextW(g_hEditName, L"");
    SetWindowTextW(g_hEditBasic, L"");
    SetWindowTextW(g_hEditOt, L"");
    SetWindowTextW(g_hPayslip, L"");
}

// ============================================================
//  INPUT PARSING & VALIDATION
// ============================================================
struct InputData {
    int    id;
    std::wstring name;
    double basicPay;
    double otHours;
    bool   valid;
    std::wstring error;
};

static InputData ParseInputs(bool requireAll) {
    InputData d{};
    d.valid = false;

    std::wstring sid = GetEditText(g_hEditId);
    std::wstring name = GetEditText(g_hEditName);
    std::wstring sbasic = GetEditText(g_hEditBasic);
    std::wstring sot = GetEditText(g_hEditOt);

    if (sid.empty()) { d.error = L"Employee ID is required."; return d; }
    try { d.id = std::stoi(sid); }
    catch (...) { d.error = L"Invalid Employee ID (must be integer)."; return d; }
    if (d.id <= 0) { d.error = L"Employee ID must be positive."; return d; }

    if (requireAll) {
        if (name.empty()) { d.error = L"Name is required.";      return d; }
        if (sbasic.empty()) { d.error = L"Basic Pay is required.";  return d; }
    }

    d.name = name;

    if (!sbasic.empty()) {
        try { d.basicPay = std::stod(sbasic); }
        catch (...) { d.error = L"Invalid Basic Pay value."; return d; }
        if (d.basicPay < 0) { d.error = L"Basic Pay cannot be negative."; return d; }
    }

    if (!sot.empty()) {
        try { d.otHours = std::stod(sot); }
        catch (...) { d.error = L"Invalid Overtime Hours value."; return d; }
        if (d.otHours < 0) { d.error = L"Overtime Hours cannot be negative."; return d; }
    }

    d.valid = true;
    return d;
}

// ============================================================
//  BUTTON HANDLERS
// ============================================================
static void OnAddEmployee() {
    InputData d = ParseInputs(true);
    if (!d.valid) { SetStatus(d.error, Palette::ACCENT_RED); return; }

    if (g_payroll.idExists(d.id)) {
        SetStatus(L"Employee ID " + std::to_wstring(d.id) + L" already exists.", Palette::ACCENT_RED);
        return;
    }

    Employee emp(d.id, d.name, d.basicPay, d.otHours);
    g_payroll.addEmployee(emp);
    RefreshListView();
    SetStatus(L"✔ Employee '" + d.name + L"' added successfully.", Palette::ACCENT_GREEN);
    ClearInputFields();
}

static void OnUpdateOT() {
    InputData d = ParseInputs(false);
    if (!d.valid) { SetStatus(d.error, Palette::ACCENT_RED); return; }

    std::wstring sot = GetEditText(g_hEditOt);
    if (sot.empty()) { SetStatus(L"Enter new Overtime Hours to update.", Palette::ACCENT_RED); return; }

    if (!g_payroll.updateOvertimeHours(d.id, d.otHours)) {
        SetStatus(L"Employee ID " + std::to_wstring(d.id) + L" not found.", Palette::ACCENT_RED);
        return;
    }
    RefreshListView();
    std::wostringstream ss; ss << std::fixed << std::setprecision(1) << d.otHours;
    SetStatus(L"✔ OT hours updated to " + ss.str() + L"h for ID " + std::to_wstring(d.id), Palette::ACCENT_GREEN);
}

static void OnDeleteEmployee() {
    InputData d = ParseInputs(false);
    if (!d.valid) { SetStatus(d.error, Palette::ACCENT_RED); return; }

    Employee* emp = g_payroll.findById(d.id);
    if (!emp) {
        SetStatus(L"Employee ID " + std::to_wstring(d.id) + L" not found.", Palette::ACCENT_RED);
        return;
    }
    std::wstring name = emp->getName();

    int res = MessageBoxW(g_hMain,
        (L"Delete employee '" + name + L"' (ID: " + std::to_wstring(d.id) + L")?\nThis cannot be undone.").c_str(),
        L"Confirm Delete", MB_YESNO | MB_ICONWARNING);
    if (res != IDYES) return;

    g_payroll.deleteEmployee(d.id);
    RefreshListView();
    SetStatus(L"✔ Employee '" + name + L"' deleted.", Palette::ACCENT_GOLD);
    ClearInputFields();
}

static void OnGeneratePayslip() {
    InputData d = ParseInputs(false);
    if (!d.valid) { SetStatus(d.error, Palette::ACCENT_RED); return; }

    std::wstring slip = g_payroll.generatePayslip(d.id);
    if (slip == L"Employee not found.") {
        SetStatus(L"Employee ID " + std::to_wstring(d.id) + L" not found.", Palette::ACCENT_RED);
        return;
    }
    SetWindowTextW(g_hPayslip, slip.c_str());
    SetStatus(L"✔ Payslip generated for ID " + std::to_wstring(d.id), Palette::ACCENT_BLUE);
}

static void OnShowReports() {
    const auto& all = g_payroll.getAll();
    if (all.empty()) {
        SetWindowTextW(g_hPayslip, L"No employees in the system.\r\nAdd employees first, then generate a report.");
        SetStatus(L"No data available for reports.", Palette::ACCENT_GOLD);
        return;
    }

    double total = g_payroll.totalSalaryPayout();
    const Employee* top = g_payroll.highestPaid();

    // ------------------------------------------------------------------
    // Column widths (chars).  Every field is padded/truncated to exactly
    // this width so every row has identical byte length.
    //
    //  | ID   | Name             | Basic Pay   | OT  | Gross Pay   | Tax | Net Pay     |
    //  |  5   |  18              |  13         |  6  |  13         |  5  |  13         |
    //
    // Border:  "+" + "-"*W + "+" where W = 1+5+1+1+18+1+1+13+1+1+6+1+1+13+1+1+5+1+1+13+1+1 = 80
    // Each cell is " " + data + " " surrounded by "|"
    // ------------------------------------------------------------------
    constexpr int C_ID = 5;
    constexpr int C_NAME = 18;
    constexpr int C_BASIC = 13;
    constexpr int C_OT = 6;
    constexpr int C_GROSS = 13;
    constexpr int C_TAX = 5;
    constexpr int C_NET = 13;
    // Total inner width = sum of (1 + Cx + 1) for each col + (ncols-1) separators
    // = (2+5) + (2+18) + (2+13) + (2+6) + (2+13) + (2+5) + (2+13) = 7+20+15+8+15+7+15 = 87
    // plus 8 '|' borders = 87 + 8 = 95 chars per line (not counting \n)
    constexpr int LINE_W = 95;

    // ------ Helpers ------

    // Pad wstring to exactly N chars (left-align, truncate with '~' if needed)
    auto PadR = [](std::wstring s, int n) -> std::wstring {
        if (static_cast<int>(s.size()) > n)
            s = s.substr(0, static_cast<size_t>(n - 1)) + L"~";
        while (static_cast<int>(s.size()) < n) s += L' ';
        return s;
        };

    // Right-align wstring to exactly N chars
    auto PadL = [](std::wstring s, int n) -> std::wstring {
        if (static_cast<int>(s.size()) > n)
            s = s.substr(0, static_cast<size_t>(n));
        while (static_cast<int>(s.size()) < n) s = L' ' + s;
        return s;
        };

    // Format double to 2dp
    auto Fmt2 = [](double v) -> std::wstring {
        std::wostringstream t; t << std::fixed << std::setprecision(2) << v;
        return t.str();
        };

    // Horizontal separator:  +-----+--...--+
    auto Sep = [&]() -> std::wstring {
        // Build by repeating the column-dash segments
        auto dash = [](int n) -> std::wstring {
            std::wstring s; for (int i = 0; i < n + 2; ++i) s += L'-'; return s;
            };
        return L"+" + dash(C_ID) + L"+" + dash(C_NAME) + L"+"
            + dash(C_BASIC) + L"+" + dash(C_OT) + L"+"
            + dash(C_GROSS) + L"+" + dash(C_TAX) + L"+"
            + dash(C_NET) + L"+\n";
        };

    // One data row — each cell: " " + padded_value + " ", validated at 95 chars
    auto DataRow = [&](const std::wstring& id, const std::wstring& name,
        const std::wstring& basic, const std::wstring& ot,
        const std::wstring& gross, const std::wstring& tax,
        const std::wstring& net) -> std::wstring {
            return (L"|" + (L" " + PadR(id, C_ID) + L" ") +
                L"|" + (L" " + PadR(name, C_NAME) + L" ") +
                L"|" + (L" " + PadL(basic, C_BASIC) + L" ") +
                L"|" + (L" " + PadL(ot, C_OT) + L" ") +
                L"|" + (L" " + PadL(gross, C_GROSS) + L" ") +
                L"|" + (L" " + PadL(tax, C_TAX) + L" ") +
                L"|" + (L" " + PadL(net, C_NET) + L" ") +
                L"|\n");
        };

    // Centred title spanning the full LINE_W (including outer '|' borders)
    auto BigTitle = [&](const std::wstring& text) -> std::wstring {
        // inner = LINE_W - 2 (the two '|' chars)
        int inner = LINE_W - 2;
        int pad = inner - static_cast<int>(text.size());
        int left = (pad > 0) ? pad / 2 : 0;
        int right = (pad > 0) ? pad - left : 0;
        std::wstring line = L"|";
        for (int i = 0; i < left; ++i) line += L' ';
        line += (static_cast<int>(text.size()) > inner)
            ? text.substr(0, static_cast<size_t>(inner)) : text;
        for (int i = 0; i < right; ++i) line += L' ';
        line += L"|\n";
        return line;
        };

    // Full-width separator matching LINE_W
    auto FullSep = [&]() -> std::wstring {
        std::wstring s = L"+";
        for (int i = 0; i < LINE_W - 2; ++i) s += L'-';
        s += L"+\n";
        return s;
        };

    // A key:value info row spanning the full line width.
    // Structure: '|' SP label(22) ' : ' value(66) SP '|'
    // = 1+1+22+3+66+1+1 = 95 = LINE_W  ✓
    auto InfoRow = [&](const std::wstring& label, const std::wstring& value) -> std::wstring {
        constexpr int LW = 22;
        constexpr int VW = 66;  // 95 - 1-1-22-3-1-1 = 66
        return L"|" + (L" " + PadR(label, LW) + L" : " + PadR(value, VW) + L" ") + L"|\n";
        };

    // Money info row — value right-aligned.
    auto MoneyInfo = [&](const std::wstring& label, double amount) -> std::wstring {
        constexpr int LW = 22;
        constexpr int VW = 66;
        std::wstring val = L"Rs." + PadL(Fmt2(amount), VW - 3);
        return L"|" + (L" " + PadR(label, LW) + L" : " + val + L" ") + L"|\n";
        };

    // ------ Build output ------
    std::wstring out;

    // === SUMMARY HEADER ===
    out += FullSep();
    out += BigTitle(L"  PAYROLL  PRO  -  SUMMARY  REPORT  ");
    out += FullSep();
    out += InfoRow(L"Total Employees", std::to_wstring(all.size()));
    out += MoneyInfo(L"Total Net Payout", total);
    out += FullSep();

    // === HIGHEST PAID ===
    if (top) {
        out += BigTitle(L"  TOP EARNER  ");
        out += FullSep();
        out += InfoRow(L"Employee ID", std::to_wstring(top->getId()));
        out += InfoRow(L"Employee Name", top->getName());
        out += MoneyInfo(L"Net Pay", top->getNetPay());
        out += FullSep();
    }

    // === TABLE HEADER ===
    out += BigTitle(L"  INDIVIDUAL BREAKDOWN  ");
    out += Sep();
    out += DataRow(L"ID", L"Name", L"Basic Pay", L"OT hrs",
        L"Gross Pay", L"Tax%", L"Net Pay");
    out += Sep();

    // === DATA ROWS ===
    for (const auto& e : all) {
        std::wostringstream othss;
        othss << std::fixed << std::setprecision(1) << e.getOtHours();

        std::wstring taxPct = std::to_wstring(
            static_cast<int>(e.getTaxRate() * 100)) + L"%";

        out += DataRow(
            std::to_wstring(e.getId()),
            e.getName(),
            Fmt2(e.getBasicPay()),
            othss.str(),
            Fmt2(e.getGrossPay()),
            taxPct,
            Fmt2(e.getNetPay())
        );
    }

    out += Sep();

    // === FOOTER TOTALS ROW ===
    // Span: blank ID, "TOTAL", blanks, net total right-aligned
    out += DataRow(L"", L"TOTAL", L"", L"", L"", L"", Fmt2(total));
    out += Sep();

    SetWindowTextW(g_hPayslip, out.c_str());
    SetStatus(L"✔ Report generated. Total payout: " + FormatCurrency(total), Palette::ACCENT_GREEN);
}

// ============================================================
//  CUSTOM DRAWING HELPERS
// ============================================================
static void DrawRoundRect(HDC hdc, RECT rc, int radius, COLORREF fill, COLORREF border = 0, int borderW = 0) {
    HBRUSH hFill = CreateSolidBrush(fill);
    HPEN   hPen = (borderW > 0) ? CreatePen(PS_SOLID, borderW, border) : (HPEN)GetStockObject(NULL_PEN);
    HBRUSH hOldBr = (HBRUSH)SelectObject(hdc, hFill);
    HPEN   hOldPen = (HPEN)SelectObject(hdc, hPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(hdc, hOldBr);
    SelectObject(hdc, hOldPen);
    DeleteObject(hFill);
    if (borderW > 0) DeleteObject(hPen);
}

static void DrawLabel(HDC hdc, const std::wstring& text, RECT rc, COLORREF clr, HFONT hFont, UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    SetTextColor(hdc, clr);
    SetBkMode(hdc, TRANSPARENT);
    HFONT old = (HFONT)SelectObject(hdc, hFont);
    DrawTextW(hdc, text.c_str(), -1, &rc, fmt);
    SelectObject(hdc, old);
}

// ============================================================
//  OWNER-DRAWN BUTTON SUBCLASS
// ============================================================
struct BtnStyle { COLORREF bg; COLORREF text; std::wstring label; };
static std::map<HWND, BtnStyle> g_btnStyles;
static WNDPROC g_origBtnProc = nullptr;

static LRESULT CALLBACK BtnSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);

        auto it = g_btnStyles.find(hwnd);
        COLORREF bgColor = (it != g_btnStyles.end()) ? it->second.bg : Palette::ACCENT_BLUE;
        COLORREF txtColor = (it != g_btnStyles.end()) ? it->second.text : Palette::TEXT_PRIMARY;
        std::wstring label = (it != g_btnStyles.end()) ? it->second.label : L"Button";

        // Hover/Press states
        POINT cursor; GetCursorPos(&cursor); ScreenToClient(hwnd, &cursor);
        bool hover = PtInRect(&rc, cursor) != 0;
        bool press = (GetKeyState(VK_LBUTTON) & 0x8000) && hover;

        COLORREF finalBg = bgColor;
        if (press)      finalBg = RGB(GetRValue(bgColor) * 7 / 10, GetGValue(bgColor) * 7 / 10, GetBValue(bgColor) * 7 / 10);
        else if (hover) finalBg = RGB(min(255, GetRValue(bgColor) + 30), min(255, GetGValue(bgColor) + 30), min(255, GetBValue(bgColor) + 30));

        DrawRoundRect(hdc, rc, 8, finalBg);

        // Icon strip on left side
        RECT iconRc = { rc.left, rc.top, rc.left + 4, rc.bottom };
        HBRUSH hIco = CreateSolidBrush(txtColor);
        HBRUSH hOld = (HBRUSH)SelectObject(hdc, hIco);
        RoundRect(hdc, iconRc.left, iconRc.top + 4, iconRc.right, iconRc.bottom - 4, 2, 2);
        SelectObject(hdc, hOld);
        DeleteObject(hIco);

        RECT textRc = { rc.left + 12, rc.top, rc.right - 4, rc.bottom };
        DrawLabel(hdc, label, textRc, txtColor, g_hFontNormal, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE)
        InvalidateRect(hwnd, nullptr, FALSE);
    if (msg == WM_MOUSEMOVE) {
        TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
    }
    return CallWindowProcW(g_origBtnProc, hwnd, msg, wp, lp);
}

static HWND CreateStyledButton(HWND hParent, int id, const std::wstring& label,
    int x, int y, int w, int h,
    COLORREF bg, COLORREF txt) {
    HWND hwnd = CreateWindowExW(0, L"BUTTON", label.c_str(),
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, x, y, w, h,
        hParent, (HMENU)(intptr_t)id, GetModuleHandleW(nullptr), nullptr);
    g_btnStyles[hwnd] = { bg, txt, label };
    if (!g_origBtnProc)
        g_origBtnProc = (WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)BtnSubclassProc);
    return hwnd;
}

// ============================================================
//  INPUT SUBCLASS (dark themed edit boxes)
// ============================================================
static WNDPROC g_origEditProc = nullptr;
static std::map<HWND, COLORREF> g_editFocusColor;

static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SETFOCUS) {
        g_editFocusColor[hwnd] = Palette::ACCENT_BLUE;
        InvalidateRect(GetParent(hwnd), nullptr, FALSE);
    }
    if (msg == WM_KILLFOCUS) {
        g_editFocusColor[hwnd] = Palette::BORDER;
        InvalidateRect(GetParent(hwnd), nullptr, FALSE);
    }
    return CallWindowProcW(g_origEditProc, hwnd, msg, wp, lp);
}

static HWND CreateStyledEdit(HWND hParent, int id, DWORD extraStyle,
    int x, int y, int w, int h) {
    HWND hwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | extraStyle,
        x, y, w, h, hParent, (HMENU)(intptr_t)id,
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(hwnd, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)Palette::BORDER);
    if (!g_origEditProc)
        g_origEditProc = (WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);
    return hwnd;
}

// ============================================================
//  LISTVIEW CUSTOM DRAW
// ============================================================
static LRESULT HandleListCustomDraw(LPARAM lp) {
    LPNMLVCUSTOMDRAW lcd = reinterpret_cast<LPNMLVCUSTOMDRAW>(lp);
    switch (lcd->nmcd.dwDrawStage) {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;
    case CDDS_ITEMPREPAINT: {
        int row = static_cast<int>(lcd->nmcd.dwItemSpec);
        lcd->clrTextBk = (row % 2 == 0) ? Palette::BG_PANEL : Palette::LIST_ROW_ALT;
        lcd->clrText = Palette::TEXT_PRIMARY;
        if (lcd->nmcd.uItemState & CDIS_SELECTED) {
            lcd->clrTextBk = Palette::LIST_SELECT;
            lcd->clrText = Palette::TEXT_PRIMARY;
        }
        return CDRF_NEWFONT;
    }
    default:
        return CDRF_DODEFAULT;
    }
}

// ============================================================
//  WM_CTLCOLOR for edit/static background
// ============================================================
static LRESULT HandleCtlColor(HWND hwnd, HDC hdc, HWND hCtl) {
    (void)hwnd;
    if (hCtl == g_hStatus) {
        COLORREF clr = static_cast<COLORREF>(GetWindowLongPtrW(hCtl, GWLP_USERDATA));
        SetTextColor(hdc, clr);
        SetBkColor(hdc, Palette::BG_DARK);
        return reinterpret_cast<LRESULT>(g_hBrushDark);
    }
    if (hCtl == g_hPayslip) {
        SetTextColor(hdc, Palette::ACCENT_GREEN);
        SetBkColor(hdc, Palette::BG_INPUT);
        return reinterpret_cast<LRESULT>(g_hBrushInput);
    }
    // Edit controls
    SetTextColor(hdc, Palette::TEXT_PRIMARY);
    SetBkColor(hdc, Palette::BG_INPUT);
    return reinterpret_cast<LRESULT>(g_hBrushInput);
}

// ============================================================
//  MAIN WINDOW PAINT
// ============================================================
static void OnPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    RECT rcClient; GetClientRect(hwnd, &rcClient);
    int W = rcClient.right, H = rcClient.bottom;

    // Background
    HBRUSH hbg = CreateSolidBrush(Palette::BG_DARK);
    FillRect(hdc, &rcClient, hbg);
    DeleteObject(hbg);

    // Title bar strip
    RECT titleRc = { 0, 0, W, 56 };
    HBRUSH hTitle = CreateSolidBrush(Palette::BG_PANEL);
    FillRect(hdc, &titleRc, hTitle);
    DeleteObject(hTitle);

    // Accent line under title
    HPEN hAccentPen = CreatePen(PS_SOLID, 2, Palette::ACCENT_BLUE);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hAccentPen);
    MoveToEx(hdc, 0, 55, nullptr);
    LineTo(hdc, W, 55);
    SelectObject(hdc, hOldPen);
    DeleteObject(hAccentPen);

    // App icon dot
    HBRUSH hDot = CreateSolidBrush(Palette::ACCENT_BLUE);
    HBRUSH hOldBr = (HBRUSH)SelectObject(hdc, hDot);
    SelectObject(hdc, (HPEN)GetStockObject(NULL_PEN));
    Ellipse(hdc, 18, 18, 38, 38);
    SelectObject(hdc, hOldBr); DeleteObject(hDot);
    hDot = CreateSolidBrush(Palette::ACCENT_GREEN);
    hOldBr = (HBRUSH)SelectObject(hdc, hDot);
    Ellipse(hdc, 24, 24, 38, 38);
    SelectObject(hdc, hOldBr); DeleteObject(hDot);

    // Title text
    RECT trc = { 48, 8, 600, 50 };
    DrawLabel(hdc, L"PayrollPro", trc, Palette::TEXT_PRIMARY, g_hFontTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT subrc = { 48 + 165, 14, 700, 44 };
    DrawLabel(hdc, L"Salary Slip Generator", subrc, Palette::TEXT_SECONDARY, g_hFontSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Left form panel background
    RECT leftPanel = { 8, 64, 330, H - 36 };
    DrawRoundRect(hdc, leftPanel, 10, Palette::BG_PANEL, Palette::BORDER, 1);

    // Section label: EMPLOYEE DATA
    RECT secLabel1 = { 20, 72, 320, 96 };
    DrawLabel(hdc, L"▸ EMPLOYEE DATA", secLabel1, Palette::ACCENT_BLUE, g_hFontSmall);

    // Field labels
    int lx = 20, fw = 145;
    struct LabelDef { int y; const wchar_t* text; };
    LabelDef labels[] = { {102,L"Employee ID"}, {142,L"Full Name"}, {182,L"Basic Pay (₹)"}, {222,L"Overtime Hours"} };
    for (auto& l : labels) {
        RECT lr = { lx, l.y, lx + fw, l.y + 18 };
        DrawLabel(hdc, l.text, lr, Palette::TEXT_SECONDARY, g_hFontSmall);
    }

    // Section: ACTIONS
    RECT secLabel2 = { 20, 272, 320, 292 };
    DrawLabel(hdc, L"▸ ACTIONS", secLabel2, Palette::ACCENT_BLUE, g_hFontSmall);

    // Divider
    HPEN hDiv = CreatePen(PS_SOLID, 1, Palette::BORDER);
    hOldPen = (HPEN)SelectObject(hdc, hDiv);
    MoveToEx(hdc, 20, 268, nullptr); LineTo(hdc, 318, 268);
    SelectObject(hdc, hOldPen); DeleteObject(hDiv);

    // Right panel background (Employee List)
    RECT rightTop = { 338, 64, W - 8, H / 2 - 10 };
    DrawRoundRect(hdc, rightTop, 10, Palette::BG_PANEL, Palette::BORDER, 1);

    RECT secLabel3 = { 350, 72, W - 20, 92 };
    DrawLabel(hdc, L"▸ EMPLOYEE REGISTER", secLabel3, Palette::ACCENT_BLUE, g_hFontSmall);

    // Bottom right panel (Payslip)
    RECT rightBot = { 338, H / 2 + 2, W - 8, H - 36 };
    DrawRoundRect(hdc, rightBot, 10, Palette::BG_PANEL, Palette::BORDER, 1);

    RECT secLabel4 = { 350, H / 2 + 8, W - 20, H / 2 + 26 };
    DrawLabel(hdc, L"▸ PAYSLIP / REPORT OUTPUT", secLabel4, Palette::ACCENT_BLUE, g_hFontSmall);

    // Status bar background
    RECT statusBg = { 0, H - 34, W, H };
    HBRUSH hSB = CreateSolidBrush(Palette::BG_PANEL);
    FillRect(hdc, &statusBg, hSB);
    DeleteObject(hSB);
    HPEN hSBpen = CreatePen(PS_SOLID, 1, Palette::BORDER);
    hOldPen = (HPEN)SelectObject(hdc, hSBpen);
    MoveToEx(hdc, 0, H - 34, nullptr); LineTo(hdc, W, H - 34);
    SelectObject(hdc, hOldPen); DeleteObject(hSBpen);

    EndPaint(hwnd, &ps);
}

// ============================================================
//  CREATE CONTROLS
// ============================================================
static void CreateControls(HWND hwnd) {
    int H = 0; { RECT r; GetClientRect(hwnd, &r); H = r.bottom; }

    // Input fields
    g_hEditId = CreateStyledEdit(hwnd, ID_EDIT_ID, ES_NUMBER, 170, 100, 140, 26);
    g_hEditName = CreateStyledEdit(hwnd, ID_EDIT_NAME, 0, 170, 140, 140, 26);
    g_hEditBasic = CreateStyledEdit(hwnd, ID_EDIT_BASIC, 0, 170, 180, 140, 26);
    g_hEditOt = CreateStyledEdit(hwnd, ID_EDIT_OT, 0, 170, 220, 140, 26);

    // Buttons
    int bx = 16, by = 296, bw = 144, bh = 38, gap = 10;
    CreateStyledButton(hwnd, ID_BTN_ADD, L"  Add Employee", bx, by, bw, bh, Palette::ACCENT_GREEN, Palette::BG_DARK);
    CreateStyledButton(hwnd, ID_BTN_UPDATE_OT, L"  Update OT Hours", bx + bw + gap, by, bw, bh, Palette::ACCENT_BLUE, Palette::BG_DARK);
    CreateStyledButton(hwnd, ID_BTN_DELETE, L"  Delete Employee", bx, by + bh + gap, bw, bh, Palette::ACCENT_RED, Palette::TEXT_PRIMARY);
    CreateStyledButton(hwnd, ID_BTN_PAYSLIP, L"  Generate Payslip", bx + bw + gap, by + bh + gap, bw, bh, Palette::ACCENT_GOLD, Palette::BG_DARK);
    CreateStyledButton(hwnd, ID_BTN_REPORTS, L"  Show Reports", bx, by + 2 * (bh + gap), bw, bh, Palette::BG_CARD, Palette::TEXT_PRIMARY);
    CreateStyledButton(hwnd, ID_BTN_CLEAR, L"  Clear Fields", bx + bw + gap, by + 2 * (bh + gap), bw, bh, Palette::BG_CARD, Palette::TEXT_SECONDARY);

    // Employee ListView
    HWND hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_EX_FULLROWSELECT | LVS_SHOWSELALWAYS | LVS_SINGLESEL,
        346, 96, 0, 0, hwnd, (HMENU)ID_LIST_EMPLOYEES, GetModuleHandleW(nullptr), nullptr);
    g_hListView = hList;
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    SendMessageW(hList, WM_SETFONT, (WPARAM)g_hFontSmall, TRUE);

    // Columns
    struct ColDef { const wchar_t* hdr; int w; };
    ColDef cols[] = { {L"ID",8},{L"Name",20},{L"Basic Pay",14},{L"OT Hrs",9},
                      {L"Gross Pay",14},{L"Tax",8},{L"Net Pay",13} };
    for (int i = 0; i < 7; ++i) {
        LVCOLUMN lvc = {};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        lvc.fmt = (i == 1) ? LVCFMT_LEFT : LVCFMT_RIGHT;
        lvc.cx = cols[i].w * 10;
        lvc.pszText = const_cast<LPWSTR>(cols[i].hdr);
        ListView_InsertColumn(hList, i, &lvc);
    }

    // Payslip edit (multiline, read-only)
    g_hPayslip = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
        346, 0, 0, 0, hwnd, (HMENU)ID_EDIT_PAYSLIP, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(g_hPayslip, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);

    // Status bar
    g_hStatus = CreateWindowExW(0, L"STATIC", L"Ready. Load data or add employees.",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        8, 0, 0, 0, hwnd, (HMENU)ID_STATIC_STATUS, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(g_hStatus, WM_SETFONT, (WPARAM)g_hFontSmall, TRUE);
    SetWindowLongPtrW(g_hStatus, GWLP_USERDATA, static_cast<LONG_PTR>(Palette::TEXT_SECONDARY));
}

// ============================================================
//  LAYOUT ON RESIZE
// ============================================================
static void DoLayout(HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;

    // List view: top-right
    SetWindowPos(g_hListView, nullptr,
        346, 96, W - 356, H / 2 - 104, SWP_NOZORDER);

    // Recalculate column widths proportionally
    int lw = W - 356;
    int widths[] = { 52,  lw * 20 / 100, lw * 14 / 100, lw * 9 / 100, lw * 14 / 100, lw * 8 / 100, lw * 13 / 100 };
    // Remainder goes to name
    int used = 52;
    for (int i = 1; i < 7; i++) used += widths[i];
    widths[1] += lw - used - 4;
    for (int i = 0; i < 7; i++) ListView_SetColumnWidth(g_hListView, i, widths[i]);

    // Payslip: bottom-right
    SetWindowPos(g_hPayslip, nullptr,
        346, H / 2 + 28, W - 356, H - H / 2 - 62, SWP_NOZORDER);

    // Status
    SetWindowPos(g_hStatus, nullptr,
        10, H - 28, W - 20, 22, SWP_NOZORDER);
}

// ============================================================
//  LIST VIEW CLICK – auto-fill form
// ============================================================
static void OnListViewClick() {
    int sel = ListView_GetNextItem(g_hListView, -1, LVNI_SELECTED);
    if (sel < 0) return;

    wchar_t buf[256];
    ListView_GetItemText(g_hListView, sel, 0, buf, 256);
    SetWindowTextW(g_hEditId, buf);

    ListView_GetItemText(g_hListView, sel, 1, buf, 256);
    SetWindowTextW(g_hEditName, buf);

    // Basic pay – strip the ₹
    ListView_GetItemText(g_hListView, sel, 2, buf, 256);
    std::wstring bp(buf);
    if (!bp.empty() && (bp[0] == L'₹' || (unsigned char)bp[0] > 127))
        bp = bp.substr(1); // strip currency char
    SetWindowTextW(g_hEditBasic, bp.c_str());

    // OT hours
    ListView_GetItemText(g_hListView, sel, 3, buf, 256);
    SetWindowTextW(g_hEditOt, buf);

    SetStatus(L"Row selected. Modify fields and use action buttons.", Palette::TEXT_SECONDARY);
}

// ============================================================
//  MAIN WINDOW PROCEDURE
// ============================================================
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateControls(hwnd);
        g_payroll.loadFromFile();
        RefreshListView();
        return 0;

    case WM_SIZE:
        DoLayout(hwnd);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;

    case WM_PAINT:
        OnPaint(hwnd);
        return 0;

    case WM_ERASEBKGND:
        return 1; // We handle all painting

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        return HandleCtlColor(hwnd, (HDC)wp, (HWND)lp);

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN_ADD:       OnAddEmployee();      break;
        case ID_BTN_UPDATE_OT: OnUpdateOT();         break;
        case ID_BTN_DELETE:    OnDeleteEmployee();   break;
        case ID_BTN_PAYSLIP:   OnGeneratePayslip();  break;
        case ID_BTN_REPORTS:   OnShowReports();      break;
        case ID_BTN_CLEAR:
            ClearInputFields();
            SetStatus(L"Fields cleared.", Palette::TEXT_SECONDARY);
            break;
        }
        return 0;

    case WM_NOTIFY: {
        NMHDR* pnm = reinterpret_cast<NMHDR*>(lp);
        if (pnm->idFrom == ID_LIST_EMPLOYEES) {
            if (pnm->code == NM_CUSTOMDRAW)
                return HandleListCustomDraw(lp);
            if (pnm->code == NM_CLICK || pnm->code == LVN_ITEMCHANGED)
                OnListViewClick();
        }
        return 0;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = reinterpret_cast<MINMAXINFO*>(lp);
        mm->ptMinTrackSize.x = 900;
        mm->ptMinTrackSize.y = 620;
        return 0;
    }

    case WM_DESTROY:
        g_payroll.saveToFile();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ============================================================
//  INIT RESOURCES
// ============================================================
static void InitResources() {
    g_hBrushDark = CreateSolidBrush(Palette::BG_DARK);
    g_hBrushPanel = CreateSolidBrush(Palette::BG_PANEL);
    g_hBrushCard = CreateSolidBrush(Palette::BG_CARD);
    g_hBrushInput = CreateSolidBrush(Palette::BG_INPUT);

    auto MakeFont = [](int pts, int weight, bool italic, const wchar_t* face) -> HFONT {
        return CreateFontW(-pts, 0, 0, 0, weight, italic ? 1 : 0, 0, 0,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
        };

    g_hFontTitle = MakeFont(20, FW_BOLD, false, L"Segoe UI");
    g_hFontNormal = MakeFont(13, FW_NORMAL, false, L"Segoe UI");
    g_hFontSmall = MakeFont(11, FW_NORMAL, false, L"Segoe UI");
    g_hFontMono = MakeFont(11, FW_NORMAL, false, L"Consolas");
}

static void CleanupResources() {
    DeleteObject(g_hBrushDark);
    DeleteObject(g_hBrushPanel);
    DeleteObject(g_hBrushCard);
    DeleteObject(g_hBrushInput);
    DeleteObject(g_hFontTitle);
    DeleteObject(g_hFontNormal);
    DeleteObject(g_hFontSmall);
    DeleteObject(g_hFontMono);
}

// ============================================================
//  WINMAIN
// ============================================================
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nShow) {
    // Enable visual styles
    INITCOMMONCONTROLSEX icc = { sizeof(INITCOMMONCONTROLSEX), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    InitResources();

    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = g_hBrushDark;
    wc.lpszClassName = L"PayrollProClass";
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);

    // Create window
    g_hMain = CreateWindowExW(
        WS_EX_APPWINDOW,
        L"PayrollProClass",
        Config::APP_TITLE.c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 720,
        nullptr, nullptr, hInst, nullptr);

    if (!g_hMain) return -1;

    ShowWindow(g_hMain, nShow);
    UpdateWindow(g_hMain);

    // Message loop
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CleanupResources();
    return static_cast<int>(msg.wParam);
}
// ============================================================
//  END OF FILE
// ============================================================