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

#include <math.h>
#include <vector>

#pragma comment(lib, "msimg32.lib")

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

namespace NDpiUtil
{
    inline HMODULE GetUser32Module()
    {
        static HMODULE hUser32 = ::GetModuleHandle(_T("user32.dll"));
        return hUser32;
    }

    inline UINT GetSystemDpi()
    {
        typedef UINT (WINAPI *PFN_GetDpiForSystem)();
        static PFN_GetDpiForSystem pfn = NULL;
        static bool bResolved = false;
        if (!bResolved)
        {
            bResolved = true;
            HMODULE h = GetUser32Module();
            if (h != NULL)
                pfn = (PFN_GetDpiForSystem)::GetProcAddress(h, "GetDpiForSystem");
        }
        if (pfn != NULL)
        {
            UINT uDpi = pfn();
            if (uDpi > 0)
                return uDpi;
        }
        HDC hDC = ::GetDC(NULL);
        if (hDC != NULL)
        {
            int iDpi = ::GetDeviceCaps(hDC, LOGPIXELSX);
            ::ReleaseDC(NULL, hDC);
            if (iDpi > 0)
                return (UINT)iDpi;
        }
        return 96;
    }

    inline UINT GetWindowDpi(HWND hWnd)
    {
        if (hWnd == NULL || !::IsWindow(hWnd))
            return GetSystemDpi();

        typedef UINT (WINAPI *PFN_GetDpiForWindow)(HWND);
        static PFN_GetDpiForWindow pfn = NULL;
        static bool bResolved = false;
        if (!bResolved)
        {
            bResolved = true;
            HMODULE h = GetUser32Module();
            if (h != NULL)
                pfn = (PFN_GetDpiForWindow)::GetProcAddress(h, "GetDpiForWindow");
        }
        if (pfn != NULL)
        {
            UINT uDpi = pfn(hWnd);
            if (uDpi > 0)
                return uDpi;
        }
        return GetSystemDpi();
    }

    inline int Scale(int nValue, UINT uDpi)
    {
        if (uDpi == 0)
            uDpi = 96;
        return ::MulDiv(nValue, (int)uDpi, 96);
    }

    inline int Scale(int nValue, HWND hWnd)
    {
        return Scale(nValue, GetWindowDpi(hWnd));
    }

    inline int GetSystemMetricsDpi(int nIndex, UINT uDpi)
    {
        typedef int (WINAPI *PFN_GetSystemMetricsForDpi)(int, UINT);
        static PFN_GetSystemMetricsForDpi pfn = NULL;
        static bool bResolved = false;
        if (!bResolved)
        {
            bResolved = true;
            HMODULE h = GetUser32Module();
            if (h != NULL)
                pfn = (PFN_GetSystemMetricsForDpi)::GetProcAddress(h, "GetSystemMetricsForDpi");
        }
        if (pfn != NULL)
            return pfn(nIndex, uDpi > 0 ? uDpi : 96);
        return ::GetSystemMetrics(nIndex);
    }

    inline bool GetNonClientMetricsDpi(NONCLIENTMETRICS &ncm, UINT uDpi)
    {
        ::ZeroMemory(&ncm, sizeof(ncm));
        ncm.cbSize = sizeof(ncm);

        typedef BOOL (WINAPI *PFN_SystemParametersInfoForDpi)(UINT, UINT, PVOID, UINT, UINT);
        static PFN_SystemParametersInfoForDpi pfn = NULL;
        static bool bResolved = false;
        if (!bResolved)
        {
            bResolved = true;
            HMODULE h = GetUser32Module();
            if (h != NULL)
                pfn = (PFN_SystemParametersInfoForDpi)::GetProcAddress(h, "SystemParametersInfoForDpi");
        }
        if (pfn != NULL)
        {
            if (pfn(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0, uDpi > 0 ? uDpi : 96))
                return true;
        }
        return ::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0) != FALSE;
    }

    inline HFONT CreateGuiFont(UINT uDpi, bool bBold = false, bool bUnderline = false,
                               int iPointSize = 0, const TCHAR *szFaceName = NULL)
    {
        if (uDpi == 0)
            uDpi = 96;

        LOGFONT lf = { 0 };
        NONCLIENTMETRICS ncm;
        if (GetNonClientMetricsDpi(ncm, uDpi))
        {
            lf = ncm.lfMessageFont;
        }
        else if (::GetObject(AtlGetDefaultGuiFont(), sizeof(LOGFONT), &lf) != sizeof(LOGFONT))
        {
            return AtlGetDefaultGuiFont();
        }

        if (bBold)
            lf.lfWeight = FW_BOLD;
        if (bUnderline)
            lf.lfUnderline = TRUE;
        if (iPointSize > 0)
            lf.lfHeight = -::MulDiv(iPointSize, (int)uDpi, 72);
        if (szFaceName != NULL && szFaceName[0] != _T('\0'))
            lstrcpyn(lf.lfFaceName, szFaceName, LF_FACESIZE);

        HFONT hFont = ::CreateFontIndirect(&lf);
        return hFont != NULL ? hFont : AtlGetDefaultGuiFont();
    }

    inline HFONT CreateMenuFont(UINT uDpi)
    {
        if (uDpi == 0)
            uDpi = 96;

        NONCLIENTMETRICS ncm;
        if (GetNonClientMetricsDpi(ncm, uDpi))
        {
            HFONT hFont = ::CreateFontIndirect(&ncm.lfMenuFont);
            if (hFont != NULL)
                return hFont;
        }
        return CreateGuiFont(uDpi);
    }

    inline HFONT GetControlFontOrGui(HWND hWnd)
    {
        if (hWnd != NULL && ::IsWindow(hWnd))
        {
            HFONT hFont = (HFONT)::SendMessage(hWnd, WM_GETFONT, 0, 0);
            if (hFont != NULL)
                return hFont;
        }
        return AtlGetDefaultGuiFont();
    }

    inline HICON LoadScaledIcon(HINSTANCE hInst, LPCTSTR lpName, int iSize)
    {
        if (iSize <= 0)
            iSize = 16;
        HICON hIcon = (HICON)::LoadImage(hInst, lpName, IMAGE_ICON, iSize, iSize, LR_DEFAULTCOLOR);
        if (hIcon == NULL)
            hIcon = (HICON)::LoadImage(hInst, lpName, IMAGE_ICON, iSize, iSize, LR_SHARED);
        return hIcon;
    }

    inline BYTE ClampByte(double v)
    {
        if (v <= 0.0)
            return 0;
        if (v >= 255.0)
            return 255;
        return (BYTE)(v + 0.5);
    }

    inline BYTE ClampByteMax(double v, BYTE maxVal)
    {
        if (v <= 0.0)
            return 0;
        if (v >= (double)maxVal)
            return maxVal;
        return (BYTE)(v + 0.5);
    }

    inline HBITMAP CreateScaledDIBFromResource(HINSTANCE hInst, UINT uResId, int nTileCount,
                                               int iDstTileW, int iDstTileH,
                                               bool bUseColorKey = false,
                                               COLORREF crColorKey = RGB(255, 0, 255),
                                               bool bPremultiplyOut = false)
    {
        if (nTileCount <= 0 || iDstTileW <= 0 || iDstTileH <= 0)
            return NULL;

        HBITMAP hSrcBmp = (HBITMAP)::LoadImage(hInst, MAKEINTRESOURCE(uResId),
                                               IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
        if (hSrcBmp == NULL)
            return NULL;

        BITMAP bm = { 0 };
        if (::GetObject(hSrcBmp, sizeof(bm), &bm) != sizeof(bm) ||
            bm.bmWidth <= 0 || bm.bmHeight <= 0)
        {
            ::DeleteObject(hSrcBmp);
            return NULL;
        }

        const int iSrcTotalW = bm.bmWidth;
        const int iSrcH = bm.bmHeight;
        const int iSrcTileW = iSrcTotalW / nTileCount;
        if (iSrcTileW <= 0)
        {
            ::DeleteObject(hSrcBmp);
            return NULL;
        }

        // Normalize source into top-down 32bpp straight-alpha BGRA buffer.
        std::vector<BYTE> srcBGRA((size_t)iSrcTotalW * (size_t)iSrcH * 4);
        const BYTE keyR = GetRValue(crColorKey);
        const BYTE keyG = GetGValue(crColorKey);
        const BYTE keyB = GetBValue(crColorKey);

        if (bm.bmBits != NULL && (bm.bmBitsPixel == 32 || bm.bmBitsPixel == 24))
        {
            const BYTE *pBase = (const BYTE *)bm.bmBits;
            const int iStride = bm.bmWidthBytes;
            const bool bBottomUp = true; // LoadImage DIB sections are bottom-up for positive biHeight.

            // Double-check orientation via DIBSECTION header when available.
            DIBSECTION ds = { 0 };
            bool bTopDown = false;
            if (::GetObject(hSrcBmp, sizeof(ds), &ds) == sizeof(ds))
                bTopDown = (ds.dsBmih.biHeight < 0);
            (void)bBottomUp;

            for (int y = 0; y < iSrcH; ++y)
            {
                const int srcRowIdx = bTopDown ? y : (iSrcH - 1 - y);
                const BYTE *pSrcRow = pBase + (size_t)srcRowIdx * (size_t)iStride;
                BYTE *pDstRow = &srcBGRA[(size_t)y * (size_t)iSrcTotalW * 4];

                if (bm.bmBitsPixel == 32)
                {
                    for (int x = 0; x < iSrcTotalW; ++x)
                    {
                        BYTE b = pSrcRow[x * 4 + 0];
                        BYTE g = pSrcRow[x * 4 + 1];
                        BYTE r = pSrcRow[x * 4 + 2];
                        BYTE a = pSrcRow[x * 4 + 3];
                        if (bUseColorKey && r == keyR && g == keyG && b == keyB)
                            a = 0;
                        pDstRow[x * 4 + 0] = b;
                        pDstRow[x * 4 + 1] = g;
                        pDstRow[x * 4 + 2] = r;
                        pDstRow[x * 4 + 3] = a;
                    }
                }
                else // 24bpp
                {
                    for (int x = 0; x < iSrcTotalW; ++x)
                    {
                        BYTE b = pSrcRow[x * 3 + 0];
                        BYTE g = pSrcRow[x * 3 + 1];
                        BYTE r = pSrcRow[x * 3 + 2];
                        BYTE a = (bUseColorKey && r == keyR && g == keyG && b == keyB) ? 0 : 255;
                        pDstRow[x * 4 + 0] = b;
                        pDstRow[x * 4 + 1] = g;
                        pDstRow[x * 4 + 2] = r;
                        pDstRow[x * 4 + 3] = a;
                    }
                }
            }
        }
        else
        {
            BITMAPINFO bmiSrc;
            ::ZeroMemory(&bmiSrc, sizeof(bmiSrc));
            bmiSrc.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmiSrc.bmiHeader.biWidth = iSrcTotalW;
            bmiSrc.bmiHeader.biHeight = -iSrcH; // top-down
            bmiSrc.bmiHeader.biPlanes = 1;
            bmiSrc.bmiHeader.biBitCount = 32;
            bmiSrc.bmiHeader.biCompression = BI_RGB;

            HDC hScreenDC = ::GetDC(NULL);
            int iGot = hScreenDC != NULL ? ::GetDIBits(hScreenDC, hSrcBmp, 0, iSrcH,
                                                       &srcBGRA[0], &bmiSrc, DIB_RGB_COLORS) : 0;
            if (hScreenDC != NULL)
                ::ReleaseDC(NULL, hScreenDC);

            if (iGot == 0)
            {
                ::DeleteObject(hSrcBmp);
                return NULL;
            }

            if (bUseColorKey || bm.bmBitsPixel < 32)
            {
                for (size_t i = 0; i < (size_t)iSrcTotalW * (size_t)iSrcH; ++i)
                {
                    BYTE b = srcBGRA[i * 4 + 0];
                    BYTE g = srcBGRA[i * 4 + 1];
                    BYTE r = srcBGRA[i * 4 + 2];
                    if (bUseColorKey && r == keyR && g == keyG && b == keyB)
                        srcBGRA[i * 4 + 3] = 0;
                    else if (bm.bmBitsPixel < 32)
                        srcBGRA[i * 4 + 3] = 255;
                }
            }
        }

        ::DeleteObject(hSrcBmp);

        const int iDstTotalW = iDstTileW * nTileCount;
        BITMAPINFO bmiDst;
        ::ZeroMemory(&bmiDst, sizeof(bmiDst));
        bmiDst.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmiDst.bmiHeader.biWidth = iDstTotalW;
        bmiDst.bmiHeader.biHeight = iDstTileH; // bottom-up DIB for GDI/UpdateLayeredWindow compatibility
        bmiDst.bmiHeader.biPlanes = 1;
        bmiDst.bmiHeader.biBitCount = 32;
        bmiDst.bmiHeader.biCompression = BI_RGB;

        BYTE *pDstBits = NULL;
        HBITMAP hDstBmp = ::CreateDIBSection(NULL, &bmiDst, DIB_RGB_COLORS, (void **)&pDstBits, NULL, 0);
        if (hDstBmp == NULL || pDstBits == NULL)
        {
            if (hDstBmp != NULL)
                ::DeleteObject(hDstBmp);
            return NULL;
        }

        const bool bDownX = (iSrcTileW > iDstTileW);
        const bool bDownY = (iSrcH > iDstTileH);

        for (int t = 0; t < nTileCount; ++t)
        {
            const int srcTileX0 = t * iSrcTileW;
            const int dstTileX0 = t * iDstTileW;

            if (iSrcTileW == iDstTileW && iSrcH == iDstTileH)
            {
                // Exact 1:1 copy per tile.
                for (int dy = 0; dy < iDstTileH; ++dy)
                {
                    const BYTE *pSrcRow = &srcBGRA[(size_t)dy * (size_t)iSrcTotalW * 4 + (size_t)srcTileX0 * 4];
                    BYTE *pDstRow = pDstBits + (size_t)(iDstTileH - 1 - dy) * (size_t)iDstTotalW * 4 + (size_t)dstTileX0 * 4;
                    for (int dx = 0; dx < iDstTileW; ++dx)
                    {
                        BYTE b = pSrcRow[dx * 4 + 0];
                        BYTE g = pSrcRow[dx * 4 + 1];
                        BYTE r = pSrcRow[dx * 4 + 2];
                        BYTE a = pSrcRow[dx * 4 + 3];
                        if (bPremultiplyOut)
                        {
                            b = (BYTE)((b * a + 127) / 255);
                            g = (BYTE)((g * a + 127) / 255);
                            r = (BYTE)((r * a + 127) / 255);
                        }
                        pDstRow[dx * 4 + 0] = b;
                        pDstRow[dx * 4 + 1] = g;
                        pDstRow[dx * 4 + 2] = r;
                        pDstRow[dx * 4 + 3] = a;
                    }
                }
                continue;
            }

            if (bDownX || bDownY)
            {
                // Area/box averaging in premultiplied alpha space within tile bounds.
                const double scaleX = (double)iSrcTileW / (double)iDstTileW;
                const double scaleY = (double)iSrcH / (double)iDstTileH;

                for (int dy = 0; dy < iDstTileH; ++dy)
                {
                    double sy0 = dy * scaleY;
                    double sy1 = (dy + 1) * scaleY;
                    int iy0 = (int)floor(sy0);
                    int iy1 = (int)ceil(sy1);
                    if (iy0 < 0) iy0 = 0;
                    if (iy1 > iSrcH) iy1 = iSrcH;

                    BYTE *pDstRow = pDstBits + (size_t)(iDstTileH - 1 - dy) * (size_t)iDstTotalW * 4 + (size_t)dstTileX0 * 4;

                    for (int dx = 0; dx < iDstTileW; ++dx)
                    {
                        double sx0 = dx * scaleX;
                        double sx1 = (dx + 1) * scaleX;
                        int ix0 = (int)floor(sx0);
                        int ix1 = (int)ceil(sx1);
                        if (ix0 < 0) ix0 = 0;
                        if (ix1 > iSrcTileW) ix1 = iSrcTileW;

                        double sumB = 0.0, sumG = 0.0, sumR = 0.0, sumA = 0.0, sumW = 0.0;

                        for (int sy = iy0; sy < iy1; ++sy)
                        {
                            double wy = min((double)(sy + 1), sy1) - max((double)sy, sy0);
                            if (wy <= 0.0) continue;
                            const BYTE *pSrcRow = &srcBGRA[(size_t)sy * (size_t)iSrcTotalW * 4 + (size_t)srcTileX0 * 4];

                            for (int sx = ix0; sx < ix1; ++sx)
                            {
                                double wx = min((double)(sx + 1), sx1) - max((double)sx, sx0);
                                if (wx <= 0.0) continue;
                                double w = wx * wy;
                                double a = (double)pSrcRow[sx * 4 + 3];
                                sumB += (double)pSrcRow[sx * 4 + 0] * a * w;
                                sumG += (double)pSrcRow[sx * 4 + 1] * a * w;
                                sumR += (double)pSrcRow[sx * 4 + 2] * a * w;
                                sumA += a * w;
                                sumW += w;
                            }
                        }

                        if (sumW > 0.0)
                        {
                            BYTE outA = ClampByte(sumA / sumW);
                            if (bPremultiplyOut)
                            {
                                pDstRow[dx * 4 + 0] = ClampByteMax((sumB / sumW) / 255.0, outA);
                                pDstRow[dx * 4 + 1] = ClampByteMax((sumG / sumW) / 255.0, outA);
                                pDstRow[dx * 4 + 2] = ClampByteMax((sumR / sumW) / 255.0, outA);
                                pDstRow[dx * 4 + 3] = outA;
                            }
                            else if (outA > 0 && sumA > 0.0)
                            {
                                pDstRow[dx * 4 + 0] = ClampByte(sumB / sumA);
                                pDstRow[dx * 4 + 1] = ClampByte(sumG / sumA);
                                pDstRow[dx * 4 + 2] = ClampByte(sumR / sumA);
                                pDstRow[dx * 4 + 3] = outA;
                            }
                            else
                            {
                                pDstRow[dx * 4 + 0] = 0;
                                pDstRow[dx * 4 + 1] = 0;
                                pDstRow[dx * 4 + 2] = 0;
                                pDstRow[dx * 4 + 3] = 0;
                            }
                        }
                    }
                }
            }
            else
            {
                // Bilinear upsampling in premultiplied alpha space clamped strictly inside tile.
                const double scaleX = (double)iSrcTileW / (double)iDstTileW;
                const double scaleY = (double)iSrcH / (double)iDstTileH;

                for (int dy = 0; dy < iDstTileH; ++dy)
                {
                    double sy = (dy + 0.5) * scaleY - 0.5;
                    int y0 = (int)floor(sy);
                    double fy = sy - y0;
                    int y1 = y0 + 1;
                    if (y0 < 0) y0 = 0;
                    if (y0 >= iSrcH) y0 = iSrcH - 1;
                    if (y1 < 0) y1 = 0;
                    if (y1 >= iSrcH) y1 = iSrcH - 1;

                    const BYTE *pSrcRow0 = &srcBGRA[(size_t)y0 * (size_t)iSrcTotalW * 4 + (size_t)srcTileX0 * 4];
                    const BYTE *pSrcRow1 = &srcBGRA[(size_t)y1 * (size_t)iSrcTotalW * 4 + (size_t)srcTileX0 * 4];
                    BYTE *pDstRow = pDstBits + (size_t)(iDstTileH - 1 - dy) * (size_t)iDstTotalW * 4 + (size_t)dstTileX0 * 4;

                    for (int dx = 0; dx < iDstTileW; ++dx)
                    {
                        double sx = (dx + 0.5) * scaleX - 0.5;
                        int x0 = (int)floor(sx);
                        double fx = sx - x0;
                        int x1 = x0 + 1;
                        if (x0 < 0) x0 = 0;
                        if (x0 >= iSrcTileW) x0 = iSrcTileW - 1;
                        if (x1 < 0) x1 = 0;
                        if (x1 >= iSrcTileW) x1 = iSrcTileW - 1;

                        const double w00 = (1.0 - fx) * (1.0 - fy);
                        const double w10 = fx * (1.0 - fy);
                        const double w01 = (1.0 - fx) * fy;
                        const double w11 = fx * fy;

                        const BYTE *c00 = pSrcRow0 + x0 * 4;
                        const BYTE *c10 = pSrcRow0 + x1 * 4;
                        const BYTE *c01 = pSrcRow1 + x0 * 4;
                        const BYTE *c11 = pSrcRow1 + x1 * 4;

                        const double a00 = c00[3], a10 = c10[3], a01 = c01[3], a11 = c11[3];
                        const double sumA = a00 * w00 + a10 * w10 + a01 * w01 + a11 * w11;
                        const double sumB = c00[0] * a00 * w00 + c10[0] * a10 * w10 + c01[0] * a01 * w01 + c11[0] * a11 * w11;
                        const double sumG = c00[1] * a00 * w00 + c10[1] * a10 * w10 + c01[1] * a01 * w01 + c11[1] * a11 * w11;
                        const double sumR = c00[2] * a00 * w00 + c10[2] * a10 * w10 + c01[2] * a01 * w01 + c11[2] * a11 * w11;

                        BYTE outA = ClampByte(sumA);
                        if (bPremultiplyOut)
                        {
                            pDstRow[dx * 4 + 0] = ClampByteMax(sumB / 255.0, outA);
                            pDstRow[dx * 4 + 1] = ClampByteMax(sumG / 255.0, outA);
                            pDstRow[dx * 4 + 2] = ClampByteMax(sumR / 255.0, outA);
                            pDstRow[dx * 4 + 3] = outA;
                        }
                        else if (outA > 0 && sumA > 0.0)
                        {
                            pDstRow[dx * 4 + 0] = ClampByte(sumB / sumA);
                            pDstRow[dx * 4 + 1] = ClampByte(sumG / sumA);
                            pDstRow[dx * 4 + 2] = ClampByte(sumR / sumA);
                            pDstRow[dx * 4 + 3] = outA;
                        }
                        else
                        {
                            pDstRow[dx * 4 + 0] = 0;
                            pDstRow[dx * 4 + 1] = 0;
                            pDstRow[dx * 4 + 2] = 0;
                            pDstRow[dx * 4 + 3] = 0;
                        }
                    }
                }
            }
        }

        return hDstBmp;
    }

    inline HIMAGELIST CreateScaledImageList(HINSTANCE hInst, UINT uResId, int nTileCount,
                                            int iDstTileW, int iDstTileH,
                                            bool bUseColorKey = false,
                                            COLORREF crColorKey = RGB(255, 0, 255))
    {
        HBITMAP hBmp = CreateScaledDIBFromResource(hInst, uResId, nTileCount,
                                                   iDstTileW, iDstTileH,
                                                   bUseColorKey, crColorKey, false);
        if (hBmp == NULL)
            return NULL;

        HIMAGELIST hImgList = ::ImageList_Create(iDstTileW, iDstTileH, ILC_COLOR32, nTileCount, 1);
        if (hImgList != NULL)
            ::ImageList_Add(hImgList, hBmp, NULL);

        ::DeleteObject(hBmp);
        return hImgList;
    }
}
