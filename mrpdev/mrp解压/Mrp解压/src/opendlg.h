#ifndef _OPENDLG_H
#define _OPENDLG_H

#include "window.h"

/*
调用打开对话框(通用)
参数 filetype 文件类型，见类型枚举
选择文件后，在WM_SHOW获取文件名
*/
VOID ShowOpenDlg(WID wndid, DWORD filetype);

//注册窗口函数
LRESULT OpenDlg_WndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam);

#endif
