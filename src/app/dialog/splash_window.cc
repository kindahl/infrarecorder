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
#include <base/graph_util.hh>
#include "resource.h"
#include "infrarecorder.hh"
#include "string_table.hh"
#include "lang_util.hh"
#include "dpi_util.hh"
#include "splash_window.hh"

CSplashWindow::CSplashWindow()
{
    m_hTextBkBrush = ::CreateSolidBrush(SPLASHWINDOW_TEXTBKCOLOR);
    m_hFont = NULL;
    m_uDpi = 96;

    // Load the function dynamically.
    HMODULE hUser32 = GetModuleHandle(_T("USER32.DLL"));
    m_pUpdateLayeredWindow = (tUpdateLayeredWindow)GetProcAddress(hUser32,"UpdateLayeredWindow");
}

CSplashWindow::~CSplashWindow()
{
    ::DeleteObject(m_hTextBkBrush);
    if (m_hFont != NULL && m_hFont != AtlGetDefaultGuiFont())
        ::DeleteObject(m_hFont);
}

LRESULT CSplashWindow::OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    m_uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    m_hFont = NDpiUtil::CreateGuiFont(m_uDpi,false,false,8);

    // Load a 32-bit transparent bitmap for Windows 2000 and newer systems.
    if (m_pUpdateLayeredWindow != NULL)
        LoadBitmap();

    SIZE sSplashBitmap = { 0, 0 };
    if (m_SplashBitmap.m_hBitmap != NULL)
        m_SplashBitmap.GetSize(sSplashBitmap);
    SetWindowPos(HWND_TOPMOST,0,0,sSplashBitmap.cx,sSplashBitmap.cy,SWP_NOMOVE);

    CenterWindow(HWND_DESKTOP);

    // For per-pixel alpha transparency the window needs to be layered.
    if (m_pUpdateLayeredWindow != NULL)
        ModifyStyleEx(0,WS_EX_LAYERED);

    return 0;
}

LRESULT CSplashWindow::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    CPaintDC dc(m_hWnd);

    if (m_pUpdateLayeredWindow == NULL)
        return 0;

    RECT rcClient;
    GetClientRect(&rcClient);

    HDC hMemDC = CreateCompatibleDC(dc);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC,m_SplashBitmap);

    DrawText(hMemDC);
    DrawBitmap(dc,hMemDC);

    SelectObject(hMemDC,hOldBitmap);

    ReleaseDC(dc);
    ReleaseDC(hMemDC);

    return 0;
}

void CSplashWindow::DrawBitmap(HDC hScreenDC,HDC hMemDC)
{
    SIZE sSplashBitmap;
    m_SplashBitmap.GetSize(sSplashBitmap);

    // Calculate window dimensions.
    RECT rcWindow;
    GetWindowRect(&rcWindow);

    POINT ptWindowPos;
    ptWindowPos.x = rcWindow.left;
    ptWindowPos.y = rcWindow.top;

    BLENDFUNCTION bfPixelFunction = { AC_SRC_OVER,0,255,AC_SRC_ALPHA };
    POINT ptSource = { 0,0 };

    m_pUpdateLayeredWindow(m_hWnd,hScreenDC,&ptWindowPos,&sSplashBitmap,hMemDC,&ptSource,0,&bfPixelFunction,ULW_ALPHA);
}

void CSplashWindow::DrawText(HDC hDC)
{
    HFONT hOldFont = (HFONT)SelectObject(hDC,m_hFont != NULL ? m_hFont : AtlGetDefaultGuiFont());

    // Calculate the text height.
    SIZE sTextSize;
    GetTextExtentPoint32(hDC,m_InfoText.c_str(),
                         static_cast<int>(m_InfoText.size()),&sTextSize);

    RECT rcText = {
        NDpiUtil::Scale(33,m_uDpi),
        NDpiUtil::Scale(125,m_uDpi),
        NDpiUtil::Scale(280,m_uDpi),
        NDpiUtil::Scale(125,m_uDpi) + sTextSize.cy
    };

    // Do the actual drawing.
    FillRect(hDC,&rcText,m_hTextBkBrush);

    ::SetBkColor(hDC,SPLASHWINDOW_TEXTBKCOLOR);
    ::SetTextColor(hDC,::GetSysColor(COLOR_WINDOWTEXT));

    ::DrawText(hDC,m_InfoText.c_str(),
               static_cast<int>(m_InfoText.size()),&rcText,
               DT_LEFT | DT_END_ELLIPSIS | DT_SINGLELINE);

    SelectObject(hDC,hOldFont);
    
    // Get bitmap information.
    BITMAP bmpInfo;
    m_SplashBitmap.GetBitmap(&bmpInfo);

    // Since the regular GDI functions (with a few exceptions) clear the alpha bit
    // when they are used we need to set it, since we don't want to draw
    // transparent text.
    unsigned char *pDataBits = (unsigned char *)bmpInfo.bmBits;
    if (pDataBits == NULL)
        return;

    int iStart = bmpInfo.bmHeight - rcText.bottom;
    int iEnd = bmpInfo.bmHeight - rcText.top;
    int xStart = rcText.left;
    int xEnd = rcText.right;
    if (iStart < 0) iStart = 0;
    if (iEnd > bmpInfo.bmHeight) iEnd = bmpInfo.bmHeight;
    if (xStart < 0) xStart = 0;
    if (xEnd > bmpInfo.bmWidth) xEnd = bmpInfo.bmWidth;

    for (int y = iStart; y < iEnd; y++)
    {
        unsigned char *pPixel = pDataBits + bmpInfo.bmWidth * 4 * y;

        pPixel += 4 * xStart;

        for (int x = xStart; x < xEnd; x++)
        {
            pPixel[3] = 0xFF;
            pPixel += 4;
        }
    }
}

void CSplashWindow::SetInfoText(const TCHAR *szInfoText)
{
    m_InfoText = szInfoText;

    // Force redraw.
    InvalidateRect(NULL);

    // Process the message queue.
    ProcessMessages();
}

void CSplashWindow::LoadBitmap()
{
    // Load the scaled premultiplied 32-bit bitmap.
    HBITMAP hBitmap = NDpiUtil::CreateScaledDIBFromResource(
        _Module.GetModuleInstance(),IDB_SPLASHBITMAP,1,
        NDpiUtil::Scale(320,m_uDpi),NDpiUtil::Scale(222,m_uDpi),
        false,0,true);
    if (hBitmap != NULL)
        m_SplashBitmap.Attach(hBitmap);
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