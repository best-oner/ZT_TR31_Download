#include "stdafx.h"
#include "command.h"




HANDLE hCom;

CHidCmd HIDdevice;


bool hid_com_flag;

u16 crc16(u8 *OriData, u32	len)
{

	u16 CRC = 0;
	u8 j, Tmp = 0;
	u32 i;
	for (i = 0; i<len; i++)
	{
		CRC ^= OriData[i];
		for (j = 0; j<8; j++)
		{
			Tmp = CRC & 0x0001;
			CRC = CRC >> 1;
			if (Tmp)CRC = (CRC ^ 0xA001);
		}
	}
	return CRC;

}


BOOL com_open(LPCWSTR COMx, int BaudRate)
{
	DCB dcb = { 0 };
	hCom = CreateFile(COMx,
		GENERIC_READ | GENERIC_WRITE,
		0,
		0,
		OPEN_EXISTING,
		0,//FILE_FLAG_OVERLAPPED,   //ͬ����ʽ �� �ص���ʽ  
		0
		);

	if (hCom == INVALID_HANDLE_VALUE)
	{
		DWORD dwError = GetLastError();
		return 1;
	}

	dcb.DCBlength = sizeof(DCB);

	if (!GetCommState(hCom, &dcb))
	{
		DWORD dwError = GetLastError();
		return 1;
	}
	COMMTIMEOUTS m_CommTimeouts5;
	m_CommTimeouts5.ReadIntervalTimeout = 1000;
	m_CommTimeouts5.ReadTotalTimeoutConstant = 1000;
	m_CommTimeouts5.ReadTotalTimeoutMultiplier = 100;
	m_CommTimeouts5.WriteTotalTimeoutConstant = 1000;
	m_CommTimeouts5.WriteTotalTimeoutMultiplier = 100;
	SetCommTimeouts(hCom, &m_CommTimeouts5);


	dcb.BaudRate = BaudRate;    //������  
	dcb.ByteSize = 8;           //λ��  
	dcb.Parity = NOPARITY;      //��ż����  
	dcb.StopBits = ONESTOPBIT;   //ֹͣλ��  
	dcb.fOutxCtsFlow = 0;					// Disable CTS monitoring
	dcb.fOutxDsrFlow = 0;					// Disable DSR monitoring
	dcb.fDtrControl = DTR_CONTROL_ENABLE;   // Enable DTR monitoring
	dcb.fOutX = 0;							// Disable XON/XOFF for transmission
	dcb.fInX = 0;							// Disable XON/XOFF for receiving
	dcb.fRtsControl = RTS_CONTROL_ENABLE;   // Enable RTS (Ready To Send)

	if (!SetCommState(hCom, &dcb))
	{
		DWORD dwError = GetLastError();
		return 1;
	}
	Sleep(16);
	if (!PurgeComm(hCom, PURGE_RXCLEAR))    
		return 1;

	SetupComm(hCom, 4096, 4096);
	return 0;
}



void com_close(void)
{
	CloseHandle(hCom);
}

u8 hidbuff[64];
u8 hidhead = 0;
u8 hidtail = 0;


int read_data(unsigned char *OutBuf, int size)
{
	DWORD cnt = 0;
	if (hid_com_flag == COM_COMM)
		ReadFile(hCom, OutBuf, size, &cnt, 0);
	else
	{
		if (hidhead == 0)
		{
			HIDdevice.ReadFile(hidbuff, 64, &cnt, 500);
			hidhead = (cnt&0xff);
		}
		if (hidhead == hidtail)
			return 0;
		*OutBuf = hidbuff[hidtail++];
		if (hidtail == hidhead)
		{
			hidhead = 0;
			hidtail = 0;
		}
		return 1;
	}
	return cnt;

}

int send_data(const void *Buf, int size)
{
	DWORD dw;
	WriteFile(hCom, Buf, size, &dw, NULL);
	return dw;
}









char hextoasc(u8 tmpdata)
{
	if ((tmpdata & 0x0f) > 9)
		return (tmpdata + 0x37);
	return (tmpdata + 0x30);
}

u8 asctohex(char tmpchr)
{
	if (tmpchr > '9')
		return(tmpchr - 0x37);
	return (tmpchr - 0x30);
}


BOOL send_command(u8 *Data, u16 dtalen)
{
	u8 lrc = 0;
	u8 cmdbuf[4096] = {0};
	u8 *pt;
	u16 tmplen,lcrc;
	DWORD length;
	pt = cmdbuf;
	*pt++ = 0x02;
	*pt++ = 0x00;
	*pt++ = 0x5A;
	*pt++ = 0x54;
	*pt++ = ((dtalen + 2) >> 8) & 0xff;
	*pt++ = (dtalen + 2)  & 0xff;
	*pt++ = 0x00;
	*pt++ = 0x70;
	memcpy(pt, Data, dtalen);
	pt += dtalen;
	*pt++ = 0x03;
	lcrc = crc16(cmdbuf, dtalen+9);
	*pt++ = (lcrc >> 8) & 0xff;
	*pt++ = lcrc & 0xff;
	tmplen = dtalen + 11;
	if (hid_com_flag == COM_COMM)
	{
		PurgeComm(hCom, PURGE_RXCLEAR);
		if (send_data(cmdbuf, tmplen) != tmplen)
			return 1;
	}
	else
	{
		hidhead = 0;
		hidtail = 0;
		for (u16 i = 0; i < (tmplen + 63) / 64;i++)
		{
			HIDdevice.WriteFile(cmdbuf+i*64, 64, &length, 100);
		}

	}
		
	return 0;
}

BOOL rec_command(u8 *Data, u16 *dtalen,int timeout1)
{
	DWORD time1, time2;
	u8 recbuf[4094];
	u16 tmplen;
	u8 tmpdata;
	BOOL com_flag;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			if (tmpdata == 0x02)
			{
				com_flag = 0;
				break;
			}
		}

	} while (time2 < (time1 + timeout1));
	if (com_flag)
		return 1;
	recbuf[0] = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			if (tmpdata == 0x00)
			{
				com_flag = 0;
				break;
			}
			else
				return 1;
		}

	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[1] = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			if (tmpdata == 0x5A)
			{
				com_flag = 0;
				break;
			}
			else
				return 1;
		}

	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[2] = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			if (tmpdata == 0x54)
			{
				com_flag = 0;
				break;
			}
			else
				return 1;
		}

	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[3] = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			com_flag = 0;
			break;
		}

	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[4] = tmpdata;
	tmplen = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			com_flag = 0;
			break;
		}

	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[5] = tmpdata;
	tmplen = (tmplen<<8)+tmpdata;
	for (int i = 0; i < (tmplen + 1); i++)
	{
		time1 = GetTickCount();
		time2 = time1;
		com_flag = 1;
		do
		{
			time2 = GetTickCount();
			if (read_data(&tmpdata, 1) == 1)
			{
				com_flag = 0;
				break;
			}
		} while (time2 < (time1 + 1000));
		if (com_flag)
			return 1;
		recbuf[i+6] = tmpdata;
	}
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			com_flag = 0;
			break;
		}
	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[tmplen + 8] = tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	com_flag = 1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			com_flag = 0;
			break;
		}
	} while (time2 < (time1 + 1000));
	if (com_flag)
		return 1;
	recbuf[tmplen + 7] = tmpdata;
	if (crc16(recbuf, tmplen + 9))
		return 1;
	memcpy(Data, &recbuf[9], tmplen - 3);
	*dtalen = tmplen - 3;
	return 0;
}

BOOL rec_onebyte(u8 *Data)
{
	DWORD time1, time2;
	u8 tmpdata;
	time1 = GetTickCount();
	time2 = time1;
	do
	{
		time2 = GetTickCount();
		if (read_data(&tmpdata, 1) == 1)
		{
			*Data = tmpdata;
			return 0;
		}

	} while (time2 < (time1 + 5000));
	return 1;
}

BOOL update_appfw(u16 fwblock, u8 *fwdata, u32 length)
{
	u8 cmdbuf[2048];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0x21;
	*pt++ = (fwblock >> 8) & 0xff;
	*pt++ = fwblock & 0xff;
	if (length != 0)
	{
		memcpy(pt, fwdata, length);
		pt += length;
	}
	if(send_command(cmdbuf, length + 3))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL finish_update_appfw(u8 *sigdata, u32 length)
{
	u8 cmdbuf[2048];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0x22;
	memcpy(pt, sigdata, length);
	pt += length;
	if (send_command(cmdbuf, length + 1))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL finish_update_iapfw(u8* sigdata, u32 length)
{
	u8 cmdbuf[2048];
	u8* pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0xfd;
	memcpy(pt, sigdata, length);
	pt += length;
	if (send_command(cmdbuf, length + 1))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL update_iapfw(u16 fwblock, u8 *fwdata, u32 length)
{
	u8 cmdbuf[2048];
	u8* pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0xfe;
	*pt++ = (fwblock >> 8) & 0xff;
	*pt++ = fwblock & 0xff;
	if (length != 0)
	{
		memcpy(pt, fwdata, length);
		pt += length;
	}
	if (send_command(cmdbuf, length + 3))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL jump_iap(void)
{
	u8 cmdbuf[1024];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0x23;
	if (send_command(cmdbuf, 1))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL start_appupdate(u16 fwblock)
{
	u8 cmdbuf[1024];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0x19;
	if (send_command(cmdbuf, 1))
		return 1;
	if(!rec_command(cmdbuf, &tmplen,100)){
		return -1;
	}
	memset(cmdbuf,0,1024);
	pt = cmdbuf;
	*pt++ = 0x20;
	*pt++ = (fwblock>>8)&0xff;
	*pt++ = fwblock&0xff;
	if (send_command(cmdbuf, 3))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL start_iapupdate(u16 fwblock)
{
	u8 cmdbuf[1024];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0xf9;
	*pt++ = (fwblock>>8)&0xff;
	*pt++ = fwblock&0xff;
	if (send_command(cmdbuf, 3))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate << 8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	return 0;
}

BOOL read_iapversion(u8 *iapversion)
{
	u8 cmdbuf[1024];
	u8 *pt;
	u16 tmplen;
	u16 cmdstate;
	pt = cmdbuf;
	*pt++ = 0x10;
	*pt++ = 0x00;
	if (send_command(cmdbuf, 2))
		return 1;
	if (rec_command(cmdbuf, &tmplen,5000))
	{
		return 1;
	}
	cmdstate = cmdbuf[0];
	cmdstate = (cmdstate<<8) + cmdbuf[1];
	if (cmdstate != 0)
	{
		return 1;
	}
	memcpy(iapversion, &cmdbuf[2], 22);
	return 0;
}


