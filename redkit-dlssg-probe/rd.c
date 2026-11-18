#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ FILE*f=fopen("C:\\rd_out.txt","w"); DWORD pid=0; PROCESSENTRY32 pe; pe.dwSize=sizeof pe; HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(Process32First(s,&pe)) do{ if(!_stricmp(pe.szExeFile,v[1])) pid=pe.th32ProcessID; }while(Process32Next(s,&pe));
 HANDLE h=OpenProcess(PROCESS_VM_READ,0,pid); if(!h){fprintf(f,"open fail pid %lu\n",pid);fclose(f);return 1;}
 for(int i=2;i+1<c;i+=2){ unsigned long long a=strtoull(v[i],0,16); int n=atoi(v[i+1]); unsigned char b[256]; SIZE_T g=0;
  if(!ReadProcessMemory(h,(void*)a,b,n,&g)){fprintf(f,"%llx FAIL\n",a);continue;} fprintf(f,"%llx:",a); for(int k=0;k<n;k++)fprintf(f," %02x",b[k]); fprintf(f,"\n"); }
 fclose(f); return 0; }
