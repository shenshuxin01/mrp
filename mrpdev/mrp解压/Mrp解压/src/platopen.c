#include "platopen.h"

#include "mrpeditwnd.h"
#include "mrc_exb.h"

typedef struct 
{
	int32  dft_list;
	char   list_path[50];  //gb绝对路径
}MR_T_FMGR_REQ, *PMR_T_FMGR_REQ;


static HWND hOpenDlg;
static HWND hParent;

/*获取系统路径*/
PSTR GetSysDir(VOID)
{
	PSTR dirname;
	char buf[40] = {0};

	dirname = (PSTR)mrc_malloc(40*sizeof(char));
	mrc_memset(dirname, 0, 40*sizeof(char));

	mrc_GetCurrentDirectory(40, buf);
	//post = (PSTR)mrc_strchr(buf, '/');
	mrc_strcpy(dirname, buf);

	return dirname;
}

/*调用平台打开文件
 * listener : 获取选中文件名的窗口
 */
VOID Plat_OpenFile(VOID)
{
	PSTR sysdir;
	uint8 type;
	MR_T_FMGR_REQ req;

	sysdir = GetSysDir();
	req.dft_list = 0;
	mrc_strcpy(req.list_path, sysdir);
	mrc_free(sysdir);

	mrc_platEx(1401, NULL, 0, NULL, NULL, NULL); //初始化帅选器
	type = 3;  //显示文件夹
	mrc_platEx(1402, &type, sizeof(uint8), NULL, NULL, NULL); //设置要显示的文件类型
	type = 39; //显示MRP文件
	mrc_platEx(1402, &type, sizeof(uint8), NULL, NULL, NULL); //设置要显示的文件类型
	
	mrc_platEx(1404, (uint8*)&req, sizeof(MR_T_FMGR_REQ), NULL, NULL, NULL);
	GAL_Flush(PHYSICALGC);
}

VOID Plat_OpenFile2(HWND listener)
{
	hParent = listener;
	if(!hOpenDlg)
		hOpenDlg = SGL_CreateWindow(Plat_Open_WndProc, 1, 1, 1, 1, MRP_PLATOPEN, WS_TABSTOP|WS_CHILD, 0);
	SGL_AddChildWindow(listener, hOpenDlg);
	SGL_SetFocusWindow(listener, hOpenDlg);
	SGL_UpdateWindow(hOpenDlg);
}

VOID Plat_SelDir(VOID)
{
	uint8 type;
	MR_T_FMGR_REQ req;
	req.dft_list = 0;
	mrc_strcpy(req.list_path, "C:/mythroad/");

	mrc_platEx(1401, NULL, 0, NULL, NULL, NULL); //初始化帅选器
	type = 3;  //显示文件夹
	mrc_platEx(1402, &type, sizeof(uint8), NULL, NULL, NULL); //设置要显示的文件类型
	
	mrc_platEx(1404, (uint8*)&req, sizeof(MR_T_FMGR_REQ), NULL, NULL, NULL);
}

LRESULT Plat_Open_WndProc(HWND hDlg, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	PMR_T_FMGR_REQ pData = _GET_WINDATA(hDlg, PMR_T_FMGR_REQ);
	switch(Msg)
	{
		case WM_CREATE:
		{
			pData = (PMR_T_FMGR_REQ)SGL_MALLOC(sizeof(MR_T_FMGR_REQ));
			if(!pData){
				SGL_TRACE("%s, %d: memory out\n", __FILE__, __LINE__);
				return 1;
			}

			SGL_MEMSET(pData, 0, sizeof(MR_T_FMGR_REQ));
			_SET_WINDATA(hDlg, pData);
			
			break;
		}
		
		case WM_DESTROY:
		{
			if(pData) SGL_FREE(pData);
			break;
		}

		case WM_HIDE:
		{
		
			break;
		}

		case WM_SHOW:
		case WM_PAINT:
		{
			uint8 type;
			pData->dft_list = 0;
			mrc_strcpy(pData->list_path, "C:/mythroad/");
			mrc_clearScreen(0,0,0);
			mrc_platEx(1401, NULL, 0, NULL, NULL, NULL); //初始化帅选器
			type = 2;  //显示文件夹
			mrc_platEx(1402, &type, sizeof(uint8), NULL, NULL, NULL); //设置要显示的文件类型
			type = 39; //显示MRP文件
			mrc_platEx(1402, &type, sizeof(uint8), NULL, NULL, NULL); //设置要显示的文件类型
			mrc_platEx(1404, (uint8*)pData, sizeof(MR_T_FMGR_REQ), NULL, NULL, NULL);
			break;
		}

		case MR_LOCALUI_EVENT:
		{
			uint8* buf;
			PWSTR filename;
			int32 namelen;
			switch(wParam)
			{
			case MR_LOCALUI_KEY_OK:
				mrc_platEx(1405, NULL, 0, (uint8**)&buf, &namelen, NULL);
				filename = mrc_malloc((namelen+1)*sizeof(char));
				mrc_memset(filename, 0, (namelen+1)*sizeof(char));
				mrc_memcpy(filename, buf, namelen);
				mrc_free(buf);
				mrc_platEx(1406, NULL, 0, NULL, NULL, NULL); //初始化帅选器
				SGL_RemoveChildWindow(hDlg);
				SGL_SendMessage(hParent, WM_GETFILE, (WPARAM)filename, 0);
				break;

			case MR_LOCALUI_KEY_CANCEL:
				mrc_platEx(1406, NULL, 0, NULL, NULL, NULL); //初始化帅选器
				SGL_RemoveChildWindow(hDlg);
				SGL_UpdateWindow(hParent);
				break;
			}
			break;
		}
	}
	return 0;
}

/**
 * 9.切换目录函数
 * 函数名：SwitchDisk
 * 参数：strDisk：为目录字符串,如"A:/", "B:/"
 * 返回值：BOOL 成功或失败
 */
BOOL SwitchDisk(const char* strDisk)  //strDisk为目录字符串,如"A:/","B:/"
{
    int ret = MR_FAILED;
	char mrpname[128];
    unsigned char* output = NULL;
    int32 output_len = 0;

	/*保存切换目录前mrp文件名，切换目录后将从根目录加载MRP文件*/
	mrc_memset(mrpname, 0, 80);
	//mrc_strcpy(mrpname,"mythroad/");
	mrc_strcat(mrpname, mrc_getPackName());

    #ifdef WIN32
         return FALSE;
    #endif
    ret = mrc_platEx(1204, (uint8*)strDisk, mrc_strlen(strDisk), &output, &output_len, NULL);
	//mrc_setPackName(mrpname); 

    return ret;
}