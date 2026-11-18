#include <windows.h>
#include <stdio.h>
int main(){ FILE*f=fopen("C:\\modes_out.txt","w"); DEVMODEW dm; dm.dmSize=sizeof dm;
 EnumDisplaySettingsW(NULL,ENUM_CURRENT_SETTINGS,&dm); fprintf(f,"current %lux%lu @%lu bpp%lu\n",dm.dmPelsWidth,dm.dmPelsHeight,dm.dmDisplayFrequency,dm.dmBitsPerPel);
 for(DWORD i=0;EnumDisplaySettingsW(NULL,i,&dm);i++) if(dm.dmBitsPerPel==32) fprintf(f,"%lux%lu@%lu\n",dm.dmPelsWidth,dm.dmPelsHeight,dm.dmDisplayFrequency);
 fclose(f); return 0; }
