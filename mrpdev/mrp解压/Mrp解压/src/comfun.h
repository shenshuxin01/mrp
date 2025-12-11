#ifndef _COMMON_FUN_H
#define _COMMON_FUN_H

#include "types.h"

//文件格式枚举
enum 
{
	FILE_TEXT = 1,   //文本文件
	FILE_ARCHIVE,    //压缩文件
	FILE_AUDIO,      //声音文件
	FILE_IMAGE,      //图像文件
	FILE_UNTYPE,     //无类型文件
	FILE_MRP         //MRP文件
};

int32 GetFileFormat(PCSTR filename);

#endif