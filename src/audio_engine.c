#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "note_io.h"
#include <windows.h>      
#include <objbase.h>      
#include <mmdeviceapi.h>  
#include <audioclient.h>  
#include <mmreg.h>        



void SetOutPutDevice(){
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if(hr!=0){
        printf("Error: failed Set Com\n");
        return;
    }

    IMMDeviceEnumerator *enumerator = NULL;
    if(FAILED(CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&enumerator))){
        return;
    }

    IMMDevice *device =NULL;
    BOOL found = SUCCEEDED(enumerator->lpVtbl->GetDefaultAudioEndpoint(enumerator, eRender, eConsole, &device));

    enumerator->lpVtbl->Release(enumerator);

    if (found) {
        return device;
    }

    return NULL;
}

void CleanWASAPI(char *ERRORTEXT, HRESULT hr, WAVEFORMATEX *waveFormat){
    printf("%s failed\n", ERRORTEXT);
    CoTaskMemFree(waveFormat);

    if (renderClient != NULL) {
        renderClient->lpVtbl->Release(renderClient);
        renderClient = NULL;
    }

    if (audioClient != NULL) {
        audioClient->lpVtbl->Release(audioClient);
        audioClient = NULL;
    }

    bufferFrameCount = 0;



}

struct Wavfile{
    char ChunkID[4];
    int ChunkSize;
    char Format[4];
    char Subchunk1ID[5];
    int32_t Subchunk1Size;
    int AudioFormat;
    int NumChannels;
    uint32_t SampleRate;
    uint32_t ByteRate;
    uint16_t BlockAlign;
    uint16_t BitsPerSample;
    char Subchunk2ID[5];
    uint32_t Subchunk2Size;
    float *Samples;
    int32_t SampleSize;
} Result[13];

static float final[24000];

static IAudioClient *audioClient = NULL;
static IAudioRenderClient *renderClient = NULL;
static UINT32 bufferFrameCount = 0;


void WASAPIStartOutPut(IMMDevice *device){

    if(device == NULL||audioClient != NULL||renderClient != NULL){
        printf("Error: Invalid device or already started\n");
        return;
    }

    WAVEFORMATEX *waveFormat = NULL;
    BYTE *TestBuffer = NULL;

    HRESULT hr = device->lpVtbl->Activate(device, &IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&audioClient);
    if(FAILED(hr)){
        CleanWASAPI("Activate", hr, waveFormat);
        return;
    }

    hr = audioClient->lpVtbl->GetMixFormat(audioClient, &waveFormat);
    if(FAILED(hr)){
        CleanWASAPI("GetMixFormat", hr, waveFormat);
        return;
    }
    hr = audioClient->lpVtbl->Initialize(audioClient, AUDCLNT_SHAREMODE_SHARED, 0, 0, 0, waveFormat, NULL);
    if(FAILED(hr)){
        CleanWASAPI("Initialize", hr, waveFormat);
        return;
    }
    hr = audioClient->lpVtbl->GetBufferSize(audioClient, &bufferFrameCount);
    if(FAILED(hr)){
        CleanWASAPI("GetBufferSize", hr, waveFormat);
        return;
    }
    hr = audioClient->lpVtbl->GetService(audioClient, &IID_IAudioRenderClient, (void**)&renderClient);
    if(FAILED(hr)){
        CleanWASAPI("GetService", hr, waveFormat);
        return;
    }

    hr = renderClient->lpVtbl->GetBuffer(renderClient, bufferFrameCount, &TestBuffer);
    if(FAILED(hr)){
        CleanWASAPI("GetBuffer", hr, waveFormat);
        return;
    }
    hr = renderClient->lpVtbl->ReleaseBuffer(renderClient, bufferFrameCount, TestBuffer);
    if(FAILED(hr)){
        CleanWASAPI("ReleaseBuffer", hr, waveFormat);
        return;
    }
    hr = audioClient->lpVtbl->Start(audioClient);
    if(FAILED(hr)){
        CleanWASAPI("Start", hr, waveFormat);
        return;
    }
    CoTaskMemFree(waveFormat);
    printf("WASAPI started successfully\n");
}
  



int Little(char data[], int size){
    int result = 0;
    for(int i= size-1; i>=0; i--){

        result = result*256 + (unsigned char)data[i];
    }
    return result;
}


// 4 id  4 s /2 2 4 4 2 2/
// Read SubChunk1
int ReadSC1(FILE *in, int i){
    
    char Subchunk1[24] = {0};
    char Fmtcheck[5] = {0};
    int found = 0;

    while (fread(Fmtcheck, sizeof(char), 4, in) == 4) {
        if (strcmp(Fmtcheck, "fmt ") == 0) {
            found = 1;
         break;
        }

        fseek(in, -3, SEEK_CUR);
        
    }

    if (found == 0) {
        printf("Error: Could not find 'fmt ' chunk.\n");
        return 1;
    }

    fseek(in, -4, SEEK_CUR);

    fread(Subchunk1, sizeof(char), 24, in);
    
    strcpy_s(Result[i].Subchunk1ID, sizeof(Result[i].Subchunk1ID), Fmtcheck);   
    Result[i].Subchunk1Size = Little(&Subchunk1[4], 4);
    Result[i].AudioFormat = Little(&Subchunk1[8], 2);
    Result[i].NumChannels = Little(&Subchunk1[10], 2);
    Result[i].SampleRate = Little(&Subchunk1[12], 4);
    Result[i].ByteRate = Little(&Subchunk1[16], 4);
    Result[i].BlockAlign = Little(&Subchunk1[20], 2);
    Result[i].BitsPerSample = Little(&Subchunk1[22], 2);
    printf("Chunk ID: %s\n", Subchunk1);
    printf("subchunk1size: %d\n", Result[i].Subchunk1Size);
    printf("audioformat: %d\n", Result[i].AudioFormat);
    printf("numchannels: %d\n", Result[i].NumChannels);
    printf("samplerate: %d\n", Result[i].SampleRate);
    printf("Byterate: %d\n", Result[i].ByteRate);
    printf("blockalign: %d\n", Result[i].BlockAlign);
    printf("bitspersample: %d\n", Result[i].BitsPerSample);
    return 0;

}

int ReadSC2(FILE *in, int i){
    char DataCheck[5] = {0};
    char Subchunk2[8] = {0};
    int found = 0;
    while (fread(DataCheck, sizeof(char), 4, in) == 4) {
        if (strcmp(DataCheck, "data") == 0) {
            found = 1;
            break;
        }

        fseek(in, -3, SEEK_CUR);
        
    }

    if (found == 0) {
        printf("Error: Could not find 'fmt ' chunk.\n");
        return 1;
    }

    fseek(in, -4, SEEK_CUR);

    fread(Subchunk2, sizeof(char), 8, in);
    

    
    strcpy_s(Result[i].Subchunk2ID, sizeof(Result[i].Subchunk2ID), DataCheck);   
    Result[i].Subchunk2Size = Little(&Subchunk2[4], 4);
    printf("\nChunk ID: %s\n", Subchunk2);
    printf("SubChunk2Size: %d\n", Result[i].Subchunk2Size);
    return 0;
}

int RTData(FILE *in, int i){
    int32_t DataSize = Result[i].Subchunk2Size;
    int32_t j=0;
    char *Data = malloc(DataSize);
    float *Trans = malloc((DataSize / 3) * sizeof *Trans);
    int32_t sample =0;
    
    fread(Data, sizeof(unsigned char), DataSize, in);
    
    
    for(int32_t i =0; i<DataSize; i+=3){
        if(i!=0&&i%3==0) j++;
        sample = Little(&Data[i], 3);

        if (sample >= 8388608) {
            sample = sample - 16777216;
        }

        Trans[j] = sample/8388608.0f;


    }
    free(Data);
    Result[i].Samples = Trans;
    Result[i].SampleSize = DataSize/3;
    for(int32_t i =0; i<20; i++){
        
        printf("%f ", Trans[i]);
        if(i!=0&&i%10==0) printf("\n");
    }
    printf("\n\n");
    return 0;
}


int Check_Header(FILE *in){
    char Header[12] ={0};
    fread(Header, sizeof(char), 12, in);
    
    if(strncmp(Header, "RIFF", 4) != 0|| strncmp(&Header[8], "WAVE", 4) != 0){
        printf("Error: Not a valid WAV file (Missing 'RIFF' header)\n");
        return 1;
    }

   
    return 0;
}
    

int ReadWav(){
    FILE *in[13];
    
    in[0] = fopen("asset/note/C4.wav", "rb");
    in[1] = fopen("asset/note/C#4.wav", "rb");
    in[2] = fopen("asset/note/D4.wav", "rb");
    in[3] = fopen("asset/note/D#4.wav", "rb");
    in[4] = fopen("asset/note/E4.wav", "rb");
    in[5] = fopen("asset/note/F4.wav", "rb");
    in[6] = fopen("asset/note/F#4.wav", "rb");
    in[7] = fopen("asset/note/G4.wav", "rb");
    in[8] = fopen("asset/note/G#4.wav", "rb");
    in[9] = fopen("asset/note/A4.wav", "rb");
    in[10] = fopen("asset/note/A#4.wav", "rb");
    in[11] = fopen("asset/note/B4.wav", "rb");
    in[12] = fopen("asset/note/C5.wav", "rb");


    for(int i =0; i<13; i++){
        if(in[i] == NULL){
            printf("Error: Could not open file\n");
            return 1;
        }
        if(Check_Header(in[i]) != 0){
            printf("Error: Check_Header failed in[%d]\n", i);
            return 1;
        }
        if(ReadSC1(in[i], i) != 0){
            printf("Error: ReadSC1 failed in[%d]\n", i);
            return 1;
        }
        if(ReadSC2(in[i], i)!=0){
            printf("Error: ReadSC2 failed in[%d]\n", i);
            return 1;
        }
        printf("Complete Read Wav Chunk in[%d]\n", i);
        if(RTData(in[i], i)!= 0){
            printf("Error: RTData failed in[%d]\n", i);
            return 1;
        }
        fclose(in[i]);
    }
    return 0;
}



int32_t notePos[13] = {0};
//임시 키 
int keys[13] = {KEY_A, KEY_W, KEY_S, KEY_E, KEY_D, KEY_F, KEY_T, KEY_G, KEY_Y, KEY_H, KEY_U, KEY_J, KEY_K};

void NoteDelieve(int i, float* left, float* right){

    if (IsKeyDown(keys[i]) && notePos[i] < Result[i].SampleSize/2) {
        int32_t TransPos = notePos[i]*2;
        *left += Result[i].Samples[TransPos];
        *right += Result[i].Samples[TransPos + 1];
        notePos[i]++;
    }
    else {
        *left += 0.0f;
        *right += 0.0f;
    };
    
}

void UpdateInput(){
    
    int i = 0;
    
    for(i=0; i<12; i++){
        if(IsKeyReleased(keys[i])){
            
            notePos[i]=0;
        }
    }
}


void SumNote(){
    int32_t i=0;
    for(i=0; i<24000/*0.5초에 요구되는 샘플 수 임시 값임*/; i++)    {
        UpdateInput();
        float leftmix=0;
        float rightmix=0;
        for(int j=0; j<12; j++){
            NoteDelieve(j, &leftmix, &rightmix);
        }
        leftmix = leftmix*0.95f;
        rightmix = rightmix*0.95f;

        if(leftmix>1.0f) leftmix = 1.0;
        if(leftmix<-1.0f) leftmix = -1.0;
        if(rightmix>1.0f) rightmix = 1.0;
        if(rightmix<-1.0f) rightmix = -1.0;

        final[i*2] = leftmix;
        final[i*2 + 1] = rightmix;

    }
}