/*
 * InfraRecorder - CD/DVD burning software
 * Copyright (C) 2006-2012 Christian Kindahl
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "stdafx.hh"
#include "theme_util.hh"
#include "dpi_util.hh"

#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")

namespace NThemeUtil
{
    namespace
    {
        int g_iThemeMode = THEME_LIGHT;
        bool g_bDarkMode = false;

        HBRUSH g_hWindowBgBrush = NULL;
        HBRUSH g_hSurfaceBrush = NULL;
        HBRUSH g_hSurfaceAltBrush = NULL;
        HBRUSH g_hBorderBrush = NULL;
        HFONT  g_hCachedTabFont = NULL;

        const UINT_PTR SUBCLASS_DARK_HEADER   = 0x49520001;
        const UINT_PTR SUBCLASS_DARK_TAB      = 0x49520002;
        const UINT_PTR SUBCLASS_DARK_TOOLBAR  = 0x49520003;
        const UINT_PTR SUBCLASS_DARK_DIALOG   = 0x49520004;
        const UINT_PTR SUBCLASS_DARK_LISTVIEW = 0x49520005;
        const UINT_PTR SUBCLASS_DARK_BUTTON   = 0x49520006;

        const Palette g_LightPalette = {
            RGB(255, 255, 255), // crWindowBg
            RGB(240, 240, 240), // crSurface
            RGB(248, 249, 250), // crSurfaceAlt
            RGB(224, 236, 252), // crHover
            RGB(200, 222, 248), // crPressed
            RGB(212, 216, 222), // crBorder
            RGB(30,  36,  44),  // crText
            RGB(100, 116, 139), // crTextMuted
            RGB(37,  99,  235), // crAccent
            RGB(245, 247, 250), // crCardBg
            RGB(232, 241, 253), // crCardHover
            RGB(236, 240, 246), // crCardSubBg
            RGB(216, 232, 252), // crCardSubHover
            RGB(37,  99,  235)  // crLink
        };

        const Palette g_DarkPalette = {
            RGB(24,  26,  32),  // crWindowBg
            RGB(32,  35,  42),  // crSurface
            RGB(40,  44,  54),  // crSurfaceAlt
            RGB(54,  60,  74),  // crHover
            RGB(66,  74,  92),  // crPressed
            RGB(60,  66,  80),  // crBorder
            RGB(230, 234, 240), // crText
            RGB(152, 162, 179), // crTextMuted
            RGB(96,  165, 250), // crAccent
            RGB(38,  42,  52),  // crCardBg
            RGB(50,  58,  74),  // crCardHover
            RGB(46,  51,  64),  // crCardSubBg
            RGB(58,  72,  96),  // crCardSubHover
            RGB(96,  165, 250)  // crLink
        };

        // Dynamic DWM & UxTheme loaders (no Win10-only static imports)
        typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
        typedef HRESULT (WINAPI *PFN_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);
        typedef int     (WINAPI *PFN_SetPreferredAppMode)(int);
        typedef void    (WINAPI *PFN_FlushMenuThemes)();
        typedef bool    (WINAPI *PFN_AllowDarkModeForWindow)(HWND, bool);

        PFN_DwmSetWindowAttribute GetDwmSetWindowAttribute()
        {
            static PFN_DwmSetWindowAttribute pfn = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                HMODULE hDwm = ::LoadLibrary(_T("dwmapi.dll"));
                if (hDwm != NULL)
                    pfn = (PFN_DwmSetWindowAttribute)::GetProcAddress(hDwm, "DwmSetWindowAttribute");
            }
            return pfn;
        }

        HMODULE GetUxTheme()
        {
            static HMODULE hUx = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                hUx = ::LoadLibrary(_T("uxtheme.dll"));
            }
            return hUx;
        }

        PFN_SetWindowTheme GetSetWindowThemeFn()
        {
            static PFN_SetWindowTheme pfn = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                HMODULE hUx = GetUxTheme();
                if (hUx != NULL)
                    pfn = (PFN_SetWindowTheme)::GetProcAddress(hUx, "SetWindowTheme");
            }
            return pfn;
        }

        PFN_SetPreferredAppMode GetSetPreferredAppModeFn()
        {
            static PFN_SetPreferredAppMode pfn = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                HMODULE hUx = GetUxTheme();
                if (hUx != NULL)
                    pfn = (PFN_SetPreferredAppMode)::GetProcAddress(hUx, MAKEINTRESOURCEA(135));
            }
            return pfn;
        }

        PFN_FlushMenuThemes GetFlushMenuThemesFn()
        {
            static PFN_FlushMenuThemes pfn = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                HMODULE hUx = GetUxTheme();
                if (hUx != NULL)
                    pfn = (PFN_FlushMenuThemes)::GetProcAddress(hUx, MAKEINTRESOURCEA(136));
            }
            return pfn;
        }

        PFN_AllowDarkModeForWindow GetAllowDarkModeForWindowFn()
        {
            static PFN_AllowDarkModeForWindow pfn = NULL;
            static bool bInit = false;
            if (!bInit)
            {
                bInit = true;
                HMODULE hUx = GetUxTheme();
                if (hUx != NULL)
                    pfn = (PFN_AllowDarkModeForWindow)::GetProcAddress(hUx, MAKEINTRESOURCEA(133));
            }
            return pfn;
        }

        bool QuerySystemPrefersDark()
        {
            HKEY hKey = NULL;
            if (::RegOpenKeyEx(HKEY_CURRENT_USER,
                               _T("Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                               0, KEY_READ, &hKey) == ERROR_SUCCESS)
            {
                DWORD dwLight = 1;
                DWORD dwSize = sizeof(dwLight);
                DWORD dwType = REG_DWORD;
                LONG lRes = ::RegQueryValueEx(hKey, _T("AppsUseLightTheme"), NULL, &dwType,
                                              (LPBYTE)&dwLight, &dwSize);
                ::RegCloseKey(hKey);
                if (lRes == ERROR_SUCCESS && dwType == REG_DWORD)
                    return dwLight == 0;
            }
            return false;
        }

        void FreeBrushes()
        {
            if (g_hWindowBgBrush != NULL)   { ::DeleteObject(g_hWindowBgBrush);   g_hWindowBgBrush = NULL; }
            if (g_hSurfaceBrush != NULL)    { ::DeleteObject(g_hSurfaceBrush);    g_hSurfaceBrush = NULL; }
            if (g_hSurfaceAltBrush != NULL) { ::DeleteObject(g_hSurfaceAltBrush); g_hSurfaceAltBrush = NULL; }
            if (g_hBorderBrush != NULL)     { ::DeleteObject(g_hBorderBrush);     g_hBorderBrush = NULL; }
        }

        void RebuildBrushes()
        {
            FreeBrushes();
            const Palette &pal = GetPalette();
            g_hWindowBgBrush   = ::CreateSolidBrush(pal.crWindowBg);
            g_hSurfaceBrush    = ::CreateSolidBrush(pal.crSurface);
            g_hSurfaceAltBrush = ::CreateSolidBrush(pal.crSurfaceAlt);
            g_hBorderBrush     = ::CreateSolidBrush(pal.crBorder);
        }

        void UpdateUxThemeMode()
        {
            PFN_SetPreferredAppMode pfnPref = GetSetPreferredAppModeFn();
            if (pfnPref != NULL)
            {
                // 2 = ForceDark, 3 = ForceLight
                pfnPref(g_bDarkMode ? 2 : 3);
            }
            PFN_FlushMenuThemes pfnFlush = GetFlushMenuThemesFn();
            if (pfnFlush != NULL)
                pfnFlush();
        }

        // Subclass: SysHeader32 dark painter
        LRESULT CALLBACK DarkHeaderProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                        UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (!g_bDarkMode)
                return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);

            if (uMsg == WM_ERASEBKGND)
                return TRUE;

            if (uMsg == WM_PAINT)
            {
                PAINTSTRUCT ps;
                HDC hDC = ::BeginPaint(hWnd, &ps);
                RECT rcClient;
                ::GetClientRect(hWnd, &rcClient);

                const Palette &pal = GetPalette();
                ::FillRect(hDC, &rcClient, GetSurfaceBrush());

                // Bottom separator
                RECT rcBot = { rcClient.left, rcClient.bottom - 1, rcClient.right, rcClient.bottom };
                ::FillRect(hDC, &rcBot, GetBorderBrush());

                HFONT hFont = NDpiUtil::GetControlFontOrGui(hWnd);
                HFONT hOldFont = (HFONT)::SelectObject(hDC, hFont);
                ::SetBkMode(hDC, TRANSPARENT);
                ::SetTextColor(hDC, pal.crText);

                int nCount = Header_GetItemCount(hWnd);
                int iPad = NDpiUtil::Scale(6, hWnd);
                for (int i = 0; i < nCount; ++i)
                {
                    RECT rcItem = { 0 };
                    if (!Header_GetItemRect(hWnd, i, &rcItem))
                        continue;

                    // Vertical divider on right edge
                    RECT rcDiv = { rcItem.right - 1, rcItem.top + 3, rcItem.right, rcItem.bottom - 4 };
                    ::FillRect(hDC, &rcDiv, GetBorderBrush());

                    TCHAR szText[256] = { 0 };
                    HDITEM hdi = { 0 };
                    hdi.mask = HDI_TEXT | HDI_FORMAT;
                    hdi.pszText = szText;
                    hdi.cchTextMax = 255;
                    if (Header_GetItem(hWnd, i, &hdi))
                    {
                        RECT rcText = rcItem;
                        rcText.left += iPad;
                        rcText.right -= iPad;
                        UINT uFmt = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS;
                        if (hdi.fmt & HDF_RIGHT)
                            uFmt |= DT_RIGHT;
                        else if (hdi.fmt & HDF_CENTER)
                            uFmt |= DT_CENTER;
                        else
                            uFmt |= DT_LEFT;

                        ::DrawText(hDC, szText, -1, &rcText, uFmt);

                        if ((hdi.fmt & HDF_SORTUP) || (hdi.fmt & HDF_SORTDOWN))
                        {
                            int cx = (rcItem.left + rcItem.right) / 2;
                            int cy = rcItem.top + NDpiUtil::Scale(4, hWnd);
                            HPEN hPen = ::CreatePen(PS_SOLID, 1, pal.crTextMuted);
                            HPEN hOldPen = (HPEN)::SelectObject(hDC, hPen);
                            if (hdi.fmt & HDF_SORTUP)
                            {
                                ::MoveToEx(hDC, cx - 3, cy + 2, NULL);
                                ::LineTo(hDC, cx, cy - 1);
                                ::LineTo(hDC, cx + 4, cy + 3);
                            }
                            else
                            {
                                ::MoveToEx(hDC, cx - 3, cy - 1, NULL);
                                ::LineTo(hDC, cx, cy + 2);
                                ::LineTo(hDC, cx + 4, cy - 2);
                            }
                            ::SelectObject(hDC, hOldPen);
                            ::DeleteObject(hPen);
                        }
                    }
                }

                ::SelectObject(hDC, hOldFont);
                ::EndPaint(hWnd, &ps);
                return 0;
            }

            if (uMsg == WM_NCDESTROY)
                ::RemoveWindowSubclass(hWnd, DarkHeaderProc, uIdSubclass);

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        // Subclass: SysTabControl32 dark painter
        LRESULT CALLBACK DarkTabProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                     UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (!g_bDarkMode)
                return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);

            if (uMsg == WM_ERASEBKGND)
                return TRUE;

            if (uMsg == WM_PAINT)
            {
                PAINTSTRUCT ps;
                HDC hDC = ::BeginPaint(hWnd, &ps);
                RECT rcClient;
                ::GetClientRect(hWnd, &rcClient);

                const Palette &pal = GetPalette();
                ::FillRect(hDC, &rcClient, GetSurfaceBrush());

                int nCount = TabCtrl_GetItemCount(hWnd);
                int iCurSel = TabCtrl_GetCurSel(hWnd);

                RECT rcPane = rcClient;
                if (nCount > 0)
                {
                    RECT rcFirst = { 0 };
                    if (TabCtrl_GetItemRect(hWnd, 0, &rcFirst))
                        rcPane.top = rcFirst.bottom - 1;
                }

                // Draw content pane background & subtle border
                ::FillRect(hDC, &rcPane, GetSurfaceBrush());
                ::FrameRect(hDC, &rcPane, GetBorderBrush());

                HFONT hFont = NDpiUtil::GetControlFontOrGui(hWnd);
                HFONT hOldFont = (HFONT)::SelectObject(hDC, hFont);
                ::SetBkMode(hDC, TRANSPARENT);

                for (int i = 0; i < nCount; ++i)
                {
                    RECT rcTab = { 0 };
                    if (!TabCtrl_GetItemRect(hWnd, i, &rcTab))
                        continue;

                    bool bSel = (i == iCurSel);
                    if (bSel)
                    {
                        rcTab.top = max(0L, rcTab.top - 2);
                        rcTab.bottom = rcPane.top + 1;
                        ::FillRect(hDC, &rcTab, GetSurfaceAltBrush());
                        // Subtle left/right border + accent top bar
                        RECT rcLeft = { rcTab.left, rcTab.top, rcTab.left + 1, rcTab.bottom };
                        RECT rcRight = { rcTab.right - 1, rcTab.top, rcTab.right, rcTab.bottom };
                        RECT rcTop = { rcTab.left, rcTab.top, rcTab.right, rcTab.top + 2 };
                        HBRUSH hAccent = ::CreateSolidBrush(pal.crAccent);
                        ::FillRect(hDC, &rcLeft, GetBorderBrush());
                        ::FillRect(hDC, &rcRight, GetBorderBrush());
                        ::FillRect(hDC, &rcTop, hAccent);
                        ::DeleteObject(hAccent);
                        ::SetTextColor(hDC, pal.crText);
                    }
                    else
                    {
                        rcTab.bottom = rcPane.top;
                        ::FillRect(hDC, &rcTab, GetSurfaceBrush());
                        ::SetTextColor(hDC, pal.crTextMuted);
                    }

                    TCHAR szText[128] = { 0 };
                    TCITEM tci = { 0 };
                    tci.mask = TCIF_TEXT;
                    tci.pszText = szText;
                    tci.cchTextMax = 127;
                    if (TabCtrl_GetItem(hWnd, i, &tci))
                        ::DrawText(hDC, szText, -1, &rcTab, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }

                ::SelectObject(hDC, hOldFont);
                ::EndPaint(hWnd, &ps);
                return 0;
            }

            if (uMsg == WM_NCDESTROY)
                ::RemoveWindowSubclass(hWnd, DarkTabProc, uIdSubclass);

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        // Subclass: ToolbarWindow32 dark background
        LRESULT CALLBACK DarkToolbarProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                         UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (!g_bDarkMode)
                return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);

            if (uMsg == WM_ERASEBKGND)
            {
                HDC hDC = (HDC)wParam;
                RECT rc;
                ::GetClientRect(hWnd, &rc);
                ::FillRect(hDC, &rc, GetSurfaceBrush());
                return TRUE;
            }

            if (uMsg == WM_NCDESTROY)
                ::RemoveWindowSubclass(hWnd, DarkToolbarProc, uIdSubclass);

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        // Helper for handling NM_CUSTOMDRAW on standard ToolbarWindow32 inside dark dialogs/rebars
        LRESULT HandleToolbarCustomDrawSafe(LPNMTBCUSTOMDRAW pCD, bool &bHandled)
        {
            bHandled = false;
            if (!g_bDarkMode)
                return CDRF_DODEFAULT;

            const Palette &pal = GetPalette();
            if (pCD->nmcd.dwDrawStage == CDDS_PREPAINT)
            {
                bHandled = true;
                return CDRF_NOTIFYITEMDRAW;
            }
            if (pCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
            {
                HDC hDC = pCD->nmcd.hdc;
                RECT rc = pCD->nmcd.rc;
                bool bHot = (pCD->nmcd.uItemState & CDIS_HOT) != 0;
                bool bSel = (pCD->nmcd.uItemState & (CDIS_SELECTED | CDIS_CHECKED)) != 0;

                if (bSel)
                {
                    HBRUSH hBr = ::CreateSolidBrush(pal.crPressed);
                    ::FillRect(hDC, &rc, hBr);
                    ::DeleteObject(hBr);
                }
                else if (bHot)
                {
                    HBRUSH hBr = ::CreateSolidBrush(pal.crHover);
                    ::FillRect(hDC, &rc, hBr);
                    ::DeleteObject(hBr);
                }
                else
                {
                    ::FillRect(hDC, &rc, GetSurfaceBrush());
                }

                pCD->clrText = pal.crText;
                pCD->clrBtnFace = pal.crSurface;
                pCD->clrBtnHighlight = pal.crHover;
                pCD->clrHighlightHotTrack = pal.crHover;
                pCD->clrTextHighlight = pal.crText;

                bHandled = true;
                return TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET;
            }
            return CDRF_DODEFAULT;
        }

        BOOL CALLBACK ThemeChildEnumProc(HWND hChild, LPARAM lParam)
        {
            (void)lParam;
            ApplyChildControlTheme(hChild);
            return TRUE;
        }

        // Subclass: SysListView32 - prevent light sorted-column background in Dark Mode
        LRESULT CALLBACK DarkListViewProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                          UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (uMsg == LVM_SETSELECTEDCOLUMN && g_bDarkMode)
                wParam = (WPARAM)-1;

            if (uMsg == WM_NCDESTROY)
                ::RemoveWindowSubclass(hWnd, DarkListViewProc, uIdSubclass);

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        // Custom dark painter for checkboxes, 3-state, radio buttons, and groupboxes
        void PaintDarkButton(HWND hWnd, HDC hDC)
        {
            RECT rcClient = { 0 };
            ::GetClientRect(hWnd, &rcClient);
            if (rcClient.right <= rcClient.left || rcClient.bottom <= rcClient.top)
                return;

            LONG lStyle = ::GetWindowLong(hWnd, GWL_STYLE);
            LONG lType = lStyle & BS_TYPEMASK;
            bool bDisabled = !::IsWindowEnabled(hWnd);
            const Palette &pal = GetPalette();

            HFONT hFont = NDpiUtil::GetControlFontOrGui(hWnd);
            HFONT hOldFont = (HFONT)::SelectObject(hDC, hFont);
            ::SetBkMode(hDC, TRANSPARENT);
            ::SetTextColor(hDC, bDisabled ? pal.crTextMuted : pal.crText);

            TCHAR szText[256] = { 0 };
            ::GetWindowText(hWnd, szText, 255);

            if (lType == BS_GROUPBOX)
            {
                TEXTMETRIC tm = { 0 };
                ::GetTextMetrics(hDC, &tm);
                RECT rcFrame = rcClient;
                rcFrame.top += tm.tmHeight / 2;
                ::FrameRect(hDC, &rcFrame, GetBorderBrush());

                if (szText[0] != _T('\0'))
                {
                    RECT rcMeasure = { 0, 0, max(1L, rcClient.right - NDpiUtil::Scale(16, hWnd)), 0 };
                    ::DrawText(hDC, szText, -1, &rcMeasure, DT_CALCRECT | DT_SINGLELINE);

                    int iPad = NDpiUtil::Scale(3, hWnd);
                    int iX = NDpiUtil::Scale(8, hWnd);
                    RECT rcBg = { iX - iPad, 0, iX + (rcMeasure.right - rcMeasure.left) + iPad, tm.tmHeight + 1 };
                    ::FillRect(hDC, &rcBg, GetSurfaceBrush());

                    RECT rcText = { iX, 0, rcBg.right - iPad, tm.tmHeight + 1 };
                    ::DrawText(hDC, szText, -1, &rcText, DT_LEFT | DT_TOP | DT_SINGLELINE);
                }
            }
            else
            {
                ::FillRect(hDC, &rcClient, GetSurfaceBrush());

                LRESULT lCheck = ::SendMessage(hWnd, BM_GETCHECK, 0, 0);
                bool bRadio = (lType == BS_RADIOBUTTON || lType == BS_AUTORADIOBUTTON);
                bool bRight = (lStyle & BS_LEFTTEXT) != 0;

                int iBox = NDpiUtil::Scale(13, hWnd);
                int iGap = NDpiUtil::Scale(6, hWnd);
                int iTop = (rcClient.bottom - iBox) / 2;
                if (iTop < 0) iTop = 0;

                RECT rcBox = { 0 };
                RECT rcText = rcClient;
                if (bRight)
                {
                    rcBox.right = rcClient.right;
                    rcBox.left = rcBox.right - iBox;
                    rcBox.top = iTop;
                    rcBox.bottom = iTop + iBox;
                    rcText.right = max(rcText.left, rcBox.left - iGap);
                }
                else
                {
                    rcBox.left = rcClient.left;
                    rcBox.right = rcBox.left + iBox;
                    rcBox.top = iTop;
                    rcBox.bottom = iTop + iBox;
                    rcText.left = min(rcText.right, rcBox.right + iGap);
                }

                if (bRadio)
                {
                    COLORREF crBorder = (lCheck == BST_CHECKED && !bDisabled) ? pal.crAccent : pal.crBorder;
                    COLORREF crFill = bDisabled ? pal.crSurface : pal.crSurfaceAlt;
                    HPEN hPen = ::CreatePen(PS_SOLID, 1, crBorder);
                    HBRUSH hBrush = ::CreateSolidBrush(crFill);
                    HPEN hOldPen = (HPEN)::SelectObject(hDC, hPen);
                    HBRUSH hOldBrush = (HBRUSH)::SelectObject(hDC, hBrush);
                    ::Ellipse(hDC, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom);
                    ::SelectObject(hDC, hOldBrush);
                    ::SelectObject(hDC, hOldPen);
                    ::DeleteObject(hBrush);
                    ::DeleteObject(hPen);

                    if (lCheck == BST_CHECKED)
                    {
                        int iInset = max(3, iBox / 4);
                        COLORREF crDot = bDisabled ? pal.crTextMuted : pal.crAccent;
                        HPEN hDotPen = ::CreatePen(PS_SOLID, 1, crDot);
                        HBRUSH hDotBrush = ::CreateSolidBrush(crDot);
                        hOldPen = (HPEN)::SelectObject(hDC, hDotPen);
                        hOldBrush = (HBRUSH)::SelectObject(hDC, hDotBrush);
                        ::Ellipse(hDC, rcBox.left + iInset, rcBox.top + iInset,
                                  rcBox.right - iInset, rcBox.bottom - iInset);
                        ::SelectObject(hDC, hOldBrush);
                        ::SelectObject(hDC, hOldPen);
                        ::DeleteObject(hDotBrush);
                        ::DeleteObject(hDotPen);
                    }
                }
                else
                {
                    bool bFilled = (lCheck == BST_CHECKED || lCheck == BST_INDETERMINATE);
                    COLORREF crFill = bFilled
                        ? (bDisabled ? pal.crBorder : pal.crAccent)
                        : (bDisabled ? pal.crSurface : pal.crSurfaceAlt);
                    COLORREF crBorder = (bFilled && !bDisabled) ? pal.crAccent : pal.crBorder;

                    int iRad = NDpiUtil::Scale(3, hWnd);
                    HPEN hPen = ::CreatePen(PS_SOLID, 1, crBorder);
                    HBRUSH hBrush = ::CreateSolidBrush(crFill);
                    HPEN hOldPen = (HPEN)::SelectObject(hDC, hPen);
                    HBRUSH hOldBrush = (HBRUSH)::SelectObject(hDC, hBrush);
                    ::RoundRect(hDC, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, iRad, iRad);
                    ::SelectObject(hDC, hOldBrush);
                    ::SelectObject(hDC, hOldPen);
                    ::DeleteObject(hBrush);
                    ::DeleteObject(hPen);

                    if (lCheck == BST_CHECKED)
                    {
                        int w = rcBox.right - rcBox.left;
                        int h = rcBox.bottom - rcBox.top;
                        POINT pts[3];
                        pts[0].x = rcBox.left + (w * 24) / 100;
                        pts[0].y = rcBox.top  + (h * 52) / 100;
                        pts[1].x = rcBox.left + (w * 43) / 100;
                        pts[1].y = rcBox.top  + (h * 72) / 100;
                        pts[2].x = rcBox.left + (w * 77) / 100;
                        pts[2].y = rcBox.top  + (h * 29) / 100;

                        COLORREF crMark = bDisabled ? pal.crTextMuted : RGB(255, 255, 255);
                        int iPenW = max(2, NDpiUtil::Scale(2, hWnd));
                        HPEN hMarkPen = ::CreatePen(PS_SOLID, iPenW, crMark);
                        hOldPen = (HPEN)::SelectObject(hDC, hMarkPen);
                        ::Polyline(hDC, pts, 3);
                        ::SelectObject(hDC, hOldPen);
                        ::DeleteObject(hMarkPen);
                    }
                    else if (lCheck == BST_INDETERMINATE)
                    {
                        int iPadX = max(3, iBox / 4);
                        int iBarH = max(2, NDpiUtil::Scale(2, hWnd));
                        int iBarY = (rcBox.top + rcBox.bottom - iBarH) / 2;
                        RECT rcBar = { rcBox.left + iPadX, iBarY, rcBox.right - iPadX, iBarY + iBarH };
                        HBRUSH hBarBr = ::CreateSolidBrush(bDisabled ? pal.crTextMuted : RGB(255, 255, 255));
                        ::FillRect(hDC, &rcBar, hBarBr);
                        ::DeleteObject(hBarBr);
                    }
                }

                if (szText[0] != _T('\0'))
                {
                    UINT uFmt = DT_LEFT | ((lStyle & BS_MULTILINE) ? DT_WORDBREAK : (DT_SINGLELINE | DT_VCENTER));
                    ::DrawText(hDC, szText, -1, &rcText, uFmt);

                    if (::GetFocus() == hWnd)
                    {
                        RECT rcFocus = rcText;
                        ::DrawText(hDC, szText, -1, &rcFocus, uFmt | DT_CALCRECT);
                        int iTextH = rcFocus.bottom - rcFocus.top;
                        if (!(lStyle & BS_MULTILINE))
                        {
                            rcFocus.top = (rcText.top + rcText.bottom - iTextH) / 2;
                            rcFocus.bottom = rcFocus.top + iTextH;
                        }
                        ::InflateRect(&rcFocus, 2, 1);
                        if (rcFocus.left < 0) rcFocus.left = 0;
                        if (rcFocus.top < 0) rcFocus.top = 0;
                        if (rcFocus.right > rcClient.right) rcFocus.right = rcClient.right;
                        if (rcFocus.bottom > rcClient.bottom) rcFocus.bottom = rcClient.bottom;
                        ::DrawFocusRect(hDC, &rcFocus);
                    }
                }
            }

            ::SelectObject(hDC, hOldFont);
        }

        // Subclass: checkbox / 3-state / radio / groupbox dark painter
        LRESULT CALLBACK DarkButtonTextProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                            UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (!g_bDarkMode)
            {
                if (uMsg == WM_NCDESTROY)
                    ::RemoveWindowSubclass(hWnd, DarkButtonTextProc, uIdSubclass);
                return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
            }

            switch (uMsg)
            {
                case WM_ERASEBKGND:
                    return TRUE;

                case WM_PAINT:
                {
                    PAINTSTRUCT ps;
                    HDC hDC = ::BeginPaint(hWnd, &ps);
                    PaintDarkButton(hWnd, hDC);
                    ::EndPaint(hWnd, &ps);
                    return 0;
                }

                case WM_PRINTCLIENT:
                    if (wParam != 0)
                        PaintDarkButton(hWnd, (HDC)wParam);
                    return 0;

                case WM_LBUTTONDOWN:
                case WM_LBUTTONUP:
                case WM_CAPTURECHANGED:
                case WM_SETFOCUS:
                case WM_KILLFOCUS:
                case WM_ENABLE:
                case BM_SETCHECK:
                case BM_SETSTATE:
                {
                    LRESULT lr = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
                    ::InvalidateRect(hWnd, NULL, FALSE);
                    ::UpdateWindow(hWnd);
                    return lr;
                }

                case WM_NCDESTROY:
                    ::RemoveWindowSubclass(hWnd, DarkButtonTextProc, uIdSubclass);
                    break;
            }

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }

        // Subclass: #32770 dialogs & property pages
        LRESULT CALLBACK DarkDialogProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                        UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
        {
            (void)uIdSubclass; (void)dwRefData;
            if (!g_bDarkMode)
            {
                if (uMsg == WM_NCDESTROY)
                    ::RemoveWindowSubclass(hWnd, DarkDialogProc, uIdSubclass);
                return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
            }

            const Palette &pal = GetPalette();

            switch (uMsg)
            {
                case WM_ERASEBKGND:
                {
                    HDC hDC = (HDC)wParam;
                    RECT rc;
                    ::GetClientRect(hWnd, &rc);
                    ::FillRect(hDC, &rc, GetSurfaceBrush());
                    return TRUE;
                }

                case WM_CTLCOLORDLG:
                    return (LRESULT)GetSurfaceBrush();

                case WM_CTLCOLORSTATIC:
                case WM_CTLCOLORBTN:
                {
                    HDC hDC = (HDC)wParam;
                    HWND hCtl = (HWND)lParam;
                    ::SetBkMode(hDC, TRANSPARENT);
                    bool bDisabled = (hCtl != NULL && !::IsWindowEnabled(hCtl));
                    ::SetTextColor(hDC, bDisabled ? pal.crTextMuted : pal.crText);
                    return (LRESULT)GetSurfaceBrush();
                }

                case WM_CTLCOLOREDIT:
                case WM_CTLCOLORLISTBOX:
                {
                    HDC hDC = (HDC)wParam;
                    HWND hCtl = (HWND)lParam;
                    bool bDisabled = (hCtl != NULL && !::IsWindowEnabled(hCtl));
                    ::SetBkColor(hDC, bDisabled ? pal.crSurface : pal.crSurfaceAlt);
                    ::SetTextColor(hDC, bDisabled ? pal.crTextMuted : pal.crText);
                    return (LRESULT)(bDisabled ? GetSurfaceBrush() : GetSurfaceAltBrush());
                }

                case WM_NOTIFY:
                {
                    LPNMHDR pNMH = (LPNMHDR)lParam;
                    if (pNMH != NULL && pNMH->code == NM_CUSTOMDRAW)
                    {
                        TCHAR szCls[64] = { 0 };
                        ::GetClassName(pNMH->hwndFrom, szCls, 63);
                        if (lstrcmpi(szCls, _T("ToolbarWindow32")) == 0)
                        {
                            bool bHandled = false;
                            LRESULT lr = HandleToolbarCustomDrawSafe((LPNMTBCUSTOMDRAW)lParam, bHandled);
                            if (bHandled)
                                return lr;
                        }
                    }
                    break;
                }

                case WM_NCDESTROY:
                    ::RemoveWindowSubclass(hWnd, DarkDialogProc, uIdSubclass);
                    break;
            }

            return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        }
    }

    void SetThemeMode(int iMode)
    {
        if (iMode < THEME_LIGHT || iMode > THEME_SYSTEM)
            iMode = THEME_LIGHT;

        g_iThemeMode = iMode;
        if (iMode == THEME_DARK)
            g_bDarkMode = true;
        else if (iMode == THEME_LIGHT)
            g_bDarkMode = false;
        else
            g_bDarkMode = QuerySystemPrefersDark();

        RebuildBrushes();
        UpdateUxThemeMode();
    }

    int GetThemeMode()
    {
        return g_iThemeMode;
    }

    bool IsDarkMode()
    {
        return g_bDarkMode;
    }

    bool RefreshSystemTheme()
    {
        if (g_iThemeMode != THEME_SYSTEM)
            return false;

        bool bNewDark = QuerySystemPrefersDark();
        if (bNewDark == g_bDarkMode)
            return false;

        g_bDarkMode = bNewDark;
        RebuildBrushes();
        UpdateUxThemeMode();
        return true;
    }

    void Shutdown()
    {
        FreeBrushes();
        if (g_hCachedTabFont != NULL)
        {
            ::DeleteObject(g_hCachedTabFont);
            g_hCachedTabFont = NULL;
        }
    }

    const Palette &GetPalette()
    {
        return g_bDarkMode ? g_DarkPalette : g_LightPalette;
    }

    HBRUSH GetWindowBgBrush()
    {
        if (g_hWindowBgBrush == NULL) RebuildBrushes();
        return g_hWindowBgBrush;
    }

    HBRUSH GetSurfaceBrush()
    {
        if (g_hSurfaceBrush == NULL) RebuildBrushes();
        return g_hSurfaceBrush;
    }

    HBRUSH GetSurfaceAltBrush()
    {
        if (g_hSurfaceAltBrush == NULL) RebuildBrushes();
        return g_hSurfaceAltBrush;
    }

    HBRUSH GetBorderBrush()
    {
        if (g_hBorderBrush == NULL) RebuildBrushes();
        return g_hBorderBrush;
    }

    void ApplyTitleBarTheme(HWND hWnd)
    {
        if (hWnd == NULL || !::IsWindow(hWnd))
            return;

        PFN_AllowDarkModeForWindow pfnAllow = GetAllowDarkModeForWindowFn();
        if (pfnAllow != NULL)
            pfnAllow(hWnd, g_bDarkMode);

        PFN_DwmSetWindowAttribute pfnDwm = GetDwmSetWindowAttribute();
        if (pfnDwm != NULL)
        {
            BOOL bDark = g_bDarkMode ? TRUE : FALSE;
            // DWMWA_USE_IMMERSIVE_DARK_MODE = 20 (Win10 2004+/Win11), 19 (older Win10)
            if (FAILED(pfnDwm(hWnd, 20, &bDark, sizeof(bDark))))
                pfnDwm(hWnd, 19, &bDark, sizeof(bDark));
        }
    }

    void ApplyTreeViewTheme(HWND hTree)
    {
        if (hTree == NULL || !::IsWindow(hTree))
            return;

        PFN_AllowDarkModeForWindow pfnAllow = GetAllowDarkModeForWindowFn();
        if (pfnAllow != NULL)
            pfnAllow(hTree, g_bDarkMode);

        PFN_SetWindowTheme pfnTheme = GetSetWindowThemeFn();
        if (pfnTheme != NULL)
            pfnTheme(hTree, g_bDarkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);

        const Palette &pal = GetPalette();
        if (g_bDarkMode)
        {
            TreeView_SetBkColor(hTree, pal.crWindowBg);
            TreeView_SetTextColor(hTree, pal.crText);
            TreeView_SetLineColor(hTree, pal.crBorder);
        }
        else
        {
            TreeView_SetBkColor(hTree, (COLORREF)-1);
            TreeView_SetTextColor(hTree, (COLORREF)-1);
            TreeView_SetLineColor(hTree, CLR_DEFAULT);
        }
        ::InvalidateRect(hTree, NULL, TRUE);
    }

    void ApplyListViewTheme(HWND hLV, bool bUseItemsView)
    {
        (void)bUseItemsView;
        if (hLV == NULL || !::IsWindow(hLV))
            return;

        PFN_AllowDarkModeForWindow pfnAllow = GetAllowDarkModeForWindowFn();
        if (pfnAllow != NULL)
        {
            pfnAllow(hLV, g_bDarkMode);
            HWND hParent = ::GetParent(hLV);
            if (hParent != NULL)
            {
                TCHAR szParentCls[64] = { 0 };
                ::GetClassName(hParent, szParentCls, 63);
                if (lstrcmpi(szParentCls, _T("SHELLDLL_DefView")) == 0)
                    pfnAllow(hParent, g_bDarkMode);
            }
        }

        PFN_SetWindowTheme pfnTheme = GetSetWindowThemeFn();
        if (pfnTheme != NULL)
            pfnTheme(hLV, g_bDarkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);

        ::SetWindowSubclass(hLV, DarkListViewProc, SUBCLASS_DARK_LISTVIEW, 0);

        const Palette &pal = GetPalette();
        if (g_bDarkMode)
        {
            ::SendMessage(hLV, LVM_SETSELECTEDCOLUMN, (WPARAM)-1, 0);
            ListView_SetBkColor(hLV, pal.crWindowBg);
            ListView_SetTextBkColor(hLV, pal.crWindowBg);
            ListView_SetTextColor(hLV, pal.crText);
        }
        else
        {
            ListView_SetBkColor(hLV, ::GetSysColor(COLOR_WINDOW));
            ListView_SetTextBkColor(hLV, ::GetSysColor(COLOR_WINDOW));
            ListView_SetTextColor(hLV, ::GetSysColor(COLOR_WINDOWTEXT));
        }

        HWND hHdr = ListView_GetHeader(hLV);
        if (hHdr != NULL)
        {
            AttachDarkHeader(hHdr);
            ::InvalidateRect(hHdr, NULL, TRUE);
        }
        ::InvalidateRect(hLV, NULL, TRUE);
    }

    void AttachDarkHeader(HWND hHdr)
    {
        if (hHdr == NULL || !::IsWindow(hHdr))
            return;
        ::SetWindowSubclass(hHdr, DarkHeaderProc, SUBCLASS_DARK_HEADER, 0);
        ::InvalidateRect(hHdr, NULL, TRUE);
    }

    void AttachDarkTabControl(HWND hTab)
    {
        if (hTab == NULL || !::IsWindow(hTab))
            return;
        ::SetWindowSubclass(hTab, DarkTabProc, SUBCLASS_DARK_TAB, 0);
        ::InvalidateRect(hTab, NULL, TRUE);
    }

    void AttachDarkToolbar(HWND hToolbar)
    {
        if (hToolbar == NULL || !::IsWindow(hToolbar))
            return;
        ::SetWindowSubclass(hToolbar, DarkToolbarProc, SUBCLASS_DARK_TOOLBAR, 0);
        ::InvalidateRect(hToolbar, NULL, TRUE);
    }

    void ApplyChildControlTheme(HWND hCtrl)
    {
        if (hCtrl == NULL || !::IsWindow(hCtrl))
            return;

        TCHAR szCls[64] = { 0 };
        ::GetClassName(hCtrl, szCls, 63);
        PFN_SetWindowTheme pfnTheme = GetSetWindowThemeFn();
        PFN_AllowDarkModeForWindow pfnAllow = GetAllowDarkModeForWindowFn();
        if (pfnAllow != NULL)
            pfnAllow(hCtrl, g_bDarkMode);

        if (lstrcmpi(szCls, _T("Button")) == 0)
        {
            LONG lType = ::GetWindowLong(hCtrl, GWL_STYLE) & BS_TYPEMASK;
            if (lType == BS_PUSHBUTTON || lType == BS_DEFPUSHBUTTON || lType == BS_SPLITBUTTON)
            {
                if (pfnTheme != NULL)
                    pfnTheme(hCtrl, g_bDarkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
            }
            else if (lType == BS_GROUPBOX || lType == BS_AUTOCHECKBOX || lType == BS_CHECKBOX ||
                     lType == BS_AUTO3STATE || lType == BS_3STATE ||
                     lType == BS_AUTORADIOBUTTON || lType == BS_RADIOBUTTON)
            {
                // Disable UxTheme painting and custom-paint clean Dark Mode checkboxes/radios/groupboxes.
                if (pfnTheme != NULL)
                    pfnTheme(hCtrl, g_bDarkMode ? L"" : NULL, g_bDarkMode ? L"" : NULL);
                ::SetWindowSubclass(hCtrl, DarkButtonTextProc, SUBCLASS_DARK_BUTTON, 0);
            }
        }
        else if (lstrcmpi(szCls, _T("ComboBox")) == 0)
        {
            if (pfnTheme != NULL)
                pfnTheme(hCtrl, g_bDarkMode ? L"DarkMode_CFD" : L"Explorer", NULL);
        }
        else if (lstrcmpi(szCls, _T("Edit")) == 0)
        {
            if (pfnTheme != NULL)
                pfnTheme(hCtrl, g_bDarkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
        }
        else if (lstrcmpi(szCls, _T("SysListView32")) == 0)
        {
            ApplyListViewTheme(hCtrl, true);
        }
        else if (lstrcmpi(szCls, _T("SysTreeView32")) == 0)
        {
            ApplyTreeViewTheme(hCtrl);
        }
        else if (lstrcmpi(szCls, _T("SysTabControl32")) == 0)
        {
            AttachDarkTabControl(hCtrl);
        }
        else if (lstrcmpi(szCls, _T("ToolbarWindow32")) == 0)
        {
            AttachDarkToolbar(hCtrl);
        }
        else if (lstrcmpi(szCls, _T("SysHeader32")) == 0)
        {
            AttachDarkHeader(hCtrl);
        }
        else if (lstrcmpi(szCls, _T("#32770")) == 0)
        {
            AttachDialogTheme(hCtrl);
        }
        else if (lstrcmpi(szCls, _T("ScrollBar")) == 0)
        {
            if (pfnTheme != NULL)
                pfnTheme(hCtrl, g_bDarkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
        }

        ::InvalidateRect(hCtrl, NULL, TRUE);
    }

    void AttachDialogTheme(HWND hDlg)
    {
        if (hDlg == NULL || !::IsWindow(hDlg))
            return;

        ApplyTitleBarTheme(hDlg);
        ::SetWindowSubclass(hDlg, DarkDialogProc, SUBCLASS_DARK_DIALOG, 0);
        ::EnumChildWindows(hDlg, ThemeChildEnumProc, 0);
        ::RedrawWindow(hDlg, NULL, NULL, RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);
    }

    void RefreshDialogTheme(HWND hDlg)
    {
        AttachDialogTheme(hDlg);
    }
}
