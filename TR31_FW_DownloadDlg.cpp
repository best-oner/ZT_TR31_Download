
// PED_FW_DownloadDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "TR31_FW_Download.h"
#include "TR31_FW_DownloadDlg.h"
#include "afxdialogex.h"
#include "auto_g_serial.h"
#include "EnumSerial.h"
#include "command.h"
//#include "HID.hpp"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 对话框数据
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CPED_FW_DownloadDlg 对话框



CPED_FW_DownloadDlg::CPED_FW_DownloadDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CPED_FW_DownloadDlg::IDD, pParent)
	, dispdata(_T(""))
	, flag_iap(FALSE)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CPED_FW_DownloadDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO1, comport_set);
	DDX_Control(pDX, IDC_COMBO2, baudrate_set);
	DDX_Control(pDX, IDC_EDIT1, cbox);
	DDX_Text(pDX, IDC_EDIT1, dispdata);
	DDX_Check(pDX, IDC_CHECK1, flag_iap);
}

BEGIN_MESSAGE_MAP(CPED_FW_DownloadDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON1, &CPED_FW_DownloadDlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CPED_FW_DownloadDlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_BUTTON3, &CPED_FW_DownloadDlg::OnBnClickedButton3)
	ON_BN_CLICKED(IDC_BUTTON4, &CPED_FW_DownloadDlg::OnBnClickedButton4)
	ON_BN_CLICKED(IDC_BUTTON5, &CPED_FW_DownloadDlg::OnBnClickedButton5)
	ON_EN_CHANGE(IDC_EDIT1, &CPED_FW_DownloadDlg::OnEnChangeEdit1)
	ON_WM_DROPFILES()
	ON_CBN_SELCHANGE(IDC_COMBO1, &CPED_FW_DownloadDlg::OnCbnSelchangeCombo1)
	ON_BN_CLICKED(IDC_BUTTON6, &CPED_FW_DownloadDlg::OnBnClickedButton6)
	//ON_MESSAGE(WM_DEVICECHANGE, &CPED_FW_DownloadDlg::OnDevicechange)
END_MESSAGE_MAP()


// CPED_FW_DownloadDlg 消息处理程序

TCHAR MyUSBdevice[20][MAX_PATH] = { 0 };
u8 startHIDindex;
int gSel = 0;

BOOL CPED_FW_DownloadDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

//	ShowWindow(SW_MINIMIZE);

	CString com_port[255];
	CString hid_port[255];

	int ser_sum = 0;
	int hid_sum = 0;
	CArray<SSerInfo, SSerInfo&> asi;
	EnumSerialPorts(asi, TRUE);
	if (asi.GetSize())
	{
		for (int i = 0; i < asi.GetSize(); i++)
		{
			CString tmpstr = asi[i].strFriendlyName;
			int head = tmpstr.Find('(') + 1;
			int count;
			int tmp = tmpstr.Find(_T("->"));
			if (tmp > 0)
			{
				count = tmpstr.Find('-') - head;
			}
			else
				count = tmpstr.Find(')') - head;
			CString tmpstr1 = tmpstr.Mid(head, count);
			comport_set.InsertString(i, tmpstr1);
			ser_sum++;
		}
		
	}
	startHIDindex = ser_sum;
	if (HIDdevice.auto_get_hid(0x23ab,hid_port, MyUSBdevice, &hid_sum))
	{
		for (int i = startHIDindex; i < startHIDindex +hid_sum; i++)
		{
			comport_set.InsertString(i, hid_port[i- ser_sum]);
		}
	}
	//io.OpenDevice(0x23ab, 0x2003);
	if((ser_sum == 0) && (hid_sum == 0))
	{
		comport_set.ResetContent();
		baudrate_set.EnableWindow(FALSE);
	}
	comport_set.SetCurSel(0);
	if (ser_sum == 0)
	{
		baudrate_set.EnableWindow(FALSE);
	}
	else
	{
		baudrate_set.SetCurSel(7);
		baudrate_set.EnableWindow(TRUE);
	}
		
	// TODO:  在此添加额外的初始化代码

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CPED_FW_DownloadDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CPED_FW_DownloadDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CPED_FW_DownloadDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

bool comport_flag = false;

bool exist_flag = false;

CString curentport = _T("");

void CPED_FW_DownloadDlg::OnBnClickedButton1()
{
	// TODO:  在此添加控件通知处理程序代码
	// TODO:  在此添加控件通知处理程序代码
	CString Ports;
	int baudrate;

	UpdateData(TRUE);
	comport_set.GetWindowText(Ports);
	curentport = Ports;
	int nSel = comport_set.GetCurSel();
	gSel = nSel;
	if (Ports.GetAt(0) == _T('C'))
	{
		hid_com_flag = COM_COMM;
		Ports = _T("\\\\.\\") + Ports;
		if (Ports.GetLength() < 3)
		{
			dispbox(_T("The device doesn't exist！\r\n"));
			return;
		}
		if (comport_flag == false)
		{
			CString tmpStr;
			baudrate_set.GetWindowText(tmpStr);
			baudrate = _wtoi(tmpStr);
			if (com_open(Ports, baudrate)) //如果串口是打不开，则失败
			{
				dispbox(_T("Failed to open device！\r\n"));
				comport_flag = false;
				exist_flag = false;
			}
			else
			{
				comport_flag = true;
				exist_flag = true;
				dispbox(_T("Open device successful！\r\n"));
			}

		}
		else
		{
			com_close();
			comport_flag = false;
			exist_flag = false;
			dispbox(_T("Close device successful！\r\n"));
		}
	}
	else
	{
		hid_com_flag = HID_COMM;
		if (comport_flag == false)
		{
			if (HIDdevice.OpenDevice_path(MyUSBdevice[nSel - startHIDindex]))
			{
				comport_flag = true;
				exist_flag = true;
				dispbox(_T("Open device successful！\r\n"));
			}
			else
			{
				comport_flag = false;
				exist_flag = false;
				dispbox(_T("Failed to open device！\r\n"));
			}
		}
		else
		{
			HIDdevice.CloseDevice();
			comport_flag = false;
			exist_flag = false;
			dispbox(_T("Close device successful！\r\n"));
		}
	}
	
	if (comport_flag == true)
	{
		SetDlgItemText(IDC_BUTTON1, _T("Close Device"));
	}
	else
	{
		SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
	}
}

CString sPath;

void CPED_FW_DownloadDlg::OnBnClickedButton2()
{
	// TODO:  在此添加控件通知处理程序代码
//	CFileDialog dlg(true, NULL, _T("*.sig;*.bin"), OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, _T("sig file(*.sig;*.bin)|*.SIG;*.BIN||"), this);
	CFileDialog dlg(true, NULL, _T("*.sig"), OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, _T("sig file(*.sig)|*.sig|bin file(*.bin)|*.bin||"), this);
	UpdateData(TRUE);
	if (dlg.DoModal() == IDOK)
	{
		sPath = dlg.GetPathName();
		dispbox(sPath);
		dispbox(_T("\r\n"));
	}
}

void  CPED_FW_DownloadDlg::dispbox(CString tempst)
{
//	cbox.AddString(tempst);
//	cbox.SetTopIndex(cbox.GetCount() - 1);
//	this->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
	cbox.SetSel(-1);
	cbox.ReplaceSel(tempst);
}



void CPED_FW_DownloadDlg::OnBnClickedButton3()
{
	// TODO:  在此添加控件通知处理程序代码
	UpdateData(TRUE);
	FILE *fpsource;
	unsigned char *readbuf;
	//unsigned char readbuf[204800] = { 0 };
	unsigned long filelen;
	unsigned char tmpver[256];
	int ret = 0;
	do
	{
	readbuf = (unsigned char *)malloc(20480000);

	if (comport_flag == false)
	{
		if(ret == -1){
			CString Ports;
			int baudrate;

			UpdateData(TRUE);
			comport_set.GetWindowText(Ports);
			curentport = Ports;
			int nSel = comport_set.GetCurSel();
			gSel = nSel;
			if (Ports.GetAt(0) == _T('C'))
			{
				hid_com_flag = COM_COMM;
				Ports = _T("\\\\.\\") + Ports;
				if (Ports.GetLength() < 3)
				{
					dispbox(_T("The device doesn't exist！\r\n"));
					return;
				}
				if (comport_flag == false)
				{
					CString tmpStr;
					baudrate_set.GetWindowText(tmpStr);
					baudrate = _wtoi(tmpStr);

					if (com_open(Ports, baudrate)) //如果串口是打不开，则失败
					{
						dispbox(_T("Failed to open device！\r\n"));
						com_close();
						comport_flag = false;
						exist_flag = false;
						SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
						free(readbuf);
						readbuf = NULL;
						return;
					}
					else
					{
						comport_flag = true;
						exist_flag = true;
						dispbox(_T("Open device successful！\r\n"));
					}

				}
			}
		}
		else{
			com_close();
			comport_flag = false;
			exist_flag = false;
			SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
			MessageBox(_T("Please open device first！"));
			free(readbuf);
			readbuf = NULL;
			return;
		}
	}
	exist_flag = true;
	if (sPath.GetLength() == 0)
	{
		MessageBox(_T("Did not select the firmware file！"));
		free(readbuf);
		readbuf = NULL;
		return;
	}
	//u8 pathname[1024];
	//for (int i = 0; i < sPath.GetLength(); i++)
	//{
	//	pathname[i] = (char)sPath.GetAt(i);
	//}
	//pathname[sPath.GetLength()] = 0;

	errno_t err;
	if ((err = _wfopen_s(&fpsource, sPath, _T("rb"))) != 0)
	{
		MessageBox(_T("The firmware doesn't exist！"));
		free(readbuf);
		readbuf = NULL;
		return;
	}
	fseek(fpsource, 0, SEEK_END);
	filelen = ftell(fpsource);
	if ((filelen < 1088) || (((filelen - 64) % 1024) != 0))
	{
		MessageBox(_T("The firmware is error！"));
		free(readbuf);
		readbuf = NULL;
		return;
	}
	fseek(fpsource, 0, SEEK_SET);
	for (unsigned long i = 0; i < filelen; i++)
	{
		fscanf_s(fpsource, "%c", &readbuf[i],1);
	}
	fclose(fpsource);
	fpsource = NULL;
	if (read_iapversion(tmpver))
	{
		com_close();
		comport_flag = false;
		exist_flag = false;
		SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
		dispbox(_T("Failed to read firmware version！\r\n"));
		free(readbuf);
		readbuf = NULL;
		return;
	}
	char tmp[23];
	memset(tmp,0,23);
	memcpy(tmp, tmpver, 22);
	CString tmp1;
	tmp1.Format(_T("Firmware version: %S\r\n"), tmp);
	u8 iap_flag = 0;
	if(tmp1.Find(_T("IAP"))==-1)
		iap_flag = 1;
	dispbox(tmp1);
	//dispbox(_T("正在跳转到IAP...\r\n"));
	//if (jump_iap())
	//{
	//	dispbox(_T("IAP跳转失败！\r\n"));
	//	return;
	//}
	//DWORD time1, time2;
	//time1 = GetTickCount();
	//time2 = time1;
	//do
	//{
	//	MSG Msg;
	//	while (PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
	//	{
	//		TranslateMessage(&Msg);
	//		DispatchMessage(&Msg);
	//	}
	//	time2 = GetTickCount();

	//} while (time2 < (time1 + 2000));
	//dispbox(_T("IAP跳转成功\r\n"));
	dispbox(_T("Start firmware downloading...\r\n"));
	u16 fwblock = ((filelen - 64) / 1024) & 0xffff;
	if(flag_iap){
		if(fwblock>64){
			dispbox(_T("IAP file is too bigger!\r\n"));
			free(readbuf);
			readbuf = NULL;
			com_close();
			comport_flag = false;
			exist_flag = false;
			SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
			return;
		}
		start_iapupdate(fwblock);
	}else{
		ret = start_appupdate(fwblock);
	}
	if (ret==1)
	{
		com_close();
		comport_flag = false;
		exist_flag = false;
		SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
		dispbox(_T("Failed to start firmware download！\r\n"));
		free(readbuf);
		readbuf = NULL;
		return;
	}else if(ret==-1){//重新建链
		dispbox(_T("Firmware download will restart..\r\n"));
		com_close();
		comport_flag = false;
		exist_flag = false;
		free(readbuf);
		readbuf = NULL;
		Sleep(3000);
		continue;
	}
	dispbox(_T("Start firmware download success!\r\n"));
	if (flag_iap)
	{
		dispbox(_T("Firmware download is in progress.\r\nPlease don't power off and wait a moment...\r\n"));
	}
	else
		dispbox(_T("Firmware download is in progress.\r\nPlease wait a moment...\r\n"));

	if (iap_flag)
	{
		Sleep(2000);
		if (hid_com_flag == HID_COMM)
		{
			int hid_sum = 0;
			CString hid_port[255];
			HIDdevice.CloseDevice();
			Sleep(5000);
			if (!HIDdevice.auto_get_hid(0x23ab, hid_port, MyUSBdevice, &hid_sum))
			{
				dispbox(_T("Failed to open device！\r\n"));
				free(readbuf);
				readbuf = NULL;
				return;
			}
			if (hid_sum == 0)
			{
				dispbox(_T("Failed to open device！\r\n"));
				free(readbuf);
				readbuf = NULL;
				return;
			}
			if (!HIDdevice.OpenDevice_path(MyUSBdevice[0]))
			{
				dispbox(_T("Failed to open device！\r\n"));
				free(readbuf);
				readbuf = NULL;
				return;
			}
		}
	}
	dispbox(_T("Firmware download completed  00%"));
	for (int i = 0; i < fwblock; i++)
	{
		MSG Msg;
		while (PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&Msg);
			DispatchMessage(&Msg);
		}
		if (flag_iap)
		{
			if (update_iapfw(i + 1, &readbuf[i * 1024], 1024))
			{
				dispbox(_T("\r\nFailed to download firmware！(Step1)\r\n"));
				free(readbuf);
				readbuf = NULL;
				com_close();
				comport_flag = false;
				exist_flag = false;
				SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
				dispbox(_T("Close device successful！\r\n"));
				return;
			};
		}
		else
		{
			if (update_appfw(i+1, &readbuf[i * 1024], 1024))
			{
				dispbox(_T("\r\nFailed to download firmware！(Step1)\r\n"));
				free(readbuf);
				readbuf = NULL;
				com_close();
				comport_flag = false;
				exist_flag = false;
				SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
				dispbox(_T("Close device successful！\r\n"));
				return;
			};
		}
		
		CString tmppercent;
		tmppercent.Format(_T("Firmware download completed  %2d%%"), (i+1) * 100 / (fwblock+1));
		cbox.SetSel(-1);
		int start, end, row, column;
		cbox.GetSel(start, end); //start或end的值就是插入符的
		row = cbox.LineFromChar(start);
		column = start - cbox.LineIndex(row);
		int charIndex = cbox.LineIndex(row) + column;
		cbox.SetSel(charIndex - 32, charIndex);
		cbox.ReplaceSel(tmppercent);
//			int count = cbox.GetCount();
//			cbox.DeleteString(count-1);
//			dispbox(tmppercent);
	}
	if (flag_iap)
	{
		if (finish_update_iapfw(&readbuf[fwblock * 1024], 64))
		{
			dispbox(_T("\r\nFailed to download firmware!(Step2)\r\n"));
			free(readbuf);
			readbuf = NULL;
			return;
		};
	}
	else
	{
		if (finish_update_appfw(&readbuf[fwblock * 1024], 64))
		{
			dispbox(_T("\r\nFailed to download firmware!(Step2)\r\n"));
			free(readbuf);
			readbuf = NULL;
			return;
		};
	}
	
//	int count = cbox.GetCount();
//	cbox.DeleteString(count - 1);
	cbox.SetSel(-1);
	free(readbuf);
	readbuf = NULL;
	int start, end, row, column;
	cbox.GetSel(start, end); //start或end的值就是插入符的
	row = cbox.LineFromChar(start);
	column = start - cbox.LineIndex(row);
	int charIndex = cbox.LineIndex(row) + column;
	cbox.SetSel(charIndex - 11, charIndex);
	cbox.ReplaceSel(_T("Firmware download completed 100%\r\n"));
	dispbox(_T("Firmware download successful！\r\n"));
	com_close();
	comport_flag = false;
	exist_flag = false;
	SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
	dispbox(_T("Close device successful！\r\n"));
	break;
	}while(1);
	/*while (exist_flag == true)
	{
		MSG Msg;
		while (PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&Msg);
			DispatchMessage(&Msg);
		}
		if (exist_flag == false)
		{
			return;
		}
		u8 tmpdata;
		if (hid_com_flag == COM_COMM)
		{
			if (read_data(&tmpdata, 1) == 1)
			{
				CString tmppercent;
				tmppercent.Format(_T("%02x "), tmpdata);
				dispbox(tmppercent);
			}
		}
			
	}*/
}


void CPED_FW_DownloadDlg::OnBnClickedButton4()
{
	// TODO:  在此添加控件通知处理程序代码
	dispdata.Empty();
	UpdateData(FALSE);
}


void CPED_FW_DownloadDlg::OnBnClickedButton5()
{
	// TODO:  在此添加控件通知处理程序代码
	CString com_port[255];
	CString hid_port[255];
	UpdateData(TRUE);
	int nSel = comport_set.GetCurSel();
	comport_set.ResetContent();
	int ser_sum = 0;
	int hid_sum = 0;
	CArray<SSerInfo, SSerInfo&> asi;
	EnumSerialPorts(asi, TRUE);
	if (asi.GetSize())
	{
		for (int i = 0; i < asi.GetSize(); i++)
		{
			CString tmpstr = asi[i].strFriendlyName;
			int head = tmpstr.Find('(') + 1;
			int count;
			int tmp = tmpstr.Find(_T("->"));
			if (tmp > 0)
			{
				count = tmpstr.Find('-') - head;
			}
			else 
				count = tmpstr.Find(')') - head;
			CString tmpstr1 = tmpstr.Mid(head, count);
			comport_set.InsertString(i, tmpstr1);
			ser_sum++;
		}

	}
	startHIDindex = ser_sum;
	if (HIDdevice.auto_get_hid(0x23ab, hid_port, MyUSBdevice, &hid_sum))
	{
		for (int i = ser_sum; i < ser_sum + hid_sum; i++)
		{
			comport_set.InsertString(i, hid_port[i - ser_sum]);
		}
	}
	if ((ser_sum == 0) && (hid_sum == 0))
	{
		comport_set.ResetContent();
		baudrate_set.EnableWindow(FALSE);
		return;
	}
	if ((ser_sum + hid_sum) != 0)
	{
		if (nSel < 0)
			nSel = 0;
		if (nSel >= (ser_sum + hid_sum))
			nSel = ser_sum + hid_sum - 1;
	}
	else
		nSel = 0;
	comport_set.SetCurSel(nSel);
	if (ser_sum == 0)
	{
		baudrate_set.EnableWindow(FALSE);
	}
	else
	{
		baudrate_set.EnableWindow(TRUE);
		baudrate_set.SetCurSel(7);
	}
	CString tmpstr;
	comport_set.GetLBText(nSel, tmpstr);
	if (tmpstr.GetAt(0) == _T('C'))
		baudrate_set.EnableWindow(true);
	else
		baudrate_set.EnableWindow(false);	
}


int clicksum = 0;



void CPED_FW_DownloadDlg::OnEnChangeEdit1()
{
	// TODO:  如果该控件是 RICHEDIT 控件，它将不
	// 发送此通知，除非重写 CDialogEx::OnInitDialog()
	// 函数并调用 CRichEditCtrl().SetEventMask()，
	// 同时将 ENM_CHANGE 标志“或”运算到掩码中。

	// TODO:  在此添加控件通知处理程序代码
	UpdateData(true);
	CString tmpchar;
	tmpchar = dispdata;
	if (tmpchar == _T("Please do IAP download.\r\n")||tmpchar == _T("IAP.\r\n"))
	{
		CEdit *edit = (CEdit*)GetDlgItem(IDC_CHECK1);
		edit->ShowWindow(TRUE);
	}
}


void CPED_FW_DownloadDlg::OnDropFiles(HDROP hDropInfo)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	TCHAR szFilePath[2000] = { 0 };                               //保存文件路径

	DragQueryFile(hDropInfo, 0, szFilePath, sizeof(szFilePath)); //获取文件路径
	CString  tmpstr;
	tmpstr = szFilePath;
	tmpstr = tmpstr.Right(4);
	if (tmpstr != _T(".sig"))
	{
		MessageBox(_T("Must be .sig file!"));
		return;
	}
	sPath = szFilePath;
	dispbox(sPath);
	dispbox(_T("\r\n"));
	DragFinish(hDropInfo);                                    //拖放结束后,释放内存 

	CDialogEx::OnDropFiles(hDropInfo);
}


void CPED_FW_DownloadDlg::OnCbnSelchangeCombo1()
{
	// TODO: 在此添加控件通知处理程序代码
	CString tmpstr;
	int nSel = comport_set.GetCurSel();
	comport_set.GetLBText(nSel, tmpstr);
	if (tmpstr.GetAt(0) == _T('C'))
		baudrate_set.EnableWindow(true);
	else
		baudrate_set.EnableWindow(false);

}


void CPED_FW_DownloadDlg::OnBnClickedButton6()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData(TRUE);
	unsigned char tmpver[256];

	if (comport_flag == false)
	{
		MessageBox(_T("Please open device first！"));
		return;
	}
	if (read_iapversion(tmpver))
	{
		dispbox(_T("Failed to read firmware version！\r\n"));
		return;
	}
	exist_flag = false;
	char tmp[23];
	memset(tmp, 0, 23);
	memcpy(tmp, tmpver, 22);
	CString tmp1;
	tmp1.Format(_T("Firmware version: %S\r\n"), tmp);
	dispbox(tmp1);
}


afx_msg LRESULT CPED_FW_DownloadDlg::OnDevicechange(WPARAM wParam, LPARAM lParam)
{
	CString com_port[255];
	CString hid_port[255];
	CString tmpstr;
	UpdateData(TRUE);
	int nSel = comport_set.GetCurSel();
	comport_set.ResetContent();
	int ser_sum = 0;
	int hid_sum = 0;
	CArray<SSerInfo, SSerInfo&> asi;
	EnumSerialPorts(asi, TRUE);
	if (asi.GetSize())
	{
		for (int i = 0; i < asi.GetSize(); i++)
		{
			CString tmpstr = asi[i].strFriendlyName;
			int head = tmpstr.Find('(') + 1;
			int count;
			int tmp = tmpstr.Find(_T("->"));
			if (tmp > 0)
			{
				count = tmpstr.Find('-') - head;
			}
			else
				count = tmpstr.Find(')') - head;
			CString tmpstr1 = tmpstr.Mid(head, count);
			comport_set.InsertString(i, tmpstr1);
			ser_sum++;
		}

	}
	startHIDindex = ser_sum;
	if (HIDdevice.auto_get_hid(0x23ab, hid_port, MyUSBdevice, &hid_sum))
	{
		for (int i = ser_sum; i < ser_sum + hid_sum; i++)
		{
			comport_set.InsertString(i, hid_port[i - ser_sum]);
		}
	}
	if ((ser_sum == 0) && (hid_sum == 0))
	{
		comport_set.ResetContent();
		baudrate_set.EnableWindow(FALSE);
		goto close_end;
	}
	if ((ser_sum + hid_sum) != 0)
	{
		if (nSel < 0)
			nSel = 0;
		if (nSel >= (ser_sum + hid_sum))
			nSel = ser_sum + hid_sum - 1;
	}
	else
		nSel = -1;
	comport_set.SetCurSel(nSel);
	if (ser_sum == 0)
	{
		baudrate_set.EnableWindow(FALSE);
	}
	else
	{
		baudrate_set.EnableWindow(TRUE);
		baudrate_set.SetCurSel(7);
	}
	comport_set.GetLBText(nSel, tmpstr);
	if (tmpstr.GetAt(0) == _T('C'))
		baudrate_set.EnableWindow(true);
	else
		baudrate_set.EnableWindow(false);
close_end:

	if (comport_flag)
	{
		u8 flag = 0;
		for (int i = 0; i < 255; i++)
		{
			if (com_port[i] == curentport)
			{
				flag = 1;
				break;
			}
		}
		if (flag == 0)
		{
			for (int i = 0; i < 255; i++)
			{
				if (hid_port[i] == curentport)
				{
					flag = 1;
					break;
				}
			}
		}
		if (flag == 0)
		{
			if (hid_com_flag == COM_COMM)
			{
				com_close();
				comport_flag = false;
				exist_flag = false;
				dispbox(_T("Close device successful！\r\n"));
			}
			else
			{
				HIDdevice.CloseDevice();
				comport_flag = false;
				exist_flag = false;
				dispbox(_T("Close device successful！\r\n"));
			}
			SetDlgItemText(IDC_BUTTON1, _T("Open Device"));
		}

	}
	return 0;
}
