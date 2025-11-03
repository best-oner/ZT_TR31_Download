#ifndef INC__HID_HPP__
#define INC__HID_HPP__

#include "stdafx.h"
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <tchar.h>
#include <string.h>
#include "dbt.h"

extern "C" {
#include "setupapi.h"
#include "hidsdi.h"
}


#define HID_MAX_PACKET_SIZE_EP 64
#define V6M_MAX_COMMAND_LENGTH (HID_MAX_PACKET_SIZE_EP - 2)

class CHidIO
{
protected:
	HANDLE m_hReadHandle;
	HANDLE m_hWriteHandle;
	HANDLE m_hReadEvent;
	HANDLE m_hWriteEvent;
	HANDLE m_hAbordEvent;
public:
	CHidIO()
		: m_hReadHandle(INVALID_HANDLE_VALUE)
		, m_hWriteHandle(INVALID_HANDLE_VALUE)
		, m_hAbordEvent(CreateEvent(NULL,TRUE,FALSE,NULL))
		, m_hReadEvent(CreateEvent(NULL,TRUE,FALSE,NULL))
		, m_hWriteEvent(CreateEvent(NULL,TRUE,FALSE,NULL))
	{
	}
	virtual ~CHidIO()
	{
		CloseDevice();
		CloseHandle(m_hWriteEvent);
		CloseHandle(m_hReadEvent);
		CloseHandle(m_hAbordEvent);
	}

	void CloseDevice()
	{
		if(m_hReadHandle != INVALID_HANDLE_VALUE)
			CancelIo(m_hReadHandle);
		if(m_hWriteHandle != INVALID_HANDLE_VALUE)
			CancelIo(m_hWriteHandle);
		if(m_hReadHandle != INVALID_HANDLE_VALUE)
		{
			CloseHandle(m_hReadHandle);
			m_hReadHandle = INVALID_HANDLE_VALUE;
		}
		if(m_hWriteHandle != INVALID_HANDLE_VALUE)
		{
			CloseHandle(m_hWriteHandle);
			m_hWriteHandle = INVALID_HANDLE_VALUE;
		}
	}

	BOOL OpenDevice_path(TCHAR *MyDevPathName)
	{
		BOOL Result;
		HANDLE hDevHandle;
		HIDD_ATTRIBUTES DevAttributes;

		m_hReadHandle = INVALID_HANDLE_VALUE;
		m_hWriteHandle = INVALID_HANDLE_VALUE;
		DevAttributes.Size = sizeof(DevAttributes);

		hDevHandle = CreateFile(MyDevPathName,
				GENERIC_READ | GENERIC_WRITE,
				FILE_SHARE_READ | FILE_SHARE_WRITE,
				NULL,
				OPEN_EXISTING,
			    FILE_ATTRIBUTE_NORMAL,
				NULL);
		if (hDevHandle == INVALID_HANDLE_VALUE)
		{
			return FALSE;
		}
		Result = HidD_GetAttributes(hDevHandle,
				&DevAttributes);
		CloseHandle(hDevHandle);
		if (Result == FALSE)
		{
			return FALSE;
		}
		m_hReadHandle = CreateFile(MyDevPathName,
					GENERIC_READ,
					FILE_SHARE_READ | FILE_SHARE_WRITE,
					NULL,
					OPEN_EXISTING,
					FILE_ATTRIBUTE_NORMAL,
						NULL);
		m_hWriteHandle = CreateFile(MyDevPathName,
					GENERIC_WRITE,
					FILE_SHARE_READ | FILE_SHARE_WRITE,
					NULL,
					OPEN_EXISTING,
					FILE_ATTRIBUTE_NORMAL,
					NULL);
		return TRUE;
	}

	BOOL OpenDevice(USHORT usVID, USHORT usPID)
	{

		TCHAR MyDevPathName[MAX_PATH];
		GUID HidGuid;
		HDEVINFO hDevInfoSet;
		DWORD MemberIndex;
		SP_DEVICE_INTERFACE_DATA DevInterfaceData;
		BOOL Result;
		DWORD RequiredSize;
		PSP_DEVICE_INTERFACE_DETAIL_DATA	pDevDetailData;
		HANDLE hDevHandle;
		HIDD_ATTRIBUTES DevAttributes;
		
		BOOL MyDevFound=FALSE;
		
		m_hReadHandle=INVALID_HANDLE_VALUE;
		m_hWriteHandle=INVALID_HANDLE_VALUE;
		DevInterfaceData.cbSize=sizeof(DevInterfaceData);
		DevAttributes.Size=sizeof(DevAttributes);

		HidD_GetHidGuid(&HidGuid);
		hDevInfoSet=SetupDiGetClassDevs(&HidGuid,
			NULL,
			NULL,
			DIGCF_DEVICEINTERFACE|DIGCF_PRESENT);
		MemberIndex=0;
		while(1)
		{
			Result=SetupDiEnumDeviceInterfaces(hDevInfoSet,
				NULL,
				&HidGuid,
				MemberIndex,
				&DevInterfaceData);
			if(Result==FALSE) break;
			
			MemberIndex++;
			Result=SetupDiGetDeviceInterfaceDetail(hDevInfoSet,
				&DevInterfaceData,
				NULL,
				NULL,
				&RequiredSize,
				NULL);
			pDevDetailData=(PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(RequiredSize);
			if(pDevDetailData==NULL) 
			{
				SetupDiDestroyDeviceInfoList(hDevInfoSet);
				return FALSE;
			}
			pDevDetailData->cbSize=sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);
			Result=SetupDiGetDeviceInterfaceDetail(hDevInfoSet,
				&DevInterfaceData,
				pDevDetailData,
				RequiredSize,
				NULL,
				NULL);

			wcscpy_s(MyDevPathName, pDevDetailData->DevicePath);
            free(pDevDetailData);
			if(!Result) continue;
			hDevHandle=CreateFile(MyDevPathName, 
				GENERIC_READ | GENERIC_WRITE,
				FILE_SHARE_READ|FILE_SHARE_WRITE, 
				NULL,
				OPEN_EXISTING,
				FILE_ATTRIBUTE_NORMAL,
				NULL);
			if(hDevHandle!=INVALID_HANDLE_VALUE)
			{
				Result=HidD_GetAttributes(hDevHandle,
					&DevAttributes);
				CloseHandle(hDevHandle);
				if(Result==FALSE) continue;
				if(DevAttributes.VendorID == usVID
					&& DevAttributes.ProductID == usPID){
							MyDevFound=TRUE; 
							m_hReadHandle=CreateFile(MyDevPathName, 
								GENERIC_READ,
								FILE_SHARE_READ|FILE_SHARE_WRITE, 
								NULL,
								OPEN_EXISTING,
								FILE_ATTRIBUTE_NORMAL,
								NULL);
							m_hWriteHandle=CreateFile(MyDevPathName, 
								GENERIC_WRITE,
								FILE_SHARE_READ|FILE_SHARE_WRITE, 
								NULL,
								OPEN_EXISTING,
								FILE_ATTRIBUTE_NORMAL,
								NULL);
							break;
						}
			}
			else continue;
		}
		SetupDiDestroyDeviceInfoList(hDevInfoSet);
		return MyDevFound;
	}


	BOOL ReadFile(char *pcBuffer, DWORD szMaxLen, DWORD *pdwLength, DWORD dwMilliseconds)
	{
		HANDLE events[2] = {m_hAbordEvent, m_hReadEvent};

		OVERLAPPED overlapped;
		memset(&overlapped, 0, sizeof(overlapped));
		overlapped.hEvent = m_hReadEvent;

		if(pdwLength != NULL)
			*pdwLength = 0;
		
		if(!::ReadFile(m_hReadHandle, pcBuffer, szMaxLen, NULL, &overlapped))
			return FALSE;
		DWORD dwIndex = WaitForMultipleObjects(2, events, FALSE, dwMilliseconds);
		if(dwIndex == WAIT_OBJECT_0
			|| dwIndex == WAIT_OBJECT_0 + 1)
		{
			ResetEvent(events[dwIndex - WAIT_OBJECT_0]);

			if(dwIndex == WAIT_OBJECT_0)
				return FALSE;	//Abort event
			else
			{
				DWORD dwLength = 0;
				//Read OK
				GetOverlappedResult(m_hReadHandle, &overlapped, &dwLength, TRUE);
				if(pdwLength != NULL)
					*pdwLength = dwLength;
				return TRUE;
			}				
		}
		else
			return FALSE;
	}

	BOOL WriteFile(const char *pcBuffer, DWORD szLen, DWORD *pdwLength, DWORD dwMilliseconds)
	{
		HANDLE events[2] = {m_hAbordEvent, m_hWriteEvent};
        
		OVERLAPPED overlapped;
		memset(&overlapped, 0, sizeof(overlapped));
		overlapped.hEvent = m_hWriteEvent;

		if(pdwLength != NULL)
			*pdwLength = 0;

		DWORD dwStart2 = GetTickCount();

		if(!::WriteFile(m_hWriteHandle, pcBuffer, szLen, NULL, &overlapped))
			return FALSE;

		DWORD dwIndex = WaitForMultipleObjects(2, events, FALSE, dwMilliseconds);
		
		if(dwIndex == WAIT_OBJECT_0
			|| dwIndex == WAIT_OBJECT_0 + 1)
		{
			ResetEvent(events[dwIndex - WAIT_OBJECT_0]);

			if(dwIndex == WAIT_OBJECT_0)
				return FALSE;	//Abort event
			else
			{
				DWORD dwLength = 0;
				//Write OK
				GetOverlappedResult(m_hWriteHandle, &overlapped, &dwLength, TRUE);
				if(pdwLength != NULL)
					*pdwLength = dwLength;
				return TRUE;
			}				
		}
		else
			return FALSE;
	}
	BOOL auto_get_hid(USHORT V_ID, CString *hidname, TCHAR(*MyUSBdevice)[MAX_PATH], int *hidsum)
	{
		GUID HidGuid;
		HDEVINFO DevInfo;
		HIDD_ATTRIBUTES DevAttributes;
		SP_DEVICE_INTERFACE_DATA DevData;
		PSP_DEVICE_INTERFACE_DETAIL_DATA DevDetail;
		PHIDP_PREPARSED_DATA PreparsedData;
		HIDP_CAPS  Capabilities;
		ULONG  Length;
		unsigned short FIFO_Length;
		int  Index;
		BOOL ok;
		HANDLE DevHandle;
		unsigned char Usbsum = 0;
		int DevCount = 0;
		/* Get GUID for all System HIDs */
		HidD_GetHidGuid(&HidGuid);
		/* Get Device Information for all present devices */
		DevInfo = SetupDiGetClassDevs(&HidGuid, NULL, NULL, (DIGCF_PRESENT | DIGCF_DEVICEINTERFACE));
		DevData.cbSize = sizeof(DevData);
		DevDetail = NULL;
		Index = -1;
		FIFO_Length = 0;
		V_ID = 0x23ab;
		*hidsum = 0;
		/* Scan all Devices */
		do
		{
			Index++;
			/* Device Interface Element of a Device Information set */
			ok = SetupDiEnumDeviceInterfaces(DevInfo,
				0,
				&HidGuid,
				Index,
				&DevData
				);
			if (!ok) break;
			/* Get Device Interface Details - Get Length */
			ok = SetupDiGetDeviceInterfaceDetail(DevInfo,
				&DevData,
				NULL,
				0,
				&Length,
				NULL
				);

			/* Allocate memory for Device Detailed Data */
			DevDetail = (PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(Length);
			/* Set cbSize in the DevDetail structure */
			DevDetail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);
			/* Get Device Interface Details */
			ok = SetupDiGetDeviceInterfaceDetail(DevInfo,
				&DevData,
				DevDetail,
				Length,
				NULL,
				NULL
				);
			if (!ok)
			{
				free(DevDetail);
				DevDetail = NULL;
				continue;
			}
			/* Create File for Device Read/Write */
			DevHandle = CreateFile(DevDetail->DevicePath,
				GENERIC_READ | GENERIC_WRITE,
				FILE_SHARE_READ | FILE_SHARE_WRITE,
				(LPSECURITY_ATTRIBUTES)NULL,
				OPEN_EXISTING,
				FILE_FLAG_OVERLAPPED,
				NULL
				);
			if (DevHandle == INVALID_HANDLE_VALUE)
			{
				free(DevDetail);
				DevDetail = NULL;
				continue;
			}
			DevAttributes.Size = sizeof(DevAttributes);
			ok = HidD_GetAttributes(DevHandle, &DevAttributes);
			if (!ok)
			{
				free(DevDetail);
				CloseHandle(DevHandle);
				DevDetail = NULL;
				continue;
			}
			if (DevAttributes.VendorID != V_ID)
			{
				free(DevDetail);
				CloseHandle(DevHandle);
				DevDetail = NULL;
				continue;
			}
			/* Get Preparsed Data */
			ok = HidD_GetPreparsedData(DevHandle, &PreparsedData);
			if (!ok)
			{
				free(DevDetail);
				CloseHandle(DevHandle);
				DevDetail = NULL;
				continue;
			}
			wcscpy_s(MyUSBdevice[Usbsum], DevDetail->DevicePath);
			hidname[Usbsum].Format(_T("VID_%04X&PID_%04X"), V_ID, DevAttributes.ProductID);
			Usbsum++;
			/* Get Device's Capabilities */
			HidP_GetCaps(PreparsedData, &Capabilities);
			FIFO_Length = Capabilities.InputReportByteLength;
			free(DevDetail);
			CloseHandle(DevHandle);
			DevDetail = NULL;
		} while (DevCount < 20);
		SetupDiDestroyDeviceInfoList(DevInfo);
		*hidsum = Usbsum;
		return TRUE;
	}
};



class CHidCmd
{
protected:
	CHAR	m_wacBuffer[HID_MAX_PACKET_SIZE_EP + 1];
	CHAR	m_racBuffer[HID_MAX_PACKET_SIZE_EP + 1];
	CHidIO	m_hidIO;
public:
	CHidCmd()
		: m_hidIO()
	{
	}
	virtual ~CHidCmd()
	{
	}

	void CloseDevice()
	{
		m_hidIO.CloseDevice();
	}

	BOOL OpenDevice(USHORT usVID, USHORT usPID)
	{
		return m_hidIO.OpenDevice(usVID, usPID);
	}

	BOOL OpenDevice_path(TCHAR *MyDevPathName)
	{
		return m_hidIO.OpenDevice_path(MyDevPathName);
	}

	BOOL auto_get_hid(USHORT V_ID, CString *hidname, TCHAR(*MyUSBdevice)[MAX_PATH], int *hidsum)
	{
		return m_hidIO.auto_get_hid(V_ID, hidname, MyUSBdevice, hidsum);
	}

	BOOL ReadFile(unsigned char *pcBuffer, size_t szMaxLen, DWORD *pdwLength, DWORD dwMilliseconds)
	{
        BOOL bRet;

        bRet = m_hidIO.ReadFile(m_racBuffer, sizeof(m_racBuffer), pdwLength, dwMilliseconds);
        (*pdwLength)--;
        memcpy(pcBuffer, m_racBuffer +1, *pdwLength);

		return bRet;
	}

	BOOL WriteFile(unsigned char *pcBuffer, DWORD dwLen, DWORD *pdwLength, DWORD dwMilliseconds)
	{
		/* Set new package index value */
		DWORD dwCmdLength = dwLen;
		if(dwCmdLength > sizeof(m_wacBuffer) - 1)
			dwCmdLength = sizeof(m_wacBuffer) - 1;
        
        memset(m_wacBuffer, 0, sizeof(m_wacBuffer));
		m_wacBuffer[0] = 0x00;	//Always 0x00
        memcpy(m_wacBuffer +1  , pcBuffer, dwCmdLength);
		BOOL bRet = m_hidIO.WriteFile(m_wacBuffer, 65, pdwLength, dwMilliseconds);
        if(bRet)
        {
                *pdwLength = *pdwLength - 1;
        }

        return bRet;
	}

};



#endif
