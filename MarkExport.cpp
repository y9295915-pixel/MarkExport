#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdio>
using namespace std;

struct Host { HWND npp,main,second; };
struct Item { wchar_t name[64]; void (*fn)(); int id; bool checked; void* shortcut; };
static Host host;
#define API extern "C" __declspec(dllexport)
API void setInfo(Host h){host=h;}
API const wchar_t* getName(){return L"MarkExport";}
API BOOL isUnicode(){return TRUE;}
API LRESULT messageProc(UINT,WPARAM,LPARAM){return TRUE;}
#ifndef INTEGRATION
API void beNotified(NMHDR*){}
#endif

struct Output {string html,rtf; wstring plain;};
string utf8(const wstring &s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),nullptr,0,nullptr,nullptr);
 string out(n,0);
 WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),out.data(),n,nullptr,nullptr);
 return out;
}
string hexColor(COLORREF c){
 char buf[8]; sprintf(buf,"#%02x%02x%02x",GetRValue(c),GetGValue(c),GetBValue(c));
 return buf;
}
Output capture(){
 int view=-1;
 SendMessage(host.npp,2028,0,(LPARAM)&view);
 if(view!=0 && view!=1)throw L"找不到活动编辑窗口。";
 HWND editor=view?host.second:host.main;
 auto sci=[&](UINT cmd,WPARAM a=0,LPARAM b=0){return SendMessage(editor,cmd,a,b);};
 if(sci(2570)!=1 || sci(2372))throw L"请选择单个连续文本区域。";
 auto start=sci(2143),end=sci(2145);
 if(start==end){start=0;end=sci(2006);}
 auto len=end-start;
 if(len<=0 || len>8*1024*1024)throw L"请选取非空且不超过 8 MiB 的文本。";
 sci(4003,0,end); // SCI_COLOURISE before reading off-screen syntax styles
 vector<unsigned char> data(2*len+2);
 struct Range { intptr_t from,to; unsigned char *buffer; } range{start,end,data.data()};
 if(sci(2778,0,(LPARAM)&range)!=2*len)throw L"无法读取样式，请检查 Notepad++ 版本。";
 UINT cp=sci(2137);
 Output out;
 string table="{\\colortbl ;",body;
 map<COLORREF,int> colors;
 auto color=[&](COLORREF c){
  if(!colors.count(c)){
   colors.emplace(c,(int)colors.size()+1);
   table+="\\red"+to_string(GetRValue(c))+"\\green"+to_string(GetGValue(c))+"\\blue"+to_string(GetBValue(c))+";";
  }
  return to_string(colors.at(c));
 };
 out.html="<pre style=\"font:11pt Consolas,monospace;white-space:pre;tab-size:"+to_string(sci(2121))+"\">";
 // Notepad++ SciLexer.h: Mark All, then manual styles 1..5. Last style wins.
 const unsigned marks=(1u<<31)|(31u<<21);
 auto mask=[&](intptr_t i){return (unsigned)sci(2506,start+i)&marks;};
 bool cr=false;
 for(intptr_t i=0;i<len;){
  int style=data[2*i+1];
  unsigned active=mask(i);
  string bytes;
  do{bytes+=(char)data[2*i++];}while(i<len && data[2*i+1]==style && mask(i)==active);
  int n=MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,bytes.data(),bytes.size(),nullptr,0);
  if(!n || bytes.find('\0')!=string::npos)throw L"文本编码无法解码或含空字符，请转换为 UTF-8。";
  wstring text(n,0);
  MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,bytes.data(),bytes.size(),text.data(),n);
  out.plain+=text;
  COLORREF fg=sci(2481,style),bg=sci(2482,style);
  for(int id:{31,25,24,23,22,21})if(active&(1u<<id))bg=sci(2083,id);
  bool bold=sci(2483,style),italic=sci(2484,style),underline=sci(2488,style);
  out.html+="<span style=\"color:"+hexColor(fg)+";background-color:"+hexColor(bg)+";"+
    (bold?"font-weight:bold;":"")+(italic?"font-style:italic;":"")+(underline?"text-decoration:underline;":"")+"\">";
  body+="{\\cf"+color(fg)+"\\highlight"+color(bg)+(bold?"\\b":"")+(italic?"\\i":"")+(underline?"\\ul":"")+" ";
  wstring escaped;
  for(wchar_t ch:text){
   bool skip=cr && ch=='\n';cr=ch=='\r';
   if(skip)continue;
   if(cr||ch=='\n'){escaped+='\n';body+="\\line ";continue;}
   if(ch=='&')escaped+=L"&amp;";else if(ch=='<')escaped+=L"&lt;";else if(ch=='>')escaped+=L"&gt;";else escaped+=ch;
   if(ch=='\t')body+="\\tab ";
   else if(ch<32 || ch>=127)body+="\\u"+to_string((short)ch)+"?";
   else{if(ch=='{'||ch=='}'||ch=='\\')body+='\\';body+=(char)ch;}
  }
  out.html+=utf8(escaped)+"</span>";body+="}";
  if(out.html.size()+body.size()>100*1024*1024)throw L"格式过多，请缩小选区。";
 }
 out.html+="</pre>";
 out.rtf="{\\rtf1\\ansi\\uc1{\\fonttbl{\\f0\\fmodern Consolas;}}"+table+"}\\f0\\fs22 "+body+"}";
 return out;
}
string clipboardHTML(const string &fragment){
 string prefix="<html><body><!--StartFragment-->",suffix="<!--EndFragment--></body></html>";
 string fmt="Version:1.0\r\nStartHTML:%010d\r\nEndHTML:%010d\r\nStartFragment:%010d\r\nEndFragment:%010d\r\n";
 char buf[180];
 int a=sprintf(buf,fmt.c_str(),0,0,0,0),b=a+prefix.size(),c=b+fragment.size();
 sprintf(buf,fmt.c_str(),a,int(c+suffix.size()),b,c);
 return buf+prefix+fragment+suffix;
}
void copyRich(HWND owner,const Output &o){
 string html=clipboardHTML(o.html);
 // Some paste targets choose the first format they recognize.
 UINT formats[]={RegisterClipboardFormat(L"HTML Format"),RegisterClipboardFormat(L"Rich Text Format"),CF_UNICODETEXT};
 const void* ptr[]={html.c_str(),o.rtf.c_str(),o.plain.c_str()};
 size_t sizes[]={html.size()+1,o.rtf.size()+1,(o.plain.size()+1)*sizeof(wchar_t)};
 HGLOBAL blocks[3]={};
 bool opened=false,ok=true;
 for(int i=0;i<3;i++){
  blocks[i]=GlobalAlloc(GMEM_MOVEABLE,sizes[i]);
  if(!formats[i] || !blocks[i]){ok=false;break;}
  void *p=GlobalLock(blocks[i]);
  if(!p){ok=false;break;}
  memcpy(p,ptr[i],sizes[i]);GlobalUnlock(blocks[i]);
 }
 if(ok && (opened=OpenClipboard(owner)) && EmptyClipboard()){
  for(int i=0;i<3;i++){
   if(SetClipboardData(formats[i],blocks[i]))blocks[i]=nullptr;
   else ok=false;
  }
 }else ok=false;
 if(opened)CloseClipboard();
 for(auto h:blocks)if(h)GlobalFree(h);
 if(!ok)throw L"剪贴板不可用或未写入全部格式，请重试。";
}
void saveFile(const wchar_t* path,const string &s){
 HANDLE f=CreateFile(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)throw L"无法创建文件，请选择未使用的文件名和可写目录。";
 DWORD n=0;
 bool ok=WriteFile(f,s.data(),s.size(),&n,nullptr)&&n==s.size();
 CloseHandle(f);
 if(!ok){DeleteFile(path);throw L"写入失败，请检查磁盘空间。";}
}
void run(int mode){
 try{
  auto o=capture();
  if(!mode)return copyRich(host.npp,o);
  wchar_t path[MAX_PATH]={};
  OPENFILENAME dlg={};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=host.npp;
  dlg.lpstrFile=path;dlg.nMaxFile=MAX_PATH;dlg.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
  dlg.lpstrFilter=mode==1?L"HTML\0*.html\0":L"RTF\0*.rtf\0";
  dlg.lpstrDefExt=mode==1?L"html":L"rtf";
  if(GetSaveFileName(&dlg))saveFile(path,mode==1?"<!doctype html><meta charset=utf-8>"+o.html:o.rtf);
  else if(CommDlgExtendedError())throw L"无法打开保存窗口。";
 }catch(const wchar_t* msg){MessageBox(host.npp,msg,getName(),MB_ICONWARNING);}
 catch(...){MessageBox(host.npp,L"导出失败，请缩小选区后重试。",getName(),MB_ICONERROR);}
}
API Item* getFuncsArray(int* count){
 static Item items[]={{L"复制带高亮的富文本",[]{run(0);},0,false,nullptr},
 {L"导出 HTML…",[]{run(1);},0,false,nullptr},{L"导出 RTF…",[]{run(2);},0,false,nullptr}};
 *count=3;return items;
}
