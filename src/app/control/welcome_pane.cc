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
#include "welcome_pane.hh"

CWelcomePane::CStandardButton::CStandardButton(CWelcomePane *pParent,
                                               unsigned short usImageId,
                                               int iX,int iY,long lCtrlId) :
    CButton(pParent,iX,iY),m_State(STATE_NORMAL),m_bFocus(false),m_lCtrlId(lCtrlId)
{
    m_Image.Open(usImageId);
}

void CWelcomePane::CStandardButton::Draw(HDC hDC,UINT uDpi)
{
    CPngFile *pBg = NULL;
    switch (m_State)
    {
        case STATE_NORMAL:
            pBg = m_bFocus ? &m_pParent->m_StandardFocusImage : &m_pParent->m_StandardNormalImage;
            break;

        case STATE_HOT:
            pBg = m_bFocus ? &m_pParent->m_StandardHoverFocusImage : &m_pParent->m_StandardHoverImage;
            break;
    }

    if (pBg != NULL)
    {
        pBg->DrawScaled(hDC,GetX(),GetY(),
                        NDpiUtil::Scale((int)pBg->GetWidth(),uDpi),
                        NDpiUtil::Scale((int)pBg->GetHeight(),uDpi));
    }

    m_Image.DrawScaled(hDC,GetX() + NDpiUtil::Scale(18,uDpi),GetY() + NDpiUtil::Scale(12,uDpi),
                       NDpiUtil::Scale((int)m_Image.GetWidth(),uDpi),
                       NDpiUtil::Scale((int)m_Image.GetHeight(),uDpi));
}

bool CWelcomePane::CStandardButton::HoverTest(int iX,int iY,UINT uDpi,bool &bChanged)
{
    (void)uDpi;
    bool bHitX = iX > GetX() && iX < GetX() + GetWidth();
    bool bHitY = iY > GetY() && iY < GetY() + GetHeight();

    if (bHitX && bHitY)
    {
        // Update status bar.
        if (m_State != STATE_HOT)
            m_pParent->SetStatusText(m_lCtrlId);

        bChanged = m_State != STATE_HOT;
        m_State = STATE_HOT;
        return true;
    }

    bChanged = m_State != STATE_NORMAL;
    m_State = STATE_NORMAL;
    return false;
}

long CWelcomePane::CStandardButton::ClickTest(int iX,int iY,UINT uDpi)
{
    (void)uDpi;
    bool bHitX = iX > GetX() && iX < GetX() + GetWidth();
    bool bHitY = iY > GetY() && iY < GetY() + GetHeight();

    if (bHitX && bHitY)
        return m_lCtrlId;
    return -1;
}

CWelcomePane::CMultiButton::CMultiButton(CWelcomePane *pParent,
                                         unsigned short usImageId,
                                         int iX,int iY,
                                         long lCtrlMainId,
                                         long lCtrlSub1Id,
                                         long lCtrlSub2Id) :
    CButton(pParent,iX,iY),m_State(STATE_NORMAL),m_bFocus(false),
    m_lCtrlMainId(lCtrlMainId),m_lCtrlSub1Id(lCtrlSub1Id),m_lCtrlSub2Id(lCtrlSub2Id)
{
    m_Image.Open(usImageId);
}

void CWelcomePane::CMultiButton::Draw(HDC hDC,UINT uDpi)
{
    CPngFile *pBg = NULL;
    switch (m_State)
    {
        case STATE_NORMAL:
            pBg = m_bFocus ? &m_pParent->m_MultiFocusImage : &m_pParent->m_MultiNormalImage;
            break;

        case STATE_HOTMAIN:
            pBg = m_bFocus ? &m_pParent->m_MultiHoverFocusImage : &m_pParent->m_MultiHoverImage;
            break;

        case STATE_HOTSUB1:
            pBg = m_bFocus ? &m_pParent->m_MultiHoverFocusSub1Image : &m_pParent->m_MultiHoverSub1Image;
            break;

        case STATE_HOTSUB2:
            pBg = m_bFocus ? &m_pParent->m_MultiHoverFocusSub2Image : &m_pParent->m_MultiHoverSub2Image;
            break;
    }

    if (pBg != NULL)
    {
        pBg->DrawScaled(hDC,GetX(),GetY(),
                        NDpiUtil::Scale((int)pBg->GetWidth(),uDpi),
                        NDpiUtil::Scale((int)pBg->GetHeight(),uDpi));
    }

    m_Image.DrawScaled(hDC,GetX() + NDpiUtil::Scale(15,uDpi),GetY() + NDpiUtil::Scale(12,uDpi),
                       NDpiUtil::Scale((int)m_Image.GetWidth(),uDpi),
                       NDpiUtil::Scale((int)m_Image.GetHeight(),uDpi));
}

bool CWelcomePane::CMultiButton::HoverTest(int iX,int iY,UINT uDpi,bool &bChanged)
{
    bool bHitX = iX > GetX() && iX < GetX() + GetWidth();
    bool bHitY = iY > GetY() && iY < GetY() + GetHeight();

    if (bHitX && bHitY)
    {
        int iSplitterX = GetX() + NDpiUtil::Scale(SPLITTER_X,uDpi);
        int iSplitterY = GetY() + NDpiUtil::Scale(SPLITTER_Y,uDpi);

        long lCtrlId;
        eState NewState;
        if (iX < iSplitterX)
        {
            lCtrlId = m_lCtrlMainId;
            NewState = STATE_HOTMAIN;
        }
        else if (iY < iSplitterY)
        {
            lCtrlId = m_lCtrlSub1Id;
            NewState = STATE_HOTSUB1;
        }
        else
        {
            lCtrlId = m_lCtrlSub2Id;
            NewState = STATE_HOTSUB2;
        }

        // Update status bar.
        if (NewState != m_State)
            m_pParent->SetStatusText(lCtrlId);

        bChanged = NewState != m_State;
        m_State = NewState;
        return true;
    }

    bChanged = m_State != STATE_NORMAL;
    m_State = STATE_NORMAL;
    return true;
}

long CWelcomePane::CMultiButton::ClickTest(int iX,int iY,UINT uDpi)
{
    bool bHitX = iX > GetX() && iX < GetX() + GetWidth();
    bool bHitY = iY > GetY() && iY < GetY() + GetHeight();

    if (bHitX && bHitY)
    {
        int iSplitterX = GetX() + NDpiUtil::Scale(SPLITTER_X,uDpi);
        int iSplitterY = GetY() + NDpiUtil::Scale(SPLITTER_Y,uDpi);

        if (iX < iSplitterX)
            return m_lCtrlMainId;
        else if (iY < iSplitterY)
            return m_lCtrlSub1Id;
        else
            return m_lCtrlSub2Id;
    }

    return -1;
}

CWelcomePane::CWelcomePane()
{
    //m_LogoImage.Open(_T("C:\\test.png"));
    m_LogoImage.Open(IDR_WELCOMELOGOPNG);

    // Load button images.
    m_StandardNormalImage.Open(IDR_BUTTONNPNG);
    m_StandardFocusImage.Open(IDR_BUTTONFPNG);
    m_StandardHoverImage.Open(IDR_BUTTONHPNG);
    m_StandardHoverFocusImage.Open(IDR_BUTTONHFPNG);

    // Load multi button images.
    m_MultiNormalImage.Open(IDR_MBUTTONNPNG);
    m_MultiFocusImage.Open(IDR_MBUTTONFPNG);
    m_MultiHoverImage.Open(IDR_MBUTTONHPNG);
    m_MultiHoverSub1Image.Open(IDR_MBUTTONHS1PNG);
    m_MultiHoverSub2Image.Open(IDR_MBUTTONHS2PNG);
    m_MultiHoverFocusImage.Open(IDR_MBUTTONFPNG);
    m_MultiHoverFocusSub1Image.Open(IDR_MBUTTONHFS1PNG);
    m_MultiHoverFocusSub2Image.Open(IDR_MBUTTONHFS2PNG);

    // Add buttons.
    m_Buttons.push_back(new CMultiButton(this,IDR_WIZARDDATAPNG,
        CButton::BUTTON_WIDTH * 0 + 10,10,
        ID_NEWPROJECT_DATA,ID_NEWPROJECT_DATACD,ID_NEWPROJECT_DATADVD));
    m_Buttons.push_back(new CStandardButton(this,IDR_WIZARDAUDIOPNG,
        CButton::BUTTON_WIDTH * 1 + 10,10,
        ID_NEWPROJECT_AUDIO));
    m_Buttons.push_back(new CStandardButton(this,IDR_WIZARDVIDEOPNG,
        CButton::BUTTON_WIDTH * 2 + 10,10,
        ID_NEWPROJECT_DVDVIDEO));
    m_Buttons.push_back(new CStandardButton(this,IDR_WIZARDWRITEPNG,
        CButton::BUTTON_WIDTH * 0 + 10,CButton::BUTTON_HEIGHT + 10,
        ID_ACTIONS_BURNIMAGE));
    m_Buttons.push_back(new CStandardButton(this,IDR_WIZARDCOPYPNG,
        CButton::BUTTON_WIDTH * 1 + 10,CButton::BUTTON_HEIGHT + 10,
        ID_COPYDISC_COMPACTDISC));
    m_Buttons.push_back(new CStandardButton(this,IDR_WIZARDREADPNG,
        CButton::BUTTON_WIDTH * 2 + 10,CButton::BUTTON_HEIGHT + 10,
        ID_COPYDISC_DISCIMAGE));
}

CWelcomePane::~CWelcomePane()
{
    // Delete all buttons.
    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
        delete *itButton;

    m_Buttons.clear();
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
    int iDrawWidth = NDpiUtil::Scale(CButton::BUTTON_WIDTH * 3 + 20,uDpi);
    int iDrawHeight = NDpiUtil::Scale(CButton::BUTTON_HEIGHT * 2 + 10,uDpi);

    int iOffsetX = (rcClient.right >> 1) - (iDrawWidth >> 1);
    int iOffsetY = (rcClient.bottom >> 1) - (iDrawHeight >> 1);

    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
    {
        (*itButton)->SetScaledRect(
            iOffsetX + NDpiUtil::Scale((*itButton)->GetBaseX(),uDpi),
            iOffsetY + NDpiUtil::Scale((*itButton)->GetBaseY(),uDpi),
            iBtnW,iBtnH);
    }
}

LRESULT CWelcomePane::OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    PAINTSTRUCT ps;
    HDC hDC = BeginPaint(&ps);

    // Calculate client rectangle.
    RECT rcClient;
    GetClientRect(&rcClient);

    UINT uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    UpdateButtonLayout(uDpi);

    // Use double-buffering.
    HDC hMemDC = CreateCompatibleDC(hDC);
    HBITMAP hMemBitmap = CreateCompatibleBitmap(hDC,rcClient.right - rcClient.left,
        rcClient.bottom - rcClient.top);

    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC,hMemBitmap);

    // Draw into the memory buffer.
    FillRect(hMemDC,&rcClient,GetSysColorBrush(COLOR_WINDOW));

    m_LogoImage.DrawScaled(hMemDC,
                           NDpiUtil::Scale(LOGO_INDENT_LEFT,uDpi),
                           NDpiUtil::Scale(LOGO_INDENT_TOP,uDpi),
                           NDpiUtil::Scale((int)m_LogoImage.GetWidth(),uDpi),
                           NDpiUtil::Scale((int)m_LogoImage.GetHeight(),uDpi));

    // Draw buttons.
    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
        (*itButton)->Draw(hMemDC,uDpi);

    // Copy the memory buffer into the frame buffer.
    BitBlt(hDC,0,0,rcClient.right,rcClient.bottom,hMemDC,0,0,SRCCOPY);

    // Free memory buffer handles.
    SelectObject(hMemDC,hOldBitmap);
    DeleteObject(hMemBitmap);
    DeleteDC(hMemDC);

    EndPaint(&ps);
    return 0;
}

LRESULT CWelcomePane::OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    return 0;
}

LRESULT CWelcomePane::OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled)
{
    int iPosX = GET_X_LPARAM(lParam); 
    int iPosY = GET_Y_LPARAM(lParam);
    UINT uDpi = NDpiUtil::GetWindowDpi(m_hWnd);
    UpdateButtonLayout(uDpi);

    bool bRedraw = false,bHasHit = false;

    std::vector<CButton *>::iterator itButton;
    for (itButton = m_Buttons.begin(); itButton != m_Buttons.end(); itButton++)
    {
        CWelcomePane::CButton *pButton = *itButton;
        
        bool bChanged = false;
        if (pButton->HoverTest(iPosX,iPosY,uDpi,bChanged))
            bHasHit = true;
        if (bChanged)
            bRedraw = true;
    }

    if (bRedraw)
    {
        RECT rcClient;
        GetClientRect(&rcClient);
        InvalidateRect(&rcClient);
    }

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
        CWelcomePane::CButton *pButton = *itButton;

        long lAction = pButton->ClickTest(iPosX,iPosY,uDpi);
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