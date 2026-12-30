#include <windows.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <wrl/client.h>
#include <map>
#include <set>
#include <string>
using Microsoft::WRL::ComPtr;
using Vol=ComPtr<ISimpleAudioVolume>;
struct Mutes {
 std::map<std::wstring,Vol> owned;
 std::set<std::wstring> initialized;
 void apply(IAudioSessionControl* c,bool background){
  ComPtr<IAudioSessionControl2> s;
  DWORD pid=0; AudioSessionState state;
  if(FAILED(c->QueryInterface(IID_PPV_ARGS(&s)))||s->GetProcessId(&pid)!=S_OK||
     pid!=GetCurrentProcessId()||FAILED(s->GetState(&state))||state!=AudioSessionStateActive)return;
  Vol v; BOOL muted=TRUE;
  if(FAILED(s.As(&v))||FAILED(v->GetMute(&muted)))return;
  LPWSTR raw=nullptr;
  if(FAILED(s->GetSessionInstanceIdentifier(&raw))||!raw)return;
  std::wstring key(raw); CoTaskMemFree(raw);
  // A previous process may have ended while Windows still had its session muted.
  // Recover once per new active session, preserving subsequent manual mutes.
  bool fresh=initialized.insert(key).second;
  if(!background){
   if(fresh && muted && FAILED(v->SetMute(FALSE,nullptr)))initialized.erase(key);
   return;
  }
  if(muted){
   if(fresh)owned[key]=v;
   return;
  }
  owned[key]=v;
  if(FAILED(v->SetMute(TRUE,nullptr)))owned.erase(key);
 }
 void scan(bool background=true){
  ComPtr<IMMDeviceEnumerator> e;ComPtr<IMMDeviceCollection> ds;UINT n=0;
  if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&e)))||
    FAILED(e->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&ds))||FAILED(ds->GetCount(&n)))return;
  for(UINT i=0;i<n;i++){
   ComPtr<IMMDevice> d; ComPtr<IAudioSessionManager2> m;ComPtr<IAudioSessionEnumerator> list;int count=0;
   if(FAILED(ds->Item(i,&d))||FAILED(d->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,(void**)m.GetAddressOf()))||
     FAILED(m->GetSessionEnumerator(&list))||FAILED(list->GetCount(&count)))continue;
   for(int j=0;j<count;j++){
    ComPtr<IAudioSessionControl> c;
    if(SUCCEEDED(list->GetSession(j,&c)))apply(c.Get(),background);
   }
  }
 }
 void restore(){
  for(auto it=owned.begin();it!=owned.end();){
   HRESULT hr=it->second->SetMute(FALSE,nullptr);
   if(SUCCEEDED(hr)||hr==AUDCLNT_E_DEVICE_INVALIDATED)it=owned.erase(it);else ++it;
  }
 }
 ~Mutes(){restore();}
};
#ifndef TEST
DWORD WINAPI watch(void*){
 HMODULE keep;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&watch,&keep))return 1;
 if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 1;
 try{
  Mutes muted; bool seen=false,away=false;ULONGLONG next=0;
  for(;;Sleep(75)){
   DWORD pid=0; HWND w=GetForegroundWindow();
   if(!w||!GetWindowThreadProcessId(w,&pid))continue;
   if(pid==GetCurrentProcessId()){
    seen=true;
    if(away){next=0;away=false;}
    muted.restore();
    if(GetTickCount64()>=next){muted.scan(false);next=GetTickCount64()+1500;}
   }
   else if(seen&&(!away||GetTickCount64()>=next)){away=true;muted.scan();next=GetTickCount64()+750;}
  }
 }catch(...){}
 CoUninitialize();return 0;
}
BOOL WINAPI DllMain(HINSTANCE,DWORD reason,LPVOID){
 if(reason==DLL_PROCESS_ATTACH){
  HANDLE t=CreateThread(nullptr,0,watch,nullptr,0,nullptr);
  if(!t)return FALSE;
  CloseHandle(t);
 }
 return TRUE;
}
#else
#include <cstdio>
#define OK(x) if(FAILED(x))return __LINE__
int main(){
 OK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
 ComPtr<IMMDeviceEnumerator> e;ComPtr<IMMDevice> d;ComPtr<IAudioClient> a;
 OK(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&e)));
 OK(e->GetDefaultAudioEndpoint(eRender,eMultimedia,&d));
 OK(d->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)a.GetAddressOf()));
 WAVEFORMATEX *fmt=nullptr;OK(a->GetMixFormat(&fmt));GUID g;OK(CoCreateGuid(&g));
 OK(a->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_NOPERSIST,10000000,0,fmt,&g));
 Vol v;OK(a->GetService(IID_PPV_ARGS(&v)));OK(a->Start());
 Mutes x;BOOL muted=FALSE;
 OK(v->SetMute(FALSE,nullptr));x.scan();OK(v->GetMute(&muted));if(!muted)return 2;
 x.scan();x.restore();OK(v->GetMute(&muted));if(muted)return 3;
 OK(v->SetMute(TRUE,nullptr));x.scan();x.restore();OK(v->GetMute(&muted));if(!muted)return 4;
 Mutes reboot;reboot.scan(false);OK(v->GetMute(&muted));if(muted)return 5;
 OK(v->SetMute(TRUE,nullptr));reboot.scan(false);OK(v->GetMute(&muted));if(!muted)return 6;
 Mutes late;late.scan();late.restore();OK(v->GetMute(&muted));if(muted)return 7;
 puts("PASS inherited mute recovery, manual mute, background first discovery");
 a->Stop();puts("PASS mute, repeat scan, restore, pre-muted");return 0;
}
#endif

