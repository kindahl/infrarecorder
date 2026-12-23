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

#define THEME_LIGHT  0
#define THEME_DARK   1
#define THEME_SYSTEM 2

namespace NThemeUtil
{
    struct Palette
    {
        COLORREF crWindowBg;
        COLORREF crSurface;
        COLORREF crSurfaceAlt;
        COLORREF crHover;
        COLORREF crPressed;
        COLORREF crBorder;
        COLORREF crText;
        COLORREF crTextMuted;
        COLORREF crAccent;
        COLORREF crCardBg;
        COLORREF crCardHover;
        COLORREF crCardSubBg;
        COLORREF crCardSubHover;
        COLORREF crLink;
    };

    void SetThemeMode(int iMode);
    int GetThemeMode();
    bool IsDarkMode();
    bool RefreshSystemTheme();
    void Shutdown();

    const Palette &GetPalette();

    HBRUSH GetWindowBgBrush();
    HBRUSH GetSurfaceBrush();
    HBRUSH GetSurfaceAltBrush();
    HBRUSH GetBorderBrush();

    void ApplyTitleBarTheme(HWND hWnd);
    void ApplyTreeViewTheme(HWND hTree);
    void ApplyListViewTheme(HWND hLV, bool bUseItemsView = true);
    void ApplyChildControlTheme(HWND hCtrl);

    void AttachDarkHeader(HWND hHdr);
    void AttachDarkTabControl(HWND hTab);
    void AttachDarkToolbar(HWND hToolbar);
    void AttachDialogTheme(HWND hDlg);
    void RefreshDialogTheme(HWND hDlg);
}
