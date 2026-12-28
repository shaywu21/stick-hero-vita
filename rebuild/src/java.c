#include <falso_jni/FalsoJNI.h>
#include <falso_jni/FalsoJNI_Impl.h>
#include <falso_jni/FalsoJNI_Logger.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <falso_jni/FalsoJNI_ImplBridge.h>
#include "game.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

/* a function, not a macro: the argument is often va_arg(), which must run exactly once */
static const char *S(jstring v) {
    static char buf[4][4096]; static int i;
    if (!v) return "";
    char *c = (char *)jni->GetStringUTFChars(&jni, v, NULL);
    char *out = buf[i++ & 3];
    snprintf(out, sizeof(buf[0]), "%s", c ? c : "");
    free(c);
    return out;
}
#define JSTR(s) jni->NewStringUTF(&jni, (s))

/* ---- save data: one file per key ---- */
static void kv_path(char *p, const char *k) {
    int n = sprintf(p, DATA_PATH "save_");
    for (; *k && n < 250; k++) p[n++] = strchr("/\\:*?\"<>|", *k) ? '_' : *k;
    p[n] = 0;
}
static const char *kv_get(const char *k) {
    static char v[4096]; char p[256]; kv_path(p, k);
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    v[fread(v, 1, sizeof(v) - 1, f)] = 0; fclose(f); return v;
}
static void kv_set(const char *k, const char *val) {
    char p[256]; kv_path(p, k);
    FILE *f = fopen(p, "wb"); if (f) { fputs(val, f); fclose(f); }
}
#define GET(name, type, conv) static type name(jmethodID id, va_list a) { \
    const char *k = S(va_arg(a, jstring)); type d = (type)va_arg(a, DEF); const char *v = kv_get(k); return v ? (type)conv(v) : d; }
#define DEF int
GET(getBool, jboolean, atoi)
GET(getInt, jint, atoi)
#undef DEF
#define DEF double
GET(getFloat, jfloat, atof)
GET(getDouble, jdouble, atof)
static jobject getString(jmethodID id, va_list a) {
    const char *k = S(va_arg(a, jstring)); jstring d = va_arg(a, jstring); const char *v = kv_get(k);
    return v ? JSTR(v) : JSTR(S(d));
}
static void setInt(jmethodID id, va_list a) { const char *k = S(va_arg(a, jstring)); char b[32]; sprintf(b, "%d", va_arg(a, int)); kv_set(k, b); }
static void setReal(jmethodID id, va_list a) { const char *k = S(va_arg(a, jstring)); char b[64]; sprintf(b, "%.17g", va_arg(a, double)); kv_set(k, b); }
static void setStr(jmethodID id, va_list a) { const char *k = S(va_arg(a, jstring)); kv_set(k, S(va_arg(a, jstring))); }
static jobject readData(jmethodID id, va_list a) { const char *v = kv_get(S(va_arg(a, jstring))); return JSTR(v ? v : ""); }

/* ---- text rendering (replaces android.graphics) ---- */
static stbtt_fontinfo font; static int font_ok;
static int utf8(const unsigned char **s) {
    int c = *(*s)++, n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (n) c &= 0x3F >> n;
    while (n-- && **s) c = (c << 6) | (*(*s)++ & 0x3F);
    return c;
}
static float line_width(const char *s, const char *end, float sc) {
    const unsigned char *p = (const void *)s; float w = 0; int adv, lsb;
    while (p < (const unsigned char *)end) { stbtt_GetCodepointHMetrics(&font, utf8(&p), &adv, &lsb); w += adv * sc; }
    return w;
}
static void draw_text(const char *text, int size, int rgb[3], int align, int w, int h) {
    if (!font_ok) {
        size_t n; unsigned char *d = apk_read("assets/fonts/ClearSans-Bold.ttf", &n);
        font_ok = d && stbtt_InitFont(&font, d, 0);
        if (!font_ok) return;
    }
    float sc = stbtt_ScaleForMappingEmToPixels(&font, size);
    int asc, desc, gap; stbtt_GetFontVMetrics(&font, &asc, &desc, &gap);
    int lh = (int)ceilf((asc - desc) * sc);
    /* split into lines, wrapping at spaces when a width is given */
    const char *ls[32], *le[32]; int n = 0; float maxw = 1;
    for (const char *s = text; *s && n < 32; ) {
        const char *e = s, *space = NULL;
        while (*e && *e != '\n') {
            const char *nx = e + 1; while ((*nx & 0xC0) == 0x80) nx++;
            if (w > 0 && e > s && line_width(s, nx, sc) > w) { if (space) e = space; break; }
            if (*e == ' ') space = e;
            e = nx;
        }
        ls[n] = s; le[n] = e; float lw = line_width(s, e, sc); if (lw > maxw) maxw = lw; n++;
        s = (*e == '\n' || *e == ' ') ? e + 1 : e;
    }
    int W = w > 0 ? w : (int)ceilf(maxw), th = lh * (n ? n : 1), H = h > 0 ? h : th;
    unsigned char *px = calloc(W * H, 4);
    int ha = align & 0xF, va = (align >> 4) & 0xF;  /* 1 left/top, 2 right/bottom, 3 centre */
    int y0 = va == 2 ? H - th : va == 3 ? (H - th) / 2 : 0;
    for (int i = 0; i < n; i++) {
        float lw = line_width(ls[i], le[i], sc);
        float x = ha == 2 ? W - lw : ha == 3 ? (W - lw) / 2 : 0;
        const unsigned char *p = (const void *)ls[i];
        while (p < (const unsigned char *)le[i]) {
            int c = utf8(&p), gw, gh, xo, yo, adv, lsb;
            unsigned char *g = stbtt_GetCodepointBitmap(&font, 0, sc, c, &gw, &gh, &xo, &yo);
            for (int gy = 0; g && gy < gh; gy++) for (int gx = 0; gx < gw; gx++) {
                int dx = (int)x + xo + gx, dy = y0 + i * lh + (int)(asc * sc) + yo + gy, al = g[gy * gw + gx];
                if (dx < 0 || dy < 0 || dx >= W || dy >= H) continue;
                unsigned char *o = px + (dy * W + dx) * 4;
                if (al > o[3]) { for (int k = 0; k < 3; k++) o[k] = rgb[k] * al / 255; o[3] = al; }
            }
            if (g) stbtt_FreeBitmap(g, NULL);
            stbtt_GetCodepointHMetrics(&font, c, &adv, &lsb); x += adv * sc;
        }
    }
    void (*init)(void *, void *, int, int, jbyteArray) =
        (void *)so_symbol(&so_mod, "Java_org_cocos2dx_lib_Cocos2dxBitmap_nativeInitBitmapDC");
    jbyteArray arr = jni->NewByteArray(&jni, W * H * 4);
    jni->SetByteArrayRegion(&jni, arr, 0, W * H * 4, (const jbyte *)px);
    init(&jni, NULL, W, H, arr);
    jda_free((void *)arr);
    free(px);
}
static void textShadowStroke(jmethodID id, va_list a) {
    const char *t = S(va_arg(a, jstring)); va_arg(a, jstring);
    int size = va_arg(a, int), rgb[3];
    for (int i = 0; i < 3; i++) rgb[i] = (int)(va_arg(a, double) * 255);
    int align = va_arg(a, int), w = va_arg(a, int), h = va_arg(a, int);
    draw_text(t, size, rgb, align, w, h);
}
static void textPlain(jmethodID id, va_list a) {
    const char *t = S(va_arg(a, jstring)); va_arg(a, jstring);
    int size = va_arg(a, int), align = va_arg(a, int), w = va_arg(a, int), h = va_arg(a, int);
    int rgb[3] = {255, 255, 255};
    draw_text(t, size, rgb, align, w, h);
}

/* ---- platform + audio ---- */
static jobject pkg(jmethodID id, va_list a) { return JSTR("com.ketchapp.stickhero"); }
static jobject lang(jmethodID id, va_list a) { return JSTR("en"); }
static jobject writable(jmethodID id, va_list a) { return JSTR(DATA_PATH); }
static jobject model(jmethodID id, va_list a) { return JSTR("PSVita"); }
static jint zero(jmethodID id, va_list a) { return 0; }
static jint dpi(jmethodID id, va_list a) { return 220; }
static jboolean musicPlaying(jmethodID id, va_list a) { return audio_music_playing(); }
static jfloat one(jmethodID id, va_list a) { return 1.0f; }
static void nop(jmethodID id, va_list a) {}
static void preload(jmethodID id, va_list a) { audio_load(S(va_arg(a, jstring))); }
static void playMusic(jmethodID id, va_list a) { const char *p = S(va_arg(a, jstring)); audio_music(p, va_arg(a, int)); }
static jint playEffect(jmethodID id, va_list a) { const char *p = S(va_arg(a, jstring)); return audio_effect(p, va_arg(a, int)); }
static void stopEffect(jmethodID id, va_list a) { audio_stop(va_arg(a, int)); }
static void stopAll(jmethodID id, va_list a) { audio_stop(-1); }
static void stopMusic(jmethodID id, va_list a) { audio_stop(0); }
static void pauseMusic(jmethodID id, va_list a) { audio_music_pause(1); }
static void resumeMusic(jmethodID id, va_list a) { audio_music_pause(0); }

#define LIST \
 X(Boolean,getBoolForKey,getBool,BOOLEAN) X(Int,getIntegerForKey,getInt,INT) X(Float,getFloatForKey,getFloat,FLOAT) \
 X(Double,getDoubleForKey,getDouble,DOUBLE) X(Object,getStringForKey,getString,OBJECT) X(Void,setBoolForKey,setInt,VOID) \
 X(Void,setIntegerForKey,setInt,VOID) X(Void,setFloatForKey,setReal,VOID) X(Void,setDoubleForKey,setReal,VOID) \
 X(Void,setStringForKey,setStr,VOID) X(Void,saveData,setStr,VOID) X(Object,readData,readData,OBJECT) \
 X(Void,createTextBitmapShadowStroke,textShadowStroke,VOID) X(Void,createTextBitmap,textPlain,VOID) \
 X(Object,getCocos2dxPackageName,pkg,OBJECT) X(Object,getCurrentLanguage,lang,OBJECT) \
 X(Object,getCocos2dxWritablePath,writable,OBJECT) X(Object,getDeviceModel,model,OBJECT) X(Int,getDPI,dpi,INT) \
 X(Int,get_RemoveAds,zero,INT) X(Int,getPhoneState,zero,INT) X(Int,getGameState,zero,INT) X(Int,ifInstallCTD_Android,zero,INT) \
 X(Boolean,isBackgroundMusicPlaying,musicPlaying,BOOLEAN) X(Float,getBackgroundMusicVolume,one,FLOAT) X(Float,getEffectsVolume,one,FLOAT) \
 X(Void,preloadEffect,preload,VOID) X(Void,preloadBackgroundMusic,preload,VOID) X(Void,playBackgroundMusic,playMusic,VOID) \
 X(Int,playEffect,playEffect,INT) X(Void,stopEffect,stopEffect,VOID) X(Void,pauseEffect,stopEffect,VOID) \
 X(Void,stopAllEffects,stopAll,VOID) X(Void,stopBackgroundMusic,stopMusic,VOID) X(Void,pauseBackgroundMusic,pauseMusic,VOID) \
 X(Void,resumeBackgroundMusic,resumeMusic,VOID) \
 X(Void,setAnimationInterval,nop,VOID) X(Void,setButtonState,nop,VOID) X(Void,setGameState,nop,VOID) X(Void,setPhoneState,nop,VOID) \
 X(Void,setRecord,nop,VOID) X(Void,purchaseIAP,nop,VOID) X(Void,get_AndroidIAP_ObjectInfo,nop,VOID) \
 X(Void,gotodownload_Android,nop,VOID) X(Void,setBackgroundMusicVolume,nop,VOID) X(Void,setEffectsVolume,nop,VOID) \
 X(Void,unloadEffect,nop,VOID) X(Void,resumeEffect,nop,VOID) X(Void,end,nop,VOID)

enum {
#define X(t,n,f,r) ID_##n,
    LIST
#undef X
};
NameToMethodID nameToMethodId[] = {
#define X(t,n,f,r) { ID_##n, #n, METHOD_TYPE_##r },
    LIST
#undef X
};
#define PICK_Boolean(n,f) MB(n,f)
#define X(t,n,f,r) SEL_##t(n,f)
#define SEL_Boolean(n,f)
#define SEL_Int(n,f)
#define SEL_Float(n,f)
#define SEL_Double(n,f)
#define SEL_Object(n,f)
#define SEL_Void(n,f)
#define TABLE(T) MethodsBoolean_unused_##T
#undef SEL_Boolean
#define SEL_Boolean(n,f) { ID_##n, f },
MethodsBoolean methodsBoolean[] = { LIST };
#undef SEL_Boolean
#define SEL_Boolean(n,f)
#undef SEL_Int
#define SEL_Int(n,f) { ID_##n, f },
MethodsInt methodsInt[] = { LIST };
#undef SEL_Int
#define SEL_Int(n,f)
#undef SEL_Float
#define SEL_Float(n,f) { ID_##n, f },
MethodsFloat methodsFloat[] = { LIST };
#undef SEL_Float
#define SEL_Float(n,f)
#undef SEL_Double
#define SEL_Double(n,f) { ID_##n, f },
MethodsDouble methodsDouble[] = { LIST };
#undef SEL_Double
#define SEL_Double(n,f)
#undef SEL_Object
#define SEL_Object(n,f) { ID_##n, f },
MethodsObject methodsObject[] = { LIST };
#undef SEL_Object
#define SEL_Object(n,f)
#undef SEL_Void
#define SEL_Void(n,f) { ID_##n, f },
MethodsVoid methodsVoid[] = { LIST };
#undef X

MethodsByte methodsByte[] = {}; MethodsChar methodsChar[] = {}; MethodsLong methodsLong[] = {}; MethodsShort methodsShort[] = {};
NameToFieldID nameToFieldId[] = {};
FieldsBoolean fieldsBoolean[] = {}; FieldsByte fieldsByte[] = {}; FieldsChar fieldsChar[] = {}; FieldsDouble fieldsDouble[] = {};
FieldsFloat fieldsFloat[] = {}; FieldsInt fieldsInt[] = {}; FieldsObject fieldsObject[] = {}; FieldsLong fieldsLong[] = {}; FieldsShort fieldsShort[] = {};
__FALSOJNI_IMPL_CONTAINER_SIZES
