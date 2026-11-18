#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
static HANDLE h; static FILE*f;
static int rd(unsigned long long a, void*b, size_t n){SIZE_T g=0; return ReadProcessMemory(h,(void*)a,b,n,&g)&&g==n;}
static void dump(const char*nm,unsigned long long a,int n){unsigned char b[1024]; if(!rd(a,b,n)){fprintf(f,"%s @%llx READ FAIL\n",nm,a);return;} fprintf(f,"%s @%llx:",nm,a); for(int i=0;i<n;i++){ if(i%16==0)fprintf(f,"\n +%03x ",i); fprintf(f,"%02x ",b[i]);} fprintf(f,"\n");}
int main(){ f=fopen("C:\\peek_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,"editor.exe")) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 fprintf(f,"pid %lu\n",pid); if(!pid){fclose(f);return 1;}
 h=OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_INFORMATION,0,pid); if(!h){fprintf(f,"open fail %lu\n",GetLastError());fclose(f);return 1;}
 unsigned short mz=0; rd(0x140000000ULL,&mz,2); fprintf(f,"mz %04x\n",mz);
 struct{const char*n;unsigned long long a;int sz;} v[]={{"AAMode",0x14bef8a98,4},{"DLSSQuality",0x14befb358,4},{"DLSSGMode",0x14befb588,4},{"DLSSGNumFrames",0x14befb668,4},{"DLSSGUseHudless",0x14befb630,1},{"AllowDLSS",0x14befb4a8,1},{"AllowDLSSG",0x14befb4e0,1},{"AllowStreamline",0x14befb470,1},{"FSRFramegen",0x14befb860,4},{"limit?",0x14bef3c90,4},{"ReflexMode",0x14befb5f8,4}};
 for(int i=0;i<sizeof v/sizeof*v;i++){ unsigned x=0; rd(v[i].a,&x,v[i].sz); fprintf(f,"%s=%u\n",v[i].n,x);} 
 unsigned long long sl=0,g=0,r=0; rd(0x14bf70ba0ULL,&sl,8); rd(0x14bef2780ULL,&g,8); rd(0x14beea300ULL,&r,8); fprintf(f,"sl=%llx game=%llx renderer=%llx\n",sl,g,r);
 if(g){unsigned x=0; unsigned char y=0; rd(g+0x160,&x,4); rd(g+0xfd7c,&y,1); fprintf(f,"game+160=%u game+fd7c=%u\n",x,y);} 
 if(sl){ dump("sl",sl,0x190); for(int k=0;k<12;k++){ unsigned char b[0x130]; Sleep(150); rd(sl,b,0x130); fprintf(f,"t%d +110=%u +111=%u +11c=%u +11d=%u frame(+120)=%u +114=%u +118=%u  +1c=%u +20=%u +24=%u +28=%u +2c=%u +30=%u +34=%d\n",k,b[0x110],b[0x111],b[0x11c],b[0x11d],*(unsigned*)(b+0x120),*(unsigned*)(b+0x114),*(unsigned*)(b+0x118),*(unsigned*)(b+0x1c),*(unsigned*)(b+0x20),*(unsigned*)(b+0x24),*(unsigned*)(b+0x28),*(unsigned*)(b+0x2c),*(unsigned*)(b+0x30),*(int*)(b+0x34)); } }
 fclose(f); return 0; }
