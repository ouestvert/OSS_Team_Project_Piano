#ifndef NOTE_IO_H
#define NOTE_IO_H

#include "raylib.h"

#define Note_Count 13
#define Key_Count (Note_Count+1)

extern Sound Note[Note_Count];


int PianoSound(void);
int Keypress(bool PressedKeys[Note_Count]);

#endif