#ifndef _MRP_EXTRACT_H
#define _MRP_EXTRACT_H

#include "window.h"


typedef struct MrpFilesInfo
{
	char filename[40];
	uint8 type;
	//int32 length;
}MRPFILESINFO, *PMRPFILESINFO;

/*
解压MRP

返回：
   >0 解压成功数目
   MR_FAILED 失败 

参数：
MrpName:
	需要解压的mrp完整文件名
ToDir:
	解压文件存放的目录

*/
int32 ExtractMrp(PSTR MrpName, PSTR ToDir);

/* 读取mrp文件里的所有文件名
 * ReadMrpFiles
 * 参数：
 *     mrp文件名
 * 返回值：
 *     存储mrp文件列表的结构体指针
 */
int32 ReadMrpFiles(PSTR mrpname); //

VOID ShowMrpExtractWnd(HWND hParent, PSTR name);

LRESULT Mrp_Extract_WndProc(HWND hDlg, UINT Msg, WPARAM wParam, LPARAM lParam);

#endif