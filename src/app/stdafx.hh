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

#pragma warning (disable: 4100)		// "unreferenced formal parameter".
#pragma warning (disable: 4706)		// "assignment within conditional expression".

// Change these values to use different versions.
#define WINVER			0x0601
#define _WIN32_WINNT	0x0601
#define _WIN32_IE		0x0700
#define _RICHEDIT_VER	0x0100

#define VERSION_COMPATIBILITY_CHECK

#include <atlbase.h>
#include <atlapp.h>

extern CAppModule _Module;

#include <atlwin.h>
#include <atlframe.h>
#include <atlctrls.h>
#include <atldlgs.h>
// CMainFrame populates m_CmdBar.m_hImageList and m_CmdBar.m_arrCommand directly
// without populating WTL 10's m_arrVistaBitmap; disable Vista menu bitmap mode
// to prevent E_BOUNDS (0x8000000B) in CCommandBarCtrlImpl::OnInitMenuPopup.
#define _WTL_CMDBAR_VISTA_MENUS 0
#include <atlctrlw.h>
#include <atlctrlx.h>		// CWaitCursor
#include <atlsplit.h>		// CSplitterWindowImpl
#include <htmlhelp.h>
#include <dbt.h>            // WM_DEVICECHANGE.
#include "atl_compat.hh"

#include <ckcore/types.hh>
using namespace ckcore;

// Manifest.
#if defined _M_IX86
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_IA64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='ia64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

// Button image list support.
#if (_WIN32_WINNT < 0x501)
#define BUTTON_IMAGELIST_ALIGN_CENTER   4

typedef struct
{
    HIMAGELIST  himl;   // Index: Normal, hot pushed, disabled. If count is less than 4, we use index 1
    RECT        margin; // Margin around icon.
    UINT        uAlign;
} BUTTON_IMAGELIST, *PBUTTON_IMAGELIST;

#define BCM_FIRST               0x1600
#define BCM_SETIMAGELIST        (BCM_FIRST + 0x0002)
#endif
