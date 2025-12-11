#include "comfun.h"

#include "mrc_exb.h"

//2.从文件名获取拓展名，返回文件拓展名指针
PSTR ExtractFileExt(PCSTR path)
{
	int32 len;
	PSTR extname, position;

	/** “.” 的ASCII值为: 46 */
	position = mrc_strrchr(path, '.');  
	len = mrc_strlen(position);
	extname = (char*)mrc_malloc(len+1);
	mrc_memset(extname, 0, len+1);
	if(position != NULL) //如果查找'.'成功
		/** 去掉“.” + sizeof(char) */
		mrc_strcpy(extname, position + 1); 

	return extname;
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
