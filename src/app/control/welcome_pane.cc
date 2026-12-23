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
#include "main_frm.hh"
#include "project_manager.hh"
#include "settings.hh"
#include "string_table.hh"
#include "lang_util.hh"
#include "action_manager.hh"
#include "dpi_util.hh"
#include "svg_util.hh"
#include "theme_util.hh"
#include "welcome_pane.hh"

namespace
{
    void FillRoundedCard(HDC hDC, const RECT &rc, int iRadius, COLORREF crFill, COLORREF crBorder)
    {
        HBRUSH hBrush = ::CreateSolidBrush(crFill);
        HPEN hPen = ::CreatePen(PS_SOLID, 1, crBorder);
        HBRUSH hOldBrush = (HBRUSH)::SelectObject(hDC, hBrush);
        HPEN hOldPen = (HPEN)::SelectObject(hDC, hPen);
        ::RoundRect(hDC, rc.left, rc.top, rc.right, rc.bottom, iRadius, iRadius);
        ::SelectObject(hDC, hOldBrush);
        ::SelectObject(hDC, hOldPen);
        ::DeleteObject(hBrush);
        ::DeleteObject(hPen);
    }
}

CWelcomePane::CStandardButton::CStandardButton(CWelcomePane *pParent,
                                               UINT uSvgResId,
                                               const TCHAR *szLine1,
                                               const TCHAR *szLine2,
                                               int iCol,int iRow,
                                               long lCtrlId) :
    CButton(pParent,uSvgResId,szLine1,szLine2,iCol,iRow),
    m_State(STATE_NORMAL),m_lCtrlId(lCtrlId)
{
}

void CWelcomePane::CStandardButton::Draw(HDC hDC,UINT uDpi,HFONT hTitleFont,HFONT hSubFont)
{
    (void)hSubFont;
    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    RECT rc = { GetX(), GetY(), GetX() + GetWidth(), GetY() + GetHeight() };
    int iRadius = NDpiUtil::Scale(10,uDpi);
    COLORREF crFill = (m_State == STATE_HOT) ? pal.crCardHover : pal.crCardBg;
    COLORREF crBorder = (m_State == STATE_HOT) ? pal.crAccent : pal.crBorder;
    FillRoundedCard(hDC,rc,iRadius,crFill,crBorder);

    // Draw crisp SVG icon on right side
    int iIcon = NDpiUtil::Scale(44,uDpi);
    int iIconX = rc.right - iIcon - NDpiUtil::Scale(10,uDpi);
    int iIconY = rc.top + (GetHeight() - iIcon) / 2;
    NSvgUtil::DrawSvgResource(hDC,_Module.GetResourceInstance(),m_uSvgResId,
                              iIconX,iIconY,iIcon,iIcon,bDark);

    // Draw crisp ClearType title text on left side
    RECT rcText = { rc.left + NDpiUtil::Scale(14,uDpi), rc.top, iIconX - NDpiUtil::Scale(4,uDpi), rc.bottom };
    TCHAR szLabel[64];
    lsprintf(szLabel,_T("%s\n%s"),m_szLine1,m_szLine2);

    HFONT hOldFont = (HFONT)::SelectObject(hDC,hTitleFont);
    ::SetBkMode(hDC,TRANSPARENT);
    ::SetTextColor(hDC,pal.crText);

    RECT rcCalc = rcText;
    ::DrawText(hDC,szLabel,-1,&rcCalc,DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
    int iTextH = rcCalc.bottom - rcCalc.top;
    rcText.top = rc.top + (GetHeight() - iTextH) / 2;
    rcText.bottom = rcText.top + iTextH;
    ::DrawText(hDC,szLabel,-1,&rcText,DT_LEFT | DT_WORDBREAK);

    ::SelectObject(hDC,hOldFont);
}

bool CWelcomePane::CStandardButton::HoverTest(int iX,int iY,UINT uDpi,bool &bChanged)
{
    (void)uDpi;
    bool bHit = (iX >= GetX() && iX < GetX() + GetWidth() &&
                 iY >= GetY() && iY < GetY() + GetHeight());

    eState NewState = bHit ? STATE_HOT : STATE_NORMAL;
    if (bHit && m_State != STATE_HOT)
        m_pParent->SetStatusText(m_lCtrlId);

    bChanged = (NewState != m_State);
    m_State = NewState;
    return bHit;
}

long CWelcomePane::CStandardButton::ClickTest(int iX,int iY,UINT uDpi)
{
    (void)uDpi;
    if (iX >= GetX() && iX < GetX() + GetWidth() &&
        iY >= GetY() && iY < GetY() + GetHeight())
        return m_lCtrlId;
    return -1;
}

CWelcomePane::CMultiButton::CMultiButton(CWelcomePane *pParent,
                                         UINT uSvgResId,
                                         const TCHAR *szLine1,
                                         const TCHAR *szLine2,
                                         int iCol,int iRow,
                                         long lCtrlMainId,
                                         long lCtrlSub1Id,
                                         long lCtrlSub2Id) :
    CButton(pParent,uSvgResId,szLine1,szLine2,iCol,iRow),
    m_State(STATE_NORMAL),
    m_lCtrlMainId(lCtrlMainId),m_lCtrlSub1Id(lCtrlSub1Id),m_lCtrlSub2Id(lCtrlSub2Id)
{
}

void CWelcomePane::CMultiButton::Draw(HDC hDC,UINT uDpi,HFONT hTitleFont,HFONT hSubFont)
{
    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    RECT rc = { GetX(), GetY(), GetX() + GetWidth(), GetY() + GetHeight() };
    int iRadius = NDpiUtil::Scale(10,uDpi);
    int iSubW = NDpiUtil::Scale(SPLITTER_RIGHT_PAD,uDpi);
    int iSplitX = rc.right - iSubW;
    int iSplitY = rc.top + GetHeight() / 2;

    COLORREF crBorder = (m_State != STATE_NORMAL) ? pal.crAccent : pal.crBorder;
    FillRoundedCard(hDC,rc,iRadius,pal.crCardBg,crBorder);

    // Paint main area & sub-button hover highlights clipped to interior
    HRGN hRgn = ::CreateRoundRectRgn(rc.left + 1, rc.top + 1, rc.right, rc.bottom, iRadius, iRadius);
    int iSavedDC = ::SaveDC(hDC);
    ::SelectClipRgn(hDC,hRgn);

    RECT rcMain = { rc.left, rc.top, iSplitX, rc.bottom };
    HBRUSH hMainBr = ::CreateSolidBrush(m_State == STATE_HOTMAIN ? pal.crCardHover : pal.crCardBg);
    ::FillRect(hDC,&rcMain,hMainBr);
    ::DeleteObject(hMainBr);

    RECT rcSub1 = { iSplitX, rc.top, rc.right, iSplitY };
    HBRUSH hSub1Br = ::CreateSolidBrush(m_State == STATE_HOTSUB1 ? pal.crCardSubHover : pal.crCardSubBg);
    ::FillRect(hDC,&rcSub1,hSub1Br);
    ::DeleteObject(hSub1Br);

    RECT rcSub2 = { iSplitX, iSplitY, rc.right, rc.bottom };
    HBRUSH hSub2Br = ::CreateSolidBrush(m_State == STATE_HOTSUB2 ? pal.crCardSubHover : pal.crCardSubBg);
    ::FillRect(hDC,&rcSub2,hSub2Br);
    ::DeleteObject(hSub2Br);

    // Hairline dividers between main/CD/DVD
    RECT rcVDiv = { iSplitX, rc.top, iSplitX + 1, rc.bottom };
    RECT rcHDiv = { iSplitX, iSplitY, rc.right, iSplitY + 1 };
    ::FillRect(hDC,&rcVDiv,NThemeUtil::GetBorderBrush());
    ::FillRect(hDC,&rcHDiv,NThemeUtil::GetBorderBrush());

    ::RestoreDC(hDC,iSavedDC);
    ::DeleteObject(hRgn);

    // Draw SVG icon inside main area
    int iIcon = NDpiUtil::Scale(38,uDpi);
    int iIconX = iSplitX - iIcon - NDpiUtil::Scale(6,uDpi);
    int iIconY = rc.top + (GetHeight() - iIcon) / 2;
    NSvgUtil::DrawSvgResource(hDC,_Module.GetResourceInstance(),m_uSvgResId,
                              iIconX,iIconY,iIcon,iIcon,bDark);

    // Title text in main area
    RECT rcText = { rc.left + NDpiUtil::Scale(12,uDpi), rc.top, iIconX - NDpiUtil::Scale(2,uDpi), rc.bottom };
    TCHAR szLabel[64];
    lsprintf(szLabel,_T("%s\n%s"),m_szLine1,m_szLine2);

    HFONT hOldFont = (HFONT)::SelectObject(hDC,hTitleFont);
    ::SetBkMode(hDC,TRANSPARENT);
    ::SetTextColor(hDC,pal.crText);

    RECT rcCalc = rcText;
    ::DrawText(hDC,szLabel,-1,&rcCalc,DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
    int iTextH = rcCalc.bottom - rcCalc.top;
    rcText.top = rc.top + (GetHeight() - iTextH) / 2;
    rcText.bottom = rcText.top + iTextH;
    ::DrawText(hDC,szLabel,-1,&rcText,DT_LEFT | DT_WORDBREAK);

    // Crisp CD / DVD labels in sub-buttons
    ::SelectObject(hDC,hSubFont);
    ::SetTextColor(hDC,m_State == STATE_HOTSUB1 ? pal.crAccent : pal.crTextMuted);
    ::DrawText(hDC,_T("CD"),-1,&rcSub1,DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    ::SetTextColor(hDC,m_State == STATE_HOTSUB2 ? pal.crAccent : pal.crTextMuted);
    ::DrawText(hDC,_T("DVD"),-1,&rcSub2,DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hDC,hOldFont);
}

bool CWelcomePane::CMultiButton::HoverTest(int iX,int iY,UINT uDpi,bool &bChanged)
{
    bool bHit = (iX >= GetX() && iX < GetX() + GetWidth() &&
                 iY >= GetY() && iY < GetY() + GetHeight());

    eState NewState = STATE_NORMAL;
    long lCtrlId = -1;
    if (bHit)
    {
        int iSplitX = GetX() + GetWidth() - NDpiUtil::Scale(SPLITTER_RIGHT_PAD,uDpi);
        int iSplitY = GetY() + GetHeight() / 2;

        if (iX < iSplitX)
        {
            lCtrlId = m_lCtrlMainId;
            NewState = STATE_HOTMAIN;
        }
        else if (iY < iSplitY)
        {
            lCtrlId = m_lCtrlSub1Id;
            NewState = STATE_HOTSUB1;
        }
        else
        {
            lCtrlId = m_lCtrlSub2Id;
            NewState = STATE_HOTSUB2;
        }
    }

    if (bHit && NewState != m_State && lCtrlId != -1)
        m_pParent->SetStatusText(lCtrlId);

    bChanged = (NewState != m_State);
    m_State = NewState;
    return bHit;
}

long CWelcomePane::CMultiButton::ClickTest(int iX,int iY,UINT uDpi)
{
    if (iX >= GetX() && iX < GetX() + GetWidth() &&
        iY >= GetY() && iY < GetY() + GetHeight())
    {
        int iSplitX = GetX() + GetWidth() - NDpiUtil::Scale(SPLITTER_RIGHT_PAD,uDpi);
        int iSplitY = GetY() + GetHeight() / 2;

        if (iX < iSplitX)
            return m_lCtrlMainId;
        else if (iY < iSplitY)
            return m_lCtrlSub1Id;
        else
            return m_lCtrlSub2Id;
    }
    return -1;
}

CWelcomePane::CWelcomePane() :
    m_hTitleFont(NULL),m_hSubFont(NULL),m_hLogoFont(NULL),m_hWatermarkFont(NULL),m_uFontDpi(0)
{
    m_Buttons.push_back(new CMultiButton(this,IDR_SVG_WIZ_DATA,_T("Data"),_T("Disc"),0,0,
        ID_NEWPROJECT_DATA,ID_NEWPROJECT_DATACD,ID_NEWPROJECT_DATADVD));
    m_Buttons.push_back(new CStandardButton(this,IDR_SVG_WIZ_AUDIO,_T("Audio"),_T("Disc"),1,0,
        ID_NEWPROJECT_AUDIO));
    m_Buttons.push_back(new CStandardButton(this,IDR_SVG_WIZ_VIDEO,_T("Video"),_T("Disc"),2,0,
        ID_NEWPROJECT_DVDVIDEO));
    m_Buttons.push_back(new CStandardButton(this,IDR_SVG_WIZ_WRITE,_T("Write"),_T("Image"),0,1,
        ID_ACTIONS_BURNIMAGE));
    m_Buttons.push_back(new CStandardButton(this,IDR_SVG_WIZ_COPY,_T("Copy"),_T("Disc"),1,1,
        ID_COPYDISC_COMPACTDISC));
    m_Buttons.push_back(new CStandardButton(this,IDR_SVG_WIZ_READ,_T("Read"),_T("Disc"),2,1,
        ID_COPYDISC_DISCIMAGE));
}

CWelcomePane::~CWelcomePane()
{
    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
        delete *itButton;
    m_Buttons.clear();

    if (m_hTitleFont != NULL && m_hTitleFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hTitleFont);
    if (m_hSubFont != NULL && m_hSubFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hSubFont);
    if (m_hLogoFont != NULL && m_hLogoFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hLogoFont);
    if (m_hWatermarkFont != NULL && m_hWatermarkFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hWatermarkFont);
}

void CWelcomePane::EnsureFonts(UINT uDpi)
{
    if (m_uFontDpi == uDpi && m_hTitleFont != NULL)
        return;

    m_uFontDpi = uDpi;
    if (m_hTitleFont != NULL && m_hTitleFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hTitleFont);
    if (m_hSubFont != NULL && m_hSubFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hSubFont);
    if (m_hLogoFont != NULL && m_hLogoFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hLogoFont);
    if (m_hWatermarkFont != NULL && m_hWatermarkFont != AtlGetDefaultGuiFont()) ::DeleteObject(m_hWatermarkFont);

    m_hTitleFont = NDpiUtil::CreateGuiFont(uDpi,false,false,10,_T("Segoe UI"));
    m_hSubFont = NDpiUtil::CreateGuiFont(uDpi,true,false,7,_T("Segoe UI"));
    m_hLogoFont = NDpiUtil::CreateGuiFont(uDpi,true,false,15,_T("Segoe UI"));
    m_hWatermarkFont = NDpiUtil::CreateGuiFont(uDpi,true,false,52,_T("Segoe UI"));
}

void CWelcomePane::SetStatusText(long lCtrlId)
{
    bool bSuccess = false;
    if (g_LanguageSettings.m_pLngProcessor != NULL &&
        g_LanguageSettings.m_pLngProcessor->EnterSection(_T("hint")))
    {
        TCHAR *szStrValue;
        if (g_LanguageSettings.m_pLngProcessor->GetValuePtr(lCtrlId,szStrValue))
        {
            ::SendMessage(g_pMainFrame->m_hWndStatusBar,SB_SETTEXT,0,(LPARAM)szStrValue);
            bSuccess = true;
        }
    }

    if (!bSuccess)
    {
        TCHAR szBuffer[256];
        LoadString(_Module.GetResourceInstance(),lCtrlId,szBuffer,sizeof(szBuffer) / sizeof(TCHAR));
        ::SendMessage(g_pMainFrame->m_hWndStatusBar,SB_SETTEXT,0,(LPARAM)szBuffer);
    }
}

void CWelcomePane::UpdateButtonLayout(UINT uDpi)
{
    RECT rcClient;
    GetClientRect(&rcClient);

    int iBtnW = NDpiUtil::Scale(CButton::BUTTON_WIDTH,uDpi);
    int iBtnH = NDpiUtil::Scale(CButton::BUTTON_HEIGHT,uDpi);
    int iGap  = NDpiUtil::Scale(CButton::GRID_GAP,uDpi);

    int iGridW = iBtnW * 3 + iGap * 2;
    int iGridH = iBtnH * 2 + iGap;

    int iStartX = (rcClient.right - iGridW) / 2;
    int iStartY = (rcClient.bottom - iGridH) / 2 + NDpiUtil::Scale(14,uDpi);

    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
    {
        int iCol = (*itButton)->GetCol();
        int iRow = (*itButton)->GetRow();
        (*itButton)->SetScaledRect(
            iStartX + iCol * (iBtnW + iGap),
            iStartY + iRow * (iBtnH + iGap),
            iBtnW,iBtnH);
    }
}

LRESULT CWelcomePane::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    PAINTSTRUCT ps;
    HDC hDC = BeginPaint(&ps);

    RECT rcClient;
    GetClientRect(&rcClient);
    int iCW = rcClient.right - rcClient.left;
    int iCH = rcClient.bottom - rcClient.top;
    if (iCW <= 0 || iCH <= 0)
    {
        EndPaint(&ps);
        return 0;
    }

    UINT uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    EnsureFonts(uDpi);
    UpdateButtonLayout(uDpi);

    const NThemeUtil::Palette &pal = NThemeUtil::GetPalette();
    bool bDark = NThemeUtil::IsDarkMode();

    // Double buffer
    HDC hMemDC = ::CreateCompatibleDC(hDC);
    HBITMAP hMemBitmap = ::CreateCompatibleBitmap(hDC,iCW,iCH);
    HBITMAP hOldBitmap = (HBITMAP)::SelectObject(hMemDC,hMemBitmap);

    // Clean themed background
    ::FillRect(hMemDC,&rcClient,NThemeUtil::GetWindowBgBrush());

    // Subtle watermark behind buttons
    COLORREF crWatermark = bDark ? RGB(32,36,44) : RGB(240,243,248);
    RECT rcWm = { 0, rcClient.bottom - NDpiUtil::Scale(118,uDpi), rcClient.right, rcClient.bottom };
    HFONT hOldFont = (HFONT)::SelectObject(hMemDC,m_hWatermarkFont);
    ::SetBkMode(hMemDC,TRANSPARENT);
    ::SetTextColor(hMemDC,crWatermark);
    ::DrawText(hMemDC,_T("InfraRecorder"),-1,&rcWm,DT_CENTER | DT_SINGLELINE | DT_BOTTOM);

    // Crisp top-left logo + heading
    int iLogoSz = NDpiUtil::Scale(36,uDpi);
    int iLX = NDpiUtil::Scale(LOGO_INDENT_LEFT,uDpi);
    int iLY = NDpiUtil::Scale(LOGO_INDENT_TOP,uDpi);
    NSvgUtil::DrawSvgResource(hMemDC,_Module.GetResourceInstance(),IDR_SVG_LOGO,
                              iLX,iLY,iLogoSz,iLogoSz,bDark);

    ::SelectObject(hMemDC,m_hLogoFont);
    ::SetTextColor(hMemDC,pal.crText);
    RECT rcHeading = { iLX + iLogoSz + NDpiUtil::Scale(10,uDpi), iLY, rcClient.right - iLX, iLY + iLogoSz };
    ::DrawText(hMemDC,_T("InfraRecorder"),-1,&rcHeading,DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    ::SelectObject(hMemDC,hOldFont);

    // Draw 6 crisp vector cards
    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
        (*itButton)->Draw(hMemDC,uDpi,m_hTitleFont,m_hSubFont);

    ::BitBlt(hDC,0,0,iCW,iCH,hMemDC,0,0,SRCCOPY);

    ::SelectObject(hMemDC,hOldBitmap);
    ::DeleteObject(hMemBitmap);
    ::DeleteDC(hMemDC);

    EndPaint(&ps);
    return 0;
}

LRESULT CWelcomePane::OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return TRUE;
}

LRESULT CWelcomePane::OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    int iPosX = GET_X_LPARAM(lParam);
    int iPosY = GET_Y_LPARAM(lParam);
    UINT uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    UpdateButtonLayout(uDpi);

    bool bRedraw = false, bHasHit = false;

    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
    {
        bool bChanged = false;
        if ((*itButton)->HoverTest(iPosX,iPosY,uDpi,bChanged))
            bHasHit = true;
        if (bChanged)
            bRedraw = true;
    }

    if (bRedraw)
        Invalidate(FALSE);

    if (!bHasHit)
        ::SetWindowText(g_pMainFrame->m_hWndStatusBar,_T(""));

    return 0;
}

LRESULT CWelcomePane::OnLButtonDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    int iPosX = GET_X_LPARAM(lParam);
    int iPosY = GET_Y_LPARAM(lParam);
    UINT uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    UpdateButtonLayout(uDpi);

    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
    {
        long lAction = (*itButton)->ClickTest(iPosX,iPosY,uDpi);
        switch (lAction)
        {
            case ID_NEWPROJECT_DATA:
                g_pMainFrame->ShowWelcomePane(false);
                break;

            case ID_NEWPROJECT_DATACD:
                g_pMainFrame->ShowWelcomePane(false);
                g_ProjectManager.NewDataProject(SPACEMETER_SIZE_703MB);
                break;

            case ID_NEWPROJECT_DATADVD:
                g_pMainFrame->ShowWelcomePane(false);
                g_ProjectManager.NewDataProject(SPACEMETER_SIZE_DVD);
                break;

            case ID_NEWPROJECT_AUDIO:
                g_pMainFrame->ShowWelcomePane(false);
                g_ProjectManager.NewAudioProject(SPACEMETER_SIZE_80MIN);
                break;

            case ID_NEWPROJECT_DVDVIDEO:
                g_pMainFrame->ShowWelcomePane(false);
                g_ProjectManager.NewDataProject(SPACEMETER_SIZE_DVD);
                g_ProjectSettings.m_iFileSystem = FILESYSTEM_DVDVIDEO;
                break;

            case ID_ACTIONS_BURNIMAGE:
                g_ActionManager.BurnImage(*g_pMainFrame,false);
                break;

            case ID_COPYDISC_COMPACTDISC:
                g_ActionManager.CopyDisc(*g_pMainFrame,false);
                break;

            case ID_COPYDISC_DISCIMAGE:
                g_ActionManager.CopyImage(*g_pMainFrame,false);
                break;
        }
    }

    return 0;
}
