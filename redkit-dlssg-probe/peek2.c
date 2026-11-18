#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(){ FILE*f=fopen("C:\\peek2_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,"editor.exe")) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 HANDLE h=OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_INFORMATION,0,pid); if(!h){fprintf(f,"open fail\n");fclose(f);return 1;}
 unsigned long long game=0; SIZE_T g; ReadProcessMemory(h,(void*)0x14bef2780ULL,&game,8,&g);
 static unsigned long long gm[0x400]; ReadProcessMemory(h,(void*)game,gm,sizeof gm,&g);
 const unsigned long long VT=0x146aef648ULL; size_t bufsz=64<<20; unsigned char*buf=malloc(bufsz); unsigned long long a=0x10000,total=0; MEMORY_BASIC_INFORMATION mi; int hits=0;
 while(VirtualQueryEx(h,(void*)a,&mi,sizeof mi)){ unsigned long long base=(unsigned long long)mi.BaseAddress, sz=mi.RegionSize;
  if(mi.State==MEM_COMMIT && mi.Type==MEM_PRIVATE && (mi.Protect&(PAGE_READWRITE))&&!(mi.Protect&PAGE_GUARD)){
   for(unsigned long long o=0;o<sz;o+=bufsz){ size_t n=sz-o<bufsz?sz-o:bufsz; if(!ReadProcessMemory(h,(void*)(base+o),buf,n,&g)) continue; total+=g;
    for(size_t i=0;i+8<=g;i+=8) if(*(unsigned long long*)(buf+i)==VT){ unsigned long long p=base+o+i; unsigned char fl=0xff; SIZE_T g2; unsigned char w[0x40];
      if(!ReadProcessMemory(h,(void*)(p+0x89d0),&fl,1,&g2)) continue; ReadProcessMemory(h,(void*)(p+0x8),w,0x40,&g2);
      int ing=-1; for(int k=0;k<0x400;k++) if(gm[k]==p){ing=k*8;break;}
      fprintf(f,"world %llx preview(+89d0)=%u inGame@+%x\n",p,fl,ing); hits++; } } }
  a=base+sz; if(a>=0x7fffffff0000ULL) break; }
 fprintf(f,"scanned %llu MB, hits %d, game=%llx\n",total>>20,hits,game); fclose(f); return 0; }
