#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
int main(int c,char**v){ DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,"editor.exe")) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 HANDLE h=OpenProcess(PROCESS_ALL_ACCESS,0,pid); if(!h) return 2; return DebugBreakProcess(h)?0:3; }
