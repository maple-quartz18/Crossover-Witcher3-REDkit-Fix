#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
int main(int c,char**v){ FILE*f=fopen("C:\\mods_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,v[1])) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 fprintf(f,"pid %lu\n",pid); if(!pid){fclose(f);return 1;}
 HANDLE m=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid); MODULEENTRY32 me; me.dwSize=sizeof me;
 if(Process32First(s,&pe));
 if(Module32First(m,&me)) do{ fprintf(f,"%p %8lu %s\n",me.modBaseAddr,me.modBaseSize,me.szExePath);}while(Module32Next(m,&me));
 else fprintf(f,"module snapshot failed %lu\n",GetLastError());
 fclose(f); return 0; }
