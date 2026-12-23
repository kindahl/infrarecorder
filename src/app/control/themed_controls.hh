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

#pragma once

#include "theme_util.hh"
#include "dpi_util.hh"

class CThemedSplitterWindow : public CSplitterWindowImpl<CThemedSplitterWindow>
{
public:
    typedef CSplitterWindowImpl<CThemedSplitterWindow> _baseClass;

    CThemedSplitterWindow() : _baseClass(true) {}

    DECLARE_WND_CLASS_EX(_T("IR_ThemedSplitter"), CS_DBLCLKS, COLOR_WINDOW)

    void DrawSplitterBar(CDCHandle dc)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            _baseClass::DrawSplitterBar(dc);
            return;
        }
        RECT rect = { 0 };
        if (GetSplitterBarRect(&rect))
            ::FillRect(dc, &rect, NThemeUtil::GetSurfaceBrush());
    }
};

class CThemedHorSplitterWindow : public CSplitterWindowImpl<CThemedHorSplitterWindow>
{
public:
    typedef CSplitterWindowImpl<CThemedHorSplitterWindow> _baseClass;

    CThemedHorSplitterWindow() : _baseClass(false) {}

    DECLARE_WND_CLASS_EX(_T("IR_ThemedHorSplitter"), CS_DBLCLKS, COLOR_WINDOW)

    void DrawSplitterBar(CDCHandle dc)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            _baseClass::DrawSplitterBar(dc);
            return;
        }
        RECT rect = { 0 };
        if (GetSplitterBarRect(&rect))
            ::FillRect(dc, &rect, NThemeUtil::GetSurfaceBrush());
    }
};

class CThemedStatusBar : public CWindowImpl<CThemedStatusBar, CStatusBarCtrl>
{
public:
    BEGIN_MSG_MAP(CThemedStatusBar)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
    END_MSG_MAP()

    LRESULT OnEraseBkgnd(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            bHandled = FALSE;
            return 0;
        }
        HDC hDC = (HDC)wParam;
        RECT rc;
        GetClientRect(&rc);
        ::FillRect(hDC, &rc, NThemeUtil::GetSurfaceBrush());
        bHandled = TRUE;
        return TRUE;
    }

    LRESULT OnPaint(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            bHandled = FALSE;
            return 0;
        }

        CPaintDC dc(m_hWnd);
        RECT rc;
        GetClientRect(&rc);

        const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
        ::FillRect(dc, &rc, NThemeUtil::GetSurfaceBrush());

        // Top hairline divider
        RECT rcTop = { rc.left, rc.top, rc.right, rc.top + 1 };
        ::FillRect(dc, &rcTop, NThemeUtil::GetBorderBrush());

        // Status text
        TCHAR szText[512] = { 0 };
        GetWindowText(szText, 511);

        RECT rcText = rc;
        rcText.left += NDpiUtil::Scale(6, m_hWnd);
        rcText.top += 1;
        rcText.right -= NDpiUtil::Scale(20, m_hWnd);

        HFONT hFont = NDpiUtil::GetControlFontOrGui(m_hWnd);
        HFONT hOldFont = (HFONT)::SelectObject(dc, hFont);
        dc.SetBkMode(TRANSPARENT);
        dc.SetTextColor(pal.crText);
        dc.DrawText(szText, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        ::SelectObject(dc, hOldFont);

        // Resize grip dots in bottom-right corner
        if ((GetStyle() & SBARS_SIZEGRIP) != 0)
        {
            HBRUSH hDot = ::CreateSolidBrush(pal.crTextMuted);
            int s = max(1, NDpiUtil::Scale(2, m_hWnd));
            int step = s + max(1, NDpiUtil::Scale(2, m_hWnd));
            for (int row = 0; row < 3; ++row)
            {
                for (int col = 0; col < 3 - row; ++col)
                {
                    int x = rc.right - s - 2 - col * step;
                    int y = rc.bottom - s - 2 - row * step;
                    RECT rcD = { x, y, x + s, y + s };
                    ::FillRect(dc, &rcD, hDot);
                }
            }
            ::DeleteObject(hDot);
        }

        bHandled = TRUE;
        return 0;
    }
};

class CThemedReBar : public CWindowImpl<CThemedReBar, CReBarCtrl>
{
public:
    BEGIN_MSG_MAP(CThemedReBar)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        NOTIFY_CODE_HANDLER(NM_CUSTOMDRAW, OnCustomDraw)
    END_MSG_MAP()

    LRESULT OnEraseBkgnd(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            bHandled = FALSE;
            return 0;
        }
        HDC hDC = (HDC)wParam;
        RECT rc;
        GetClientRect(&rc);
        ::FillRect(hDC, &rc, NThemeUtil::GetSurfaceBrush());
        bHandled = TRUE;
        return TRUE;
    }

    LRESULT OnCustomDraw(int idCtrl, LPNMHDR pnmh, BOOL &bHandled)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            bHandled = FALSE;
            return CDRF_DODEFAULT;
        }

        TCHAR szCls[64] = { 0 };
        ::GetClassName(pnmh->hwndFrom, szCls, 63);
        if (lstrcmpi(szCls, _T("ToolbarWindow32")) != 0)
        {
            bHandled = FALSE;
            return CDRF_DODEFAULT;
        }

        // Skip CommandBar - it handles its own custom draw via parent ALT_MSG_MAP(1).
        if (lstrcmpi(szCls, _T("IR_ThemedCommandBar")) == 0 ||
            ::GetDlgCtrlID(pnmh->hwndFrom) != ATL_IDW_TOOLBAR)
        {
            bHandled = FALSE;
            return CDRF_DODEFAULT;
        }

        LPNMTBCUSTOMDRAW pCD = (LPNMTBCUSTOMDRAW)pnmh;
        const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();

        if (pCD->nmcd.dwDrawStage == CDDS_PREPAINT)
        {
            RECT rc;
            ::GetClientRect(pnmh->hwndFrom, &rc);
            ::FillRect(pCD->nmcd.hdc, &rc, NThemeUtil::GetSurfaceBrush());
            bHandled = TRUE;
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
                ::FillRect(hDC, &rc, NThemeUtil::GetSurfaceBrush());
            }

            pCD->clrText = pal.crText;
            pCD->clrBtnFace = pal.crSurface;
            pCD->clrBtnHighlight = pal.crHover;
            pCD->clrHighlightHotTrack = pal.crHover;
            pCD->clrTextHighlight = pal.crText;

            bHandled = TRUE;
            return TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET;
        }

        bHandled = FALSE;
        return CDRF_DODEFAULT;
    }
};
