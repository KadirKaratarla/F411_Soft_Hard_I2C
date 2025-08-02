#ifndef _SI2C_H
#define _SI2C_H

void SI2C_Init(void);
int SI2C_Write(unsigned char devAdr, const void *buf, int len);
int SI2C_Read(unsigned char devAdr, void *buf, int len);

#endif  /* _SI2C_H */
