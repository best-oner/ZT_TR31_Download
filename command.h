#pragma once

#include "HID.hpp"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern bool comport_flag;

char hextoasc(u8 tmpdata);

u8 asctohex(char tmpchr);

BOOL com_open(LPCWSTR COMx, int BaudRate);

void com_close(void);

int read_data(unsigned char *OutBuf, int size);

BOOL send_command(u8 *Data, u16 dtalen);

BOOL rec_command(u8 *Data, u16 *dtalen,int timeout1);

u16 crc16(u8 *OriData, u32	len);

BOOL update_appfw(u16 fwblock, u8 *fwdata, u32 length);

BOOL read_iapversion(u8 *iapversion);

BOOL rec_onebyte(u8 *Data);

BOOL update_iapfw(u16 fwblock, u8 *fwdata, u32 length);

BOOL finish_update_iapfw(u8* sigdata, u32 length);

BOOL finish_update_appfw(u8 *sigdata, u32 length);

BOOL jump_iap(void);

BOOL start_appupdate(u16 fwblock);

BOOL start_iapupdate(u16 fwblock);

#define HID_COMM 0
#define COM_COMM 1

extern CHidCmd HIDdevice;
extern bool hid_com_flag;