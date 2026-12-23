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
#include "visual_styles.hh"
#include "resource.h"
#include "dpi_util.hh"
#include "svg_util.hh"
#include "theme_util.hh"
#include "main_view.hh"

CMainView::CMainView() : _baseClass(false),m_uiBorderSize(MAINVIEW_THEMEDBORDER_SIZE),
    m_uDpi(96),m_hHintFont(NULL),
    m_bHintBar(false),m_HintType(HT_INFORMATION),
    m_ButtonState(BS_NORMAL),
    m_hIconImageList(NULL),m_hCloseImageList(NULL)
{
    RebuildImageLists(96);
}

CMainView::~CMainView()
{
    if (m_hIconImageList != NULL)
        ImageList_Destroy(m_hIconImageList);

    if (m_hCloseImageList != NULL)
        ImageList_Destroy(m_hCloseImageList);

    if (m_hHintFont != NULL && m_hHintFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hHintFont);
}

void CMainView::RebuildImageLists(UINT uDpi)
{
    int iIconSize = NDpiUtil::Scale(16,uDpi);

    if (m_hIconImageList != NULL)
    {
        ImageList_Destroy(m_hIconImageList);
        m_hIconImageList = NULL;
    }

    m_hIconImageList = ImageList_Create(iIconSize,iIconSize,ILC_COLOR32,0,4);
    HICON hIcon;
    hIcon = NDpiUtil::LoadScaledIcon(NULL,IDI_INFORMATION,iIconSize);
    if (hIcon) { ImageList_AddIcon(m_hIconImageList,hIcon); ::DestroyIcon(hIcon); }
    hIcon = NDpiUtil::LoadScaledIcon(NULL,IDI_WARNING,iIconSize);
    if (hIcon) { ImageList_AddIcon(m_hIconImageList,hIcon); ::DestroyIcon(hIcon); }
    hIcon = NDpiUtil::LoadScaledIcon(NULL,IDI_ERROR,iIconSize);
    if (hIcon) { ImageList_AddIcon(m_hIconImageList,hIcon); ::DestroyIcon(hIcon); }
    hIcon = NDpiUtil::LoadScaledIcon(NULL,IDI_WINLOGO,iIconSize);
    if (hIcon) { ImageList_AddIcon(m_hIconImageList,hIcon); ::DestroyIcon(hIcon); }

    if (m_hCloseImageList != NULL)
    {
        ImageList_Destroy(m_hCloseImageList);
        m_hCloseImageList = NULL;
    }

    static const UINT kCloseIds[4] = {
        IDR_SVG_CLOSE_0, IDR_SVG_CLOSE_1, IDR_SVG_CLOSE_2, IDR_SVG_CLOSE_3
    };
    m_hCloseImageList = NSvgUtil::CreateImageListFromSvgResources(
        _Module.GetResourceInstance(),kCloseIds,4,
        iIconSize,iIconSize,NThemeUtil::IsDarkMode());
}

void CMainView::UpdateDpi(UINT uDpi)
{
    m_uDpi = uDpi > 0 ? uDpi : 96;
    m_uiBorderSize = NDpiUtil::Scale(
        g_VisualStyles.IsThemeActive() ? MAINVIEW_THEMEDBORDER_SIZE : MAINVIEW_NORMALBORDER_SIZE,
        m_uDpi);

    if (m_hHintFont != NULL && m_hHintFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hHintFont);
    m_hHintFont = NDpiUtil::CreateGuiFont(m_uDpi);

    RebuildImageLists(m_uDpi);

    if (IsWindow())
    {
        SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE | SWP_FRAMECHANGED);
        Invalidate(TRUE);
    }
}

LRESULT CMainView::OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    UpdateDpi(NDpiUtil::GetWindowDpi(m_hWnd));
    return 0;
}

LRESULT CMainView::OnNCCalcSize(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    RECT *pRect = (RECT *)lParam;

    // Contract all size of the rectangle except for the bottom. The reason for
    // this is that the space meter and this view is separated by a splitter.
    pRect->left += m_uiBorderSize;
    pRect->right -= m_uiBorderSize;
    pRect->top += m_uiBorderSize;

    // Let the default window proc adjust the rect further since there might be
    // a scrollbar visible.
    //DefWindowProc(uMsg,wParam,lParam);

    if (m_bHintBar)
        pRect->top += NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);

    return 0;
}

LRESULT CMainView::OnNCPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    RECT rcClient;

    // Get the window rect and convert it's origin to 0,0 instead of the top
    // left of the screen.
    GetWindowRect(&rcClient);

    HDC hDC = GetWindowDC();

        rcClient.bottom -= rcClient.top;
        rcClient.top = 0;
        rcClient.right -= rcClient.left;
        rcClient.left = 0;
    
        int iHintBarSize = NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);

        // Since FillRect is used, the center needs to be excluded.
        // Otherwise there will be some flicker and drawing issues.
        ExcludeClipRect(hDC,rcClient.left + m_uiBorderSize,
            rcClient.top + m_uiBorderSize + (m_bHintBar ? iHintBarSize : 0),
            rcClient.right - m_uiBorderSize,
            rcClient.bottom);
        FillRect(hDC,&rcClient,NThemeUtil::IsDarkMode() ? NThemeUtil::GetSurfaceBrush() : GetSysColorBrush(COLOR_BTNFACE));

        if (m_bHintBar)
        {
            RECT rcHintBar = rcClient;
            rcHintBar.bottom = rcHintBar.top + iHintBarSize;

            DrawHintBar(hDC,rcHintBar);
        }

    ReleaseDC(hDC);

    bHandled = false;
    return 0;
}

LRESULT CMainView::OnNCMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the hint bar is visible.
    if (!m_bHintBar)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcWindow;
    GetWindowRect(&rcWindow);

    int iHintBarSize = NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);
    int iIconSize = NDpiUtil::Scale(16,m_uDpi);
    int iPad = (iHintBarSize - iIconSize) / 2;

    RECT rcHintBar = rcWindow;
    rcHintBar.bottom = rcHintBar.top + iHintBarSize;

    rcButton.top = rcHintBar.top + iPad;
    rcButton.right = rcHintBar.right - iPad;
    rcButton.bottom = rcButton.top + iIconSize;
    rcButton.left = rcButton.right - iIconSize;

    eButtonState NewState;
    if (::PtInRect(&rcButton,ptMouse))
    {
        if (m_ButtonState != BS_DOWN)
            NewState = BS_HOVER;
        else
            NewState = BS_DOWN;
    }
    else
    {
        NewState = BS_NORMAL;
    }

    if (NewState != m_ButtonState)
    {
        m_ButtonState = NewState;
        InvalidateRect(&rcButton);

        SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                     SWP_DRAWFRAME);
    }

    return 0;
}

LRESULT CMainView::OnNCMouseDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the hint bar is visible.
    if (!m_bHintBar)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcWindow;
    GetWindowRect(&rcWindow);

    int iHintBarSize = NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);
    int iIconSize = NDpiUtil::Scale(16,m_uDpi);
    int iPad = (iHintBarSize - iIconSize) / 2;

    RECT rcHintBar = rcWindow;
    rcHintBar.bottom = rcHintBar.top + iHintBarSize;

    rcButton.top = rcHintBar.top + iPad;
    rcButton.right = rcHintBar.right - iPad;
    rcButton.bottom = rcButton.top + iIconSize;
    rcButton.left = rcButton.right - iIconSize;

    if (::PtInRect(&rcButton,ptMouse))
    {
        m_ButtonState = BS_DOWN;
        InvalidateRect(&rcButton);

        SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                     SWP_DRAWFRAME);
    }

    return 0;
}

LRESULT CMainView::OnNCMouseUp(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the hint bar is visible.
    if (!m_bHintBar)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcWindow;
    GetWindowRect(&rcWindow);

    int iHintBarSize = NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);
    int iIconSize = NDpiUtil::Scale(16,m_uDpi);
    int iPad = (iHintBarSize - iIconSize) / 2;

    RECT rcHintBar = rcWindow;
    rcHintBar.bottom = rcHintBar.top + iHintBarSize;

    rcButton.top = rcHintBar.top + iPad;
    rcButton.right = rcHintBar.right - iPad;
    rcButton.bottom = rcButton.top + iIconSize;
    rcButton.left = rcButton.right - iIconSize;

    if (::PtInRect(&rcButton,ptMouse))
    {
        if (m_ButtonState == BS_DOWN)
            HideHintMsg();

        m_ButtonState = BS_HOVER;
        InvalidateRect(&rcButton);

        SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                     SWP_DRAWFRAME);
    }
    else
    {
        m_ButtonState = BS_NORMAL;
        InvalidateRect(&rcButton);

        SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                     SWP_DRAWFRAME);
    }

    return 0;
}

LRESULT CMainView::OnNCHitTest(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return HTBORDER;
}

void CMainView::DrawHintBar(HDC hDC,RECT &rcHintBar)
{
    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    // Draw the background.
    if (bDark)
        FillRect(hDC,&rcHintBar,NThemeUtil::GetSurfaceAltBrush());
    else
        FillRect(hDC,&rcHintBar,GetSysColorBrush(COLOR_INFOBK));

    // Draw background highlight.
    RECT rcHighlight = rcHintBar;
    rcHighlight.bottom = rcHighlight.top + 1;
    FillRect(hDC,&rcHighlight,bDark ? NThemeUtil::GetBorderBrush() : GetSysColorBrush(COLOR_WINDOW));

    rcHighlight.bottom = rcHintBar.bottom;
    rcHighlight.right = rcHighlight.left + 1;
    FillRect(hDC,&rcHighlight,bDark ? NThemeUtil::GetBorderBrush() : GetSysColorBrush(COLOR_WINDOW));

    // Draw background shadow.
    RECT rcShadow = rcHintBar;
    rcShadow.top = rcShadow.bottom - 1;
    FillRect(hDC,&rcShadow,bDark ? NThemeUtil::GetBorderBrush() : GetSysColorBrush(COLOR_3DLIGHT));

    rcShadow.top = rcHintBar.top;
    rcShadow.left = rcShadow.right - 1;
    FillRect(hDC,&rcShadow,bDark ? NThemeUtil::GetBorderBrush() : GetSysColorBrush(COLOR_3DLIGHT));

    int iHintBarSize = NDpiUtil::Scale(MAINVIEW_HINTBAR_SIZE,m_uDpi);
    int iIconSize = NDpiUtil::Scale(16,m_uDpi);
    int iPad = (iHintBarSize - iIconSize) / 2;

    // Draw icon.
    ImageList_Draw(m_hIconImageList,static_cast<int>(m_HintType),hDC,
                   iPad,iPad,ILD_TRANSPARENT);

    // Draw the close button.
    ImageList_Draw(m_hCloseImageList,static_cast<int>(m_ButtonState),hDC,
            rcHintBar.right - iPad - iIconSize,
            iPad,ILD_TRANSPARENT);

    // Draw text.
    RECT rcText;
    rcText.left = rcHintBar.left + iIconSize + iPad * 2;
    rcText.right = rcHintBar.right - iIconSize - iPad * 2;
    rcText.top = rcHintBar.top;
    rcText.bottom = rcHintBar.bottom;

    SetBkColor(hDC,bDark ? pal.crSurfaceAlt : GetSysColor(COLOR_INFOBK));
    SetTextColor(hDC,bDark ? pal.crText : GetSysColor(COLOR_INFOTEXT));

    HFONT hOldFont = (HFONT)SelectObject(hDC,m_hHintFont != NULL ? m_hHintFont : AtlGetDefaultGuiFont());

    DrawText(hDC,m_HintMsg.c_str(),static_cast<int>(m_HintMsg.size()),&rcText,
             DT_LEFT | DT_END_ELLIPSIS | DT_SINGLELINE | DT_VCENTER);

    if (hOldFont != NULL)
        SelectObject(hDC,hOldFont);
}

void CMainView::ShowHintMsg(eHintType HintType,const TCHAR *szHintMsg)
{
    m_bHintBar = true;

    m_HintType = HintType;
    m_HintMsg = szHintMsg;

    m_ButtonState = BS_NORMAL;

    SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                 SWP_FRAMECHANGED);

    PlaySound(_T("SystemNotification"),0,SND_ASYNC | SND_ALIAS | SND_NOWAIT);
}

void CMainView::HideHintMsg()
{
    m_bHintBar = false;

    SetWindowPos(NULL,0,0,0,0,SWP_NOOWNERZORDER | SWP_NOSIZE | SWP_NOMOVE |
                 SWP_FRAMECHANGED);
}
