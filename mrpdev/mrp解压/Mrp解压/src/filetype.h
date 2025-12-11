#ifndef _FILETYPE_H
#define _FILETYPE_H

#include "types.h"

//文件格式枚举
enum File_Formate
{
	FILE_TEXT = 1,   //文本文件
	FILE_ARCHIVE,    //压缩文件
	FILE_AUDIO,      //声音文件
	FILE_IMAGE,      //图像文件
	FILE_MRP,        //MRP文件
	FILE_UNTYPE      //无类型文件
};

int32 GetFileFormat(PCSTR filename);

//2.从文件名获取拓展名，返回文件拓展名指针
PSTR ExtractFileExt(PCSTR path);

#endif