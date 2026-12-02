#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H
#include <stdint.h>

 

int ReadWav(void);
void SumNote(uint32_t frameCount);
void Update_Output(void);
#endif
