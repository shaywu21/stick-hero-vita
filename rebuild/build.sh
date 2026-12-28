#!/bin/bash
# usage: bash rebuild/build.sh game.apk
set -e
APK=$(realpath "$1"); R=$(realpath "$(dirname "$0")"); mkdir -p work; cd work; W=$PWD
pip install -q cmake pillow --break-system-packages || pip install -q cmake pillow
clone(){ [ -d $2 ] || { git clone -q https://github.com/$1 $2; git -C $2 checkout -q $3; }; }
clone v-atamanenko/soloader-boilerplate port 0a382f0ebce348c8cdc68f32fb5fa3186baddc38
clone Rinnegatamante/so_util so_util c4732373e33d808cd885dec3c2c75302cc4c739b
clone v-atamanenko/FalsoJNI falso_jni 083d5a07e025c6dfbb54ac68fd1acf696c23a86c
clone Rinnegatamante/vitaGL vitaGL 0346b5fb3c2dbaef4cc8ab55073a4bf8dbdd2c9c
clone Rinnegatamante/vitaShaRK vitaShaRK df24065e65098b2d1ac533760109ad4367573f28
clone Rinnegatamante/math-neon math-neon 0faab814782c071ff4015527f1ca955ab1ccc470
clone bythos14/SceShaccCgExt ext d3c83efceedeca3be863d0c1f19bb145daf1685f
clone madler/zlib zlib 3a4e51569cbdf19726935cd308e69d395d051935
clone nothings/stb stb 21866938dc8288aec83f31bb02e655a0d3847cd7
clone mackron/dr_libs dr dfbebc36e7a17a0f9511798c1bd77d96f0e74413
if [ ! -d sdk/vitasdk ]; then
  curl -fsSL -o sdk.tar.bz2 https://github.com/vitasdk/autobuilds/releases/download/sdk-vita_softfp-snapshot-20261225.1040.1/vitasdk-x86_64-linux-gnu-2026-12-25_11-49-13.tar.bz2
  mkdir -p sdk && tar xf sdk.tar.bz2 -C sdk
fi
export VITASDK=$W/sdk/vitasdk PATH=$W/sdk/vitasdk/bin:$PATH; I=$VITASDK/arm-vita-eabi
for p in taihen kubridge; do mkdir -p pk/$p; curl -fsSL https://github.com/vitasdk/packages/releases/download/master/$p.tar.xz | tar xJ -C pk/$p; cp -r pk/$p/include/* $I/include/; cp pk/$p/lib/*.a $I/lib/; done
(cd zlib && CHOST=arm-vita-eabi ./configure --static --prefix=$I >/dev/null && make -j8 install >/dev/null)
(cd math-neon && make -j8 >/dev/null && make install >/dev/null)
(cd ext && cmake -S . -B b -DCMAKE_C_FLAGS=-std=gnu17 >/dev/null && cmake --build b >/dev/null && cmake --install b >/dev/null)
(cd vitaShaRK && make >/dev/null && make install >/dev/null)
F="SOFTFP_ABI=1 HAVE_GLSL_SUPPORT=1"
(cd vitaGL && make -j8 $F >/dev/null && make $F install >/dev/null)
cd port
git checkout -q . && git apply $R/port.patch
rm -rf lib/so_util lib/falso_jni; cp -r ../so_util lib/so_util; cp -r ../falso_jni lib/falso_jni
cp $R/src/* source/; cp $R/viewport.c source/; cp $W/pk/kubridge/include/kubridge.h lib/kubridge/
cp ../stb/stb_truetype.h ../dr/dr_mp3.h ../dr/dr_wav.h source/
cp ../zlib/contrib/minizip/{unzip.c,unzip.h,ioapi.c,ioapi.h,ints.h,crypt.h,skipset.h} source/
python3 - "$APK" <<'PY'
import sys,zipfile,io
from PIL import Image
z=zipfile.ZipFile(sys.argv[1])
ims=[Image.open(io.BytesIO(z.read(n))) for n in z.namelist() if n.startswith('res/drawable') and n.endswith('/icon.png')]
max(ims,key=lambda i:i.size).convert('RGB').resize((128,128)).convert('P',palette=1,colors=255).save('extras/livearea/icon0.png')
PY
echo 'target_link_options(${CMAKE_PROJECT_NAME} PRIVATE -Wl,--wrap=sceGxmBeginScene -Wl,--wrap=sceGxmSetViewport)' >> CMakeLists.txt
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build build -j8 >/dev/null
rm -rf ../pkg; mkdir -p ../pkg/data/stickhero; cp build/StickHero.vpk ../pkg/
cp "$APK" ../pkg/data/stickhero/game.apk; unzip -p "$APK" lib/armeabi/libstickhero.so > ../pkg/data/stickhero/libstickhero.so
(cd ../pkg && rm -f ../StickHero_Vita.zip && python3 -m zipfile -c ../StickHero_Vita.zip StickHero.vpk data)
echo "OK: $W/StickHero_Vita.zip"
