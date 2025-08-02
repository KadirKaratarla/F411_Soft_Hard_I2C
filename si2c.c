#include <stdio.h>

#include "io.h"
#include "system.h"
#include "si2c.h"

//////////////////////////////////////////////////////////////////
// SOFTWARE SI2C

enum { FALSE, TRUE };

static void SI2C_Wait(void)
{
  //DelayUs(1);
}

static void SDA_Low(void)
{
  IO_Write(IOP_SI2C_SDA, 0);
  
  SI2C_Wait();
}

static void SDA_High(void)
{
  IO_Write(IOP_SI2C_SDA, 1);
  
  SI2C_Wait();
}

static void SCL_Low(void)
{
  IO_Write(IOP_SI2C_SCL, 0);
  
  SI2C_Wait();
}
static void SCL_High(void)
{
  IO_Write(IOP_SI2C_SCL, 1);
  
  SI2C_Wait();
}

void SI2C_Init(void)
{
    // GND ucu eger I/O'ya baglandiysa
#ifdef I2C_GND
    IO_Write(IOP_I2C_GND, 0);
    IO_Init(IOP_I2C_GND, IO_MODE_OUTPUT);
#endif

    // VDD ucu eger I/O'ya baglandiysa
#ifdef I2C_VDD
    IO_Write(IOP_I2C_VDD, 1);
    IO_Init(IOP_I2C_VDD, IO_MODE_OUTPUT);
#endif

  IO_Write(IOP_SI2C_SCL, 1);
  IO_Init(IOP_SI2C_SCL, IO_MODE_OUTPUT_OD);
  
  IO_Write(IOP_SI2C_SDA, 1);
  IO_Init(IOP_SI2C_SDA, IO_MODE_OUTPUT_OD);
  
  DelayMs(10);
}

void SI2C_Stop(void)
{
  //SCL=0  
  SDA_Low();
  SCL_High();
  
  SDA_High();   // Stop condition
}

void SI2C_SendBit(int b)
{
  // SCL=0
  // Senkron haberlesme veri gönderme
  // 1) Data setup (verinin hazirlanmasi)
  if (b)
    SDA_High();
  else
    SDA_Low();
  
  // 2) Clock generation (saat onay isaretini üretilmesi)
  SCL_High();
  SCL_Low();
}

int SI2C_RecvBit(void)
{
  int b;
  // SCL=0
  SDA_High();
  
  SCL_High();
  b = IO_Read(IOP_SI2C_SDA);
  SCL_Low();
  
  return b;
}

// Slave device'a 1 byte veri gönderir
// ACK yanitina geri döner TRUE/FALSE
int SI2C_SendByte(unsigned char val)
{
  int i;
  
  for (i = 0; i < 8; ++i) {
      SI2C_SendBit(val & 0x80);
      val <<= 1;
  }
  
  return !SI2C_RecvBit();
}

int SI2C_Start(unsigned char ctl)
{
  SDA_High();
  SCL_High();
  
  SDA_Low();    // Start condition
  SCL_Low();
  
  // Send control byte
  return SI2C_SendByte(ctl);
}

// Slave device'tan 1 byte veri alir
unsigned char SI2C_RecvByte(int ack)
{
  int i;
  unsigned char val = 0;
  
  for (i = 0; i < 8; ++i) {
      val <<= 1;
      if (SI2C_RecvBit())
        val |= 1;
  }
  
  SI2C_SendBit(ack);
  
  return val;
}

// Bu fonksiyon I2C bus üzerindeki devAdr adresli device'a
// buf parametresindeki adresten len byte veri gönderir
// geri dönüs: TRUE/FALSE
int SI2C_Write(unsigned char devAdr, const void *buf, int len)
{
  const unsigned char *ptr = (const unsigned char *)buf;
  unsigned char ctl;
  
  // Control byte'in en düsük anlamli biti 0: Yazma cümlesi
  ctl = devAdr & 0xFE;
  
  if (!SI2C_Start(ctl)) {
  ERR_NAK:
    SI2C_Stop();
    return FALSE;
  }
  
  while (len--) {
    if (!SI2C_SendByte(*ptr++))
      goto ERR_NAK;
  }
  
  SI2C_Stop();
  return TRUE;
}

// Bu fonksiyon I2C bus üzerindeki devAdr adresli device'tan
// buf parametresindeki adrese n byte veri okur
// geri dönüs: TRUE/FALSE
int SI2C_Read(unsigned char devAdr, void *buf, int len)
{
  unsigned char *ptr = (unsigned char *)buf;
  unsigned char ctl;
  int ack;
  
  // Control byte'in en düsük anlamli biti 1 okuma cümlesi
  ctl = devAdr | 0x01;
  
  if (!SI2C_Start(ctl)) {
    SI2C_Stop();
    return FALSE;
  }
  
  do {
    ack = (--len == 0);
    *ptr++ = SI2C_RecvByte(ack);   
  } while (len);
  
  SI2C_Stop();
  return TRUE;
}
