#include "raylib.h"
#include "recording.h"
#include "note_io.h"


int RecordingKey = -1;


static bool isRecording= false;
static bool isPlayback = false;

static int PlayBackIndex = 0;
static int noteCount =0;
static double startTime = 0.0;
static double recordingDuration = 0.0;
static NoteEvent notes[MAX_NOTE];

void RecordingStart(void){
    isRecording = true;
    isPlayback = false;
    noteCount = 0;
    recordingDuration = 0.0;
    startTime = GetTime();
}

void RecordingStop(void){
    isRecording = false;
    recordingDuration = GetTime()- startTime;
}
void RecordingInput(int key)
{
    RecordingKey = key;
    
    if(!isRecording) return;
    if(noteCount >= MAX_NOTE) return;
    if(key < 0 || key >= Note_Count) return;
    double currentTime = GetTime()- startTime;

    notes[noteCount].note =key;
    notes[noteCount].time = currentTime;
    notes[noteCount].duration = 0.0;

    if(noteCount > 0){
        notes[noteCount-1].duration = currentTime - notes[noteCount-1].time;

    }
    noteCount++;
}
void PlayBackStart(){
     if(noteCount <= 0) return;

    PlayBackIndex =0;

    isPlayback = true;
    isRecording = false;

    startTime = GetTime();
}

void PlayBackStop(){
    isPlayback = false;
    PlayBackIndex =0;
}
void PlayBackUpdate(void){
    if(!isPlayback) return;

    double currenTime = (double)GetTime() - startTime;

    while(PlayBackIndex < noteCount && currenTime >= notes[PlayBackIndex].time){
        int noteIndex = notes[PlayBackIndex].note;
        if(noteIndex >=0 && noteIndex < Note_Count){
            PlaySound(Note[noteIndex]);
        }
        PlayBackIndex++;
    }
    if(PlayBackIndex >= noteCount && currenTime >= recordingDuration) PlayBackStop();
}
bool IsRecording(void){
    
    return isRecording;
}
bool IsPlayBack(void){
    return isPlayback;
}

int RecordingGetCount(void){
    return noteCount;
}

const NoteEvent *RecordingGetNotes(void){
    return notes;
}

double RecordingGetDuration(void){
    return recordingDuration;
}