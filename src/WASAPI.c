#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>




IMMDevice* SetOutPutDevice(){
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        printf("CoInitializeEx failed: 0x%08lX\n", (unsigned long)hr);
        return NULL;
    }
    IMMDeviceEnumerator *enumerator = NULL;
    if(FAILED(CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&enumerator))){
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
  
