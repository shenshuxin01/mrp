/*
** mrpeditwnd.c: the implements of mrpeditwnd.h
** 
** E界网(mrpej.com)发行
** Copyright (C) 2010-2011 zhujianbin AS.  All rights reserved.
**
** Create date: 2011-2-18 by zhujianbin
**
** MRP信息编辑模块
** It may not be redistributed under any circumstances.
*/

#include "mrpeditwnd.h"
#include "topwnd.h"
#include "string.h"
#include "i18n.h"
#include "smp.h"
#include "bmp.h"
#include "mrc_exb.h"
#include "mrpextract.h"
#include "opendlg.h"
#include "comfun.h"

#include "smp_label.h"
#include "smp_toolbar.h"
#include "smp_button.h"
#include "smp_scrollview.h"
#include "smp_edit.h"
#include "smp_menuwnd.h"
#include "smp_menu.h"
#include "smp_msgbox.h"
#include "smp_textinfo.h"
#include "smp_titlebar.h"
#include "smp_list.h"

//#include "mrc_base_i.h"

//mrp头信息结构体
MRPHEADERINFO MrpInfo;

//菜单项
static const DWORD miOptions[] = 
{
	STR_FILE, //0.文件
	STR_ABOUT,//1.关于
	STR_EXIT     //2.返回
};

static const DWORD miFile[] = 
{
	STR_OPEN,//3.打开
	STR_EXTRACT,//4.解压
	STR_SAVE//5.保存
};

//1.写入MRP
int32 WriteToMrp(HWND hWnd);
//读取mrp信息
VOID ReadMrpInfo(HWND hWnd);

//1.从文件路径获取文件名，返回文件名指针
PSTR ExtractFileName(PSTR path)
{
	PSTR post, name;
	int32 len, i;

	len = mrc_strlen(path);
	post = path;
	for(i=0; i<len; i++)
	{
		if(*post == '/')
		{
			post++;
			if(*post == '/')
			{
				post++;
				break;
			}
		}
		post++;
	}
	len = (mrc_strlen(post) + 1);
	name = (PSTR)mrc_malloc(len);
	mrc_memset(name, 0, len);
	mrc_memcpy(name, post, len-1);

	return name;
}

//显示菜单
static VOID MRP_Opt_Menu(HWND hWnd)
{
	PMRPDATA pData = _GET_WINDATA(hWnd, PMRPDATA);
	SMP_Menu_ClearMenuItems();
	SMP_Menu_SetMenuItem2(0, miOptions, TABLESIZE(miOptions));
	SMP_Menu_SetMenuItem2(TABLESIZE(miOptions), miFile, TABLESIZE(miFile));
	SMP_Menu_SetSubMenu(0, TABLESIZE(miOptions));

	if(mrc_strlen(pData->mrpName) == 0)
	{
		SMP_Menu_DisableMenuItem(4, 1); 
		SMP_Menu_DisableMenuItem(5, 1); 
	}

	SMP_Menu_Popup(MRP_OPTMENU, SMP_MENUS_BOTTOMLEFT, hWnd, 0, _HEIGHT(hWnd) - SMP_TOOLBAR_HEIGHT, NULL);
}


//主窗口函数
LRESULT MrpEdit_WndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	PMRPDATA pData = _GET_WINDATA(hWnd, PMRPDATA);
	HWND hControl;

	switch(Msg)
	{

	case WM_CREATE:
	{
		int y = 2;            //控件Y坐标
		uint32 bgclr;         //输入框背景

		pData = SGL_MALLOC(sizeof(MRPDATA));
		if(!pData){
			SGL_TRACE("%s, %d: memory out\n", __FILE__, __LINE__);
			return 1;
		}

		SGL_MEMSET(pData, 0, sizeof(MRPDATA));
		_SET_WINDATA(hWnd, pData);
		//初始化mrp信息结构
		SGL_MEMSET(&MrpInfo, 0, sizeof(MRPHEADERINFO));

		_BGCOLOR(hWnd) = COLOR_MAIN_BG;
		_FGCOLOR(hWnd) = COLOR_lightwhite ;
		bgclr = COLOR_controlbg;

		//创建标题栏
		hControl = SGL_CreateWindow(
			SMP_Titlebar_WndProc,
			0, 0, 
			SCREEN_WIDTH, SMP_HEADER_HEIGHT,
			MRP_TITLEBAR, 
			SMP_TITLEBAR_STATIC,
			0);
		_FGCOLOR(hControl) = COLOR_user3;
		SMP_Titlebar_SetContent(hControl, BMP_ICO1, SGL_LoadString(STR_TITLE_MRP));
		SGL_AddChildWindow(hWnd, hControl);

		//创建滚动视图容器窗口，除titlebar和toolbar以外的客户区都应当交给他
		pData->hScrview = SGL_CreateWindow(
			SMP_ScrollView_WndProc,
			0 , SMP_HEADER_HEIGHT,
			SMP_CONTENT_VIEW_WIDTH, SMP_CONTENT_VIEW_HEIGHT,
			MRP_SCRVIEW,
			WS_CHILD|WS_TABSTOP,
			0);
		//获取滚动视图容器
		pData->hContent =  SMP_ScrollView_GetContentView(pData->hScrview);
		
		//创建标签，1.显示名
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			0, WS_TABSTOP|SMP_LABELS_STATIC, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_FNAME), 500);
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//1.显示名创建编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT1, WS_TABSTOP, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_FNAME), MrpInfo.appname, 48);
		_LISTENER(hControl) = hWnd;   // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent, hControl);
		y += 28;

		//创建标签，2.内部名
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_APPNAME), 500 );
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//2.内部名创建编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT2, WS_TABSTOP|ES_ALPHA, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_APPNAME), MrpInfo.filename, 24);
		_LISTENER(hControl) = hWnd; // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;

		//创建标签，3.序列号
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_SID), 500 );
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//3.序列号创建编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT3, WS_TABSTOP|ES_ALPHA, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_SID), MrpInfo.code, 34);
		_LISTENER(hControl) = hWnd; // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;

		//创建标签，4.APPID标签
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl, RESID_INVALID, SGL_LoadString(STR_MRP_APPID), 500 );
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent, hControl);
		y += SMP_ITEM_HEIGHT;

		//4.APPID编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT4, WS_TABSTOP|ES_NUM, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_APPID), MrpInfo.appidstr, 22);
		_LISTENER(hControl) = hWnd; // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;

		//创建标签，5.版本ID标签
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_APPVER), 500 );
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//5.版本ID编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT5, WS_TABSTOP|ES_NUM, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_APPVER), MrpInfo.appverstr, 22);
		_LISTENER(hControl) = hWnd; // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;
		
		//创建标签，6.开发商
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_AUTHOR), 500 );
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//6.开发商创建编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT6, WS_TABSTOP, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_AUTHOR), MrpInfo.vender, 80);
		_LISTENER(hControl) = hWnd;   //设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;

		//创建标签，7.应用说明
		hControl = SGL_CreateWindow(SMP_Label_WndProc,
			5, y, SMP_ITEM_LENGTH, SMP_ITEM_HEIGHT,
			0, 0, 0);
		SMP_Label_SetContent(hControl,RESID_INVALID, SGL_LoadString(STR_MRP_ABOUT), 500);
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = _FGCOLOR(hWnd);
		SGL_AddChildWindow(pData->hContent , hControl);
		y += SMP_ITEM_HEIGHT;

		//7.应用说明创建编辑框
		hControl = SGL_CreateWindow(SMP_Edit_WndProc,
			5, y, SMP_ITEM_LENGTH - SMP_SCRBAR_WIDTH, SMP_ITEM_HEIGHT,
			MRP_EDIT7, WS_TABSTOP, 0);
		SMP_Edit_SetInfo(hControl, SGL_LoadString(STR_MRP_ABOUT), MrpInfo.descrip, 128);
		_LISTENER(hControl) = hWnd; // 设置监听窗口，既接受消息的窗口
		_BGCOLOR(hControl) = _BGCOLOR(hWnd);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SGL_AddChildWindow(pData->hContent , hControl);
		y += 28;

		
		//添加滚动视图窗口
		_BGCOLOR(pData->hContent) = _BGCOLOR(hWnd);
		_FGCOLOR(pData->hContent) = _FGCOLOR(hWnd);
	    SGL_AddChildWindow(hWnd, pData->hScrview); 

		//创建工具栏
		hControl = SGL_CreateWindow(
			SMP_Toolbar_WndProc, 
			0,  _HEIGHT(hWnd) - SMP_TOOLBAR_HEIGHT, 
			_WIDTH(hWnd), SMP_TOOLBAR_HEIGHT,
			MRP_TOOLBAR,
			0, 0);
		_FGCOLOR(hControl) = COLOR_lightwhite;
		SMP_Toolbar_SetStrings(hControl,  STR_OPTIONS , RESID_INVALID, STR_EXIT, TRUE);
		SGL_AddChildWindow(hWnd, hControl);

		break;
	}
	//窗口销毁
	case WM_DESTROY:
	{
		if(pData) 
			SGL_FREE(pData);
		break;
	}

	case WM_SHOW:
	{
		PSTR name = _GET_USERDATA(hWnd, PSTR);

		if(_USERDATA(hWnd) == 1001)
			break;

		if(name != NULL)
		{
			mrc_strcpy(pData->mrpName, name);
			ReadMrpInfo(hWnd);
		}
		else if(MR_IS_FILE == mrc_fileState("test.mrp"))
		{
			mrc_strcpy(pData->mrpName, "test.mrp");
			ReadMrpInfo(hWnd);
		}
		else
		{
			SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT), SGL_LoadString(STR_HINT7), ID_OK|SMP_MSGBOXS_AUTOCLOSE , NULL);
		}
		break;
	}
	
	case WM_PAINT:
	{
		break;
	}

	case WM_INITFOCUS:
	{
		SGL_SetFocusWindow(hWnd , pData->hScrview);
		//SGL_FocusNext(hWnd, TRUE);
		//SGL_FocusNext(hWnd, TRUE);
		break;
	}

	case WM_MODALHIDE:
	{
		break;
	}

	case WM_KEYDOWN:
	case WM_KEYDOWNREPEAT:
		{
			switch(wParam)
			{
			case MR_KEY_UP:
				return 1;
			case MR_KEY_DOWN:
				return 1;
			}
			break;
		}
	
	case WM_KEYUP:
		{
			switch(wParam)
			{
			case MR_KEY_SOFTRIGHT: 
				mrc_exit();
				return 1 ;  //注意这里的 return 1 

			case MR_KEY_SOFTLEFT:
				MRP_Opt_Menu(hWnd);
				return 1 ;   //注意这里的 return 1 

			case MR_KEY_5:
				return 1;

			//case MR_KEY_1:
			//	HideTopWindow(TOPWND_MRPEDIT, 0, 1);
			//	ShowTopWindow(TOPWND_IMIGSHOW, 0, 0);
			//	return 1;
			}
			break;
		}

	case WM_GETFILE:
		{
			ReadMrpInfo(hWnd);
			SGL_UpdateWindow(hWnd);
			break;
		}

	case MR_LOCALUI_EVENT:
		{
			uint8* buf;
			int32 namelen;
			PSTR buf2;

			switch(wParam)
			{
			case MR_LOCALUI_KEY_OK:
				mrc_platEx(1405, NULL, 0, (uint8**)&buf, &namelen, NULL);
				buf2 = ExtractFileName((PSTR)buf);
				mrc_strcpy(pData->mrpName, (char*)buf2);
				mrc_free(buf);
				mrc_free(buf2);
				mrc_platEx(1406, NULL, 0, NULL, NULL, NULL); //销毁浏览器
				ReadMrpInfo(hWnd);
				//SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT), (PWSTR)CharToUnicode(pData->mrpName), ID_OK, NULL);
				break;

			case MR_LOCALUI_KEY_CANCEL:
				mrc_platEx(1406, NULL, 0, NULL, NULL, NULL); //销毁浏览器
				break;
			}
			SGL_UpdateWindow(hWnd);
			break;
		}

	case WM_COMMAND:
		{
			WID id = LOWORD(wParam);
 			WORD code = HIWORD(wParam);
			int32 result;
			switch(id)
			{
			
			case MRP_OPTMENU:
				{
					switch(code)
					{
					case STR_EXIT:     //返回
						mrc_exit();
						break;

					case STR_EXTRACT:  //解压
						SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT), SGL_LoadString(STR_HINT8), ID_OK|SMP_MSGBOXS_AUTOCLOSE , NULL);
						ShowMrpExtractWnd(hWnd, pData->mrpName);
						break;

					case STR_OPEN:
						SGL_SetFocusWindow(hWnd , pData->hScrview);
						ShowOpenDlg(TOPWND_MRPEDIT, FILE_MRP|FILE_TEXT);
						break;

					case STR_ABOUT:
						SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_ABOUT), SGL_LoadString(STR_AUTHOR), ID_OK|SMP_MSGBOXS_AUTOCLOSE , NULL);
						break;

					case STR_SAVE:
						{
							result = WriteToMrp(hWnd);  //写入MRP
							if(result == MR_SUCCESS)
								SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT), SGL_LoadString(STR_EDIT_SUC), ID_OK | SMP_MSGBOXS_AUTOCLOSE, NULL);
							else
								SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT), SGL_LoadString(STR_EDIT_FAIL), ID_OK | SMP_MSGBOXS_AUTOCLOSE, NULL);
							break;
						}
					}
				break;
				}//OPTMENU
			}
		break;
		} //WM_COMMAND
	}
	//返回菜单事件
 	return SMP_MenuWnd_WndProc(hWnd, Msg, wParam, lParam);  
}

//读取mrp信息
VOID ReadMrpInfo(HWND hWnd)
{
	int32 mrpHandel;
	char buffer[128] = {0};
	HWND hControl;
	int32 appid, appver;

	PMRPDATA pData = _GET_WINDATA(hWnd, PMRPDATA);

	mrpHandel = mrc_open((PCSTR)pData->mrpName, MR_FILE_RDONLY);

	//1.从开始位置把指针移到偏移28，读取mrp显示名，22字节(假设全为中文)
	mrc_seek(mrpHandel, 28, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));        //初始化缓冲区
	mrc_read(mrpHandel, (char*)buffer, 22);
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT1);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//2.从开始位置把指针移到偏移16，读取mrp内部名，12字节（假设全为英文）
	mrc_seek(mrpHandel, 16, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, (char*)buffer, 12);
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT2);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//3.从开始位置把指针移到偏移52，读取mrp序列号，16字节（假设全文英文）
	mrc_seek(mrpHandel, 52, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, (char*)buffer, 16);
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT3);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//4.读取APPID
	mrc_seek(mrpHandel, 68, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, &appid, sizeof(int32));
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT4);
	mrc_sprintf(buffer, "%d", appid);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//5.读取应用版本
	mrc_seek(mrpHandel, 72, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, &appver, sizeof(int32));
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT5);
	mrc_sprintf(buffer, "%d", appver);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//6.从开始位置把指针移到偏移88，读取mrp作者，38字节（假设全为中文）
	mrc_seek(mrpHandel, 88, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, (char*)buffer, 38);
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT6);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	//7.从开始位置把指针移到偏移128，读取mrp应用说明，60字节
	mrc_seek(mrpHandel, 128, MR_SEEK_SET);
	mrc_memset(buffer, 0, sizeof(buffer));
	mrc_read(mrpHandel, (char*)buffer, 60);
	hControl = SGL_FindChildWindow(pData->hContent, MRP_EDIT7);
	SMP_Edit_SetText(hControl, (PWSTR)CharToUnicode((char*)buffer), TRUE, FALSE);

	mrc_close(mrpHandel);      //读取完毕，关闭文件
	mrpHandel = 0;
}

//写入信息到MRP
int32 WriteToMrp(HWND hWnd)
{
	int32 mrpHandel = 0, ret  = 0, write = 0;    //待写入MRP文件句柄
	uint8* buffer;   //待写入缓冲区数据
	int appid, appver;

	PMRPDATA pData = _GET_WINDATA(hWnd, PMRPDATA);

	//打开mrp文件
	mrpHandel = mrc_open((PCSTR)pData->mrpName, MR_FILE_RDWR);

	//1.从开始位置把指针移到偏移28，写入mrp显示名，22字节
	mrc_seek(mrpHandel, 28, MR_SEEK_SET);
	buffer = UnicodeToChar(MrpInfo.appname);
	ret = mrc_write(mrpHandel, buffer, 22);
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	//2.从开始位置把指针移到偏移16，读取mrp内部名，11字节
	mrc_seek(mrpHandel, 16, MR_SEEK_SET);
	buffer = UnicodeToChar(MrpInfo.filename);
	ret = mrc_write(mrpHandel, buffer, 11);
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	//3.从开始位置把指针移到偏移52，读取mrp序列号，16字节
	mrc_seek(mrpHandel, 52, MR_SEEK_SET);
	buffer = UnicodeToChar(MrpInfo.code);
	ret = mrc_write(mrpHandel, buffer, 16);
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	//4.写APPID(有两处一是68，一是192)
	buffer = UnicodeToChar(MrpInfo.appidstr);
	appid = mrc_atoi((PCSTR)buffer);
	mrc_seek(mrpHandel, 68, MR_SEEK_SET);
	ret = mrc_write(mrpHandel, &appid, sizeof(int));
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;
	
	buffer = (uint8*)mrc_malloc(4*sizeof(uint8));
	mrc_writeBigEndianU32((uint32)appid, buffer);
	mrc_seek(mrpHandel, 192, MR_SEEK_SET);
	ret = mrc_write(mrpHandel, buffer, sizeof(int));
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	//5.写应用版本(两处 偏移 72, 196)
	buffer = UnicodeToChar(MrpInfo.appverstr);
	appver = mrc_atoi((PCSTR)buffer);
	mrc_seek(mrpHandel, 72, MR_SEEK_SET);
	ret = mrc_write(mrpHandel, &appver, sizeof(int));
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	buffer = (uint8*)mrc_malloc(4*sizeof(uint8));
	mrc_writeBigEndianU32((uint32)appver, buffer);
	mrc_seek(mrpHandel, 196, MR_SEEK_SET);
	ret = mrc_write(mrpHandel, buffer, sizeof(int));
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;


	//6.从开始位置把指针移到偏移88，读取mrp作者，38字节
	mrc_seek(mrpHandel, 88, MR_SEEK_SET);
	buffer = UnicodeToChar(MrpInfo.vender);
	ret = mrc_write(mrpHandel, (char*)buffer, 38);
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL;

	//7.从开始位置把指针移到偏移128，读取mrp应用说明，60字节
	mrc_seek(mrpHandel, 128, MR_SEEK_SET);
	buffer = UnicodeToChar(MrpInfo.descrip);
	ret = mrc_write(mrpHandel, (char*)buffer, 60);
	write += ret;   //记下写入的字节数
	mrc_free(buffer);
	buffer = NULL; 

	mrc_close(mrpHandel);      //写入完毕，关闭文件
	if(write > 0)
		return MR_SUCCESS;
	else
		return MR_FAILED;
}
