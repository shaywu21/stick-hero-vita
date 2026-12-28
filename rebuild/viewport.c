/* vitaGL's own viewport leaves the screen black in this build; GXM's default 960x544 viewport draws.
 * The linker routes these two calls here (--wrap). */
#include <psp2/gxm.h>

int __real_sceGxmBeginScene(SceGxmContext *, unsigned, const SceGxmRenderTarget *, const SceGxmValidRegion *,
    SceGxmSyncObject *, SceGxmSyncObject *, const SceGxmColorSurface *, const SceGxmDepthStencilSurface *);

int __wrap_sceGxmBeginScene(SceGxmContext *c, unsigned f, const SceGxmRenderTarget *rt, const SceGxmValidRegion *vr,
    SceGxmSyncObject *vs, SceGxmSyncObject *fs, const SceGxmColorSurface *col, const SceGxmDepthStencilSurface *ds) {
    int r = __real_sceGxmBeginScene(c, f, rt, vr, vs, fs, col, ds);
    sceGxmSetDefaultRegionClipAndViewport(c, 959, 543);
    return r;
}

__attribute__((pcs("aapcs-vfp")))
void __wrap_sceGxmSetViewport(SceGxmContext *c, float a, float b, float d, float e, float f, float g) {
    sceGxmSetDefaultRegionClipAndViewport(c, 959, 543);
}
