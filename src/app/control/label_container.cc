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
#include "label_container.hh"
#include <base/graph_util.hh>
#include "ctrl_messages.hh"
#include "version.hh"
#include "visual_styles.hh"
#include "resource.h"
#include "ctrl_messages.hh"
#include "dpi_util.hh"
#include "svg_util.hh"
#include "theme_util.hh"

CLabelContainer::CLabelContainer(bool bClosable)
{
    m_iHeaderHeight = 0;

    m_hBorderBrush = ::CreateSolidBrush(LABELCONTAINER_COLOR_BORDER);
    m_szLabelText[0] = '\0';

    m_hWndCustomDraw = NULL;
    m_iControlID = -1;

    // Button releated.
    m_bClosable = bClosable;
    m_uDpi = 96;
    m_hFont = NULL;
    m_hBoldFont = NULL;
    m_hCloseImageList = NULL;
    m_hWndCloseHost = NULL;
    if (m_bClosable)
        InitializeImageList(m_uDpi);

    m_iButtonState = PANE_BUTTON_NORMAL;
    m_bButtonDown = false;
}

CLabelContainer::~CLabelContainer()
{
    if (m_hBorderBrush != NULL)
        ::DeleteObject(m_hBorderBrush);

    // Destroy the image list.
    if (m_hCloseImageList != NULL)
        ImageList_Destroy(m_hCloseImageList);

    if (m_hFont != NULL && m_hFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hFont);

    if (m_hBoldFont != NULL && m_hBoldFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hBoldFont);
}

void CLabelContainer::InitializeImageList(UINT uDpi)
{
    if (m_hCloseImageList != NULL)
    {
        ImageList_Destroy(m_hCloseImageList);
        m_hCloseImageList = NULL;
    }

    int iBtn = NDpiUtil::Scale(16,uDpi);
    static const UINT kCloseIds[4] = {
        IDR_SVG_CLOSE_0, IDR_SVG_CLOSE_1, IDR_SVG_CLOSE_2, IDR_SVG_CLOSE_3
    };
    m_hCloseImageList = NSvgUtil::CreateImageListFromSvgResources(
        _Module.GetResourceInstance(),kCloseIds,4,
        iBtn,iBtn,NThemeUtil::IsDarkMode());
}

void CLabelContainer::UpdateDpi(UINT uDpi)
{
    m_uDpi = uDpi > 0 ? uDpi : 96;

    if (m_hFont != NULL && m_hFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hFont);
    if (m_hBoldFont != NULL && m_hBoldFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hBoldFont);

    m_hFont = NDpiUtil::CreateGuiFont(m_uDpi,false);
    m_hBoldFont = NDpiUtil::CreateGuiFont(m_uDpi,true);

    if (m_bClosable)
        InitializeImageList(m_uDpi);

    if (IsWindow())
        Invalidate(TRUE);
}

LRESULT CLabelContainer::OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    UpdateDpi(NDpiUtil::GetWindowDpi(m_hWnd));
    return 0;
}

void CLabelContainer::SetCustomDrawHandler(HWND hWndCustomDraw,int iID)
{
    m_hWndCustomDraw = hWndCustomDraw;
    m_iControlID = iID;
}

void CLabelContainer::SetClient(HWND hWndClient)
{
    m_ClientWindow = hWndClient;

    UpdateLayout();
}

void CLabelContainer::SetCloseHost(HWND hWndCloseHost)
{
    m_hWndCloseHost = hWndCloseHost;
}

void CLabelContainer::UpdateLayout()
{
    RECT rcClient;
    GetClientRect(&rcClient);

    UpdateLayout(rcClient.right,rcClient.bottom);
}

void CLabelContainer::UpdateLayout(int iWidth,int iHeight)
{
    RECT rcHeader = { 0,0,iWidth,m_iHeaderHeight };

    if (m_ClientWindow.m_hWnd != NULL)
        m_ClientWindow.SetWindowPos(NULL,0,m_iHeaderHeight,iWidth,iHeight - m_iHeaderHeight,SWP_NOZORDER);
    else
        rcHeader.bottom = iHeight;

    InvalidateRect(&rcHeader);
}

LRESULT CLabelContainer::OnSize(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    UpdateLayout(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam));
    return 0;
}

LRESULT CLabelContainer::OnSetFocus(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    if (m_ClientWindow.m_hWnd != NULL)
        m_ClientWindow.SetFocus();

    return 0;
}

LRESULT CLabelContainer::OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return TRUE;
}

LRESULT CLabelContainer::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    RECT rcHeader;
    GetClientRect(&rcHeader);

    rcHeader.bottom = rcHeader.top + m_iHeaderHeight;

    if (wParam != NULL)
    {
        HDC hDC = (HDC)wParam;

        DrawBackground(hDC,&rcHeader);
        DrawText(hDC,&rcHeader);
        DrawButton(hDC,&rcHeader);

        ReleaseDC(hDC);
    }
    else
    {
        CPaintDC dc(m_hWnd);

        DrawBackground(dc.m_hDC,&rcHeader);
        DrawText(dc.m_hDC,&rcHeader);
        DrawButton(dc.m_hDC,&rcHeader);

        ReleaseDC(dc);
    }

    return 0;
}

LRESULT CLabelContainer::OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the panel is closable.
    if (m_hCloseImageList == NULL)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcClient;
    GetClientRect(&rcClient);

    int iBtn = NDpiUtil::Scale(16,m_uDpi);
    rcButton.top = rcClient.top + NDpiUtil::Scale(LABELCONTAINER_BUTTON_TOPSPACING,m_uDpi);
    rcButton.right = rcClient.right - NDpiUtil::Scale(LABELCONTAINER_BUTTON_RIGHTSPACING,m_uDpi);
    rcButton.bottom = rcButton.top + iBtn;
    rcButton.left = rcButton.right - iBtn;

    int iNewState;
    if (::PtInRect(&rcButton,ptMouse))
    {
        SetCapture();
        if (m_iButtonState != PANE_BUTTON_DOWN)
            iNewState = PANE_BUTTON_HOVER;
        else
            iNewState = PANE_BUTTON_DOWN;
    }
    else
    {
        ReleaseCapture();
        iNewState = PANE_BUTTON_NORMAL;
    }

    if (iNewState != m_iButtonState)
    {
        m_iButtonState = iNewState;
        InvalidateRect(&rcButton);
    }

    return 0;
}

LRESULT CLabelContainer::OnMouseDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the panel is closable.
    if (m_hCloseImageList == NULL)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcClient;
    GetClientRect(&rcClient);

    int iBtn = NDpiUtil::Scale(16,m_uDpi);
    rcButton.top = rcClient.top + NDpiUtil::Scale(LABELCONTAINER_BUTTON_TOPSPACING,m_uDpi);
    rcButton.right = rcClient.right - NDpiUtil::Scale(LABELCONTAINER_BUTTON_RIGHTSPACING,m_uDpi);
    rcButton.bottom = rcButton.top + iBtn;
    rcButton.left = rcButton.right - iBtn;

    if (::PtInRect(&rcButton,ptMouse))
    {
        m_iButtonState = PANE_BUTTON_DOWN;
        InvalidateRect(&rcButton);
    }

    return 0;
}

LRESULT CLabelContainer::OnMouseUp(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    // Only deal with this event if the panel is closable.
    if (m_hCloseImageList == NULL)
        return 0;

    POINT ptMouse = { GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam) };

    RECT rcButton,rcClient;
    GetClientRect(&rcClient);

    int iBtn = NDpiUtil::Scale(16,m_uDpi);
    rcButton.top = rcClient.top + NDpiUtil::Scale(LABELCONTAINER_BUTTON_TOPSPACING,m_uDpi);
    rcButton.right = rcClient.right - NDpiUtil::Scale(LABELCONTAINER_BUTTON_RIGHTSPACING,m_uDpi);
    rcButton.bottom = rcButton.top + iBtn;
    rcButton.left = rcButton.right - iBtn;

    if (::PtInRect(&rcButton,ptMouse))
    {
        if (m_iButtonState == PANE_BUTTON_DOWN && m_hWndCloseHost != NULL)
            ::PostMessage(m_hWndCloseHost,WM_LABELCONTAINER_CLOSE,0,0);

        m_iButtonState = PANE_BUTTON_HOVER;
        InvalidateRect(&rcButton);
    }
    else
    {
        m_iButtonState = PANE_BUTTON_NORMAL;
        InvalidateRect(&rcButton);
    }

    return 0;
}

LRESULT CLabelContainer::OnCustomDraw(int idCtrl,LPNMHDR pnmh,BOOL &bHandled)
{
    if (m_hWndCustomDraw != NULL && idCtrl == m_iControlID)
        return ::SendMessage(m_hWndCustomDraw,WM_CONTROLCUSTOMDRAW,0,(LPARAM)pnmh);
        
    bHandled = false;
    return CDRF_DODEFAULT;
}

void CLabelContainer::DrawText(CDCHandle dc,RECT *pHeaderRect)
{
    HFONT hOldFont = NULL;

    if (NThemeUtil::IsDarkMode())
    {
        hOldFont = (HFONT)SelectObject(dc,m_hBoldFont != NULL ? m_hBoldFont : AtlGetDefaultGuiFont());
        ::SetBkMode(dc,TRANSPARENT);
        ::SetTextColor(dc,NThemeUtil::GetPalette().crText);
    }
    else if (g_WinVer.m_ulMajorVersion == MAJOR_WINVISTA &&
        g_WinVer.m_ulMinorVersion == MINOR_WINVISTA &&
        g_VisualStyles.IsThemeActive())
    {
        hOldFont = (HFONT)SelectObject(dc,m_hFont != NULL ? m_hFont : AtlGetDefaultGuiFont());

        ::SetBkMode(dc,TRANSPARENT);
        ::SetTextColor(dc,RGB(139,139,139));
    }
    else
    {
        hOldFont = (HFONT)SelectObject(dc,m_hBoldFont != NULL ? m_hBoldFont : AtlGetDefaultGuiFont());

        ::SetBkMode(dc,TRANSPARENT);
        ::SetTextColor(dc,::GetSysColor(COLOR_BTNFACE));
    }

    int iBottomBorder = NDpiUtil::Scale(LABELCONTAINER_BOTTOMBORDER_HEIGHT,m_uDpi);
    RECT rcText;
    rcText.left = pHeaderRect->left + NDpiUtil::Scale(3,m_uDpi);
    rcText.right = pHeaderRect->right;
    rcText.top = pHeaderRect->top;
    rcText.bottom = pHeaderRect->bottom - iBottomBorder;

    ::DrawText(dc,m_szLabelText,lstrlen(m_szLabelText),&rcText,
        DT_LEFT | DT_END_ELLIPSIS | DT_SINGLELINE | DT_VCENTER);

    if (hOldFont != NULL)
        SelectObject(dc,hOldFont);
}

void CLabelContainer::DrawBackground(CDCHandle dc,RECT *pHeaderRect)
{
    int iBottomBorder = NDpiUtil::Scale(LABELCONTAINER_BOTTOMBORDER_HEIGHT,m_uDpi);
    int iBorder = NDpiUtil::Scale(LABELCONTAINER_BORDER_HEIGHT,m_uDpi);
    RECT rcMisc;
    rcMisc.left = pHeaderRect->left;
    rcMisc.right = pHeaderRect->right;

    // Bottom border.
    rcMisc.top = pHeaderRect->bottom - iBottomBorder;
    rcMisc.bottom = pHeaderRect->bottom;
    if (NThemeUtil::IsDarkMode())
    {
        FillRect(dc,&rcMisc,NThemeUtil::GetSurfaceBrush());
        rcMisc.top = pHeaderRect->top;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder;
        FillRect(dc,&rcMisc,NThemeUtil::GetSurfaceAltBrush());
        RECT rcLine = { pHeaderRect->left, pHeaderRect->bottom - iBottomBorder - 1, pHeaderRect->right, pHeaderRect->bottom - iBottomBorder };
        FillRect(dc,&rcLine,NThemeUtil::GetBorderBrush());
        return;
    }
    FillRect(dc,&rcMisc,GetSysColorBrush(COLOR_BTNFACE));

    if (g_WinVer.m_ulMajorVersion == MAJOR_WINVISTA &&
        g_WinVer.m_ulMinorVersion == MINOR_WINVISTA &&
        g_VisualStyles.IsThemeActive())
    {
        // Gradient background.
        rcMisc.top = pHeaderRect->top;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder;
        DrawHorGradientRect(dc.m_hDC,&rcMisc,LABELCONTAINER_COLOR_BACKGROUNDVISTA,GetSysColor(COLOR_BTNFACE));
    }
    else if (true)
    {
        // Gradient background.
        rcMisc.top = pHeaderRect->top;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder;
        DrawHorGradientRect(dc.m_hDC,&rcMisc,LABELCONTAINER_COLOR_BACKGROUNDALT,GetSysColor(COLOR_BTNFACE));
    }
    else
    {
        // Gradient background.
        rcMisc.left = iBorder;
        rcMisc.top = pHeaderRect->top + iBorder;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder - iBorder;
        DrawHorGradientRect(dc.m_hDC,&rcMisc,LABELCONTAINER_COLOR_BACKGROUND,GetSysColor(COLOR_BTNFACE));

        // Border lines.
        rcMisc.left = pHeaderRect->left;

        rcMisc.top = pHeaderRect->top;
        rcMisc.bottom = pHeaderRect->top + iBorder;
        DrawHorGradientRect(dc.m_hDC,&rcMisc,LABELCONTAINER_COLOR_BORDER,GetSysColor(COLOR_BTNFACE));

        rcMisc.top = pHeaderRect->bottom - iBorder - iBottomBorder;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder;
        DrawHorGradientRect(dc.m_hDC,&rcMisc,LABELCONTAINER_COLOR_BORDER,GetSysColor(COLOR_BTNFACE));

        rcMisc.top = pHeaderRect->top;
        rcMisc.bottom = pHeaderRect->bottom - iBottomBorder;
        rcMisc.right = pHeaderRect->left + iBorder;
        FillRect(dc,&rcMisc,m_hBorderBrush);
    }
}

void CLabelContainer::DrawButton(CDCHandle dc,RECT *pHeaderRect)
{
    if (m_hCloseImageList != NULL)
    {
        int iBtn = NDpiUtil::Scale(16,m_uDpi);
        ImageList_Draw(m_hCloseImageList,m_iButtonState,dc,
            pHeaderRect->right - iBtn - NDpiUtil::Scale(LABELCONTAINER_BUTTON_RIGHTSPACING,m_uDpi),
            NDpiUtil::Scale(LABELCONTAINER_BUTTON_TOPSPACING,m_uDpi),ILD_TRANSPARENT);
    }
}

void CLabelContainer::SetHeaderHeight(int iHeight)
{
    m_iHeaderHeight = iHeight;
}

void CLabelContainer::SetLabelText(const TCHAR *szText)
{
    lstrcpy(m_szLabelText,szText);
}
