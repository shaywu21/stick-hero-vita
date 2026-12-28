#include "utils/init.h"
#include "utils/glutil.h"
#include "reimpl/controls.h"
#include <psp2/kernel/threadmgr.h>
#include <falso_jni/FalsoJNI.h>
#include <vitaGL.h>
#include <falso_jni/FalsoJNI_ImplBridge.h>
#include "game.h"

int _newlib_heap_size_user = 160 * 1024 * 1024;
#ifdef USE_SCELIBC_IO
int sceLibcHeapSize = 8 * 1024 * 1024;
#endif
so_module so_mod;

#define GW 544
#define GH 960
void gfx_frame(void);

#define R "Java_org_cocos2dx_lib_Cocos2dxRenderer_"
static void (*tBegin)(void *, void *, int, float, float), (*tEnd)(void *, void *, int, float, float);
static void (*tMove)(void *, void *, jintArray, jfloatArray, jfloatArray);

int main() {
    soloader_init_all();
    int (*onLoad)(void *) = (void *)so_symbol(&so_mod, "JNI_OnLoad");
    onLoad(&jvm);
    gl_init();
    audio_init();

    glClearColor(0, 0, 0, 1);

    void (*setApk)(void *, void *, jstring) = (void *)so_symbol(&so_mod, "Java_org_cocos2dx_lib_Cocos2dxHelper_nativeSetApkPath");
    void (*init)(void *, void *, int, int) = (void *)so_symbol(&so_mod, R "nativeInit");
    void (*render)(void *, void *) = (void *)so_symbol(&so_mod, R "nativeRender");
    tBegin = (void *)so_symbol(&so_mod, R "nativeTouchesBegin");
    tEnd = (void *)so_symbol(&so_mod, R "nativeTouchesEnd");
    tMove = (void *)so_symbol(&so_mod, R "nativeTouchesMove");

    setApk(&jni, NULL, jni->NewStringUTF(&jni, APK_PATH));
    init(&jni, NULL, GW, GH);
    while (1) {
        controls_poll();
        render(&jni, NULL);
        gfx_frame();
    }
}

static void touch(int id, float x, float y, ControlsAction a) {
    if (a == CONTROLS_ACTION_DOWN) tBegin(&jni, NULL, id, x, y);
    else if (a == CONTROLS_ACTION_UP) tEnd(&jni, NULL, id, x, y);
    else {
        jintArray i = jni->NewIntArray(&jni, 1); jfloatArray xs = jni->NewFloatArray(&jni, 1), ys = jni->NewFloatArray(&jni, 1);
        jni->SetIntArrayRegion(&jni, i, 0, 1, &id); jni->SetFloatArrayRegion(&jni, xs, 0, 1, &x); jni->SetFloatArrayRegion(&jni, ys, 0, 1, &y);
        tMove(&jni, NULL, i, xs, ys);
        jda_free((void *)i); jda_free((void *)xs); jda_free((void *)ys);
    }
}
/* panel -> portrait coordinates (Vita held with its left side up) */
void controls_handler_touch(int32_t id, float x, float y, ControlsAction a) { touch(id, GW - y, x, a); }
/* Cross or R = finger on the screen: hold to grow the stick */
void controls_handler_key(int32_t key, ControlsAction a) {
    if (key == AKEYCODE_BUTTON_A || key == AKEYCODE_BUTTON_R1) touch(9, GW / 2, GH / 2, a);
}
void controls_handler_analog(ControlsStickId w, float x, float y, ControlsAction a) {}
