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

#include <string>
#include <commdlg.h>
#include <shobjidl.h>
#include <atldlgs.h>

namespace NFileDialogUtil
{
    inline std::wstring BuildLegacyFilterString(const COMDLG_FILTERSPEC *pFilters,UINT uFilterCount)
    {
        std::wstring sFilter;
        if (pFilters != NULL && uFilterCount > 0)
        {
            for (UINT i = 0; i < uFilterCount; ++i)
            {
                if (pFilters[i].pszName != NULL && pFilters[i].pszSpec != NULL)
                {
                    sFilter.append(pFilters[i].pszName);
                    sFilter.push_back(L'\0');
                    sFilter.append(pFilters[i].pszSpec);
                    sFilter.push_back(L'\0');
                }
            }
        }

        if (sFilter.empty())
            sFilter.push_back(L'\0');
        sFilter.push_back(L'\0');
        return sFilter;
    }

    inline bool ShowSaveFileDialog(HWND hWndParent,LPCTSTR lpszDefExt,
        LPCTSTR lpszDefaultFileName,bool bOverwritePrompt,
        const COMDLG_FILTERSPEC *pFilters,UINT uFilterCount,
        TCHAR *szOutPath,size_t cchOutPath)
    {
        if (szOutPath == NULL || cchOutPath == 0)
            return false;

        szOutPath[0] = _T('\0');

#if (_WIN32_WINNT >= 0x0600)
        DWORD dwOptions = FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR;
        if (bOverwritePrompt)
            dwOptions |= FOS_OVERWRITEPROMPT;

        WTL::CShellFileSaveDialog dlg(lpszDefaultFileName,dwOptions,lpszDefExt,
            pFilters,uFilterCount);
        if (!dlg.IsNull())
        {
            if (dlg.DoModal(hWndParent) == IDOK)
            {
                HRESULT hr = dlg.GetFilePath(szOutPath,static_cast<int>(cchOutPath));
                return SUCCEEDED(hr) && szOutPath[0] != _T('\0');
            }
            return false;
        }
#endif

        // Fallback without OFN_ENABLEHOOK to avoid legacy shell hook crashes.
        std::wstring sFilter = BuildLegacyFilterString(pFilters,uFilterCount);
        if (lpszDefaultFileName != NULL)
            lstrcpyn(szOutPath,lpszDefaultFileName,static_cast<int>(cchOutPath));

        OPENFILENAME ofn;
        ZeroMemory(&ofn,sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hWndParent;
        ofn.lpstrFilter = (pFilters != NULL && uFilterCount > 0) ? sFilter.c_str() : NULL;
        ofn.lpstrFile = szOutPath;
        ofn.nMaxFile = static_cast<DWORD>(cchOutPath);
        ofn.lpstrDefExt = lpszDefExt;
        ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
            (bOverwritePrompt ? OFN_OVERWRITEPROMPT : 0);

        if (::GetSaveFileName(&ofn))
            return szOutPath[0] != _T('\0');

        szOutPath[0] = _T('\0');
        return false;
    }

    inline bool ShowOpenFileDialog(HWND hWndParent,
        const COMDLG_FILTERSPEC *pFilters,UINT uFilterCount,
        TCHAR *szOutPath,size_t cchOutPath)
    {
        if (szOutPath == NULL || cchOutPath == 0)
            return false;

        szOutPath[0] = _T('\0');

#if (_WIN32_WINNT >= 0x0600)
        DWORD dwOptions = FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST |
            FOS_FILEMUSTEXIST | FOS_NOCHANGEDIR;

        WTL::CShellFileOpenDialog dlg(NULL,dwOptions,NULL,pFilters,uFilterCount);
        if (!dlg.IsNull())
        {
            if (dlg.DoModal(hWndParent) == IDOK)
            {
                HRESULT hr = dlg.GetFilePath(szOutPath,static_cast<int>(cchOutPath));
                return SUCCEEDED(hr) && szOutPath[0] != _T('\0');
            }
            return false;
        }
#endif

        // Fallback without OFN_ENABLEHOOK to avoid legacy shell hook crashes.
        std::wstring sFilter = BuildLegacyFilterString(pFilters,uFilterCount);

        OPENFILENAME ofn;
        ZeroMemory(&ofn,sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hWndParent;
        ofn.lpstrFilter = (pFilters != NULL && uFilterCount > 0) ? sFilter.c_str() : NULL;
        ofn.lpstrFile = szOutPath;
        ofn.nMaxFile = static_cast<DWORD>(cchOutPath);
        ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

        if (::GetOpenFileName(&ofn))
            return szOutPath[0] != _T('\0');

        szOutPath[0] = _T('\0');
        return false;
    }

    inline bool ShowFolderPickerDialog(HWND hWndParent,LPCTSTR lpszTitle,
        TCHAR *szOutPath,size_t cchOutPath)
    {
        if (szOutPath == NULL || cchOutPath == 0)
            return false;

        szOutPath[0] = _T('\0');

#if (_WIN32_WINNT >= 0x0600)
        DWORD dwOptions = FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM |
            FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR;

        WTL::CShellFileOpenDialog dlg(NULL,dwOptions);
        if (!dlg.IsNull())
        {
            if (lpszTitle != NULL && lpszTitle[0] != _T('\0'))
                dlg.GetPtr()->SetTitle(lpszTitle);

            if (dlg.DoModal(hWndParent) == IDOK)
            {
                HRESULT hr = dlg.GetFilePath(szOutPath,static_cast<int>(cchOutPath));
                return SUCCEEDED(hr) && szOutPath[0] != _T('\0');
            }
            return false;
        }
#endif

        WTL::CFolderDialog folderDlg(hWndParent,lpszTitle,
            BIF_NEWDIALOGSTYLE | BIF_RETURNONLYFSDIRS);
        if (folderDlg.DoModal() == IDOK)
        {
            lstrcpyn(szOutPath,folderDlg.GetFolderPath(),static_cast<int>(cchOutPath));
            return szOutPath[0] != _T('\0');
        }

        return false;
    }
}
