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
#include "resource.h"
#include "infrarecorder.hh"
#include "string_table.hh"
#include "lang_util.hh"
#include "dpi_util.hh"
#include "svg_util.hh"
#include "theme_util.hh"
#include "splash_window.hh"

CSplashWindow::CSplashWindow() : m_hTitleFont(NULL),m_hFont(NULL),m_uDpi(96)
{
}

CSplashWindow::~CSplashWindow()
{
    if (m_hTitleFont != NULL && m_hTitleFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hTitleFont);
    if (m_hFont != NULL && m_hFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hFont);
}

LRESULT CSplashWindow::OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    m_uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    m_hTitleFont = NDpiUtil::CreateGuiFont(m_uDpi,true,false,16,_T("Segoe UI"));
    m_hFont = NDpiUtil::CreateGuiFont(m_uDpi,false,false,9,_T("Segoe UI"));

    int iW = NDpiUtil::Scale(340,m_uDpi);
    int iH = NDpiUtil::Scale(140,m_uDpi);
    SetWindowPos(HWND_BOTTOM,0,0,iW,iH,SWP_NOMOVE | SWP_NOACTIVATE);
    CenterWindow(HWND_DESKTOP);
    return 0;
}

LRESULT CSplashWindow::OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return TRUE;
}

LRESULT CSplashWindow::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    CPaintDC dc(m_hWnd);
    RECT rcClient;
    GetClientRect(&rcClient);

    int iW = rcClient.right - rcClient.left;
    int iH = rcClient.bottom - rcClient.top;
    if (iW <= 0 || iH <= 0)
        return 0;

    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    HDC hMemDC = ::CreateCompatibleDC(dc);
    HBITMAP hMemBmp = ::CreateCompatibleBitmap(dc,iW,iH);
    HBITMAP hOldBmp = (HBITMAP)::SelectObject(hMemDC,hMemBmp);

    ::FillRect(hMemDC,&rcClient,bDark ? NThemeUtil::GetSurfaceBrush() : NThemeUtil::GetWindowBgBrush());
    HBRUSH hAccent = ::CreateSolidBrush(pal.crAccent);
    RECT rcBar = { 0, 0, iW, NDpiUtil::Scale(4,m_uDpi) };
    ::FillRect(hMemDC,&rcBar,hAccent);
    ::DeleteObject(hAccent);
    ::FrameRect(hMemDC,&rcClient,NThemeUtil::GetBorderBrush());

    int iLogo = NDpiUtil::Scale(44,m_uDpi);
    int iLX = NDpiUtil::Scale(24,m_uDpi);
    int iLY = NDpiUtil::Scale(26,m_uDpi);
    NSvgUtil::DrawSvgResource(hMemDC,_Module.GetResourceInstance(),IDR_SVG_LOGO,
                              iLX,iLY,iLogo,iLogo,bDark);

    ::SetBkMode(hMemDC,TRANSPARENT);
    HFONT hOldFont = (HFONT)::SelectObject(hMemDC,m_hTitleFont);
    ::SetTextColor(hMemDC,pal.crText);
    RECT rcTitle = { iLX + iLogo + NDpiUtil::Scale(12,m_uDpi), iLY, iW - iLX, iLY + iLogo };
    ::DrawText(hMemDC,_T("InfraRecorder"),-1,&rcTitle,DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hMemDC,m_hFont);
    ::SetTextColor(hMemDC,pal.crTextMuted);
    RECT rcInfo = { iLX, NDpiUtil::Scale(92,m_uDpi), iW - iLX, NDpiUtil::Scale(120,m_uDpi) };
    ::DrawText(hMemDC,m_InfoText.c_str(),static_cast<int>(m_InfoText.size()),&rcInfo,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    ::SelectObject(hMemDC,hOldFont);
    ::BitBlt(dc,0,0,iW,iH,hMemDC,0,0,SRCCOPY);
    ::SelectObject(hMemDC,hOldBmp);
    ::DeleteObject(hMemBmp);
    ::DeleteDC(hMemDC);
    return 0;
}

void CSplashWindow::SetInfoText(const TCHAR *szInfoText)
{
    m_InfoText = szInfoText;
    InvalidateRect(NULL,FALSE);
    ProcessMessages();
}

void CSplashWindow::event_status(ckmmc::DeviceManager::ScanCallback::Status Status)
{
    if (Status == ckmmc::DeviceManager::ScanCallback::ckEVENT_DEV_SCAN)
        SetInfoText(lngGetString(INIT_SCANBUS));
    else if (Status == ckmmc::DeviceManager::ScanCallback::ckEVENT_DEV_CAP)
        SetInfoText(lngGetString(INIT_LOADCAPABILITIES));
}

bool CSplashWindow::event_device(ckmmc::Device::Address &Addr)
{
    return true;
}

void CSplashWindow::SafeCreate()
{
    Create(HWND_DESKTOP,CWindow::rcDefault);
}

void CSplashWindow::SafeDestroy()
{
    DestroyWindow();
}
