/* Portrait game on a landscape panel: rotate the game's own drawing (no off-screen pass). */
#include <vitaGL.h>
#include <string.h>

static GLuint cur_fbo;           /* 0 = the screen; render textures are left unrotated */
static GLint mvp[128]; static int nmvp;

void glBindFramebuffer_rot(GLenum t, GLuint id) { cur_fbo = id; glBindFramebuffer(t, id); }
void glViewport_rot(GLint x, GLint y, GLsizei w, GLsizei h) {
    if (cur_fbo) glViewport(x, y, w, h); else glViewport(960 - y - h, x, h, w);
}
void glScissor_rot(GLint x, GLint y, GLsizei w, GLsizei h) {
    if (cur_fbo) glScissor(x, y, w, h); else glScissor(960 - y - h, x, h, w);
}
GLint glGetUniformLocation_rot(GLuint p, const GLchar *name) {
    GLint loc = glGetUniformLocation(p, name);
    if (!strcmp(name, "CC_MVPMatrix")) {
        if (loc != -1 && nmvp < 128) mvp[nmvp++] = loc;
    }
    return loc;
}
void glUniformMatrix4fv_rot(GLint loc, GLsizei n, GLboolean transpose, const GLfloat *m) {
    if (!cur_fbo && n == 1) for (int i = 0; i < nmvp; i++) if (mvp[i] == loc) {
        float r[16]; memcpy(r, m, sizeof r);
        for (int c = 0; c < 4; c++) { r[c * 4] = -m[c * 4 + 1]; r[c * 4 + 1] = m[c * 4]; }
        glUniformMatrix4fv(loc, n, transpose, r);
        return;
    }
    glUniformMatrix4fv(loc, n, transpose, m);
}
void gfx_frame(void) { vglSwapBuffers(GL_FALSE); }
