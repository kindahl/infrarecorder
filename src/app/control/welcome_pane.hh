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
#include <vector>

class CWelcomePane : public CWindowImpl<CWelcomePane,CWindow>
{
private:
    enum
    {
        LOGO_INDENT_LEFT = 14,
        LOGO_INDENT_TOP  = 12
    };

    class CButton
    {
    public:
        enum
        {
            BUTTON_WIDTH  = 152,
            BUTTON_HEIGHT = 84,
            GRID_GAP      = 10
        };

    private:
        int m_iCol;
        int m_iRow;
        int m_iX;
        int m_iY;
        int m_iWidth;
        int m_iHeight;

    protected:
        CWelcomePane *m_pParent;
        UINT m_uSvgResId;
        const TCHAR *m_szLine1;
        const TCHAR *m_szLine2;

    public:
        CButton(CWelcomePane *pParent,UINT uSvgResId,
                const TCHAR *szLine1,const TCHAR *szLine2,
                int iCol,int iRow) :
            m_pParent(pParent),m_uSvgResId(uSvgResId),
            m_szLine1(szLine1),m_szLine2(szLine2),
            m_iCol(iCol),m_iRow(iRow),
            m_iX(0),m_iY(0),m_iWidth(BUTTON_WIDTH),m_iHeight(BUTTON_HEIGHT) {}
        virtual ~CButton() {}

        void SetScaledRect(int iX,int iY,int iWidth,int iHeight)
        {
            m_iX = iX;
            m_iY = iY;
            m_iWidth = iWidth;
            m_iHeight = iHeight;
        }

        int GetCol() const { return m_iCol; }
        int GetRow() const { return m_iRow; }
        int GetX() const { return m_iX; }
        int GetY() const { return m_iY; }
        int GetWidth() const { return m_iWidth; }
        int GetHeight() const { return m_iHeight; }

        virtual void Draw(HDC hDC,UINT uDpi,HFONT hTitleFont,HFONT hSubFont) = 0;
        virtual bool HoverTest(int iX,int iY,UINT uDpi,bool &bChanged) = 0;
        virtual long ClickTest(int iX,int iY,UINT uDpi) = 0;
    };

    class CStandardButton : public CButton
    {
    private:
        enum eState
        {
            STATE_NORMAL,
            STATE_HOT
        };

        long m_lCtrlId;
        eState m_State;

    public:
        CStandardButton(CWelcomePane *pParent,UINT uSvgResId,
                        const TCHAR *szLine1,const TCHAR *szLine2,
                        int iCol,int iRow,long lCtrlId);

        void Draw(HDC hDC,UINT uDpi,HFONT hTitleFont,HFONT hSubFont);
        bool HoverTest(int iX,int iY,UINT uDpi,bool &bChanged);
        long ClickTest(int iX,int iY,UINT uDpi);
    };

    class CMultiButton : public CButton
    {
    private:
        enum
        {
            SPLITTER_RIGHT_PAD = 34
        };

        enum eState
        {
            STATE_NORMAL,
            STATE_HOTMAIN,
            STATE_HOTSUB1,
            STATE_HOTSUB2
        };

        long m_lCtrlMainId;
        long m_lCtrlSub1Id;
        long m_lCtrlSub2Id;
        eState m_State;

    public:
        CMultiButton(CWelcomePane *pParent,UINT uSvgResId,
                     const TCHAR *szLine1,const TCHAR *szLine2,
                     int iCol,int iRow,
                     long lCtrlMainId,long lCtrlSub1Id,long lCtrlSub2Id);

        void Draw(HDC hDC,UINT uDpi,HFONT hTitleFont,HFONT hSubFont);
        bool HoverTest(int iX,int iY,UINT uDpi,bool &bChanged);
        long ClickTest(int iX,int iY,UINT uDpi);
    };

    std::vector<CButton *> m_Buttons;
    HFONT m_hTitleFont;
    HFONT m_hSubFont;
    HFONT m_hLogoFont;
    HFONT m_hWatermarkFont;
    UINT m_uFontDpi;

    void EnsureFonts(UINT uDpi);
    void SetStatusText(long lCtrlId);
    void UpdateButtonLayout(UINT uDpi);

public:
    CWelcomePane();
    ~CWelcomePane();

    void Initialize();

    BEGIN_MSG_MAP(CWelcomePane)
        MESSAGE_HANDLER(WM_PAINT,OnPaint)
        MESSAGE_HANDLER(WM_ERASEBKGND,OnEraseBkgnd)
        MESSAGE_HANDLER(WM_MOUSEMOVE,OnMouseMove)
        MESSAGE_HANDLER(WM_LBUTTONDOWN,OnLButtonDown)

        REFLECT_NOTIFICATIONS()
    END_MSG_MAP()

    LRESULT OnPaint(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnEraseBkgnd(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnMouseMove(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
    LRESULT OnLButtonDown(UINT uMsg,WPARAM wParam,LPARAM lParam,BOOL &bHandled);
};
