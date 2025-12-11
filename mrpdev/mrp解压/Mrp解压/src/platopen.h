#ifndef _PLAT_OPEN_FILE
#define _PLAT_OPEN_FILE

#include "window.h"

/*调用平台打开文件
 * listener : 获取选中文件名的窗口
 */
VOID Plat_OpenFile(VOID);
VOID Plat_OpenFile2(HWND listener);
VOID Plat_SelDir(VOID);
BOOL SwitchDisk(const char* strDisk);  //strDisk为目录字符串,如"A:/","B:/"

LRESULT Plat_Open_WndProc(HWND hDlg, UINT Msg, WPARAM wParam, LPARAM lParam);

#endif