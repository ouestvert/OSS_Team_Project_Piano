#ifndef RECORDING_H
#define RECORDING_H

#include "raylib.h"
#include <stdbool.h>
#include "note_io.h"

#define MAX_NOTE 500

typedef struct {
    int note;
    float time;
    float duration;
} NoteEvent;

void RecordingInput(int key);
void RecordingRelease(int key);

void RecordingStart(void);
void RecordingStop(void);

void PlayBackStart(void);
void PlayBackStop(void);
void PlayBackUpdate(void);

bool IsRecording(void);
bool IsPlayBack(void);

int RecordingGetCount(void);

const NoteEvent*RecordingGetNotes(void);
double RecordingGetDuration(void);

const NoteEvent *RecordingGetEvents(void);
double RecordingGetTotalTime(void);

#endif