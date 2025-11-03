
// PED_FW_Download.h : PROJECT_NAME 应用程序的主头文件
//

#pragma once

#ifndef __AFXWIN_H__
	#error "在包含此文件之前包含“stdafx.h”以生成 PCH 文件"
#endif

#include "resource.h"		// 主符号


// CPED_FW_DownloadApp: 
// 有关此类的实现，请参阅 PED_FW_Download.cpp
//

class CPED_FW_DownloadApp : public CWinApp
{
public:
	CPED_FW_DownloadApp();

// 重写
public:
	virtual BOOL InitInstance();

// 实现

	DECLARE_MESSAGE_MAP()
};

extern CPED_FW_DownloadApp theApp;