#include "raylib.h"
#include "note_io.h"
#ifndef RECORDING_H
#define RECORDING_H

void RecordingInput(int key);

#include <stdbool.h>

#define MAX_NOTE 500

typedef struct  {
    int note;
    float time;
    float duration;
}NoteEvent;

void RecordingInput(int key);

void RecordingStart(void);
void RecordingStop(void);

void PlayBackStart(void);
void PlayBackUpdate(void);
void PlayBackStop(void);

bool IsRecording(void);
bool IsPlayback(void);

int RecordingGetCount(void);
#endif