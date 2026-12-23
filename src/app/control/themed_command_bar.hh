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

class CThemedCommandBarCtrl : public CCommandBarCtrlImpl<CThemedCommandBarCtrl>
{
public:
    typedef CCommandBarCtrlImpl<CThemedCommandBarCtrl> _baseClass;

    DECLARE_WND_SUPERCLASS(_T("IR_ThemedCommandBar"), GetWndClassName())

    BEGIN_MSG_MAP(CThemedCommandBarCtrl)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        CHAIN_MSG_MAP(_baseClass)
    ALT_MSG_MAP(1)
        NOTIFY_CODE_HANDLER(NM_CUSTOMDRAW, OnParentCustomDraw)
        CHAIN_MSG_MAP_ALT(_baseClass, 1)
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

    LRESULT OnParentCustomDraw(int idCtrl, LPNMHDR pnmh, BOOL &bHandled)
    {
        if (!NThemeUtil::IsDarkMode() || pnmh->hwndFrom != m_hWnd)
            return _baseClass::OnParentCustomDraw(idCtrl, pnmh, bHandled);

        LPNMTBCUSTOMDRAW lpCD = (LPNMTBCUSTOMDRAW)pnmh;
        const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();

        if (lpCD->nmcd.dwDrawStage == CDDS_PREPAINT)
        {
            RECT rc;
            GetClientRect(&rc);
            ::FillRect(lpCD->nmcd.hdc, &rc, NThemeUtil::GetSurfaceBrush());
            bHandled = TRUE;
            return CDRF_NOTIFYITEMDRAW;
        }
        if (lpCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
        {
            HDC hDC = lpCD->nmcd.hdc;
            RECT rc = lpCD->nmcd.rc;
            bool bDisabled = (lpCD->nmcd.uItemState & CDIS_DISABLED) != 0;
            bool bHot = (lpCD->nmcd.uItemState & CDIS_HOT) != 0;
            bool bSel = (lpCD->nmcd.uItemState & CDIS_SELECTED) != 0;

            if (!bDisabled && (bHot || bSel))
            {
                HBRUSH hBr = ::CreateSolidBrush(bSel ? pal.crPressed : pal.crHover);
                ::FillRect(hDC, &rc, hBr);
                ::DeleteObject(hBr);
                lpCD->clrText = pal.crText;
            }
            else
            {
                ::FillRect(hDC, &rc, NThemeUtil::GetSurfaceBrush());
                lpCD->clrText = (bDisabled || !m_bParentActive) ? pal.crTextMuted : pal.crText;
            }

            _ParentCustomDrawHelper(lpCD);
            bHandled = TRUE;
            return CDRF_SKIPDEFAULT;
        }

        return _baseClass::OnParentCustomDraw(idCtrl, pnmh, bHandled);
    }

    void DrawItem(LPDRAWITEMSTRUCT lpDIS)
    {
        if (!NThemeUtil::IsDarkMode())
        {
            _baseClass::DrawItem(lpDIS);
            return;
        }

        _MenuItemData *pmd = (_MenuItemData *)lpDIS->itemData;
        CDCHandle dc = lpDIS->hDC;
        const RECT &rcItem = lpDIS->rcItem;
        const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();

        // Always paint dark menu background
        ::FillRect(dc, &rcItem, NThemeUtil::GetSurfaceAltBrush());

        if (pmd == NULL)
            return;

        if (pmd->fType & MFT_SEPARATOR)
        {
            int y = (rcItem.top + rcItem.bottom) / 2;
            RECT rcLine = { rcItem.left + 6, y, rcItem.right - 6, y + 1 };
            ::FillRect(dc, &rcLine, NThemeUtil::GetBorderBrush());
            return;
        }

        BOOL bDisabled = (lpDIS->itemState & ODS_GRAYED) != 0;
        BOOL bSelected = (lpDIS->itemState & ODS_SELECTED) != 0;
        BOOL bChecked  = (lpDIS->itemState & ODS_CHECKED) != 0;

        if (LOWORD(lpDIS->itemID) == (WORD)-1)
            bSelected = FALSE;

        if (bSelected && !bDisabled)
        {
            HBRUSH hBr = ::CreateSolidBrush(pal.crHover);
            ::FillRect(dc, &rcItem, hBr);
            ::DeleteObject(hBr);
        }

        RECT rcButn = { rcItem.left, rcItem.top, rcItem.left + m_szButton.cx, rcItem.top + m_szButton.cy };
        ::OffsetRect(&rcButn, 0, ((rcItem.bottom - rcItem.top) - (rcButn.bottom - rcButn.top)) / 2);

        int iButton = pmd->iButton;
        if (iButton >= 0 && m_hImageList != NULL)
        {
            SIZE sz = { rcButn.right - rcButn.left - m_szBitmap.cx,
                        rcButn.bottom - rcButn.top - m_szBitmap.cy };
            POINT pt = { rcButn.left + sz.cx / 2, rcButn.top + sz.cy / 2 };

            if (bChecked)
            {
                HBRUSH hBr = ::CreateSolidBrush(pal.crPressed);
                ::FillRect(dc, &rcButn, hBr);
                ::DeleteObject(hBr);
                ::FrameRect(dc, &rcButn, NThemeUtil::GetBorderBrush());
            }

            if (!bDisabled)
                ::ImageList_Draw(m_hImageList, iButton, dc, pt.x, pt.y, ILD_TRANSPARENT);
            else
                ::ImageList_Draw(m_hImageList, iButton, dc, pt.x, pt.y, ILD_TRANSPARENT | ILD_BLEND50);
        }
        else if (bChecked)
        {
            RECT rcChk = rcButn;
            ::InflateRect(&rcChk, -3, -3);
            HBRUSH hBr = ::CreateSolidBrush(pal.crPressed);
            ::FillRect(dc, &rcChk, hBr);
            ::DeleteObject(hBr);
            ::FrameRect(dc, &rcChk, NThemeUtil::GetBorderBrush());

            HPEN hPen = ::CreatePen(PS_SOLID, 2, pal.crAccent);
            HPEN hOldPen = (HPEN)::SelectObject(dc, hPen);
            int cx = (rcChk.left + rcChk.right) / 2;
            int cy = (rcChk.top + rcChk.bottom) / 2;
            ::MoveToEx(dc, cx - 3, cy, NULL);
            ::LineTo(dc, cx - 1, cy + 3);
            ::LineTo(dc, cx + 4, cy - 3);
            ::SelectObject(dc, hOldPen);
            ::DeleteObject(hPen);
        }

        int cxButn = m_szButton.cx;
        RECT rcText = rcItem;
        rcText.left += cxButn + s_kcxGap + s_kcxTextMargin;
        rcText.right -= cxButn;
        dc.SetBkMode(TRANSPARENT);
        COLORREF crText = bDisabled ? pal.crTextMuted : pal.crText;
        DrawMenuText(dc, rcText, pmd->lpstrText, crText);
    }
};
