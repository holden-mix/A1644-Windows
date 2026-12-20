#include <windows.h>
#include <wdf.h>
typedef struct {
    BYTE held[12], remapped[12];

    BYTE navigation[4];
    WDFWAITLOCK lock;
} KEY_STATE;
WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(KEY_STATE, StateOf)
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD AddKeyboard;
EVT_WDF_IO_QUEUE_IO_READ ForwardRead;
EVT_WDF_REQUEST_COMPLETION_ROUTINE CompleteRead;

static void MapShortcuts(KEY_STATE *state, BYTE *report) {
    if (report[0] != 1) return;
    BYTE held[12] = {0};
    for (int slot=3;slot<=8;slot++)
        if (report[slot] && report[slot]<=3) return;
    WdfWaitLockAcquire(state->lock,NULL);
    BOOL fn=(report[2]&1)||(report[9]&2);
    const BYTE navigationKeys[4]={0x52,0x51,0x50,0x4f};
    const BYTE navigationOutput[4]={0x4a,0x4d,0x4b,0x4e};
    BYTE navigationHeld[4]={0};
    for(int slot=3;slot<=8;slot++){
        for(int direction=0;direction<4;direction++){
            if(report[slot]!=navigationKeys[direction]) continue;
            navigationHeld[direction]=1;
            if(!state->navigation[direction]) state->navigation[direction]=fn?2:1;
            if(state->navigation[direction]==2) report[slot]=navigationOutput[direction];
            break;
        }
    }
    for(int direction=0;direction<4;direction++)
        if(!navigationHeld[direction]) state->navigation[direction]=0;
    // Consumer Eject is bit 0 of byte 9 in the A1644 input report.
    if(report[9]&1){
        for(int slot=3;slot<=8;slot++){
            if(report[slot]==0){report[slot]=0x4c;report[9]&=~1;break;}
        }
    }
    for (int slot=3;slot<=8;slot++) {
        if (report[slot]<0x3a || report[slot]>0x45 || (report[slot]>=0x3c && report[slot]<=0x3d) || report[slot]==0x3f) continue;
        unsigned key=report[slot]-0x3a;
        if (!state->held[key] && !held[key]) {
            state->remapped[key]=(report[2]&1)||(report[9]&2);
                        if (key!=4 && state->remapped[key]) {
                WCHAR name[]=L"Global\\A1644Sandbox.Media.A";
                name[ARRAYSIZE(name)-2]=(WCHAR)(L'A'+key);
                HANDLE notify=OpenEventW(EVENT_MODIFY_STATE,FALSE,name);
                if (notify) {SetEvent(notify);CloseHandle(notify);}
            }
        }
        held[key]=1;
        if (state->remapped[key]) report[slot]=key==4?0x46:0;
    }
    memcpy(state->held,held,sizeof(held));
    WdfWaitLockRelease(state->lock);
}

void CompleteRead(WDFREQUEST request,WDFIOTARGET target,PWDF_REQUEST_COMPLETION_PARAMS result,WDFCONTEXT context){
    UNREFERENCED_PARAMETER(target);
    if(NT_SUCCESS(result->IoStatus.Status) && result->IoStatus.Information==10){
        void *buffer=NULL;
        if(NT_SUCCESS(WdfRequestRetrieveOutputBuffer(request,10,&buffer,NULL)))
            MapShortcuts((KEY_STATE*)context,(BYTE*)buffer);
    }
    WdfRequestCompleteWithInformation(request,result->IoStatus.Status,result->IoStatus.Information);
}
void ForwardRead(WDFQUEUE queue,WDFREQUEST request,size_t length){
    UNREFERENCED_PARAMETER(length);
    WDFDEVICE device=WdfIoQueueGetDevice(queue);
    WdfRequestFormatRequestUsingCurrentType(request);
    WdfRequestSetCompletionRoutine(request,CompleteRead,StateOf(device));
    if(!WdfRequestSend(request,WdfDeviceGetIoTarget(device),NULL))
        WdfRequestComplete(request,WdfRequestGetStatus(request));
}
NTSTATUS AddKeyboard(WDFDRIVER driver,PWDFDEVICE_INIT init){
    UNREFERENCED_PARAMETER(driver);
    WdfFdoInitSetFilter(init);
    WDF_OBJECT_ATTRIBUTES attrs;
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attrs,KEY_STATE);
    WDFDEVICE device;
    NTSTATUS status=WdfDeviceCreate(&init,&attrs,&device);
    if(!NT_SUCCESS(status)) return status;
    WDF_OBJECT_ATTRIBUTES lockAttributes;
    WDF_OBJECT_ATTRIBUTES_INIT(&lockAttributes);
    lockAttributes.ParentObject=device;
    status=WdfWaitLockCreate(&lockAttributes,&StateOf(device)->lock);
    if(!NT_SUCCESS(status)) return status;

    WDF_IO_QUEUE_CONFIG cfg;
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&cfg,WdfIoQueueDispatchParallel);
    cfg.EvtIoRead=ForwardRead;

    return WdfIoQueueCreate(device,&cfg,WDF_NO_OBJECT_ATTRIBUTES,NULL);
}
NTSTATUS DriverEntry(PDRIVER_OBJECT obj,PUNICODE_STRING path){
    WDF_DRIVER_CONFIG cfg;
    WDF_DRIVER_CONFIG_INIT(&cfg,AddKeyboard);
    return WdfDriverCreate(obj,path,WDF_NO_OBJECT_ATTRIBUTES,&cfg,WDF_NO_HANDLE);
}





