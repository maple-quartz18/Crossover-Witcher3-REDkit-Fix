#!/bin/zsh
# inZOI 运行时快照：读几个控制台变量的当前值和 MetalFX 对象。用法: zoi-snapshot.sh <标签>
C=/Volumes/LexarSSD/Bottles/WINE11/drive_c
W="/Applications/CrossOver Preview.app/Contents/SharedSupport/CrossOver/bin/wine"
OUT=/Volumes/LexarSSD/Bottles/wined3dmetal/redkit-dlssg-probe/zoi-snap-$1.txt
rd() { "$W" --bottle WINE11 'C:\rd.exe' inZOI-Win64-Shipping.exe "$@" >/dev/null 2>&1; cat "$C/rd_out.txt"; }
le() { echo $@ | awk '{for(i=NF;i>=1;i--) printf "%s",$i}' | sed 's/^0*//'; }
{
echo "== $1 $(date '+%F %T')"
# 名字  取值指针所在的全局地址  类型
for spec in "t.MaxFPS 15079f1b8 f" "t.Streamline.Reflex.Enable 150948ed8 i" "t.Streamline.Reflex.Mode 150948f38 i" "t.Streamline.Reflex.Auto 150948f08 i" "r.Streamline.DLSSG.Enable 150948d80 i" "r.Streamline.DLSSG.FullScreenMenuDetection 150948e40 i"; do
  set -- ${=spec}
  p=$(le $(rd $2 8 | cut -d: -f2)); v=$(rd $p 8 | cut -d: -f2)
  python3 -c "import struct,sys;b=bytes(int(x,16) for x in sys.argv[2].split());print(f'{sys.argv[1]:45s}', struct.unpack('<ff' if sys.argv[3]=='f' else '<ii',b))" $1 "$v" $3
done
/Volumes/LexarSSD/Bottles/wined3dmetal/mfx-check.sh inzoi-win64 | grep -v "^==" | sed 's/^/  /'
} | tee $OUT
