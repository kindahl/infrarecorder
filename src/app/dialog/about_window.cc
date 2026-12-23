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
#include <ckcore/crcstream.hh>
#include <ckcore/filestream.hh>
#include <base/string_util.hh>
#include "resource.h"
#include "settings.hh"
#include "infrarecorder.hh"
#include "version.hh"
#include "core.hh"
#include "dpi_util.hh"
#include "svg_util.hh"
#include "theme_util.hh"
#include "about_window.hh"

#define ABOUT_YEARS _T("2006-2012")

typedef struct
{
    ckcore::tuint32 uiChecksum;
    const TCHAR *szVersion;
} tCdrtoolsChecksumVer;

static size_t g_CdrtoolsChecksumVerCount = 1;
static tCdrtoolsChecksumVer g_CdrtoolsChecksumVer[1] =
{
    { 0xd47a1004,_T("2.01.01.a61") }
};

CAboutWindow::CAboutWindow() :
    m_TitleFont(NULL),m_VerFont(NULL),m_NormalFont(NULL),m_UrlFont(NULL),
    m_uDpi(96),m_bUrlHover(false),m_hWndParent(NULL)
{
    m_szVersion[0] = _T('\0');
}

CAboutWindow::~CAboutWindow()
{
    ReleaseFonts();
}

void CAboutWindow::ReleaseFonts()
{
    if (m_TitleFont != NULL && m_TitleFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_TitleFont);
    if (m_VerFont != NULL && m_VerFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_VerFont);
    if (m_NormalFont != NULL && m_NormalFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_NormalFont);
    if (m_UrlFont != NULL && m_UrlFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_UrlFont);
    m_TitleFont = m_VerFont = m_NormalFont = m_UrlFont = NULL;
}

void CAboutWindow::CreateFonts(UINT uDpi)
{
    ReleaseFonts();
    m_TitleFont  = NDpiUtil::CreateGuiFont(uDpi,true,false,20,_T("Segoe UI"));
    m_VerFont    = NDpiUtil::CreateGuiFont(uDpi,true,false,9,_T("Segoe UI"));
    m_NormalFont = NDpiUtil::CreateGuiFont(uDpi,false,false,9,_T("Segoe UI"));
    m_UrlFont    = NDpiUtil::CreateGuiFont(uDpi,false,true,9,_T("Segoe UI"));
}

RECT CAboutWindow::GetUrlRect() const
{
    RECT rc = {
        NDpiUtil::Scale(ABOUTWINDOW_URL_LEFT,m_uDpi),
        NDpiUtil::Scale(ABOUTWINDOW_URL_TOP,m_uDpi),
        NDpiUtil::Scale(ABOUTWINDOW_URL_RIGHT,m_uDpi),
        NDpiUtil::Scale(ABOUTWINDOW_URL_BOTTOM,m_uDpi)
    };
    return rc;
}

void CAboutWindow::UpdateVersionInfo()
{
    TCHAR szFileName[MAX_PATH];
    GetModuleFileName(NULL,szFileName,MAX_PATH - 1);

    unsigned long ulDummy;
    unsigned long ulDataSize = GetFileVersionInfoSize(szFileName,&ulDummy);

    if (ulDataSize != 0)
    {
        unsigned char *pBlock = new unsigned char[ulDataSize];

        struct LANGANDCODEPAGE
        {
            unsigned short usLanguage;
            unsigned short usCodePage;
        } *pTranslate;

        if (GetFileVersionInfo(szFileName,NULL,ulDataSize,pBlock) > 0)
        {
            VerQueryValue(pBlock,_T("\\VarFileInfo\\Translation"),
                (LPVOID *)&pTranslate,(unsigned int *)&ulDummy);

            lsprintf(m_szVersion,_T("\\StringFileInfo\\%04x%04x\\FileVersion"),
                     pTranslate[0].usLanguage,pTranslate[0].usCodePage);

            unsigned char *pBuffer;
            VerQueryValue(pBlock,m_szVersion,(LPVOID *)&pBuffer,(unsigned int *)&ulDataSize);

#ifdef _M_IA64
            const TCHAR *szArcStr = _T("IA64");
#elif defined _M_X64
            const TCHAR *szArcStr = _T("x64");
#else
            const TCHAR *szArcStr = _T("x86");
#endif

#ifdef PORTABLE
            lsprintf(m_szVersion,_T("Version %s portable (unicode, %s)"),
                (TCHAR *)pBuffer,szArcStr);
#else
            lsprintf(m_szVersion,_T("Version %s (unicode, %s)"),
                (TCHAR *)pBuffer,szArcStr);
#endif
        }

        delete [] pBlock;
    }

    m_szCdrtoolsVersion = _T("Installed version: Unknown");

    ckcore::Path CdrecordPath = g_GlobalSettings.m_szCDRToolsPath;
    CdrecordPath += _T(CORE_WRITEAPP);

    ckcore::FileInStream CdrecordStream(CdrecordPath);
    if (!CdrecordStream.open())
        return;

    ckcore::CrcStream CrcStream(ckcore::CrcStream::ckCRC_32);
    if (!ckcore::stream::copy(CdrecordStream,CrcStream))
        return;

    for (size_t i = 0; i < g_CdrtoolsChecksumVerCount; i++)
    {
        if (g_CdrtoolsChecksumVer[i].uiChecksum == CrcStream.checksum())
        {
            m_szCdrtoolsVersion  = _T("Installed version: ");
            m_szCdrtoolsVersion += g_CdrtoolsChecksumVer[i].szVersion;
            m_szCdrtoolsVersion += _T(" (officially supported)");
            break;
        }
    }
}

LRESULT CAboutWindow::OnCreate(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    m_uDpi = NDpiUtil::GetWindowDpi(m_hWndParent != NULL ? m_hWndParent : m_hWnd);
    CreateFonts(m_uDpi);

    int iW = NDpiUtil::Scale(430,m_uDpi);
    int iH = NDpiUtil::Scale(372,m_uDpi);
    SetWindowPos(HWND_TOP,0,0,iW,iH,SWP_NOMOVE | SWP_NOACTIVATE);

    if (m_hWndParent != NULL && ::IsWindow(m_hWndParent))
        CenterWindow(m_hWndParent);
    else
        CenterWindow(HWND_DESKTOP);

    return 0;
}

LRESULT CAboutWindow::OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return TRUE;
}

LRESULT CAboutWindow::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    CPaintDC dc(m_hWnd);
    RECT rcClient;
    GetClientRect(&rcClient);

    int iW = rcClient.right - rcClient.left;
    int iH = rcClient.bottom - rcClient.top;
    if (iW <= 0 || iH <= 0)
        return 0;

    HDC hMemDC = ::CreateCompatibleDC(dc);
    HBITMAP hMemBmp = ::CreateCompatibleBitmap(dc,iW,iH);
    HBITMAP hOldBmp = (HBITMAP)::SelectObject(hMemDC,hMemBmp);

    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    // Card background + accent top bar + 1px border
    ::FillRect(hMemDC,&rcClient,bDark ? NThemeUtil::GetSurfaceBrush() : NThemeUtil::GetWindowBgBrush());
    HBRUSH hAccent = ::CreateSolidBrush(pal.crAccent);
    RECT rcBar = { 0, 0, iW, NDpiUtil::Scale(4,m_uDpi) };
    ::FillRect(hMemDC,&rcBar,hAccent);
    ::DeleteObject(hAccent);
    ::FrameRect(hMemDC,&rcClient,NThemeUtil::GetBorderBrush());

    // Header: SVG Logo + InfraRecorder heading
    int iLogo = NDpiUtil::Scale(48,m_uDpi);
    int iPadL = NDpiUtil::Scale(32,m_uDpi);
    int iPadR = NDpiUtil::Scale(28,m_uDpi);
    int iLogoY = NDpiUtil::Scale(26,m_uDpi);
    NSvgUtil::DrawSvgResource(hMemDC,_Module.GetResourceInstance(),IDR_SVG_LOGO,
                              iPadL,iLogoY,iLogo,iLogo,bDark);

    ::SetBkMode(hMemDC,TRANSPARENT);
    HFONT hOldFont = (HFONT)::SelectObject(hMemDC,m_TitleFont);
    ::SetTextColor(hMemDC,pal.crText);
    RECT rcTitle = { iPadL + iLogo + NDpiUtil::Scale(14,m_uDpi), iLogoY, iW - iPadR, iLogoY + iLogo };
    ::DrawText(hMemDC,_T("InfraRecorder"),-1,&rcTitle,DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Subtle divider below header
    RECT rcDiv = { iPadL, NDpiUtil::Scale(90,m_uDpi), iW - iPadR, NDpiUtil::Scale(91,m_uDpi) };
    ::FillRect(hMemDC,&rcDiv,NThemeUtil::GetBorderBrush());

    // Body text
    ::SelectObject(hMemDC,m_VerFont);
    ::SetTextColor(hMemDC,pal.crText);
    RECT rcVer = { iPadL, NDpiUtil::Scale(106,m_uDpi), iW - iPadR, NDpiUtil::Scale(132,m_uDpi) };
    ::DrawText(hMemDC,m_szVersion,-1,&rcVer,DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    ::SelectObject(hMemDC,m_NormalFont);
    ::SetTextColor(hMemDC,pal.crText);

    RECT rcCopy = { iPadL, NDpiUtil::Scale(136,m_uDpi), iW - iPadR, NDpiUtil::Scale(160,m_uDpi) };
    ::DrawText(hMemDC,_T("Copyright \u00A9 ") ABOUT_YEARS _T(" Christian Kindahl."),
               -1,&rcCopy,DT_LEFT | DT_SINGLELINE);

    ::SetTextColor(hMemDC,pal.crTextMuted);
    RECT rcLegal = { iPadL, NDpiUtil::Scale(166,m_uDpi), iW - iPadR, NDpiUtil::Scale(226,m_uDpi) };
    ::DrawText(hMemDC,_T("InfraRecorder comes with absolutely no warranty. ")
                      _T("This is free software, and you are welcome to ")
                      _T("redistribute it under certain conditions; please ")
                      _T("see License.txt for more information."),
               -1,&rcLegal,DT_LEFT | DT_WORDBREAK);

    RECT rcThanks = { iPadL, NDpiUtil::Scale(228,m_uDpi), iW - iPadR, NDpiUtil::Scale(250,m_uDpi) };
    ::DrawText(hMemDC,_T("Special thanks to R. Diez for his contributions."),
               -1,&rcThanks,DT_LEFT | DT_SINGLELINE);

    RECT rcCdr = { iPadL, NDpiUtil::Scale(256,m_uDpi), iW - iPadR, NDpiUtil::Scale(294,m_uDpi) };
    ::DrawText(hMemDC,_T("InfraRecorder uses cdrecord, readcd and cdda2wav from ")
                      _T("the cdrtools software suite. cdrtools copyright \u00A9 ")
                      _T("1995-2009 J\u00F6rg Schilling."),
               -1,&rcCdr,DT_LEFT | DT_WORDBREAK);

    RECT rcCdrVer = { iPadL, NDpiUtil::Scale(296,m_uDpi), iW - iPadR, NDpiUtil::Scale(318,m_uDpi) };
    ::DrawText(hMemDC,m_szCdrtoolsVersion.c_str(),-1,&rcCdrVer,DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    ::SelectObject(hMemDC,m_bUrlHover ? m_UrlFont : m_NormalFont);
    ::SetTextColor(hMemDC,pal.crLink);
    RECT rcUrl = GetUrlRect();
    ::DrawText(hMemDC,_T("http://infrarecorder.org"),-1,&rcUrl,DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hMemDC,m_NormalFont);
    ::SetTextColor(hMemDC,pal.crTextMuted);
    RECT rcHint = { iPadL, rcUrl.top, iW - iPadR, rcUrl.bottom };
    ::DrawText(hMemDC,_T("Click anywhere to close"),-1,&rcHint,DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hMemDC,hOldFont);
    ::BitBlt(dc,0,0,iW,iH,hMemDC,0,0,SRCCOPY);
    ::SelectObject(hMemDC,hOldBmp);
    ::DeleteObject(hMemBmp);
    ::DeleteDC(hMemDC);
    return 0;
}

LRESULT CAboutWindow::OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    RECT rcUrl = GetUrlRect();
    bool bHover = (::PtInRect(&rcUrl,pt) != FALSE);

    ::SetCursor(::LoadCursor(NULL,bHover ? IDC_HAND : IDC_ARROW));
    if (bHover != m_bUrlHover)
    {
        m_bUrlHover = bHover;
        InvalidateRect(&rcUrl,FALSE);
    }
    return 0;
}

LRESULT CAboutWindow::OnLButtonDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    RECT rcUrl = GetUrlRect();
    if (::PtInRect(&rcUrl,pt))
        ::ShellExecute(m_hWnd,_T("open"),_T("http://infrarecorder.org"),NULL,NULL,SW_SHOW);

    if (m_hWndParent != NULL)
        ::EnableWindow(m_hWndParent,TRUE);

    DestroyWindow();
    return 0;
}

LRESULT CAboutWindow::OnKeyDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    if (wParam == VK_ESCAPE || wParam == VK_RETURN || wParam == VK_SPACE)
    {
        if (m_hWndParent != NULL)
            ::EnableWindow(m_hWndParent,TRUE);
        DestroyWindow();
    }
    return 0;
}

void CAboutWindow::CreateAndShow(HWND hWndParent)
{
    UpdateVersionInfo();
    m_bUrlHover = false;
    m_hWndParent = hWndParent;
    if (m_hWndParent != NULL)
        ::EnableWindow(m_hWndParent,FALSE);

    Create(hWndParent,CWindow::rcDefault);
    ShowWindow(SW_SHOWNOACTIVATE);
    UpdateWindow();
}
