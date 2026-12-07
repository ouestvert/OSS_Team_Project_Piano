#include "raylib.h"
#include "note_io.h"
#include "recording.h"
#define Note_Count 13
#define Key_Count (Note_Count+3)
char NotePaths[Note_Count][50];
Sound Note[Note_Count];

char NotePaths[Note_Count][50]=
{
    "asset/note/C4.wav",
    "asset/note/C#4.wav",
    "asset/note/D4.wav",
    "asset/note/D#4.wav",
    "asset/note/E4.wav",
    "asset/note/F4.wav",
    "asset/note/F#4.wav",
    "asset/note/G4.wav",
    "asset/note/G#4.wav",
    "asset/note/A4.wav",
    "asset/note/A#4.wav",
    "asset/note/B4.wav",
    "asset/note/C5.wav",

};


int PianoSound(void)
{

    for(int i=0;i<Note_Count;i++)
    {
        Note[i]=LoadSound(NotePaths[i]);

        if(Note[i]. frameCount==0)
        {
            return 0;
        }
    }

    return 1;

};

int Keypress(bool PressedKeys[Key_Count])
{
    for (int i = 0; i < Key_Count; i++)
    {
        PressedKeys[i] = false;
    }

    if(IsKeyPressed(KEY_A))
    {
            PressedKeys[0]=true;
           PlaySound(Note[0]);
    }
    if(IsKeyPressed(KEY_W))
    {
            PressedKeys[1]=true;
            PlaySound(Note[1]);
            
    }
    if(IsKeyPressed(KEY_S))
    {
            PressedKeys[2]=true;
            PlaySound(Note[2]);
    }
    if(IsKeyPressed(KEY_E))
    {
            PressedKeys[3]=true;
            PlaySound(Note[3]);
    }
    if(IsKeyPressed(KEY_D))
    {
            PressedKeys[4]=true;
            PlaySound(Note[4]);
            

    }
    if(IsKeyPressed(KEY_F))
    {
            PressedKeys[5]=true;
            PlaySound(Note[5]);
            

    }
    if(IsKeyPressed(KEY_T))
    {
            PressedKeys[6]=true;
            PlaySound(Note[6]);
        
  
    }
    if(IsKeyPressed(KEY_G))
    {
            PressedKeys[7]=true;
            PlaySound(Note[7]);
            
 
    }
    if(IsKeyPressed(KEY_Y))
    {
            PressedKeys[8]=true;
            PlaySound(Note[8]);
            

    }
    if(IsKeyPressed(KEY_H))
    {
            PressedKeys[9]=true;
            PlaySound(Note[9]);
            
    
    }
    if(IsKeyPressed(KEY_U))
    {
            PressedKeys[10]=true;
            PlaySound(Note[10]);
            
 
    }
    if(IsKeyPressed(KEY_J))
    {
            PressedKeys[11]=true;
            PlaySound(Note[11]);
             
  
    }
    if(IsKeyPressed(KEY_K))
    {
            PressedKeys[12]=true;
            PlaySound(Note[12]);
            

    }
    if (IsKeyPressed(KEY_R)) {
        PressedKeys[13] = true;
    }
    if (IsKeyPressed(KEY_P)) {
        PressedKeys[14] = true;
        }
    if(IsKeyPressed(KEY_V)){
        PressedKeys[15] = true;
    }

        return -1;
}

void KeyRelease(bool ReleasedKeys[Note_Count]){
        const int pianoKeys[Note_Count] ={KEY_A,KEY_W,KEY_S,KEY_E,KEY_D,KEY_F,KEY_T,KEY_G,KEY_Y,KEY_H,KEY_U,KEY_J,KEY_K};
        for(int i = 0; i <Note_Count; i++){
                ReleasedKeys[i] = IsKeyReleased(pianoKeys[i]);
        }
}