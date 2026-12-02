#ifndef WASAPI_H
#define WASAPI_H

typedef struct IMMDevice IMMDevice;

IMMDevice *SetOutPutDevice(void);
void WASAPIStartOutPut(IMMDevice *device);
void WASAPIOutput(float* final);
void CloseWASAPI(void);
#endif