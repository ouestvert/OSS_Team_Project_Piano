#ifndef NOTE_IO_H
#define NOTE_IO_H

#include "raylib.h"
#include <stdbool.h>

#define Note_Count 13
#define Key_Count (Note_Count+3)

extern Sound Note[Note_Count];
extern char NotePaths[Note_Count][50];
void KeyRelease(bool ReleasedKeys[Note_Count]);

int PianoSound(void);
int Keypress(bool PressedKeys[Note_Count]);

#endif