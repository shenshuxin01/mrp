/*
** opendlg.c: the implements of opendlg.h
** 
** E界网(mrpej.com)发行
** Copyright (C) 2010-2011 zhujianbin AS.  All rights reserved.
**
** Create date: 2011-2-18 by zhujianbin
**
** 通用文件打开对话框
** It may not be redistributed under any circumstances.
*/

#include "opendlg.h"
#include "topwnd.h"
#include "comfun.h"

#include "smp.h"
#include "smp_menu.h"
#include "smp_toolbar.h"
#include "smp_titlebar.h"
#include "smp_menuwnd.h"
#include "smp_msgbox.h"
#include "bmp.h"
#include "smp_label.h"
#include "smp_list.h"
#include "string.h"
#include "mrc_exb.h"
#include "i18n.h"

//主窗口上的子窗口ID列表
enum
{
	MAINWND_EDIT = 1,
	MAINWND_LABEL,          //滚动提示标签
	MAINWND_TOOLBAR,        //工具条
	MAINWND_OPTMENU,	    //主菜单
	FILELIST_OPTMENU,       //文件操作菜单
	FILELIST_FILE_ID,       //列表项窗口id
	MAINWND_LIST
};

/* 文件信息结构体 版本2(指针型) */
typedef struct FileSt
{
	char* name;
	uint8 type;
	uint8 formate;
	uint8 checked;
	struct FileSt *next;
}FILEST, *PFILEST;

typedef struct 
{
	int32 count;
	int32 hlIndex;
}FLISTDATA;

typedef struct 
{
	int32 filenum;
	int32 dirnum;
}FILECOUNT;


#define BUF_FILE_NUM      600   //文件数
#define BUF_FOLDER_NUM    400   //文件夹数 二者总数 = MAX_FILEN
#define MAX_FILEN         1000  

static PFILEST file[MAX_FILEN];  //文件
static FILECOUNT FileCount;  //记录文件数目
static FLISTDATA ListData;   //列表
static char cur_path[256];   //当前路径
static char file_path_name[340];  //用来保存一个文件的完整路径
static WID Entry_Wnd_Id;     //调用本窗口的顶级窗口ID
static DWORD FileType;       //要显示的文件类型(过滤器)

//链表
static PFILEST pFolder_head, pFolder_temp;   //文件夹链表
static PFILEST pFile_head, pFile_temp;       //文件链表


VOID StartSearchDir(VOID);
VOID FileList_Return(HWND hWnd);

//从文件名合成路径名,使用当前路径cur_path
PSTR ExpandFileName(PSTR name)
{
	mrc_memset(&file_path_name, 0, sizeof(file_path_name));
	mrc_strcpy(file_path_name, cur_path);
	mrc_strcat(file_path_name, name);
	return file_path_name;
}

/*
调用打开对话框(通用)
参数 filetype 文件类型，见类型枚举
*/
VOID ShowOpenDlg(WID wndid, DWORD filetype)
{
	Entry_Wnd_Id = wndid;
	FileType = filetype;
	HideTopWindow(Entry_Wnd_Id, 0, 0);
	ShowTopWindow(TOPWND_OPENDLG, NULL, 0);
}

VOID HideOpenDlg(VOID)
{
	HideTopWindow(TOPWND_OPENDLG, 0, 0);
	ShowTopWindow(Entry_Wnd_Id, NULL, (DWORD)ExpandFileName(file[ListData.hlIndex]->name));
}

//1.获取列表数目的回调函数
int GetFileNumber(VOID)
{
	return (int)ListData.count;
}

//2.给列表添加数据的回调函数
VOID AddFileToList(int index, PSMPROWDATA pRowData)
{
	int w, h;
	int32 type = MR_IS_INVALID, fileformat ;  //文件类型，文件格式
	PSTR name;        //文件名(数组中的)

	if (!pRowData || index < 0) //如果出错跳出
		return;
	
	name = file[index]->name;    //文件名
	type = file[index]->type;    //类型（文件/文件夹）

	//判断类型（文件/文件夹）
	switch(type)
	{
	case MR_IS_FILE:
		fileformat = GetFileFormat((PCSTR)name);  
		switch(fileformat)
			{
			case FILE_MRP:
				pRowData->hBmp = SGL_LoadBitmap(BMP_MRP, &w, &h);
				file[index]->formate = FILE_MRP;
				break;
			case FILE_TEXT:
				pRowData->hBmp = SGL_LoadBitmap(BMP_TEXT, &w, &h);
				file[index]->formate = FILE_TEXT;
				break;
			case FILE_ARCHIVE:
				pRowData->hBmp = SGL_LoadBitmap(BMP_ARCHIVE, &w, &h);
				file[index]->formate = FILE_ARCHIVE;
				break;
			case FILE_AUDIO:
				pRowData->hBmp = SGL_LoadBitmap(BMP_AUDIO, &w, &h);
				file[index]->formate = FILE_AUDIO;
				break;
			case FILE_IMAGE:
				pRowData->hBmp = SGL_LoadBitmap(BMP_IMAGE, &w, &h);
				file[index]->formate = FILE_IMAGE;
				break;
			case FILE_UNTYPE:
				pRowData->hBmp = SGL_LoadBitmap(BMP_FILE, &w, &h);
				file[index]->formate = FILE_UNTYPE;
				break;
			}
		break;

	case MR_IS_DIR:
		pRowData->hBmp = SGL_LoadBitmap(BMP_FOLDER, &w, &h);
		break;

	case MR_IS_INVALID:
		//pRowData->hBmp = SGL_LoadBitmap(BMP_ERROR, &w, &h);
		break;
	}

	pRowData->margin = 4;              //列表左间距
	pRowData->colWidth0 = (uint16)w;   //图标宽度
	pRowData->colHeight0 = (uint16)h;  //图标高度
	pRowData->cols[0].width = SCREEN_WIDTH - 4 - w - 20;  //列表宽度
	pRowData->cols[0].str = (PCWSTR)name;      //文件名
}


LRESULT OpenDlg_WndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	HWND hControl, hList;
	switch(Msg)
	{
	case WM_CREATE:    //来自创建的消息，从此处创建各个控件
		{
			_BGCOLOR(hWnd) = COLOR_user3;        //设置客户区背景颜色

			//初始化数据
			mrc_memset(cur_path, 0, sizeof(cur_path));

			//创建标题栏
			hControl = SGL_CreateWindow(SMP_Titlebar_WndProc,
				0, 0, SCREEN_WIDTH, SMP_HEADER_HEIGHT,
				0, SMP_TITLEBAR_STATIC,0);
			SMP_Titlebar_SetContent(hControl, BMP_ICO1, SGL_LoadString(STR_OPENFILE));
			SGL_AddChildWindow(hWnd, hControl);

			//创建list
			hList = SGL_CreateWindow(SMP_List_WndProc,
				0, SMP_HEADER_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT - SMP_TOOLBAR_HEIGHT- SMP_HEADER_HEIGHT,
				MAINWND_LIST, 0, 0);
			_FGCOLOR(hList) = COLOR_blue;
			StartSearchDir();
			SMP_List_SetDataProvider(hList, GetFileNumber, AddFileToList);
			SGL_AddChildWindow(hWnd, hList);

			//创建工具栏
			hControl = SGL_CreateWindow(
				SMP_Toolbar_WndProc, 
				0, SCREEN_HEIGHT - SMP_TOOLBAR_HEIGHT, 
				SCREEN_WIDTH,SMP_TOOLBAR_HEIGHT,
				MAINWND_TOOLBAR,
				0, 
				0);
			_FGCOLOR(hControl) = COLOR_lightwhite;
			SMP_Toolbar_SetStrings(hControl, STR_SELECT, RESID_INVALID, STR_BACK, FALSE);
			SGL_AddChildWindow(hWnd, hControl);

			break;  
		}

	case WM_INITFOCUS:  
		{
			hControl=SGL_FindChildWindow(hWnd, MAINWND_LIST);
			SGL_SetFocusWindow(hWnd, hControl);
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
			case MR_KEY_SOFTLEFT: 
				if(file[ListData.hlIndex]->type == MR_IS_FILE)
					HideOpenDlg();
				return 1;

			case MR_KEY_SOFTRIGHT:  //返回
				if(cur_path[0] == 0)
				{
					HideTopWindow(TOPWND_OPENDLG, 0, 0);
					ShowTopWindow(Entry_Wnd_Id, NULL, 1001); 
				}else
					FileList_Return(hWnd);
				return 1;
			}
			break;
		}

	case WM_COMMAND:   
		{
			WID id = LOWORD(wParam);  
			WORD code = HIWORD(wParam);  

			switch(id)    
			{
			case MAINWND_LIST:
				{
					switch(code)
					{
					case SMP_LISTN_HILICHANGED:
						ListData.hlIndex = (int32)lParam;
						break;

					case SMP_LISTN_SELECTED:
					case SMP_LISTN_CLICKED:
						{
							ListData.hlIndex = (int32)lParam;
							if(file[ListData.hlIndex]->type == MR_IS_FILE)
								HideOpenDlg();
							else
							{
								HWND hMsgBox = SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT),
									(PCWSTR)"\x6b\x63\x57\x28\x64\x1c\x7d\x22\x30\x2\x30\x2\x30\x2",
									ID_NON, NULL);
								hControl = SGL_FindChildWindow(hWnd, MAINWND_LIST);
								MR_STRCAT(cur_path, file[ListData.hlIndex]->name);
								MR_STRCAT(cur_path, "/");
								StartSearchDir();
								SMP_List_Refresh(hControl);
								SMP_Close_MsgBox(hMsgBox);
								SGL_UpdateWindow(hControl);
							}
						}
						break;
					}
				}
				break;
			}//switch(id) 的结束括号
			break;
		}//WM_COMMAND  结束括号
	}
	return 0;
}

//3.申请一个文件结构空间
int32 NewFile(PSTR name, int32 type)
{
	int32 name_len;
	PFILEST temp;
	PSTR temp2;

	if(!name) return MR_FAILED;

	//进行累加
	ListData.count++;   
	if(type == MR_IS_FILE)
		FileCount.filenum++;
	else
		FileCount.dirnum++;

	temp = (PFILEST)mrc_malloc(sizeof(FILEST));
	mrc_memset(temp, 0, sizeof(FILEST));

	name_len = mrc_strlen(name);
	name_len += 2;
	temp2 = (PSTR)mrc_malloc(name_len);
	mrc_memset(temp2, 0, name_len);
	mrc_memcpy(temp2, name, name_len-2);

	if(NULL == temp || NULL == temp2)
		return MR_FAILED;

	temp->name = temp2;
	if(type == MR_IS_FILE)
	{
		if(FileCount.filenum == 1)
			pFile_temp = pFile_head = temp;
		else
		{
			pFile_temp->next = temp;
			pFile_temp = temp;
		}
		//pFile[FileCount.filenum-1] = temp;
	}
	else
	{
		if(FileCount.dirnum == 1)
			pFolder_temp = pFolder_head = temp;
		else
		{
			pFolder_temp->next = temp;
			pFolder_temp = temp;
		}
		//pFolder[FileCount.dirnum-1] = temp;
	}
	temp->type = (uint8)type;
	return MR_SUCCESS;
}

//4.释放上次的文件结构空间并初始化搜索数据
VOID FreeLastSearch(VOID)
{
	int i;
	for(i=0; i<ListData.count; i++)
	{
		if(file[i])
		{
			if(file[i]->name)
				mrc_free(file[i]->name);
			mrc_free(file[i]);
		}
	}
	pFile_head = pFile_temp = NULL;
	pFolder_head = pFolder_temp = NULL;
	mrc_memset(&file, 0, sizeof(file));
	mrc_memset(&FileCount, 0, sizeof(FileCount));
	ListData.count = 0;
	ListData.hlIndex = 0; 
}
//5.文件排序并添加列表
VOID SortingFiles(VOID)
{
	PFILEST p;

	int i, j = 0;
	//1.文件夹排序
	p = pFolder_head;
	for(i=0; i<FileCount.dirnum; ++i)
	{
		file[j++] = p;
		p = p->next;
	}
	//2.文件排序
	p = pFile_head;
	for(i=0; i<FileCount.filenum; ++i)
	{
		file[j++] = p;
		p = p->next;
	}
}

/*
 * 函数 1.遍历指定目录
 * 函数名：StartSearchDir
 * 参数 ：hWnd：文件列表窗口句柄
 */
VOID StartSearchDir(VOID)  //此处传入父窗口ID
{
	uint32 len;
	char path[200] = {0};
	char name_get[80] = {0};  
	int32 handel, ret, type;

	len = 80;                     //文件名缓冲长度
	handel = ret = MR_FAILED;     //初始化搜索句柄

	//1.释放上一次搜索的数据
	FreeLastSearch();
	 
	//2.启动搜索
	handel = mrc_findStart(cur_path, name_get, len);   //如果发生路径错误这一步就查找失败.
	if(handel > 0)               
	{
		ret = MR_SUCCESS;
		while( ret == MR_SUCCESS && ListData.count < MAX_FILEN-1)
		{
			mrc_strcpy(path, cur_path); //合成路径
			mrc_strcat(path, name_get);    
			type = mrc_fileState(path);
			
			//如果fileName为“”、“.”、或无效文件则放弃本次搜索
			if(name_get[0] && name_get[0] != '.' && type != MR_IS_INVALID) 
			{
				if(MR_IS_DIR == type)
				{
					if(MR_FAILED == NewFile(name_get, type))
						mrc_findStop(handel);
				}
				else 
				{
					if(FileType != 0)
					{
						int32 format = GetFileFormat((PCSTR)name_get);  //判断文件格式进行筛选
						if(format & FileType)
						{
							if(MR_FAILED == NewFile(name_get, type))
								mrc_findStop(handel);
						}
					}
					else
					{
						//if(MR_FAILED == NewFile(name_get, type))
						//	mrc_findStop(handel);
					}
				}
			}
			ret = mrc_findGetNext(handel, name_get, len);
		}

		//3.停止搜索并进行文件排序
		mrc_findStop(handel);
		SortingFiles();
	}
	else
	{
		mrc_findStop(handel); 
	}
}

/*
 * 函数名 2.返回上级 
 * 参数 ：hWnd:文件列表窗口句柄
 */
VOID FileList_Return(HWND hWnd)
{
	int len;
	PSTR position;
	char buf[128] = {0};
	HWND hControl;

	position = mrc_strrchr((PCSTR)cur_path ,'/');
	if(position != NULL)       //如果查找成功说明不是根目录
	{
		len = position - cur_path;
		//从源字符串复制 n 个字符串到目标字符串
		mrc_strncpy(buf ,(PSTR)cur_path, len);
		position = mrc_strrchr((PCSTR)buf, '/');
		if(position != NULL)   //如果查找成功说明非一级子目录
		{
			mrc_memset(cur_path, 0, sizeof(cur_path));
			len = position - buf + 1;
			mrc_strncpy(cur_path, (PSTR)buf, len);
			mrc_strcat(cur_path, "\0");
		}else    //为一级子目录，相当于返回主页
			mrc_memset(cur_path, 0, sizeof(cur_path));

		hControl = SGL_FindChildWindow(hWnd, MAINWND_LIST);
		StartSearchDir();
		SMP_List_Refresh(hControl);
		SGL_UpdateWindow(hControl);
	}
}