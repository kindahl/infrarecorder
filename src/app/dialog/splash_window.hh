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
#include <ckmmc/devicemanager.hh>

class CSplashWindow : public CWindowImpl<CSplashWindow,CWindow,CWinTraits<WS_POPUP | WS_VISIBLE,WS_EX_TOOLWINDOW> >,
    public ckmmc::DeviceManager::ScanCallback
{
private:
    HFONT m_hTitleFont;
    HFONT m_hFont;
    UINT m_uDpi;
    ckcore::tstring m_InfoText;

    void SetInfoText(const TCHAR *szInfoText);

    void event_status(ckmmc::DeviceManager::ScanCallback::Status Status);
    bool event_device(ckmmc::Device::Address &Addr);

public:
    CSplashWindow();
    ~CSplashWindow();

    BEGIN_MSG_MAP(CSplashWindow)
        MESSAGE_HANDLER(WM_CREATE,OnCreate)
        MESSAGE_HANDLER(WM_ERASEBKGND,OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT,OnPaint)
    END_MSG_MAP()

    LRESULT OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);

    void SafeCreate();
    void SafeDestroy();
};
