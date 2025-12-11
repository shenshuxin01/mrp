#ifndef _MRPEDITWND_H
#define _MRPEDITWND_H

#include "window.h"

enum WinIds
{
	MRP_EDIT1 = 1,  //各个编辑框ID
	MRP_EDIT2,
	MRP_EDIT3,
	MRP_EDIT4,
	MRP_EDIT5,
	MRP_EDIT6,
	MRP_EDIT7,
	MRP_TITLEBAR,
	MRP_TOOLBAR,
	MRP_BTN_SAVE,   //保存修改按钮ID
	MRP_SCRVIEW,    //滚动视图窗口ID
	MRP_OPTMENU,    //主菜单
	MRP_FILELIST,   //列表窗口
	MRP_PLATOPEN,
	MRP_EXTMENU     //解压菜单
};

//数据结构
typedef struct SMP_MrpEdit_Data
{
	char mrpName[128];     //待处理mrp文件名
	BOOL modified;    //修改标志
	int32 index;      //
	HWND hScrview;    //滚动视图窗口句柄 
	HWND hContent;
}MRPDATA, *PMRPDATA;

//只用作编辑框的缓存
typedef struct MrpInfo
{
	UCHAR filename[24];  //文件名
	UCHAR appname[48];   //应用名
	UCHAR code[34];      //序列号
	UCHAR appidstr[22];  //APPID字串形式
	UCHAR appverstr[22]; //应用版本字串
	UCHAR vender[80];    //作者
	UCHAR descrip[128];  //应用描述
}MRPHEADERINFO;


LRESULT MrpEdit_WndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam);

#endif