#include "file.h"

#include "mrc_exb.h"
#include "smp_msgbox.h"
#include "string.h"
#include "topwnd.h"
#include "i18n.h"
#include "smp_progbar.h"

#define SIZEOFBUFFER 1024  /* 缓冲区大小，默认为1024B */


//1.从文件路径获取文件名，返回文件名指针
PSTR ExtractFileName(PCSTR path)
{
	char buf[128] = {0};
	PSTR name, position;
	//下面返回找到的第一个“/”的位置，
	position = mrc_strrchr(path ,47);  //反斜杠的ASCII码“/”: 47
	if(position != NULL)
		//去掉“/” + sizeof(char)
		mrc_strcpy(buf, (PCSTR)(position + sizeof(char)));
	else
		mrc_strcpy(buf, path);

	name = buf;
	return name;
}

//2.从文件名获取拓展名，返回文件拓展名指针
PSTR ExtractFileExt(PCSTR path)
{
	PSTR extname, position;

	extname = (char*)mrc_malloc(10);
	mrc_memset(extname, 0, 10);
	/** “.” 的ASCII值为: 46 */
	position = mrc_strrchr(path, '.');  
	if(position != NULL)               //如果查找'.'成功
		/** 去掉“.” + sizeof(char) */
		mrc_strcpy(extname, position + sizeof(char)); 

	return extname;
}

//3. ExtractFileDir 从绝对文件名中获取目录名。 
//函数原型如下： 
PSTR ExtractFileDir(PSTR path)
{
	int32 len = 0;
	char buf[128] = {0}; 
	PSTR  position, Dir;

	//下面返回找到的第一个“/”的位置，
	position = mrc_strrchr(path ,'/');  //反斜杠的ASCII码“/”: 47
	if(position != NULL)
	{
		len = (position + sizeof(char)) - path ;
		/** 从源字符串复制 n 个字符串到,到目标字符串 */
		mrc_strncpy(buf, path, len);
		/** 使用mrc_strncpy函数后如果len小于字符串长度则要手动加字符串结束符 */
		mrc_strcat(buf, "\0");    
		Dir = buf;
	}
	else 
		Dir = buf;

	return Dir;
}

/* 函数4
 * 名称：FileCopyToClipboard
 * 功能：将文件复制到剪切板 
 * 参数：
 * file_path_name : 要复制的文件(完整路径)
 * iscut: 是否剪切 TRUE剪切，否则复制
 * 返回:
 *    MR_SUCCESS  成功
 *    MR_FAILED   剪切板满
 */
int32 FileCopyToClipboard(PCSTR file_path_name, BOOL iscut)
{
	if(FileClipboard.count >= Max_ClipFileN)
		return MR_FAILED;

	FileClipboard.count++;
	/** 将路径名保存起来 */
	mrc_strcpy(FileClipboard.files[FileClipboard.count-1].filepn, file_path_name);
	/** 保存复制方式 */
	FileClipboard.files[FileClipboard.count-1].isCut = iscut;

	return MR_SUCCESS;
}

/**
 * 函数5
 * 名称：FilePastFromClipboard
 * 功能：将剪切板中的文件粘贴到新目录 
 * 参数：
 * file_path : 新文件存放路径
 * 返回
 *	   MR_SUCCESS: 复制成功
 *	   MR_FAILED: 打开文件错误
 *	   MR_WAITING: 源文件与目标文件为同一文件
 **/
/** 复制文件：源文件，目标文件 */

//文件复制函数版本2带进度条的
//int32 CopyFiles2(PCSTR srcfile, PCSTR destfile)
//{
//	BYTE buffer[SIZEOFBUFFER];     /*文件读写缓冲*/
//	int32 fd_dest_file = 0, fd_src_file = 0, read = 0, write = 0, len = 0; //目标文件和源文件句柄
//	PPROGBOXINFO info;             /*进度条对话框*/
//	HWND hWnd =  GetTopWindow(TOPWND_FILEWND), Progbox, progbar;
//
//	len = mrc_getLen(srcfile);    /* 获取源文件长度 */
//	fd_src_file = mrc_open(srcfile, MR_FILE_RDONLY);                  //打开源文件(只读)
//	fd_dest_file = mrc_open(destfile, MR_FILE_WRONLY|MR_FILE_CREATE); //打开目标文件(不存在创建)
//
//	/*设置对话框参数*/
//	info = (PPROGBOXINFO)SGL_MALLOC(sizeof(PROGBOXINFO));
//	SGL_MEMSET(info, 0, sizeof(PROGBOXINFO));
//	info->content = (PCWSTR)CharToUnicode((PSTR)srcfile);
//	info->title = SGL_LoadString(STR_HINT4);
//	info->maxValue = len;
////	Progbox = SGL_ProgressBox(0, hWnd, info, 0);
////	progbar = SGL_FindChildWindow(Progbox, 2);
//			
//	if(fd_src_file != 0 && fd_dest_file != 0) //打开文件都成功
//	{
//		read = mrc_read(fd_src_file, buffer, sizeof(buffer));   //读取文件
//		while(read != 0)  //如果读取的字节数不为0,则进行写文件
//		{
//			write += mrc_write(fd_dest_file, buffer, read);
//			if(progbar) //进度条
//				SMP_ProgBar_SetValue(progbar, write, TRUE, FALSE);
//			read = mrc_read(fd_src_file, buffer, sizeof(buffer));
//		}
//		mrc_close(fd_src_file);    //关闭源文件
//		mrc_close(fd_dest_file);   //关闭目标文件
//		SGL_FREE(info);
//		info = NULL;
//		SGL_CloseMsgBox(Progbox);
//
//		return MR_SUCCESS;  //复制成功
//
//	}
//	else  /* 执行这里说明源/目标文件打开失败 */
//	{ 	
//		mrc_close(fd_src_file);    //关闭源文件
//		mrc_close(fd_dest_file);   //关闭目标文件
//		SGL_FREE(info);
//		SGL_CloseMsgBox(Progbox);
//
//		return MR_FAILED;     
//	}
//}

//文件复制函数(不带进度条)
int32 CopyFiles(PCSTR srcfile, PCSTR destfile)
{
	BYTE buffer[SIZEOFBUFFER];     /*文件读写缓冲*/
	int32 fd_dest_file = 0, fd_src_file = 0, read = 0 ; //目标文件和源文件句柄

	fd_src_file = mrc_open(srcfile, MR_FILE_RDONLY);                  //打开源文件(只读)
	fd_dest_file = mrc_open(destfile, MR_FILE_WRONLY|MR_FILE_CREATE); //打开目标文件(不存在创建)
	
	if(fd_src_file != 0 && fd_dest_file != 0) //打开文件都成功
	{
		read = mrc_read(fd_src_file, buffer, sizeof(buffer));   //读取文件
		while(read != 0)  //如果读取的字节数不为0,则进行写文件
		{
			mrc_write(fd_dest_file, buffer, read);
			read = mrc_read(fd_src_file, buffer, sizeof(buffer));
		}
		mrc_close(fd_src_file);    //关闭源文件
		mrc_close(fd_dest_file);   //关闭目标文件

		return MR_SUCCESS;  //复制成功

	}
	else  /* 执行这里说明源/目标文件打开失败 */
	{ 	
		mrc_close(fd_src_file);    //关闭源文件
		mrc_close(fd_dest_file);   //关闭目标文件

		return MR_FAILED;     
	}
}
/** 移动文件其实就是改文件名路径 */
int32 MoveFiles(PCSTR srcfile, PCSTR destpath)
{
	char dest_file_np[128] = {0};  /* 目标文件完整文件名 */
	PSTR src_file_n;   /* 源文件名 */
	int32 ret = MR_FAILED;

	mrc_strcpy(dest_file_np, (PSTR)destpath);  //先合成新文件路径
	src_file_n = ExtractFileName(srcfile); /* 从剪切板中的文件获取短文件名 */
	mrc_strcat(dest_file_np, src_file_n);       //合成新文件完整路径名

	ret = mrc_rename(srcfile, (PCSTR)dest_file_np);
	if(MR_SUCCESS == ret)
		return MR_SUCCESS;
	else
		return MR_FAILED;
}

int32 FilePastFromClipboard2(PCSTR file_path, int32 index)
{
	int ret = 0;       //识别源路径
	char dest_file_np[128] = {0};  /* 目标文件完整文件名 */
	PSTR src_file_n;               /* 源文件名 */
	char buf[200] = {0}, buf2[50] = {0};
	HWND hWnd =  GetTopWindow(TOPWND_FILEWND);

	mrc_strcpy(dest_file_np, (PSTR)file_path);  //先合成新文件路径
	/** 从剪切板中的文件获取短文件名 */
	src_file_n = ExtractFileName((PCSTR)FileClipboard.files[index].filepn); 
	mrc_strcat(dest_file_np, src_file_n);       //合成新文件完整路径名

	ret = mrc_strcmp(dest_file_np, (char*)FileClipboard.files[index].filepn);
	if(ret != 0)     // ret !=0 说明源路径与目标路径不同
	{
		if(FileClipboard.files[index].isCut == TRUE) //如果用户执行的剪切操作
			return MoveFiles((PCSTR)FileClipboard.files[index].filepn, file_path);
		else
		{
			int32 len = mrc_getLen((PCSTR)FileClipboard.files[index].filepn); 
			mrc_strncpy(buf2, FileClipboard.files[index].filepn, 40);
			mrc_strcat(buf, "...");
			buf2[44] = 0;
			mrc_sprintf(buf, "请稍后，正在复制文件: %s \n大小: (%.1f K)", buf2, len/1024.0);
			//显示正在复制提示对话框
			SMP_MsgBox(0, hWnd, NULL, SGL_LoadString(STR_HINT4), 
						(PCWSTR)CharToUnicode(buf),
						ID_NON, NULL);
			return CopyFiles((PCSTR)FileClipboard.files[index].filepn, dest_file_np);
		}
	}else
		return MR_FAILED;
}

/* 真正调用的部分，批量操作用 */
COPYBACK FilePastFromClipboard(PCSTR file_path)
{
	int32 i, success = 0 ;     /* 记录成功与失败的文件数 */
	int32 t1, t2;
	COPYBACK ret;

	t1 = mrc_getUptime();
	for(i=0; i < FileClipboard.count; i++)
	{
		if(FilePastFromClipboard2(file_path, i) == MR_SUCCESS)
			++success;
	}
	t2 = mrc_getUptime();
	ret.sucCount = (uint8)success;
	ret.timeUsed = t2 - t1;

	return ret;
}

/* 函数6
 * 名称：ClipboardisEmpty
 * 功能：检查剪切板是否为空
 * 参数：(无)
 * 返回值
 * TRUE  剪切板不为空
 * FALSE 剪切板为空
 */
BOOL ClipboardisEmpty(VOID)
{
	if(FileClipboard.count == 0)
		return TRUE;
	else 
		return FALSE;
}

/* 函数7
 * 名称：ClearClipboard
 * 功能：清空剪切板 
 * 参数：(无)
 * 返回值：(无)
 */
VOID ClearClipboard(VOID)
{
	mrc_memset(&FileClipboard, 0, sizeof(CBDATA));
}

/* 函数8
 * 名称：GetFileFormat
 * 功能：获取文件格式 
 * 参数：文件名
 * 返回值：文件格式(..)
 */
int32 GetFileFormat(PCSTR filename)
{
	PSTR extname;
	int32 filetype;

	extname = ExtractFileExt(filename);
	if((mrc_strcmp(extname, "txt") == 0)
		||(mrc_strcmp(extname, "TXT") == 0))
		filetype = FILE_TEXT;       //文本文件

	else if((mrc_strcmp(extname, "zip") == 0)||(mrc_strcmp(extname, "ZIP") == 0) 
		|| (mrc_strcmp(extname, "rar") == 0)||(mrc_strcmp(extname, "RAR") == 0) )
		filetype = FILE_ARCHIVE;    //压缩文件

	else if((mrc_strcmp(extname, "mid") == 0)||(mrc_strcmp(extname, "MID") == 0) 
		|| (mrc_strcmp(extname, "mp3") == 0)||(mrc_strcmp(extname, "MP3") == 0) 
		|| (mrc_strcmp(extname, "wav") == 0)||(mrc_strcmp(extname, "WAV") == 0) )
		filetype = FILE_AUDIO;      //声音文件

	else if((mrc_strcmp(extname, "jpg") == 0)||(mrc_strcmp(extname, "JPG") == 0)  
		|| (mrc_strcmp(extname, "png") == 0)||(mrc_strcmp(extname, "PNG") == 0)  
		|| (mrc_strcmp(extname, "bmp") == 0)||(mrc_strcmp(extname, "BMP") == 0) 
		|| (mrc_strcmp(extname, "gif") == 0)||(mrc_strcmp(extname, "GIF") == 0) )
		filetype = FILE_IMAGE;     //图像文件

	else if((mrc_strcmp(extname, "mrp") == 0)
		|| (mrc_strcmp(extname, "MRP") == 0))
		filetype = FILE_MRP;     //图像文件

	else
		filetype = FILE_UNTYPE;    //无类型文件

	mrc_free(extname);
	extname = NULL;
	return filetype;  //返回文件类型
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
	char mrpname[50] = {0}, buf[20] = {0};
    unsigned char* output = NULL;
    int32 output_len = 0;
	PSTR post;

	
    #ifdef WIN32
         return FALSE;
    #endif

	/*保存切换目录前mrp文件名，切换目录后将从根目录加载MRP文件*/
	mrc_GetCurrentDirectory(sizeof(buf), buf);
	post = (PSTR)mrc_strchr(buf, '/');
	mrc_strcpy(mrpname, post + 1);
	mrc_strcat(mrpname, "xplore/xplore.mrp");

    ret = mrc_platEx(1204, (uint8*)strDisk, mrc_strlen(strDisk), &output, &output_len, NULL);
	mrc_setPackName(mrpname); 

    return ret;
}
/**
 * 函数 9 子函数
 * 获取当前路径名
 */
BOOL GetDir(char* strDir)
{
    int32 ret = MR_FAILED;
    int32 len;
    unsigned char* pDir = NULL;
    #ifdef WIN32
        return FALSE;
    #endif
    ret = mrc_platEx( 1204, (uint8*)"Y", 1, &pDir, &len, NULL );
    mrc_memcpy( (void*)strDir, (void*)pDir, len );
    return ret;
}

/*  检测 文件\文件夹 是否存在 */
BOOL isFileExist(PSTR filepn)
{
	if( mrc_fileState((PCSTR)filepn) == MR_IS_INVALID)
		return FALSE;
	else
		return TRUE;
}