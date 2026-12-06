#include "wav_recording.h"
#include "recording.h"
#include "note_io.h"
#include "raylib.h"

#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <stddef.h>
#include <math.h>
#include <direct.h>
#include <errno.h>
#include <stdio.h>

#define ENGINE_SAMPLE_RATE 48000
#define ENGINE_CHANNELS 2
#define ENGINE_GAIN 0.95f

bool SaveRecordingWav(const char *fileName)
{
    if (fileName == NULL || fileName[0] == '\0')
        return false;

    if(_mkdir("../../recordings")!= 0 && errno != EEXIST){
        TraceLog(LOG_ERROR, "cannot create recordings folder");
        return false;
    }

    TraceLog(LOG_INFO, "Working directory: %s", GetWorkingDirectory());

    if (IsRecording())
        return false;

    int noteCount = RecordingGetCount();

    if (noteCount <= 0 || noteCount > MAX_NOTE)
        return false;

    const NoteEvent *events = RecordingGetNotes();

    if (events == NULL)
        return false;

    double recordingDuration = RecordingGetDuration();

    if (!isfinite(recordingDuration) ||
        recordingDuration <= 0.0 ||
        recordingDuration >
        (double)UINT_MAX / ENGINE_SAMPLE_RATE)
    {
        return false;
    }

    bool used[Note_Count] = { false };

    for (int i = 0; i < noteCount; i++)
    {
        if (events[i].note < 0 ||
            events[i].note >= Note_Count ||
            !isfinite(events[i].time) ||
            !isfinite(events[i].duration) ||
            events[i].time < 0.0f ||
            events[i].duration < 0.0f)
        {
            return false;
        }

        used[events[i].note] = true;
    }


    Wave sourceWaves[Note_Count] = { 0 };
    float *sourceSamples[Note_Count] = { NULL };

    for (int i = 0; i < Note_Count; i++)
    {
        if (!used[i])
            continue;

        sourceWaves[i] = LoadWave(NotePaths[i]);

        if (!IsWaveValid(sourceWaves[i]))
            goto cleanup;

       
        if (sourceWaves[i].channels != ENGINE_CHANNELS)
        {
            TraceLog(
                LOG_ERROR,
                "WAV Export: %s must be 24-bit Stereo",
                NotePaths[i]
            );

            goto cleanup;
        }

        sourceSamples[i] = LoadWaveSamples(sourceWaves[i]);

        if (sourceSamples[i] == NULL)
            goto cleanup;
    }

  
    uint64_t totalFrames =
        (uint64_t)(recordingDuration *
                   ENGINE_SAMPLE_RATE + 0.5);

    if (totalFrames == 0 ||
        totalFrames > UINT_MAX ||
        totalFrames > SIZE_MAX /
        (ENGINE_CHANNELS * sizeof(float)))
    {
        goto cleanup;
    }

    size_t totalSamples =
        (size_t)totalFrames * ENGINE_CHANNELS;

   
    float *mixBuffer =
        calloc(totalSamples, sizeof(float));

    if (mixBuffer == NULL)
        goto cleanup;

 
    for (int i = 0; i < noteCount; i++)
    {
        int note = events[i].note;

        uint64_t startFrame =
            (uint64_t)((double)events[i].time *
                       ENGINE_SAMPLE_RATE + 0.5);

        uint64_t playFrames =
            (uint64_t)((double)events[i].duration *
                       ENGINE_SAMPLE_RATE + 0.5);

        uint64_t availableFrames =
            sourceWaves[note].frameCount;

       
        if (playFrames > availableFrames)
            playFrames = availableFrames;

    
        if (startFrame >= totalFrames)
            continue;

        if (playFrames > totalFrames - startFrame)
            playFrames = totalFrames - startFrame;

        const float *source = sourceSamples[note];

        for (uint64_t frame = 0;
             frame < playFrames;
             frame++)
        {
            size_t srcIndex =
                (size_t)frame * ENGINE_CHANNELS;

            size_t dstIndex =
                (size_t)(startFrame + frame) *
                ENGINE_CHANNELS;

            mixBuffer[dstIndex] += source[srcIndex];
            mixBuffer[dstIndex + 1] += source[srcIndex + 1];
        }
    }


    for (size_t i = 0; i < totalSamples; i++)
    {
        mixBuffer[i] *= ENGINE_GAIN;

        if (mixBuffer[i] > 1.0f)
            mixBuffer[i] = 1.0f;

        if (mixBuffer[i] < -1.0f)
            mixBuffer[i] = -1.0f;
    }

  
    Wave output = { 0 };

    output.frameCount = (unsigned int)totalFrames;
    output.sampleRate = ENGINE_SAMPLE_RATE;
    output.sampleSize = 32;
    output.channels = ENGINE_CHANNELS;
    output.data = mixBuffer;

    
    bool success = ExportWave(output, fileName);

    free(mixBuffer);

   
    for (int i = 0; i < Note_Count; i++)
    {
        if (sourceSamples[i] != NULL)
            UnloadWaveSamples(sourceSamples[i]);

        if (IsWaveValid(sourceWaves[i]))
            UnloadWave(sourceWaves[i]);
    }

    return success;

cleanup:

    for (int i = 0; i < Note_Count; i++)
    {
        if (sourceSamples[i] != NULL)
            UnloadWaveSamples(sourceSamples[i]);

        if (IsWaveValid(sourceWaves[i]))
            UnloadWave(sourceWaves[i]);
    }

    return false;
}

bool SaveRecordingWithUniqueName(void){
    if(_mkdir("../../recordings") != 0 && errno != EEXIST){
        TraceLog(LOG_ERROR, "Cannot create recordings folder!");
        return false;
    }
    char fileName[260];

    for(int i = 1; i <1000; i++){
        snprintf(
            fileName,
            sizeof(fileName),
            "../../recordings/Recording_%03d.wav",
            i
        );

        FILE *file = fopen(fileName, "rb");
        if(file != NULL) {
            fclose(file);
            continue;
        }

        if(SaveRecordingWav(fileName)){
            TraceLog(
                LOG_INFO,
                "WAV saved: %s",
                fileName
            );
             return true;
        }
       return false;
    }
    TraceLog(LOG_ERROR, "No available WAV filename!");
    return false;
}