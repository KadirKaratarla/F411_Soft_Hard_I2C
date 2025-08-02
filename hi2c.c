#include <stdio.h>

#include "io.h"
#include "system.h"
#include "hi2c.h"

enum { FALSE, TRUE };

typedef struct {
  I2C_TypeDef   *i2c;
  uint32_t      clk;
  int           scl;
  int           sda;
  uint32_t      sclAF;
  uint32_t      sdaAF;  
} hi2c_t; 

hi2c_t s_i2c[] = {
  { I2C1, RCC_APB1Periph_I2C1, IOP_I2C1_SCL, IOP_I2C1_SDA, GPIO_AF_I2C1, GPIO_AF_I2C1 },
  { I2C2, RCC_APB1Periph_I2C2, IOP_I2C2_SCL, IOP_I2C2_SDA, GPIO_AF_I2C2, GPIO_AF9_I2C2 },
  { I2C3, RCC_APB1Periph_I2C3, IOP_I2C3_SCL, IOP_I2C3_SDA, GPIO_AF_I2C3, GPIO_AF9_I2C3 }, 
};

void HI2C_Init(int nI2C, int bps)
{
  I2C_InitTypeDef iInit;
  int i;
  
  // 1) I/O uçlari yapilandirilacak
  i = s_i2c[nI2C].scl;
  IO_Init(i, IO_MODE_ALTERNATE_OD);
  GPIO_PinAFConfig(g_ios[i].port, g_ios[i].pin, s_i2c[nI2C].sclAF); 
  
  i = s_i2c[nI2C].sda;
  IO_Init(i, IO_MODE_ALTERNATE_OD);
  GPIO_PinAFConfig(g_ios[i].port, g_ios[i].pin, s_i2c[nI2C].sdaAF); 
  
  // 2) Çevresel birim clock isareti aktif olmali
  RCC_APB1PeriphClockCmd(s_i2c[nI2C].clk, ENABLE);
  
  // 3) I2C yapilandirma parametreleri belirlenecek
  I2C_StructInit(&iInit);
  
  iInit.I2C_Ack = I2C_Ack_Enable;
  iInit.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
  iInit.I2C_ClockSpeed = bps;
  iInit.I2C_DutyCycle = I2C_DutyCycle_2;
  iInit.I2C_Mode = I2C_Mode_I2C;
  iInit.I2C_OwnAddress1 = 0;
  
  I2C_Init(s_i2c[nI2C].i2c, &iInit);
  
  // 4) I2C on (enerji)
  I2C_Cmd(s_i2c[nI2C].i2c, ENABLE);  
}

void HI2C_Close(int nI2C)
{
  int i;
  
  // I2C off
  I2C_Cmd(s_i2c[nI2C].i2c, DISABLE);  
  
  // DeInit
  
  // Clock off
  RCC_APB1PeriphClockCmd(s_i2c[nI2C].clk, DISABLE);
  
  // IO reset
  i = s_i2c[nI2C].scl;
  IO_Init(i, IO_MODE_INPUT);
  
  i = s_i2c[nI2C].sda;
  IO_Init(i, IO_MODE_INPUT);
}

static int HI2C_Event(int nI2C, uint32_t event)
{
  uint32_t tmOut = 1000;
  I2C_TypeDef *pI2C = s_i2c[nI2C].i2c;
  
  do {
      if (I2C_CheckEvent(pI2C, event) == SUCCESS)
        break;
  } while (--tmOut);
  
  return (tmOut != 0);
}

void HI2C_Stop(int nI2C)
{
  I2C_TypeDef *pI2C = s_i2c[nI2C].i2c;
  
  I2C_GenerateSTOP(pI2C, ENABLE);
}

int HI2C_Start(int nI2C, unsigned char ctl)
{
  uint32_t nTry = 100;
  I2C_TypeDef *pI2C = s_i2c[nI2C].i2c;
  
  do {
    I2C_GenerateSTART(pI2C, ENABLE);
    
    if (HI2C_Event(nI2C, I2C_EVENT_MASTER_MODE_SELECT)) {
      I2C_SendData(pI2C, ctl);
      
      if (HI2C_Event(nI2C, ctl & 1 ?
        I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED :
        I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
        break;
    }     
  } while (--nTry);
  
  return (nTry != 0);
}

int HI2C_SendByte(int nI2C, unsigned char val)
{
  I2C_TypeDef *pI2C = s_i2c[nI2C].i2c;
  
  I2C_SendData(pI2C, val);
  
  return HI2C_Event(nI2C, I2C_EVENT_MASTER_BYTE_TRANSMITTED);
}

unsigned char HI2C_RecvByte(int nI2C, int ack)
{
  I2C_TypeDef *pI2C = s_i2c[nI2C].i2c;
  
  I2C_AcknowledgeConfig(pI2C, ack ? DISABLE : ENABLE);
  
  if (!HI2C_Event(nI2C, I2C_EVENT_MASTER_BYTE_RECEIVED))
    return 0xFF;
  
  return I2C_ReceiveData(pI2C);
}
              
int HI2C_Write(int nI2C, unsigned char devAdr, const void *buf, int len)
{
  const unsigned char *ptr = (const unsigned char *)buf;
  unsigned char ctl;
  
  // Control byte'in en düsük anlamli biti 0: Yazma cümlesi
  ctl = devAdr & 0xFE;
  
  if (!HI2C_Start(nI2C, ctl)) {
  ERR_NAK:
    HI2C_Stop(nI2C);
    return FALSE;
  }
  
  while (len--) {
    if (!HI2C_SendByte(nI2C, *ptr++))
      goto ERR_NAK;
  }
  
  HI2C_Stop(nI2C);
  return TRUE;
}

int HI2C_Read(int nI2C, unsigned char devAdr, void *buf, int len)
{
  unsigned char *ptr = (unsigned char *)buf;
  unsigned char ctl;
  int ack;
  
  // Control byte'in en düsük anlamli biti 1 okuma cümlesi
  ctl = devAdr | 0x01;
  
  if (!HI2C_Start(nI2C, ctl)) {
    HI2C_Stop(nI2C);
    return FALSE;
  }
  
  do {
    ack = (--len == 0);
    *ptr++ = HI2C_RecvByte(nI2C, ack);   
  } while (len);
  
  HI2C_Stop(nI2C);
  return TRUE;
}

