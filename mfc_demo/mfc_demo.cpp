// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include "WaveformEffect.h"
#include <commdlg.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

#define MAX_LOADSTRING 100
#define ID_TIMER_WAVEFORM 1001
#define ID_TIMER_PLAYBACK 1002

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HWND g_hWnd = nullptr;
WCHAR g_szCurrentFile[MAX_PATH] = {0};
MCIDEVICEID g_wDeviceID = 0;
BOOL g_bIsPlaying = FALSE;
BOOL g_bIsPaused = FALSE;

WaveformEffect* g_pWaveformEffect = nullptr;
float g_fCurrentEnergy = 0.0f;
float g_fTargetEnergy = 0.0f;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);

BOOL OpenMp3File(HWND hWnd, LPCWSTR lpFileName);
void CloseMp3File();
BOOL PlayMp3();
BOOL PauseMp3();
BOOL StopMp3();
void UpdateWaveformAnimation();
void DrawWaveformDisplay(HDC hdc);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = nullptr;
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   g_hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 1000, 700, nullptr, nullptr, hInstance, nullptr);

   if (!g_hWnd)
   {
      return FALSE;
   }

   g_pWaveformEffect = new WaveformEffect();
   g_pWaveformEffect->Initialize(800, 300);

   SetTimer(g_hWnd, ID_TIMER_WAVEFORM, 30, nullptr);

   ShowWindow(g_hWnd, nCmdShow);
   UpdateWindow(g_hWnd);

   return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        {
        }
        break;

    case WM_ERASEBKGND:
        {
            return 1;
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;

            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;

            case IDM_OPEN_MP3:
                {
                    OPENFILENAME ofn;
                    WCHAR szFile[MAX_PATH] = {0};

                    ZeroMemory(&ofn, sizeof(ofn));
                    ofn.lStructSize = sizeof(ofn);
                    ofn.hwndOwner = hWnd;
                    ofn.lpstrFile = szFile;
                    ofn.nMaxFile = sizeof(szFile);
                    ofn.lpstrFilter = L"MP3 文件\0*.mp3\0所有文件\0*.*\0";
                    ofn.nFilterIndex = 1;
                    ofn.lpstrFileTitle = nullptr;
                    ofn.nMaxFileTitle = 0;
                    ofn.lpstrInitialDir = nullptr;
                    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

                    if (GetOpenFileName(&ofn) == TRUE)
                    {
                        CloseMp3File();
                        
                        wcscpy_s(g_szCurrentFile, szFile);
                        
                        if (OpenMp3File(hWnd, szFile))
                        {
                            WCHAR szTitleText[MAX_PATH + 50];
                            swprintf_s(szTitleText, L"%s - %s", szTitle, szFile);
                            SetWindowTextW(hWnd, szTitleText);
                        }
                        else
                        {
                            MessageBoxW(hWnd, L"无法打开 MP3 文件", L"错误", MB_ICONERROR);
                            g_szCurrentFile[0] = 0;
                        }
                    }
                }
                break;

            case IDM_PLAY:
                if (g_szCurrentFile[0] != 0)
                {
                    if (g_bIsPaused)
                    {
                        PauseMp3();
                    }
                    else if (!g_bIsPlaying)
                    {
                        PlayMp3();
                    }
                }
                else
                {
                    MessageBoxW(hWnd, L"请先打开一个 MP3 文件", L"提示", MB_ICONINFORMATION);
                }
                break;

            case IDM_PAUSE:
                if (g_bIsPlaying || g_bIsPaused)
                {
                    PauseMp3();
                }
                break;

            case IDM_STOP:
                StopMp3();
                break;

            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            
            DrawWaveformDisplay(hdc);
            
            EndPaint(hWnd, &ps);
        }
        break;

    case WM_TIMER:
        {
            if (wParam == ID_TIMER_WAVEFORM)
            {
                UpdateWaveformAnimation();
                InvalidateRect(hWnd, nullptr, FALSE);
            }
        }
        break;

    case WM_SIZE:
        {
            RECT rect;
            GetClientRect(hWnd, &rect);
            if (g_pWaveformEffect)
            {
                g_pWaveformEffect->SetSize(rect.right - rect.left - 40, 300);
            }
        }
        break;

    case MM_MCINOTIFY:
        {
            if (wParam == MCI_NOTIFY_SUCCESSFUL)
            {
                g_bIsPlaying = FALSE;
                g_bIsPaused = FALSE;
                g_fCurrentEnergy = 0.0f;
                g_fTargetEnergy = 0.0f;
            }
        }
        break;

    case WM_DESTROY:
        {
            KillTimer(hWnd, ID_TIMER_WAVEFORM);
            KillTimer(hWnd, ID_TIMER_PLAYBACK);
            CloseMp3File();
            
            if (g_pWaveformEffect)
            {
                delete g_pWaveformEffect;
                g_pWaveformEffect = nullptr;
            }
            
            PostQuitMessage(0);
        }
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

BOOL OpenMp3File(HWND hWnd, LPCWSTR lpFileName)
{
    MCI_OPEN_PARMS mciOpenParms;
    ZeroMemory(&mciOpenParms, sizeof(mciOpenParms));
    
    mciOpenParms.lpstrDeviceType = L"mpegvideo";
    mciOpenParms.lpstrElementName = lpFileName;
    
    DWORD dwResult = mciSendCommand(0, MCI_OPEN, 
        MCI_OPEN_TYPE | MCI_OPEN_ELEMENT, 
        (DWORD_PTR)&mciOpenParms);
    
    if (dwResult != 0)
    {
        mciOpenParms.lpstrDeviceType = L"waveaudio";
        dwResult = mciSendCommand(0, MCI_OPEN, 
            MCI_OPEN_TYPE | MCI_OPEN_ELEMENT, 
            (DWORD_PTR)&mciOpenParms);
            
        if (dwResult != 0)
        {
            return FALSE;
        }
    }
    
    g_wDeviceID = mciOpenParms.wDeviceID;
    g_bIsPlaying = FALSE;
    g_bIsPaused = FALSE;
    
    return TRUE;
}

void CloseMp3File()
{
    if (g_wDeviceID != 0)
    {
        mciSendCommand(g_wDeviceID, MCI_STOP, 0, 0);
        mciSendCommand(g_wDeviceID, MCI_CLOSE, 0, 0);
        g_wDeviceID = 0;
    }
    g_bIsPlaying = FALSE;
    g_bIsPaused = FALSE;
    g_fCurrentEnergy = 0.0f;
    g_fTargetEnergy = 0.0f;
}

BOOL PlayMp3()
{
    if (g_wDeviceID == 0)
        return FALSE;
    
    MCI_PLAY_PARMS mciPlayParms;
    ZeroMemory(&mciPlayParms, sizeof(mciPlayParms));
    mciPlayParms.dwCallback = (DWORD_PTR)g_hWnd;
    
    DWORD dwResult = mciSendCommand(g_wDeviceID, MCI_PLAY, 
        MCI_NOTIFY, (DWORD_PTR)&mciPlayParms);
    
    if (dwResult == 0)
    {
        g_bIsPlaying = TRUE;
        g_bIsPaused = FALSE;
        return TRUE;
    }
    
    return FALSE;
}

BOOL PauseMp3()
{
    if (g_wDeviceID == 0)
        return FALSE;
    
    if (g_bIsPaused)
    {
        MCI_PLAY_PARMS mciPlayParms;
        ZeroMemory(&mciPlayParms, sizeof(mciPlayParms));
        mciPlayParms.dwCallback = (DWORD_PTR)g_hWnd;
        
        mciSendCommand(g_wDeviceID, MCI_PLAY, 
            MCI_NOTIFY, (DWORD_PTR)&mciPlayParms);
            
        g_bIsPlaying = TRUE;
        g_bIsPaused = FALSE;
    }
    else if (g_bIsPlaying)
    {
        mciSendCommand(g_wDeviceID, MCI_PAUSE, 0, 0);
        g_bIsPaused = TRUE;
    }
    
    return TRUE;
}

BOOL StopMp3()
{
    if (g_wDeviceID == 0)
        return FALSE;
    
    mciSendCommand(g_wDeviceID, MCI_STOP, 0, 0);
    
    MCI_SEEK_PARMS mciSeekParms;
    ZeroMemory(&mciSeekParms, sizeof(mciSeekParms));
    mciSeekParms.dwTo = 0;
    mciSendCommand(g_wDeviceID, MCI_SEEK, MCI_TO, (DWORD_PTR)&mciSeekParms);
    
    g_bIsPlaying = FALSE;
    g_bIsPaused = FALSE;
    g_fCurrentEnergy = 0.0f;
    g_fTargetEnergy = 0.0f;
    
    if (g_pWaveformEffect)
    {
        g_pWaveformEffect->Reset();
    }
    
    return TRUE;
}

void UpdateWaveformAnimation()
{
    if (!g_pWaveformEffect)
        return;
    
    if (g_bIsPlaying && !g_bIsPaused)
    {
        float baseEnergy = 0.15f;
        
        float randomFactor = static_cast<float>(rand()) / RAND_MAX;
        float pulseEnergy = baseEnergy + randomFactor * 0.6f;
        
        static int beatCounter = 0;
        beatCounter++;
        if (beatCounter % 8 == 0)
        {
            pulseEnergy += 0.3f;
        }
        
        g_fTargetEnergy = pulseEnergy;
    }
    else
    {
        g_fTargetEnergy = 0.0f;
    }
    
    g_fCurrentEnergy += (g_fTargetEnergy - g_fCurrentEnergy) * 0.15f;
    
    g_pWaveformEffect->Update(g_fCurrentEnergy);
}

void DrawWaveformDisplay(HDC hdc)
{
    RECT clientRect;
    GetClientRect(g_hWnd, &clientRect);
    
    int clientWidth = clientRect.right - clientRect.left;
    int clientHeight = clientRect.bottom - clientRect.top;
    
    if (clientWidth <= 0 || clientHeight <= 0)
        return;
    
    HDC hMemDC = CreateCompatibleDC(hdc);
    HBITMAP hMemBitmap = CreateCompatibleBitmap(hdc, clientWidth, clientHeight);
    HBITMAP hOldBitmap = static_cast<HBITMAP>(SelectObject(hMemDC, hMemBitmap));
    
    HBRUSH hBgBrush = CreateSolidBrush(RGB(15, 25, 50));
    FillRect(hMemDC, &clientRect, hBgBrush);
    DeleteObject(hBgBrush);
    
    int waveformWidth = clientWidth - 40;
    int waveformHeight = 300;
    int waveformX = 20;
    int waveformY = 80;
    
    if (waveformWidth < 100) waveformWidth = 100;
    if (waveformHeight < 100) waveformHeight = 100;
    
    RECT waveRect;
    waveRect.left = waveformX - 2;
    waveRect.top = waveformY - 2;
    waveRect.right = waveformX + waveformWidth + 2;
    waveRect.bottom = waveformY + waveformHeight + 2;
    
    HPEN hBorderPen = CreatePen(PS_SOLID, 2, RGB(80, 150, 220));
    HBRUSH hBorderBrush = static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
    
    HPEN hOldPen = static_cast<HPEN>(SelectObject(hMemDC, hBorderPen));
    HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hMemDC, hBorderBrush));
    
    Rectangle(hMemDC, waveRect.left, waveRect.top, waveRect.right, waveRect.bottom);
    
    SelectObject(hMemDC, hOldPen);
    SelectObject(hMemDC, hOldBrush);
    DeleteObject(hBorderPen);
    
    if (g_pWaveformEffect)
    {
        g_pWaveformEffect->Draw(hMemDC, waveformX, waveformY, waveformWidth, waveformHeight);
    }
    
    RECT textRect;
    textRect.left = 20;
    textRect.top = 20;
    textRect.right = clientWidth - 20;
    textRect.bottom = 60;
    
    SetBkMode(hMemDC, TRANSPARENT);
    
    WCHAR szDisplayText[MAX_PATH + 100];
    if (g_szCurrentFile[0] != 0)
    {
        WCHAR* pFileName = wcsrchr(g_szCurrentFile, L'\\');
        if (pFileName)
        {
            pFileName++;
        }
        else
        {
            pFileName = g_szCurrentFile;
        }
        
        LPCWSTR pStatus = L"已停止";
        if (g_bIsPlaying && !g_bIsPaused)
        {
            pStatus = L"正在播放";
        }
        else if (g_bIsPaused)
        {
            pStatus = L"已暂停";
        }
        
        swprintf_s(szDisplayText, L"当前文件: %s  [%s]", pFileName, pStatus);
        
        SetTextColor(hMemDC, RGB(200, 220, 255));
    }
    else
    {
        wcscpy_s(szDisplayText, L"请通过 目录->打开 选择一个 MP3 文件");
        SetTextColor(hMemDC, RGB(150, 160, 180));
    }
    
    HFONT hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");
    
    HFONT hOldFont = static_cast<HFONT>(SelectObject(hMemDC, hFont));
    
    DrawTextW(hMemDC, szDisplayText, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    
    int infoY = waveformY + waveformHeight + 30;
    RECT infoRect;
    infoRect.left = 20;
    infoRect.top = infoY;
    infoRect.right = clientWidth - 20;
    infoRect.bottom = infoY + 80;
    
    SetTextColor(hMemDC, RGB(120, 140, 180));
    
    HFONT hSmallFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");
    
    SelectObject(hMemDC, hSmallFont);
    
    const WCHAR* szInfo = L"操作说明:\r\n"
                           L"  目录 -> 打开: 选择 MP3 文件\r\n"
                           L"  控制 -> 播放: 开始播放音乐\r\n"
                           L"  控制 -> 暂停: 暂停/继续播放\r\n"
                           L"  控制 -> 停止: 停止播放";
    
    DrawTextW(hMemDC, szInfo, -1, &infoRect, DT_LEFT | DT_TOP);
    
    SelectObject(hMemDC, hOldFont);
    DeleteObject(hFont);
    DeleteObject(hSmallFont);
    
    BitBlt(hdc, 0, 0, clientWidth, clientHeight, hMemDC, 0, 0, SRCCOPY);
    
    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hMemBitmap);
    DeleteDC(hMemDC);
}
