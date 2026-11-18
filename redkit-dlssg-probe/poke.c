#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ FILE*f=fopen("C:\\poke_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,"editor.exe")) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 HANDLE h=OpenProcess(PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION,0,pid); if(!h){fprintf(f,"open fail\n");fclose(f);return 1;}
 unsigned char old=9,nv=(unsigned char)atoi(v[1]),chk=9; SIZE_T g; void*a=(void*)0x14befb630ULL;
 ReadProcessMemory(h,a,&old,1,&g); int ok=WriteProcessMemory(h,a,&nv,1,&g); ReadProcessMemory(h,a,&chk,1,&g);
 fprintf(f,"DLSSGUseHudless old=%u write_ok=%d now=%u\n",old,ok,chk); fclose(f); return 0; }
