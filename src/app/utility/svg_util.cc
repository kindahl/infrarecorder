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
#include "svg_util.hh"

#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <math.h>

#pragma comment(lib, "msimg32.lib")

#pragma warning(push)
#pragma warning(disable: 4100 4127 4189 4244 4456 4457 4458 4701 4702 4706 4996)
#define NANOSVG_IMPLEMENTATION
#include "../third_party/nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../third_party/nanosvg/nanosvgrast.h"
#pragma warning(pop)

namespace NSvgUtil
{
    namespace
    {
        struct CacheKey
        {
            UINT uResId;
            int iW;
            int iH;
            bool bDark;

            bool operator<(const CacheKey &other) const
            {
                if (uResId != other.uResId) return uResId < other.uResId;
                if (iW != other.iW) return iW < other.iW;
                if (iH != other.iH) return iH < other.iH;
                return (int)bDark < (int)other.bDark;
            }
        };

        std::map<CacheKey, HBITMAP> g_BitmapCache;

        void ReplaceAll(std::string &str, const char *szFrom, const char *szTo)
        {
            size_t nFrom = strlen(szFrom);
            size_t nTo = strlen(szTo);
            size_t pos = 0;
            while ((pos = str.find(szFrom, pos)) != std::string::npos)
            {
                str.replace(pos, nFrom, szTo);
                pos += nTo;
            }
        }

        std::string ApplyThemeTokens(const char *pData, DWORD dwSize, bool bDarkMode)
        {
            std::string svg(pData, (size_t)dwSize);

            if (bDarkMode)
            {
                ReplaceAll(svg, "{{INK}}",        "#E6EAF0");
                ReplaceAll(svg, "{{SUBTLE}}",     "#94A3B8");
                ReplaceAll(svg, "{{SURFACE}}",    "#333742");
                ReplaceAll(svg, "{{ACCENT}}",     "#60A5FA");
                ReplaceAll(svg, "{{DISC_RIM}}",   "#CBD5E1");
                ReplaceAll(svg, "{{DISC_FILL}}",  "#475569");
                ReplaceAll(svg, "{{DISC_INNER}}", "#1E222B");
            }
            else
            {
                ReplaceAll(svg, "{{INK}}",        "#2C3440");
                ReplaceAll(svg, "{{SUBTLE}}",     "#64748B");
                ReplaceAll(svg, "{{SURFACE}}",    "#F1F5F9");
                ReplaceAll(svg, "{{ACCENT}}",     "#2563EB");
                ReplaceAll(svg, "{{DISC_RIM}}",   "#94A3B8");
                ReplaceAll(svg, "{{DISC_FILL}}",  "#E2E8F0");
                ReplaceAll(svg, "{{DISC_INNER}}", "#FFFFFF");
            }

            return svg;
        }

        bool LoadSvgText(HINSTANCE hInst, UINT uResId, bool bDarkMode, std::string &outSvg)
        {
            HMODULE hMod = hInst != NULL ? hInst : _Module.GetResourceInstance();
            HRSRC hRes = ::FindResource(hMod, MAKEINTRESOURCE(uResId), _T("SVG"));
            if (hRes == NULL)
                return false;

            DWORD dwSize = ::SizeofResource(hMod, hRes);
            if (dwSize == 0)
                return false;

            HGLOBAL hData = ::LoadResource(hMod, hRes);
            if (hData == NULL)
                return false;

            const char *pData = (const char *)::LockResource(hData);
            if (pData == NULL)
                return false;

            outSvg = ApplyThemeTokens(pData, dwSize, bDarkMode);
            return !outSvg.empty();
        }
    }

    HBITMAP RenderSvgResourceToDIB(HINSTANCE hInst, UINT uResId,
                                   int iDstW, int iDstH,
                                   bool bDarkMode, bool bPremultiplyOut)
    {
        if (iDstW <= 0 || iDstH <= 0)
            return NULL;

        std::string svgText;
        if (!LoadSvgText(hInst, uResId, bDarkMode, svgText))
            return NULL;

        // nsvgParse modifies the buffer in place.
        std::vector<char> buf(svgText.begin(), svgText.end());
        buf.push_back('\0');

        NSVGimage *pImg = nsvgParse(&buf[0], "px", 96.0f);
        if (pImg == NULL)
            return NULL;

        if (pImg->width <= 0.0f || pImg->height <= 0.0f)
        {
            nsvgDelete(pImg);
            return NULL;
        }

        NSVGrasterizer *pRast = nsvgCreateRasterizer();
        if (pRast == NULL)
        {
            nsvgDelete(pImg);
            return NULL;
        }

        const float fScaleX = (float)iDstW / pImg->width;
        const float fScaleY = (float)iDstH / pImg->height;
        const float fScale = (fScaleX < fScaleY) ? fScaleX : fScaleY;
        const float fTx = ((float)iDstW - pImg->width * fScale) * 0.5f;
        const float fTy = ((float)iDstH - pImg->height * fScale) * 0.5f;

        std::vector<unsigned char> rgba((size_t)iDstW * (size_t)iDstH * 4, 0);
        nsvgRasterize(pRast, pImg, fTx, fTy, fScale, &rgba[0], iDstW, iDstH, iDstW * 4);

        nsvgDeleteRasterizer(pRast);
        nsvgDelete(pImg);

        BITMAPINFO bmi;
        ::ZeroMemory(&bmi, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = iDstW;
        // Top-down for AlphaBlend (premultiplied), bottom-up for ImageList_Add / CreateIconIndirect (straight).
        bmi.bmiHeader.biHeight = bPremultiplyOut ? -iDstH : iDstH;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        BYTE *pDstBits = NULL;
        HBITMAP hBmp = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, (void **)&pDstBits, NULL, 0);
        if (hBmp == NULL || pDstBits == NULL)
        {
            if (hBmp != NULL)
                ::DeleteObject(hBmp);
            return NULL;
        }

        for (int y = 0; y < iDstH; ++y)
        {
            const unsigned char *pSrcRow = &rgba[(size_t)y * (size_t)iDstW * 4];
            const int dstRowIdx = bPremultiplyOut ? y : (iDstH - 1 - y);
            BYTE *pDstRow = pDstBits + (size_t)dstRowIdx * (size_t)iDstW * 4;

            for (int x = 0; x < iDstW; ++x)
            {
                const unsigned int r = pSrcRow[x * 4 + 0];
                const unsigned int g = pSrcRow[x * 4 + 1];
                const unsigned int b = pSrcRow[x * 4 + 2];
                const unsigned int a = pSrcRow[x * 4 + 3];

                if (bPremultiplyOut)
                {
                    pDstRow[x * 4 + 0] = (BYTE)((b * a + 127) / 255);
                    pDstRow[x * 4 + 1] = (BYTE)((g * a + 127) / 255);
                    pDstRow[x * 4 + 2] = (BYTE)((r * a + 127) / 255);
                    pDstRow[x * 4 + 3] = (BYTE)a;
                }
                else
                {
                    pDstRow[x * 4 + 0] = (BYTE)b;
                    pDstRow[x * 4 + 1] = (BYTE)g;
                    pDstRow[x * 4 + 2] = (BYTE)r;
                    pDstRow[x * 4 + 3] = (BYTE)a;
                }
            }
        }

        return hBmp;
    }

    HIMAGELIST CreateImageListFromSvgResources(HINSTANCE hInst,
                                                 const UINT *pResIds, int nCount,
                                                 int iIconW, int iIconH,
                                                 bool bDarkMode)
    {
        if (pResIds == NULL || nCount <= 0 || iIconW <= 0 || iIconH <= 0)
            return NULL;

        HIMAGELIST hImgList = ::ImageList_Create(iIconW, iIconH, ILC_COLOR32, nCount, 1);
        if (hImgList == NULL)
            return NULL;

        for (int i = 0; i < nCount; ++i)
        {
            HBITMAP hBmp = RenderSvgResourceToDIB(hInst, pResIds[i], iIconW, iIconH, bDarkMode, false);
            if (hBmp != NULL)
            {
                ::ImageList_Add(hImgList, hBmp, NULL);
                ::DeleteObject(hBmp);
            }
        }

        return hImgList;
    }

    HICON CreateIconFromSvgResource(HINSTANCE hInst, UINT uResId,
                                    int iSize, bool bDarkMode)
    {
        if (iSize <= 0)
            iSize = 16;

        HBITMAP hColor = RenderSvgResourceToDIB(hInst, uResId, iSize, iSize, bDarkMode, false);
        if (hColor == NULL)
            return NULL;

        // All-zero monochrome mask so Windows uses the 32bpp alpha channel cleanly.
        const int maskStride = ((iSize + 15) / 16) * 2;
        std::vector<BYTE> maskBits((size_t)maskStride * (size_t)iSize, 0);
        HBITMAP hMask = ::CreateBitmap(iSize, iSize, 1, 1, &maskBits[0]);
        if (hMask == NULL)
        {
            ::DeleteObject(hColor);
            return NULL;
        }

        ICONINFO ii = { 0 };
        ii.fIcon = TRUE;
        ii.hbmMask = hMask;
        ii.hbmColor = hColor;

        HICON hIcon = ::CreateIconIndirect(&ii);

        ::DeleteObject(hMask);
        ::DeleteObject(hColor);
        return hIcon;
    }

    bool DrawSvgResource(HDC hDC, HINSTANCE hInst, UINT uResId,
                         int iX, int iY, int iW, int iH,
                         bool bDarkMode)
    {
        if (hDC == NULL || iW <= 0 || iH <= 0)
            return false;

        CacheKey key = { uResId, iW, iH, bDarkMode };
        HBITMAP hBmp = NULL;

        std::map<CacheKey, HBITMAP>::iterator it = g_BitmapCache.find(key);
        if (it != g_BitmapCache.end())
        {
            hBmp = it->second;
        }
        else
        {
            hBmp = RenderSvgResourceToDIB(hInst, uResId, iW, iH, bDarkMode, true);
            if (hBmp == NULL)
                return false;
            g_BitmapCache[key] = hBmp;
        }

        HDC hMemDC = ::CreateCompatibleDC(hDC);
        if (hMemDC == NULL)
            return false;

        HBITMAP hOldBmp = (HBITMAP)::SelectObject(hMemDC, hBmp);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        BOOL bOk = ::AlphaBlend(hDC, iX, iY, iW, iH, hMemDC, 0, 0, iW, iH, bf);

        ::SelectObject(hMemDC, hOldBmp);
        ::DeleteDC(hMemDC);
        return bOk != FALSE;
    }

    void ClearCache()
    {
        for (std::map<CacheKey, HBITMAP>::iterator it = g_BitmapCache.begin();
             it != g_BitmapCache.end(); ++it)
        {
            if (it->second != NULL)
                ::DeleteObject(it->second);
        }
        g_BitmapCache.clear();
    }
}
