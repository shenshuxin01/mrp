#include "topwnd.h"
#include "smp.h"

/* TOP WINDOWS */
#include "mrpeditwnd.h"
#include "mrpextract.h"
#include "imgshow.h"
#include "opendlg.h"

//macro to map a top window entry
#define MAP_TOPWND_ENTRY(id, proc) \
	topwindows[id - TOPWND_ID_START].wndproc = proc

//top window pool
static struct {
	HWND hWnd;
	SGL_WndProc wndproc;
}topwindows[MAX_TOPWND_COUNT - TOPWND_ID_START];


////////////////////////////////////////////////////////////////////////////////

VOID InitTopWindow(VOID)
{
	//add the map entry here
	//MAP_TOPWND_ENTRY(TOPWND_MAINWND, MAINWND_WndProc);
	//MRP±à¼­Æ÷´°¿Ú
	MAP_TOPWND_ENTRY(TOPWND_MRPEDIT, MrpEdit_WndProc);
	MAP_TOPWND_ENTRY(TOPWND_EXTRACT, Mrp_Extract_WndProc);
	MAP_TOPWND_ENTRY(TOPWND_IMIGSHOW, ImigShow_WndProc);
	MAP_TOPWND_ENTRY(TOPWND_OPENDLG, OpenDlg_WndProc);
	//MAP_TOPWND_ENTRY(TOPWND_ID_MENU, MENUWND_WndProc);
	//MAP_TOPWND_ENTRY(TOPWND_ID_MENU, SUBMENUWND_WndProc);
}


HWND GetTopWindow(WID wid)
{
	wid -= TOPWND_ID_START;
	return topwindows[wid].hWnd;
}


HWND ShowTopWindow(WID wid, HWND listener, DWORD userdata)
{
	wid -= TOPWND_ID_START;
	
	if(!topwindows[wid].hWnd)
	{	
		if(NULL == (topwindows[wid].hWnd = SGL_CreateWindow(topwindows[wid].wndproc, 
				0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (WID)(wid + TOPWND_ID_START), 0, userdata)))
		{
			SGL_TRACE("%s, %d\n", __FILE__, __LINE__);
			return NULL;
		}
	}else{
		_SET_USERDATA(topwindows[wid].hWnd, userdata);
	}

	_LISTENER(topwindows[wid].hWnd) = listener;
	if(_PARENT(topwindows[wid].hWnd) != NULL)
	{
		if(SGL_GetNextChild(HWND_DESKTOP, NULL) == topwindows[wid].hWnd)
			SGL_UpdateWindow(topwindows[wid].hWnd);
		else
			SGL_BringWindowToTop(topwindows[wid].hWnd);
	}else{
		SGL_AddChildWindow(HWND_DESKTOP, topwindows[wid].hWnd);	
	}

	return topwindows[wid].hWnd;
}


VOID HideTopWindow(WID wid, BOOL destroy, BOOL redraw)
{
	wid -= TOPWND_ID_START;
	
	if(!topwindows[wid].hWnd) return;

	if(!redraw)
		SGL_SuspendDrawing();
	
	SGL_RemoveChildWindow(topwindows[wid].hWnd);
	
	if(destroy)
	{
		SGL_DestroyWindow(topwindows[wid].hWnd);
		topwindows[wid].hWnd = NULL;
	}

	if(!redraw)
		SGL_UnsuspendDrawing();
}

