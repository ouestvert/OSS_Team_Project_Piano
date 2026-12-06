#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>

#include "audio_engine.h"

const CLSID CLSID_MMDeviceEnumerator = {
    0xBCDE0395, 0xE52F, 0x467C,
    {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}
};

const IID IID_IMMDeviceEnumerator = {
    0xA95664D2, 0x9614, 0x4F35,
    {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}
};

const IID IID_IAudioClient = {
    0x1CB9AD4C, 0xDBFA, 0x4C32,
    {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}
};

const IID IID_IAudioRenderClient = {
    0xF294ACFC, 0x3146, 0x4483,
    {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}
};

static const IID WASAPI_IID_IMMDeviceEnumerator =
    {0xa95664d2, 0x9614, 0x4f35, {0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6}};

static const IID WASAPI_IID_IAudioClient =
    {0x1cb9ad4c, 0xdbfa, 0x4c32, {0xb1, 0x78, 0xc2, 0xf5, 0x68, 0xa7, 0x03, 0xb2}};

static const IID WASAPI_IID_IAudioRenderClient =
    {0xf294acfc, 0x3146, 0x4483, {0xa7, 0xbf, 0xad, 0xdc, 0xa7, 0xc2, 0x60, 0xe2}};


IMMDevice* SetOutPutDevice(){
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        printf("CoInitializeEx failed: 0x%08lX\n", (unsigned long)hr);
        return NULL;
    }
    IMMDeviceEnumerator *enumerator = NULL;
    if(FAILED(CoCreateInstance(&WASAPI_CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL, &WASAPI_IID_IMMDeviceEnumerator, (void **)&enumerator))){
        return NULL;
    }

    IMMDevice *device =NULL;
    BOOL found = SUCCEEDED(enumerator->lpVtbl->GetDefaultAudioEndpoint(enumerator, eRender, eConsole, &device));

    enumerator->lpVtbl->Release(enumerator);

    if (found) {
        return device;
    }

    return NULL;
}

static IAudioClient *audioClient = NULL;
static IAudioRenderClient *renderClient = NULL;
static UINT32 bufferFrameCount = 0;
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



void WASAPIStartOutPut(IMMDevice *device){

    if(device == NULL||audioClient != NULL||renderClient != NULL){
        printf("Error: Invalid device or already started\n");
        return;
    }

    WAVEFORMATEX *waveFormat = NULL;
    BYTE *TestBuffer = NULL;

    HRESULT hr = device->lpVtbl->Activate(device, &WASAPI_IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&audioClient);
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
    hr = audioClient->lpVtbl->GetService(audioClient, &WASAPI_IID_IAudioRenderClient, (void**)&renderClient);
    if(FAILED(hr)){
        CleanWASAPI("GetService", hr, waveFormat);
        return;
    }

    hr = renderClient->lpVtbl->GetBuffer(renderClient, bufferFrameCount, &TestBuffer);
    if(FAILED(hr)){
        CleanWASAPI("GetBuffer", hr, waveFormat);
        return;
    }
    hr = renderClient->lpVtbl->ReleaseBuffer(renderClient, bufferFrameCount, 0);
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
  
int Calculate_CurrentBsize(){
    UINT32 currentPadding = 0;
    HRESULT hr = audioClient->lpVtbl->GetCurrentPadding(audioClient, &currentPadding);
    if(FAILED(hr)){
        printf("Error: GetCurrentPadding failed\n");
        return -1;
    }


    UINT32 currentBufferSize = bufferFrameCount - currentPadding;
    return currentBufferSize;

}



void WASAPIOutput(float* final){
    UINT32 frameCount = Calculate_CurrentBsize();
    BYTE *buffer = NULL;
   
    HRESULT hr = renderClient->lpVtbl->GetBuffer(renderClient, frameCount, &buffer);
    SumNote(frameCount);
    memcpy(buffer, final, frameCount * sizeof(float) * 2);
    
    
    renderClient->lpVtbl->ReleaseBuffer(renderClient, frameCount, 0);
}


void CloseWASAPI(){
    if (renderClient != NULL) {
        renderClient->lpVtbl->Release(renderClient);
        renderClient = NULL;
    }

    if (audioClient != NULL) {
        audioClient->lpVtbl->Stop(audioClient);
        audioClient->lpVtbl->Release(audioClient);
        audioClient = NULL;
    }

    bufferFrameCount = 0;
}