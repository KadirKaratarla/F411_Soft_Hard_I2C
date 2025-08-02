#ifndef _HI2C_H
#define _HI2C_H

enum {
  I2C_1,
  I2C_2,
  I2C_3
};

void HI2C_Init(int nI2C, int bps);
int HI2C_Write(int nI2C, unsigned char devAdr, const void *buf, int len);
int HI2C_Read(int nI2C, unsigned char devAdr, void *buf, int len);

#endif  /* _HI2C_H */
