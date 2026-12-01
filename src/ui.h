#ifndef UI_H
#define UI_H

void DrawPianoUI(void);
void UIInput(int key);
void DrawRecording();
void DrawPlayBack();
#endif
#include "raylib.h"
#ifndef UI_H
#define UI_H

void DrawPianoUI(void);
void UIInput(bool PressedKeys[Note_Count]);
void DrawRecording(void);

#endif