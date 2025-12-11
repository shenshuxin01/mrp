
/*此文件提供通用文件操作函数*/

#ifndef _FILE_H
#define _FILE_H

#include "window.h"

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

#define MAX_CBN      30    /* 剪切板最大数目 */


//文件格式枚举
enum File_Formate
{
	FILE_TEXT = 1,   //文本文件
	FILE_ARCHIVE,    //压缩文件
	FILE_AUDIO,      //声音文件
	FILE_IMAGE,      //图像文件
	FILE_UNTYPE,     //无类型文件
	FILE_MRP         //MRP文件
};

//存储文件信息的结构体
typedef struct File_data //文件结构，包括文件名、类型、格式
{
	char name[64];    //文件名
	int8 type;        //类型
	int8 fileformat;  //文件格式：-1:错误；0:文件夹，>0:文件
	BOOL checked;     //文件选中状态 
}FILE, *PFILE;        //结构指针，临时分配大小

//复制文件返回值
typedef struct CopyCallback
{
	uint8 sucCount;
	int32 timeUsed;
}COPYBACK;

/** 文件信息 */
typedef struct ClipFileInfo
{
	/** 文件路径 */
	char filepn[128]; 
	/** 是否剪切 */
	BOOL isCut;      
}CLIPFILE, *PCLIPFILE;

typedef struct ClipboardData
{
	/** 剪切板数目 */
	uint8 count;
	/** 文件信息 */
	CLIPFILE files[MAX_CBN];
}CBDATA;  /* 剪切板数据结构 */


/**
 * \全局变量区
 */


/**
 * \函数定义区
 */

//1. ExtractFileName 从路径获取文件名
PSTR ExtractFileName(PCSTR path);

//2. ExtractFileExt 从文件名获取拓展名
PSTR ExtractFileExt(PCSTR path);

//3. ExtractFileDir 从绝对文件名中获取目录名。 
PSTR ExtractFileDir(PSTR path);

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
int32 FileCopyToClipboard(PCSTR file_path_name, BOOL iscut);

/* 函数5
 * 名称：FilePastFromClipboard
 * 功能：将剪切板中的文件粘贴到当前目录 
 * 参数：
 * file_path : 新文件存放路径
 * 返回值
 * MR_SUCCESS: 复制成功
 * MR_FAILED: 打开文件错误
 * MR_WAITING: 源文件与目标文件为同一文件
 */
/** 复制文件：源文件，目标文件 */
int32 CopyFiles(PCSTR srcfile, PCSTR destfile);
/** 移动文件其实就是改文件名路径 */
int32 MoveFiles(PCSTR srcfile, PCSTR destpath);
/** 批量剪切板函数 */
COPYBACK FilePastFromClipboard(PCSTR file_path);

/* 函数6
 * 名称：ClipboardisEmpty
 * 功能：剪切板状态 
 * 参数：(无)
 * 返回值
 * TRUE  剪切板为空
 */
BOOL ClipboardisEmpty(VOID);

/* 函数7
 * 名称：ClearClipboard
 * 功能：清空剪切板 
 * 参数：(无)
 * 返回值：(无)
 */
VOID ClearClipboard(VOID);

/* 函数8
 * 名称：GetFileFormat
 * 功能：获取文件格式 
 * 参数：文件名
 * 返回值：文件格式(..)
 */
int32 GetFileFormat(PCSTR filename);

/**
 * 9.切换目录函数
 * 函数名：SwitchDisk
 * 参数：strDisk：为目录字符串,如"A:/", "B:/"
 * 返回值：成功或失败
 */
BOOL SwitchDisk(const char* strDisk);  //strDisk为目录字符串,如"A:/","B:/"

/**
 * 函数 9 子函数
 * 获取当前路径名
 * 参数 char* strDir 用来存放路径名的字符指针
 */
BOOL GetDir(char* strDir);

/*  检测指定文件是否存在 */
BOOL isFileExist(PSTR filepn);

//10.启动MRP
BOOL Runmrp(PCSTR mrp);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _FILE_H */