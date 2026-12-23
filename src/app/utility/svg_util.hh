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

namespace NSvgUtil
{
    HBITMAP RenderSvgResourceToDIB(HINSTANCE hInst, UINT uResId,
                                   int iDstW, int iDstH,
                                   bool bDarkMode, bool bPremultiplyOut);

    HIMAGELIST CreateImageListFromSvgResources(HINSTANCE hInst,
                                                 const UINT *pResIds, int nCount,
                                                 int iIconW, int iIconH,
                                                 bool bDarkMode);

    HICON CreateIconFromSvgResource(HINSTANCE hInst, UINT uResId,
                                    int iSize, bool bDarkMode);

    bool DrawSvgResource(HDC hDC, HINSTANCE hInst, UINT uResId,
                         int iX, int iY, int iW, int iH,
                         bool bDarkMode);

    void ClearCache();
}
