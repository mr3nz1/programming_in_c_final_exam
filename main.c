#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#pragma comment(lib, "comctl32.lib")

#define MAX_MENU 100
#define MAX_ORDERS 100
#define MAX_ITEMS 50
#define PREMIUM 10000.0

typedef struct
{
    int id;
    char name[50], category[20];
    double price;
} MenuItem;

typedef struct
{
    int itemId, quantity;
    char name[50];
    double price;
} OrderItem;

typedef struct
{
    OrderItem items[MAX_ITEMS];
    int count;
    double subtotal, discount, vat, service, total;
    char timestamp[30];
} Order;

// Store
MenuItem menu[MAX_MENU];
int menuCount = 0;
Order currentOrder = {0};
Order orderHistory[MAX_ORDERS];
int orderHistoryCount = 0;
HWND hMainWnd, hMenuList, hOrderList;

// Prototypes
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

void RefreshMenuView();
void RefreshOrderView();
void AddMenuItem();
void ViewMenu();
void CreateOrder();
void RemoveMenuOrOrderItem();
void CalculateBill();
void ApplyPromo();
void FinalizeOrder();
void SearchMenuItem();
void ShowOrderHistory();
void GenerateReport();
// Data is stored in restaurant.dat
void SaveData();
void LoadData();

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show)
{
    INITCOMMONCONTROLSEX icex = {sizeof(icex), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icex);

    WNDCLASSEX wc = {sizeof(wc), 0, WndProc, 0, 0, hInst, NULL,
                     LoadCursor(NULL, IDC_ARROW), (HBRUSH)(COLOR_WINDOW + 1),
                     NULL, "RestaurantApp", NULL};
    RegisterClassEx(&wc);

    hMainWnd = CreateWindowEx(0, "RestaurantApp", "Restaurant Ordering System",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, 1200, 700,
                              NULL, NULL, hInst, NULL);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        // Buttons
        CreateWindow("BUTTON", "Add Menu Item", WS_VISIBLE | WS_CHILD, 20, 20, 140, 30, hwnd, (HMENU)1, NULL, NULL);
        CreateWindow("BUTTON", "View Menu", WS_VISIBLE | WS_CHILD, 170, 20, 140, 30, hwnd, (HMENU)2, NULL, NULL);
        CreateWindow("BUTTON", "Create Order", WS_VISIBLE | WS_CHILD, 320, 20, 140, 30, hwnd, (HMENU)3, NULL, NULL);
        CreateWindow("BUTTON", "Remove Item", WS_VISIBLE | WS_CHILD, 470, 20, 140, 30, hwnd, (HMENU)10, NULL, NULL);
        CreateWindow("BUTTON", "Calculate Bill", WS_VISIBLE | WS_CHILD, 20, 60, 140, 30, hwnd, (HMENU)4, NULL, NULL);
        CreateWindow("BUTTON", "Apply Promo", WS_VISIBLE | WS_CHILD, 170, 60, 140, 30, hwnd, (HMENU)5, NULL, NULL);
        CreateWindow("BUTTON", "Finalize Order", WS_VISIBLE | WS_CHILD, 320, 60, 140, 30, hwnd, (HMENU)6, NULL, NULL);
        CreateWindow("BUTTON", "Search Menu", WS_VISIBLE | WS_CHILD, 470, 60, 140, 30, hwnd, (HMENU)7, NULL, NULL);
        CreateWindow("BUTTON", "Order History", WS_VISIBLE | WS_CHILD, 20, 100, 140, 30, hwnd, (HMENU)8, NULL, NULL);
        CreateWindow("BUTTON", "Sales Report", WS_VISIBLE | WS_CHILD, 170, 100, 140, 30, hwnd, (HMENU)9, NULL, NULL);

        // Labels
        CreateWindow("STATIC", "Menu Items:", WS_VISIBLE | WS_CHILD, 20, 145, 200, 20, hwnd, NULL, NULL, NULL);
        CreateWindow("STATIC", "Current Order:", WS_VISIBLE | WS_CHILD, 670, 145, 200, 20, hwnd, NULL, NULL, NULL);

        // Menu ListView
        hMenuList = CreateWindowEx(0, WC_LISTVIEW, "",
                                   WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                                   20, 170, 620, 470, hwnd, NULL, NULL, NULL);

        LVCOLUMN lvc = {LVCF_TEXT | LVCF_WIDTH, 0, 50, "ID"};
        ListView_InsertColumn(hMenuList, 0, &lvc);
        lvc.cx = 200;
        lvc.pszText = "Name";

        ListView_InsertColumn(hMenuList, 1, &lvc);
        lvc.cx = 120;
        lvc.pszText = "Category";

        ListView_InsertColumn(hMenuList, 2, &lvc);
        lvc.cx = 100;
        lvc.pszText = "Price";

        ListView_InsertColumn(hMenuList, 3, &lvc);
        ListView_SetExtendedListViewStyle(hMenuList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        // Order ListView
        hOrderList = CreateWindowEx(0, WC_LISTVIEW, "",
                                    WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                                    670, 170, 500, 470, hwnd, NULL, NULL, NULL);

        lvc.cx = 200;
        lvc.pszText = "Item";

        ListView_InsertColumn(hOrderList, 0, &lvc);
        lvc.cx = 100;
        lvc.pszText = "Price";

        ListView_InsertColumn(hOrderList, 1, &lvc);
        lvc.cx = 80;
        lvc.pszText = "Qty";

        ListView_InsertColumn(hOrderList, 2, &lvc);
        lvc.cx = 100;
        lvc.pszText = "Total";

        ListView_InsertColumn(hOrderList, 3, &lvc);
        ListView_SetExtendedListViewStyle(hOrderList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        LoadData();
        RefreshMenuView();
        break;
    }

    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case 1:
            AddMenuItem();
            break;
        case 2:
            ViewMenu();
            break;
        case 3:
            CreateOrder();
            break;
        case 4:
            CalculateBill();
            break;
        case 5:
            ApplyPromo();
            break;
        case 6:
            FinalizeOrder();
            break;
        case 7:
            SearchMenuItem();
            break;
        case 8:
            ShowOrderHistory();
            break;
        case 9:
            GenerateReport();
            break;
        case 10:
            RemoveMenuOrOrderItem();
            break;
        }
        break;

    case WM_DESTROY:
        SaveData();
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

void RefreshMenuView()
{
    ListView_DeleteAllItems(hMenuList);
    for (int i = 0; i < menuCount; i++)
    {
        char buf[50];
        LVITEM lvi = {LVIF_TEXT, i, 0};
        sprintf(buf, "%d", menu[i].id);
        lvi.pszText = buf;

        ListView_InsertItem(hMenuList, &lvi);
        ListView_SetItemText(hMenuList, i, 1, menu[i].name);
        ListView_SetItemText(hMenuList, i, 2, menu[i].category);

        sprintf(buf, "%.2f", menu[i].price);
        ListView_SetItemText(hMenuList, i, 3, buf);

        if (menu[i].price > PREMIUM)
            ListView_SetItemState(hMenuList, i, LVIS_CUT, LVIS_CUT);
    }
}

void RefreshOrderView()
{
    ListView_DeleteAllItems(hOrderList);
    for (int i = 0; i < currentOrder.count; i++)
    {
        char buf[50];
        LVITEM lvi = {LVIF_TEXT, i, 0};
        lvi.pszText = currentOrder.items[i].name;

        ListView_InsertItem(hOrderList, &lvi);
        sprintf(buf, "%.2f", currentOrder.items[i].price);

        ListView_SetItemText(hOrderList, i, 1, buf);
        sprintf(buf, "%d", currentOrder.items[i].quantity);

        ListView_SetItemText(hOrderList, i, 2, buf);
        sprintf(buf, "%.2f", currentOrder.items[i].price * currentOrder.items[i].quantity);

        ListView_SetItemText(hOrderList, i, 3, buf);
    }
}

void AddMenuItem()
{
    char name[50], cat[20], price[20];
    name[0] = cat[0] = price[0] = 0;

    HWND hDlg = CreateWindowEx(WS_EX_DLGMODALFRAME, "Static", "Add Menu Item",
                               WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               400, 250, 380, 240, hMainWnd, NULL, NULL, NULL);

    CreateWindow("STATIC", "Name:", WS_VISIBLE | WS_CHILD, 20, 20, 80, 20, hDlg, NULL, NULL, NULL);
    HWND hName = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                              110, 20, 240, 25, hDlg, (HMENU)101, NULL, NULL);

    CreateWindow("STATIC", "Category:", WS_VISIBLE | WS_CHILD, 20, 60, 80, 20, hDlg, NULL, NULL, NULL);
    HWND hCat = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
                             110, 60, 240, 100, hDlg, (HMENU)102, NULL, NULL);
    SendMessage(hCat, CB_ADDSTRING, 0, (LPARAM) "Food");
    SendMessage(hCat, CB_ADDSTRING, 0, (LPARAM) "Drink");
    SendMessage(hCat, CB_ADDSTRING, 0, (LPARAM) "Dessert");
    SendMessage(hCat, CB_SETCURSEL, 0, 0);

    CreateWindow("STATIC", "Price:", WS_VISIBLE | WS_CHILD, 20, 100, 80, 20, hDlg, NULL, NULL, NULL);
    HWND hPrice = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                               110, 100, 240, 25, hDlg, (HMENU)103, NULL, NULL);

    HWND hOk = CreateWindow("BUTTON", "Add", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                            110, 150, 110, 35, hDlg, (HMENU)IDOK, NULL, NULL);
    HWND hCancel = CreateWindow("BUTTON", "Cancel", WS_VISIBLE | WS_CHILD,
                                230, 150, 110, 35, hDlg, (HMENU)IDCANCEL, NULL, NULL);

    MSG msg;
    int done = 0;
    while (!done)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (!IsWindow(hDlg))
            {
                done = 1;
                break;
            }

            if (msg.message == WM_LBUTTONUP)
            {
                if (msg.hwnd == hCancel)
                {
                    DestroyWindow(hDlg);
                    done = 1;
                    continue;
                }

                if (msg.hwnd == hOk)
                {
                    GetWindowText(hName, name, 50);
                    GetWindowText(hCat, cat, 20);
                    GetWindowText(hPrice, price, 20);
                    double p = atof(price);

                    if (strlen(name) == 0 || p <= 0)
                    {
                        MessageBox(hDlg, "Invalid input!", "Error", MB_OK | MB_ICONERROR);
                    }
                    else
                    {
                        MenuItem item = {menuCount + 1};
                        strcpy(item.name, name);
                        strcpy(item.category, cat);
                        item.price = p;
                        menu[menuCount++] = item;
                        RefreshMenuView();
                        MessageBox(hDlg, "Menu item added!", "Success", MB_OK | MB_ICONINFORMATION);
                        DestroyWindow(hDlg);
                        done = 1;
                        continue;
                    }
                }
            }

            //  Exiting dialog loop
            if (msg.message == WM_QUIT)
            {
                PostQuitMessage((int)msg.wParam);
                done = 1;
                continue;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
}

void ViewMenu()
{
    if (menuCount == 0)
    {
        MessageBox(hMainWnd, "No menu items", "Info", MB_OK);
        return;
    }

    char buf[5000] = "=== MENU ===\n\n";

    for (int i = 0; i < menuCount; i++)
    {
        char line[300];
        sprintf(line, "ID: %d\nName: %s\nCategory: %s\nPrice: %.2f%s\n\n",
                menu[i].id, menu[i].name, menu[i].category, menu[i].price,
                menu[i].price > PREMIUM ? " [PREMIUM]" : "");
        strcat(buf, line);
    }

    MessageBox(hMainWnd, buf, "Menu", MB_OK);
}

void CreateOrder()
{
    if (menuCount == 0)
    {
        MessageBox(hMainWnd, "No menu items!", "Error", MB_OK | MB_ICONERROR);
        return;
    }

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME, "Static", "Create Order",
        WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
        400, 250, 420, 200, hMainWnd, NULL, NULL, NULL);

    CreateWindow("STATIC", "Select Item:", WS_VISIBLE | WS_CHILD, 20, 20, 100, 20, hDlg, NULL, NULL, NULL);
    HWND hCombo = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                               130, 20, 260, 200, hDlg, (HMENU)201, NULL, NULL);

    for (int i = 0; i < menuCount; i++)
    {
        char item[100];
        sprintf(item, "%d - %s (%.2f)", menu[i].id, menu[i].name, menu[i].price);
        SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)item);
    }

    SendMessage(hCombo, CB_SETCURSEL, 0, 0);

    CreateWindow("STATIC", "Quantity:", WS_VISIBLE | WS_CHILD, 20, 60, 100, 20, hDlg, NULL, NULL, NULL);
    HWND hQty = CreateWindow("EDIT", "1", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER,
                             130, 60, 100, 25, hDlg, (HMENU)202, NULL, NULL);

    HWND hOk = CreateWindow("BUTTON", "Add to Order", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                            130, 110, 120, 35, hDlg, (HMENU)IDOK, NULL, NULL);
    HWND hCancel = CreateWindow("BUTTON", "Cancel", WS_VISIBLE | WS_CHILD,
                                260, 110, 120, 35, hDlg, (HMENU)IDCANCEL, NULL, NULL);

    MSG msg;
    int done = 0;
    while (!done)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            // Check if dialog window was destroyed
            if (!IsWindow(hDlg))
            {
                done = 1;
                break;
            }

            // Handle button clicks
            if (msg.message == WM_LBUTTONUP)
            {
                if (msg.hwnd == hCancel)
                {
                    DestroyWindow(hDlg);
                    done = 1;
                    continue;
                }

                if (msg.hwnd == hOk)
                {
                    int idx = SendMessage(hCombo, CB_GETCURSEL, 0, 0);
                    char qtyStr[20];
                    GetWindowText(hQty, qtyStr, 20);
                    int qty = atoi(qtyStr);

                    if (qty <= 0)
                    {
                        MessageBox(hDlg, "Quantity must be > 0!", "Error", MB_OK | MB_ICONERROR);
                    }
                    else
                    {
                        OrderItem oi = {menu[idx].id, qty};
                        strcpy(oi.name, menu[idx].name);
                        oi.price = menu[idx].price;
                        currentOrder.items[currentOrder.count++] = oi;
                        RefreshOrderView();
                        MessageBox(hDlg, "Item added!", "Success", MB_OK);
                        DestroyWindow(hDlg);
                        done = 1;
                        continue;
                    }
                }
            }

            // Handle WM_QUIT to exit the dialog loop
            if (msg.message == WM_QUIT)
            {
                PostQuitMessage((int)msg.wParam);
                done = 1;
                continue;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
}

void RemoveMenuOrOrderItem()
{
    int menuSel = ListView_GetNextItem(hMenuList, -1, LVNI_SELECTED);
    int orderSel = ListView_GetNextItem(hOrderList, -1, LVNI_SELECTED);

    if (menuSel == -1 && orderSel == -1)
    {
        MessageBox(hMainWnd, "Select an item from either Menu or Order list to remove", "Info", MB_OK);
        return;
    }

    if (menuSel != -1 && orderSel != -1)
    {
        MessageBox(hMainWnd, "Please select only one item at a time", "Info", MB_OK);
        return;
    }

    // Remove from Menu List
    if (menuSel != -1)
    {
        if (MessageBox(hMainWnd, "Remove this menu item permanently?", "Confirm", MB_YESNO | MB_ICONWARNING) == IDYES)
        {
            for (int i = menuSel; i < menuCount - 1; i++)
            {
                menu[i] = menu[i + 1];
            }
            menuCount--;
            RefreshMenuView();
            MessageBox(hMainWnd, "Menu item removed", "Success", MB_OK);
        }
        return;
    }

    // Remove from Order List
    if (orderSel != -1)
    {
        if (MessageBox(hMainWnd, "Remove this item from current order?", "Confirm", MB_YESNO) == IDYES)
        {
            for (int i = orderSel; i < currentOrder.count - 1; i++)
            {
                currentOrder.items[i] = currentOrder.items[i + 1];
            }
            currentOrder.count--;
            RefreshOrderView();
            MessageBox(hMainWnd, "Order item removed", "Success", MB_OK);
        }
    }
}

void CalculateBill()
{
    if (currentOrder.count == 0)
    {
        MessageBox(hMainWnd, "No items in order", "Error", MB_OK);
        return;
    }

    double sub = 0;
    for (int i = 0; i < currentOrder.count; i++)
        sub += currentOrder.items[i].price * currentOrder.items[i].quantity;

    currentOrder.subtotal = sub;
    currentOrder.vat = sub * 0.18;
    currentOrder.service = sub * 0.05;
    currentOrder.total = sub + currentOrder.vat + currentOrder.service - currentOrder.discount;

    char buf[1000];

    sprintf(buf, "=== BILL ===\n\nSubtotal: %.2f\nVAT (18%%): %.2f\n"
                 "Service (5%%): %.2f\nDiscount: %.2f\n-------------------\n"
                 "TOTAL: %.2f",
            sub, currentOrder.vat, currentOrder.service,
            currentOrder.discount, currentOrder.total);

    MessageBox(hMainWnd, buf, "Bill", MB_OK);
}

void ApplyPromo()
{
    char code[20];

    HWND hDlg = CreateWindowEx(WS_EX_DLGMODALFRAME, "Static", "Apply Promo",
                               WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               400, 250, 380, 200, hMainWnd, NULL, NULL, NULL);

    CreateWindow("STATIC", "Enter Code:", WS_VISIBLE | WS_CHILD, 20, 20, 100, 20, hDlg, NULL, NULL, NULL);

    HWND hCode = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_UPPERCASE,
                              20, 45, 340, 25, hDlg, (HMENU)301, NULL, NULL);

    CreateWindow("STATIC", "Valid: MEAL10, VIP20, SAVE15", WS_VISIBLE | WS_CHILD,
                 20, 80, 340, 20, hDlg, NULL, NULL, NULL);

    HWND hOk = CreateWindow("BUTTON", "Apply", WS_VISIBLE | WS_CHILD,
                            90, 120, 100, 35, hDlg, (HMENU)IDOK, NULL, NULL);

    HWND hCancel = CreateWindow("BUTTON", "Cancel", WS_VISIBLE | WS_CHILD,
                                200, 120, 100, 35, hDlg, (HMENU)IDCANCEL, NULL, NULL);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        // Check for left clicks on the cancel button specifically
        if (msg.message == WM_LBUTTONUP && msg.hwnd == hCancel)
        {
            DestroyWindow(hDlg);
            break;
        }

        if (msg.message == WM_LBUTTONUP && msg.hwnd == hOk)
        {
            GetWindowText(hCode, code, 20);

            double disc = 0;

            if (strcmp(code, "MEAL10") == 0)
                disc = 0.10;
            else if (strcmp(code, "VIP20") == 0)
                disc = 0.20;
            else if (strcmp(code, "SAVE15") == 0)
                disc = 0.15;
            else
            {
                MessageBox(hDlg, "Invalid code!", "Error", MB_OK);
                TranslateMessage(&msg);
                DispatchMessage(&msg);
                continue;
            }

            if (currentOrder.count == 0)
            {
                MessageBox(hDlg, "No order!", "Error", MB_OK);
                DestroyWindow(hDlg);
                break;
            }

            double sub = 0;

            for (int i = 0; i < currentOrder.count; i++)
            {
                sub += currentOrder.items[i].price * currentOrder.items[i].quantity;
            }

            currentOrder.discount = sub * disc;
            char m[200];

            sprintf(m, "Promo applied!\nDiscount: %.2f (%.0f%%)", currentOrder.discount, disc * 100);
            MessageBox(hDlg, m, "Success", MB_OK);
            DestroyWindow(hDlg);
            break;
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void FinalizeOrder()
{
    if (currentOrder.count == 0)
    {
        MessageBox(hMainWnd, "No order!", "Error", MB_OK);
        return;
    }

    if (MessageBox(hMainWnd, "Finalize order?", "Confirm", MB_YESNO) == IDYES)
    {
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        strftime(currentOrder.timestamp, 30, "%Y-%m-%d %H:%M:%S", t);

        if (currentOrder.total == 0)
        {
            double sub = 0;
            for (int i = 0; i < currentOrder.count; i++)
            {
                sub += currentOrder.items[i].price * currentOrder.items[i].quantity;
            }

            currentOrder.subtotal = sub;
            currentOrder.vat = sub * 0.18;
            currentOrder.service = sub * 0.05;
            currentOrder.total = sub + currentOrder.vat + currentOrder.service - currentOrder.discount;
        }

        orderHistory[orderHistoryCount++] = currentOrder;
        char m[200];

        snprintf(
            m,
            sizeof(m),
            "Order completed!\n\n"
            "Total: %.2f\n"
            "Time: %s\n",
            currentOrder.total,
            currentOrder.timestamp);

        memset(&currentOrder, 0, sizeof(Order));
        RefreshOrderView();
        MessageBox(hMainWnd, m, "Success", MB_OK);
    }
}

void ToLowerStr(const char *src, char *dst)
{
    int i = 0;
    while (src[i])
    {
        dst[i] = tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

void SearchMenuItem()
{
    char query[50];
    HWND hDlg = CreateWindowEx(WS_EX_DLGMODALFRAME, "Static", "Search Menu",
                               WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               400, 250, 380, 180, hMainWnd, NULL, NULL, NULL);

    CreateWindow("STATIC", "Enter ID or Name:", WS_VISIBLE | WS_CHILD, 20, 20, 150, 20, hDlg, NULL, NULL, NULL);
    HWND hSearch = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER,
                                20, 45, 340, 25, hDlg, (HMENU)401, NULL, NULL);

    HWND hOk = CreateWindow("BUTTON", "Search", WS_VISIBLE | WS_CHILD,
                            90, 90, 100, 35, hDlg, (HMENU)IDOK, NULL, NULL);

    HWND hCancel = CreateWindow("BUTTON", "Cancel", WS_VISIBLE | WS_CHILD,
                                200, 90, 100, 35, hDlg, (HMENU)IDCANCEL, NULL, NULL);

    MSG msg;
    int done = 0;
    while (!done)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_LBUTTONUP)
            {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hDlg, &pt);

                RECT rcCancel, rcOk;
                GetWindowRect(hCancel, &rcCancel);
                GetWindowRect(hOk, &rcOk);

                POINT ptCancel = {rcCancel.left, rcCancel.top};
                POINT ptOk = {rcOk.left, rcOk.top};
                ScreenToClient(hDlg, &ptCancel);
                ScreenToClient(hDlg, &ptOk);

                rcCancel.left = ptCancel.x;
                rcCancel.top = ptCancel.y;
                rcCancel.right = rcCancel.left + (rcCancel.right - rcCancel.left);
                rcCancel.bottom = rcCancel.top + (rcCancel.bottom - rcCancel.top);

                rcOk.left = ptOk.x;
                rcOk.top = ptOk.y;
                rcOk.right = rcOk.left + (rcOk.right - rcOk.left);
                rcOk.bottom = rcOk.top + (rcOk.bottom - rcOk.top);

                if (PtInRect(&rcCancel, pt))
                {
                    DestroyWindow(hDlg);
                    done = 1;
                    continue;
                }

                if (PtInRect(&rcOk, pt))
                {
                    GetWindowText(hSearch, query, sizeof(query));

                    // Convert query to lowercase for case-insensitive search
                    char queryLower[50];
                    ToLowerStr(query, queryLower);

                    int found = 0;
                    for (int i = 0; i < menuCount; i++)
                    {
                        char nameLower[100];
                        ToLowerStr(menu[i].name, nameLower);

                        int idQuery = atoi(query);

                        if ((idQuery != 0 && idQuery == menu[i].id) || strstr(nameLower, queryLower))
                        {
                            char buf[300];
                            sprintf(buf, "Found!\n\nID: %d\nName: %s\nCategory: %s\nPrice: %.2f",
                                    menu[i].id, menu[i].name, menu[i].category, menu[i].price);
                            MessageBox(hDlg, buf, "Search Result", MB_OK);
                            found = 1;
                            break;
                        }
                    }

                    if (!found)
                    {
                        MessageBox(hDlg, "Not found!", "Info", MB_OK);
                    }

                    DestroyWindow(hDlg);
                    done = 1;
                    continue;
                }
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
}

void ShowOrderHistory()
{
    if (orderHistoryCount == 0)
    {
        MessageBox(hMainWnd, "No order history", "Info", MB_OK);
        return;
    }

    char buf[5000] = "=== ORDER HISTORY ===\n\n";

    for (int i = 0; i < orderHistoryCount; i++)
    {
        char line[300];
        sprintf(line, "Order #%d\nTime: %s\nItems: %d\nTotal: %.2f\n\n",
                i + 1, orderHistory[i].timestamp, orderHistory[i].count, orderHistory[i].total);
        strcat(buf, line);
    }

    MessageBox(hMainWnd, buf, "Order History", MB_OK);
}

void GenerateReport()
{
    if (orderHistoryCount == 0)
    {
        MessageBox(hMainWnd, "No orders yet", "Info", MB_OK);
        return;
    }

    double totalSales = 0, maxBill = 0;
    char bestItem[50] = "None";
    int itemCount[MAX_MENU] = {0};

    for (int i = 0; i < orderHistoryCount; i++)
    {
        totalSales += orderHistory[i].total;
        if (orderHistory[i].total > maxBill)
            maxBill = orderHistory[i].total;
        for (int j = 0; j < orderHistory[i].count; j++)
        {
            for (int k = 0; k < menuCount; k++)
            {
                if (orderHistory[i].items[j].itemId == menu[k].id)
                    itemCount[k] += orderHistory[i].items[j].quantity;
            }
        }
    }

    int maxCount = 0;
    for (int i = 0; i < menuCount; i++)
    {
        if (itemCount[i] > maxCount)
        {
            maxCount = itemCount[i];
            strcpy(bestItem, menu[i].name);
        }
    }

    char buf[1000];

    sprintf(buf, "=== SALES REPORT ===\n\nTotal Orders: %d\nTotal Sales: %.2f\n"
                 "Best-selling Item: %s (%d sold)\nHighest Bill: %.2f",
            orderHistoryCount, totalSales, bestItem, maxCount, maxBill);
    MessageBox(hMainWnd, buf, "Sales Report", MB_OK);
}

void SaveData()
{
    FILE *f = fopen("restaurant.dat", "wb");
    if (!f)
    {
        return;
    }

    fwrite(&menuCount, sizeof(int), 1, f);
    fwrite(menu, sizeof(MenuItem), menuCount, f);
    fwrite(&orderHistoryCount, sizeof(int), 1, f);
    fwrite(orderHistory, sizeof(Order), orderHistoryCount, f);
    fclose(f);
}

void LoadData()
{
    FILE *f = fopen("restaurant.dat", "rb");
    if (!f)
    {
        return;
    }

    fread(&menuCount, sizeof(int), 1, f);
    fread(menu, sizeof(MenuItem), menuCount, f);
    fread(&orderHistoryCount, sizeof(int), 1, f);
    fread(orderHistory, sizeof(Order), orderHistoryCount, f);
    fclose(f);
}