#include "raylib.h"
#include "note_io.h"
#include "ui.h"
#include "recording.h"
#include "audio_engine.h"
#include "WASAPI.h"
#include "wav_recording.h"
int main(void)
{
    InitWindow(1000, 600, "Team Piano - raylib Test");
    SetTargetFPS(60);
    

    InitAudioDevice();
    PianoSound();
    ReadWav();
    WASAPIStartOutPut(SetOutPutDevice());
    bool PressedKeys[Key_Count]={false};

    while (!WindowShouldClose()) 
    {   
       

        int key = Keypress(PressedKeys);
       
        
        UIInput(PressedKeys);
        for (int i = 0; i < Note_Count; i++)
        {
            if (PressedKeys[i])
            {
                RecordingInput(i);
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawPianoUI();
        DrawRecording();
        DrawPlayBack();
        PlayBackUpdate();
        EndDrawing();
        
    }

    CloseWASAPI();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}