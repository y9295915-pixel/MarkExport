#define INTEGRATION
#define getName probeName
#include "MarkExport.cpp"
#undef getName
API const wchar_t* getName(){return L"ExportProbe";}
static wstring target,trace;
static void CALLBACK fillDialog(HWND,UINT,UINT_PTR timer,DWORD){
 HWND w=GetActiveWindow();
 if(!w || w==host.npp || !GetDlgItem(w,IDOK))return;
 wchar_t title[160]={}; GetWindowText(w,title,160); trace+=title;
 GetDlgItemText(w,65535,title,160);trace+=title;
 HWND edit=nullptr;
 EnumChildWindows(w,[](HWND child,LPARAM arg)->BOOL{
  wchar_t cls[64]={};
  GetClassName(child,cls,64);
  trace+=wstring(L"/")+cls; if(wstring(cls)==L"Edit"){
   *(HWND*)arg=child;
   return FALSE;
  }
  return TRUE;
 },(LPARAM)&edit);
 if(!edit){PostMessage(w,WM_CLOSE,0,0);return;}
 KillTimer(nullptr,timer);
 SetWindowText(edit,target.c_str());
 PostMessage(GetDlgItem(w,IDOK),BM_CLICK,0,0);
}
API void beNotified(NMHDR* n){
 if(n->code!=1001)return;
 wchar_t dir[MAX_PATH];
 if(!GetEnvironmentVariable(L"MARKEXPORT_TEST_DIR",dir,MAX_PATH))return;
 wstring base=wstring(dir)+L"\\";
 string report;
 try{
  auto s=[](UINT cmd,WPARAM a=0,LPARAM b=0){return SendMessage(host.main,cmd,a,b);};
  auto before=capture();
  if(before.plain!=L"int 中文 = 3;\r\n// <&> {\\} 🙂")throw L"fixture";
  s(2160,0,10);
  SendMessage(host.npp,WM_COMMAND,43062,0);
  s(2160,4,11);
  SendMessage(host.npp,WM_COMMAND,43064,0);
  report+="mask="+to_string(s(2506,4))+" ";
  if(!(s(2506,0)&(1u<<25))||!(s(2506,4)&(1u<<23)))throw L"manual marks";
  s(2160,0,0);
  auto after=capture();
  HMODULE dll=GetModuleHandle(L"MarkExport.dll");
  if(!dll)throw L"missing release DLL";
  auto funcs=(Item*(*)(int*))GetProcAddress(dll,"getFuncsArray");
  int count=0;
  auto items=funcs(&count);
  if(count!=3 || !items[0].id)throw L"menu registration";
  wchar_t station[100]={};
  if(!GetUserObjectInformation(GetProcessWindowStation(),UOI_NAME,station,sizeof station,nullptr) ||
      wstring(station).find(L"Service-")!=0)throw L"clipboard not isolated";
  SendMessage(host.npp,WM_COMMAND,items[0].id,0);
  if(!OpenClipboard(host.npp))throw L"clipboard";
  auto check=[](const wchar_t* format,const string& expected){
   HANDLE h=GetClipboardData(RegisterClipboardFormat(format));
   auto ptr=(char*)GlobalLock(h);
   bool match=ptr && expected==ptr;
   if(ptr)GlobalUnlock(h);
   return match;
  };
  bool same=check(L"HTML Format",clipboardHTML(after.html))&&check(L"Rich Text Format",after.rtf);
  CloseClipboard();
  if(!same)throw L"clipboard mismatch";
  for(int i:{1,2}){
   target=base+(i==1?L"out.html":L"out.rtf");
   UINT_PTR timer=SetTimer(nullptr,0,150,fillDialog);
   SendMessage(host.npp,WM_COMMAND,items[i].id,0);
   KillTimer(nullptr,timer);
   if(GetFileAttributes(target.c_str())==INVALID_FILE_ATTRIBUTES)throw L"save dialog";
  }
  report+="release menus OK ";
  if(after.plain!=before.plain || after.html==before.html || after.rtf==before.rtf)throw L"content";
  for(int id:{25,23}){
   if(after.html.find("background-color:"+hexColor(s(2083,id)))==string::npos)throw L"color";
  }
  if(after.html.find("&lt;&amp;&gt;")==string::npos || after.rtf.find("\\u20013?")==string::npos)throw L"encoding";
  s(2160,4,18);
  if(capture().plain!=L"中文 = 3;\r\n/")throw L"selection";
  try{saveFile((base+L"out.html").c_str(),"bad");throw 1;}catch(const wchar_t*){}
  if(s(2159))throw L"document modified";
  auto reject=[](){
   try{capture();}catch(const wchar_t*){return;}
   throw L"invalid input accepted";
  };
  s(2573,1,0);
  if(s(2570)<2)throw L"multi-selection fixture";
  reject();s(2571);
  s(2422,1);
  if(!s(2372))throw L"rectangular fixture";
  reject();s(2422,0);
  auto set=[&](const string& text){s(2181,0,(LPARAM)text.c_str());s(2160,0,0);};
  set("");reject();
  set("A\tB\n<&>\rZ");
  auto lines=capture();
  if(lines.plain!=L"A\tB\n<&>\rZ" || lines.rtf.find("\\tab ")==string::npos)throw L"tabs";
  for(int id:{31,25,24,23,22,21}){
   s(2500,id);s(2504,0,1);
   if(capture().html.find("background-color:"+hexColor(s(2083,id))+";\">A</span>")==string::npos)
    throw L"priority";
  }
  set(string(131072,'a'));
  if(capture().plain.size()!=131072)throw L"long line";
  set(string(8*1024*1024+1,'b'));reject();
  set(string(1,(char)0xff));reject();
  report+="boundaries OK PASS";
 }catch(const wchar_t *e){report+=utf8(e)+utf8(trace);}catch(...){report+="ERROR";}
 try{saveFile((base+L"result.txt").c_str(),report);}catch(...){}
}
