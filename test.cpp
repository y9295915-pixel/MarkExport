#include "MarkExport.cpp"
#include <cassert>
int main(){
 // A private window station keeps this test away from the user's clipboard.
 HWINSTA old=GetProcessWindowStation();
 HWINSTA station=CreateWindowStation(nullptr,0,WINSTA_ALL_ACCESS,nullptr);
 if(!station || !SetProcessWindowStation(station))return 2;
 HDESK desktop=CreateDesktop(L"MarkExportTest",nullptr,nullptr,0,GENERIC_ALL,nullptr);
 if(!desktop || !SetThreadDesktop(desktop))return 3;
 HWND owner=CreateWindow(L"STATIC",L"",0,0,0,0,0,nullptr,nullptr,nullptr,nullptr);
 assert(owner);
 Output o{"<pre>测试🙂 &amp; text</pre>","{\\rtf1 test}",L"测试🙂 & text"};
 copyRich(owner,o);
 assert(OpenClipboard(owner));
 auto read=[](UINT format){
  HANDLE h=GetClipboardData(format);assert(h);
  char *p=(char*)GlobalLock(h);assert(p);
  string s=p;GlobalUnlock(h);return s;
 };
 assert(EnumClipboardFormats(0)==RegisterClipboardFormat(L"HTML Format"));
 auto html=read(RegisterClipboardFormat(L"HTML Format"));
 auto offset=[&](string field){return stoi(html.substr(html.find(field)+field.size()));};
 int a=offset("StartFragment:"),b=offset("EndFragment:");
 assert(html.substr(a,b-a)==o.html && offset("EndHTML:")==(int)html.size());
 assert(read(RegisterClipboardFormat(L"Rich Text Format"))==o.rtf);
 HANDLE h=GetClipboardData(CF_UNICODETEXT);
 assert((wchar_t*)GlobalLock(h)==o.plain);GlobalUnlock(h);
 CloseClipboard();DestroyWindow(owner);
 SetProcessWindowStation(old);
 puts("PASS private clipboard: HTML byte offsets, RTF, Unicode");
}
