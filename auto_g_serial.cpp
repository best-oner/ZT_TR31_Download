#include "stdafx.h"
#include "auto_g_serial.h"

BOOL auto_get_serial(CString *strSerialList,int *ser_sum)
{
	int i = 0;
	TCHAR  Name[255];
	UCHAR szPortName[255];
	LONG Status;
	DWORD dwIndex = 0;
	DWORD dwName;
	DWORD dwSizeofPortName;
	DWORD Type;
	HKEY hKey;
	LPCTSTR data_Set = _T("HARDWARE\\DEVICEMAP\\SERIALCOMM\\");
	dwName = sizeof(Name);
	dwSizeofPortName = sizeof(szPortName);
	//long ret0 = (::RegOpenKeyEx(HKEY_LOCAL_MACHINE, data_Set, 0, KEY_READ, &hKey)); 
	long ret0 = RegOpenKeyEx(HKEY_LOCAL_MACHINE, data_Set, 0, KEY_READ, &hKey); //打开一个制定的注册表键,成功返回ERROR_SUCCESS即“0”值
	if (ret0 == ERROR_SUCCESS)
	{
		do
		{

			Status = RegEnumValue(hKey, dwIndex++, Name, &dwName, NULL, &Type, szPortName, &dwSizeofPortName);//读取键值 
			if ((Status == ERROR_SUCCESS) || (Status == ERROR_MORE_DATA))
			{
				UCHAR tmpChar[255];
				memset(tmpChar, 0, sizeof(tmpChar));
				for (DWORD j = 0,k = 0; j < dwSizeofPortName; k++,j++)
				{
					tmpChar[k] = szPortName[j++];

				}
				strSerialList[i] = CString(tmpChar);       // 串口字符串保存 
				i++;// 串口计数 
			}
			//每读取一次dwName和dwSizeofPortName都会被修改 
			//注意一定要重置,否则会出现很离奇的错误,本人就试过因没有重置,出现先插入串口号大的（如COM4）,再插入串口号小的（如COM3），此时虽能发现两个串口，但都是同一串口号（COM4）的问题，同时也读不了COM大于10以上的串口 
			dwName = sizeof(Name);
			dwSizeofPortName = sizeof(szPortName);
		} while ((Status == ERROR_SUCCESS) || (Status == ERROR_MORE_DATA));
		*ser_sum = i;
		RegCloseKey(hKey);
		if (*ser_sum > 0)
			return TRUE;
		else
			return FALSE;
	}
	else
		return FALSE;
}
