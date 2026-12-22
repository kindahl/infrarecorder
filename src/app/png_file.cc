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
#include "png_file.hh"
#include <pngpriv.h>	// FIXME: Recent versions of libpng hides functionality used by this class.

#pragma comment(lib, "msimg32.lib")

CPngFile::CPngFile() : m_ulWidth(0),m_ulHeight(0),m_hBitmap(NULL),m_pRowData(NULL)
{
}

CPngFile::~CPngFile()
{
    Close();
}

void CPngFile::ReadMemFile(png_structp pPng,png_bytep pData,png_size_t iSize)
{
    CMemFile *pMemFile = (CMemFile *)pPng->io_ptr;
    if (pMemFile->m_iRemainBytes >= iSize)
    {
        memcpy(pData,pMemFile->m_pData,iSize);
        pMemFile->m_pData += iSize;
        pMemFile->m_iRemainBytes -= iSize;
    }
    else
    {
        png_error(pPng,"io error");
    }
}

bool CPngFile::BuildBitmapFromInfo(png_infop pInfo)
{
    Close();

    if (!(pInfo->valid & PNG_INFO_IDAT) || pInfo->pixel_depth != 32 ||
        pInfo->width == 0 || pInfo->height == 0 || pInfo->row_pointers == NULL)
    {
        return false;
    }

    m_ulWidth = pInfo->width;
    m_ulHeight = pInfo->height;

    BITMAPINFO bmi;
    ::ZeroMemory(&bmi,sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)m_ulWidth;
    bmi.bmiHeader.biHeight = -(LONG)m_ulHeight; // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    BYTE *pDestBits = NULL;
    m_hBitmap = ::CreateDIBSection(NULL,&bmi,DIB_RGB_COLORS,(void **)&pDestBits,NULL,0);
    if (m_hBitmap == NULL || pDestBits == NULL)
    {
        Close();
        return false;
    }

    for (unsigned long y = 0; y < m_ulHeight; y++)
    {
        const unsigned char *pSrc = pInfo->row_pointers[y];
        BYTE *pDst = pDestBits + (size_t)y * (size_t)m_ulWidth * 4;
        for (unsigned long x = 0; x < m_ulWidth; x++)
        {
            const unsigned int r = pSrc[0];
            const unsigned int g = pSrc[1];
            const unsigned int b = pSrc[2];
            const unsigned int a = pSrc[3];

            pDst[0] = (BYTE)((b * a + 127) / 255); // B (premultiplied)
            pDst[1] = (BYTE)((g * a + 127) / 255); // G (premultiplied)
            pDst[2] = (BYTE)((r * a + 127) / 255); // R (premultiplied)
            pDst[3] = (BYTE)a;                     // A

            pSrc += 4;
            pDst += 4;
        }
    }

    return true;
}

bool CPngFile::Open(unsigned short usResourceId)
{
    HRSRC hPngResource = FindResource(NULL,MAKEINTRESOURCE(usResourceId),_T("PNG"));
    if (hPngResource == NULL)
        return false;

    unsigned long ulSize = SizeofResource(NULL,hPngResource);
    HGLOBAL hPngData = LoadResource(NULL,hPngResource);
    unsigned char *pData = (unsigned char *)LockResource(hPngData);

    if (pData == NULL)
        return false;

    // Read the data.
    CMemFile MemFile(pData,ulSize);

    // Create data structures.
    png_structp pRead = png_create_read_struct(PNG_LIBPNG_VER_STRING,0,0,0);
    png_infop pInfo = png_create_info_struct(pRead);

    png_set_read_fn(pRead,&MemFile,ReadMemFile);

    // Read entire image.
    png_read_png(pRead,pInfo,PNG_TRANSFORM_EXPAND,0);

    bool bOk = BuildBitmapFromInfo(pInfo);
    png_destroy_read_struct(&pRead,&pInfo,0);

    return bOk;
}

bool CPngFile::Open(const TCHAR *szFullPath)
{
    FILE *pFile = _wfopen(szFullPath,_T("rb"));
    if (pFile == NULL)
        return false;

    // Create data structures.
    png_structp pRead = png_create_read_struct(PNG_LIBPNG_VER_STRING,0,0,0);
    png_infop pInfo = png_create_info_struct(pRead);

    png_init_io(pRead,pFile);

    // Read entire image.
    png_read_png(pRead,pInfo,PNG_TRANSFORM_EXPAND,0);
    fclose(pFile);

    bool bOk = BuildBitmapFromInfo(pInfo);
    png_destroy_read_struct(&pRead,&pInfo,0);

    return bOk;
}

bool CPngFile::Close()
{
    bool bHadData = (m_hBitmap != NULL || m_pRowData != NULL);

    if (m_hBitmap != NULL)
    {
        ::DeleteObject(m_hBitmap);
        m_hBitmap = NULL;
    }

    if (m_pRowData != NULL)
    {
        for (unsigned long y = 0; y < m_ulHeight; y++)
            free(m_pRowData[y]);
        free(m_pRowData);
        m_pRowData = NULL;
    }

    m_ulWidth = 0;
    m_ulHeight = 0;
    return bHadData;
}

bool CPngFile::Draw(HDC hDC,int iX,int iY,int iWidth,int iHeight)
{
    if (m_hBitmap == NULL || m_ulWidth == 0 || m_ulHeight == 0)
        return false;

    if (iWidth > (int)m_ulWidth)
        iWidth = (int)m_ulWidth;

    if (iHeight > (int)m_ulHeight)
        iHeight = (int)m_ulHeight;

    if (iWidth <= 0 || iHeight <= 0)
        return false;

    HDC hMemDC = ::CreateCompatibleDC(hDC);
    if (hMemDC == NULL)
        return false;

    HBITMAP hOldBitmap = (HBITMAP)::SelectObject(hMemDC,m_hBitmap);

    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL bOk = ::AlphaBlend(hDC,iX,iY,iWidth,iHeight,hMemDC,0,0,iWidth,iHeight,bf);

    ::SelectObject(hMemDC,hOldBitmap);
    ::DeleteDC(hMemDC);

    return bOk != FALSE;
}

bool CPngFile::DrawScaled(HDC hDC,int iX,int iY,int iDestWidth,int iDestHeight)
{
    if (m_hBitmap == NULL || m_ulWidth == 0 || m_ulHeight == 0 ||
        iDestWidth <= 0 || iDestHeight <= 0)
        return false;

    HDC hMemDC = ::CreateCompatibleDC(hDC);
    if (hMemDC == NULL)
        return false;

    HBITMAP hOldBitmap = (HBITMAP)::SelectObject(hMemDC,m_hBitmap);

    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL bOk = ::AlphaBlend(hDC,iX,iY,iDestWidth,iDestHeight,
                            hMemDC,0,0,(int)m_ulWidth,(int)m_ulHeight,bf);

    ::SelectObject(hMemDC,hOldBitmap);
    ::DeleteDC(hMemDC);

    return bOk != FALSE;
}
