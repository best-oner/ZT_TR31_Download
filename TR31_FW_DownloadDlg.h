
// PED_FW_DownloadDlg.h : 头文件
//

#pragma once
#include "afxwin.h"


// CPED_FW_DownloadDlg 对话框
class CPED_FW_DownloadDlg : public CDialogEx
{
// 构造
public:
	CPED_FW_DownloadDlg(CWnd* pParent = NULL);	// 标准构造函数

// 对话框数据
	enum { IDD = IDD_PED_FW_DOWNLOAD_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedButton1();
	CComboBox comport_set;
	CComboBox baudrate_set;
	afx_msg void OnBnClickedButton2();
	afx_msg void OnBnClickedButton3();
	afx_msg void OnBnClickedButton4();
	void dispbox(CString tempst);
	CEdit cbox;
	CString dispdata;
	afx_msg void OnBnClickedButton5();
	afx_msg void OnEnChangeEdit1();
	BOOL flag_iap;
	afx_msg void OnDropFiles(HDROP hDropInfo);
	afx_msg void OnCbnSelchangeCombo1();
	afx_msg void OnBnClickedButton6();
protected:
	afx_msg LRESULT OnDevicechange(WPARAM wParam, LPARAM lParam);
};
