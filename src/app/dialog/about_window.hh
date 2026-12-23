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

#define ABOUTWINDOW_URL_LEFT   32
#define ABOUTWINDOW_URL_TOP    322
#define ABOUTWINDOW_URL_RIGHT  250
#define ABOUTWINDOW_URL_BOTTOM 350

#ifndef IDC_HAND
#define IDC_HAND MAKEINTRESOURCE(32649)
#endif

class CAboutWindow : public CWindowImpl<CAboutWindow,CWindow,CWinTraits<WS_POPUP | WS_VISIBLE,WS_EX_TOOLWINDOW> >
{
private:
    HFONT m_TitleFont;
    HFONT m_VerFont;
    HFONT m_NormalFont;
    HFONT m_UrlFont;
    UINT m_uDpi;
    bool m_bUrlHover;

    TCHAR m_szVersion[128];
    ckcore::tstring m_szCdrtoolsVersion;

    HWND m_hWndParent;

    void UpdateVersionInfo();
    void ReleaseFonts();
    void CreateFonts(UINT uDpi);
    RECT GetUrlRect() const;

public:
    CAboutWindow();
    ~CAboutWindow();

    BEGIN_MSG_MAP(CAboutWindow)
        MESSAGE_HANDLER(WM_CREATE,OnCreate)
        MESSAGE_HANDLER(WM_ERASEBKGND,OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT,OnPaint)
        MESSAGE_HANDLER(WM_MOUSEMOVE,OnMouseMove)
        MESSAGE_HANDLER(WM_LBUTTONDOWN,OnLButtonDown)
        MESSAGE_HANDLER(WM_KEYDOWN,OnKeyDown)
    END_MSG_MAP()

    LRESULT OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnLButtonDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnKeyDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);

    void CreateAndShow(HWND hWndParent);
};

extern CAboutWindow *g_pAboutWnd;
