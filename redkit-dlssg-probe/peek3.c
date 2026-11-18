#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(){ FILE*f=fopen("C:\\peek3_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,"editor.exe")) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 HANDLE h=OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_INFORMATION,0,pid); if(!h){fprintf(f,"open fail\n");fclose(f);return 1;}
 unsigned long long sl=0,game=0; SIZE_T g; ReadProcessMemory(h,(void*)0x14bf70ba0ULL,&sl,8,&g); ReadProcessMemory(h,(void*)0x14bef2780ULL,&game,8,&g);
 unsigned cur=0,pc=0; unsigned char b111=0; ReadProcessMemory(h,(void*)(sl+0x120),&cur,4,&g); ReadProcessMemory(h,(void*)(sl+0x111),&b111,1,&g); ReadProcessMemory(h,(void*)(game+0x160),&pc,4,&g);
 fprintf(f,"cur frame %u sl+111=%u pauseCount=%u\n",cur,b111,pc);
 size_t bufsz=64<<20, ov=0x10000; unsigned char*buf=malloc(bufsz+ov); unsigned long long a=0x10000; MEMORY_BASIC_INFORMATION mi; int hits=0;
 while(VirtualQueryEx(h,(void*)a,&mi,sizeof mi)){ unsigned long long base=(unsigned long long)mi.BaseAddress, sz=mi.RegionSize;
  if(mi.State==MEM_COMMIT && mi.Type==MEM_PRIVATE && (mi.Protect&PAGE_READWRITE)&&!(mi.Protect&PAGE_GUARD)){
   for(unsigned long long o=0;o<sz;o+=bufsz){ size_t n=sz-o<bufsz+ov?sz-o:bufsz+ov; if(!ReadProcessMemory(h,(void*)(base+o),buf,n,&g)) continue;
    for(size_t i=0;i+0xf548<=g && i<bufsz;i+=8){ unsigned id=*(unsigned*)(buf+i+0xc44); if(id>cur+400||id+3000<cur) continue;
      unsigned char*q=buf+i; if(q[0xc5c]>1||q[0xc5d]>1||q[0xf53c]>1||q[0xf53d]>1||q[0xf53e]>1||q[0xf53f]>1) continue;
      unsigned long long p0=*(unsigned long long*)q; if(p0 && (p0<0x10000||p0>0x7fffffffffffULL)) continue;
      unsigned w=*(unsigned*)(q+0x10),hh=*(unsigned*)(q+0x14); if(w==0||w>8192||hh==0||hh>8192) continue;
      if(hits<60) fprintf(f,"fi %llx id=%u vp=%llx w=%u h=%u c5c=%u c5d=%u f53c=%u f53d=%u f53e=%u f53f=%u f538=%u f544=%d\n",base+o+i,id,p0,w,hh,q[0xc5c],q[0xc5d],q[0xf53c],q[0xf53d],q[0xf53e],q[0xf53f],*(unsigned*)(q+0xf538),*(int*)(q+0xf544)); hits++; } } }
  a=base+sz; if(a>=0x7fffffff0000ULL) break; }
 fprintf(f,"hits %d\n",hits); fclose(f); return 0; }
