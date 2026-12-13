#ifndef CAT_PHOTO_HEAD_H
#define CAT_PHOTO_HEAD_H
/* RGBA rows run top to bottom. Depth and colour buffers are owned by the caller.
   Angles are bounded by the desk pet's 0.5 radian yaw limit. No I/O or allocation. */
#define CAT_PHOTO_LIMIT 384
#ifdef __cplusplus
extern "C" {
#endif
void cat_photo_depth(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float *depth);
/* Optional local RGBA samples, in nose-left, nose-right, rear order.
   Mask bits 1,2,4. No view data is read for absent slots. */
/* Additional bits 8/16/32 select registered, surface-bound maps instead
   of legacy swatches. Three sets of 16 relative radii, in the same order. */
void cat_photo_relief(const unsigned char *rgba, int w, int h, float eye_line,
                      const float *profiles, int mask, float *depth);
#define CAT_VIEW_W 64
#define CAT_VIEW_H 96
#define CAT_VIEW_BYTES (CAT_VIEW_W*CAT_VIEW_H*4)
void cat_photo_depth_fit(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float snout, float flat, float *depth);
void cat_photo_yaw_fit(const unsigned char *rgba, const float *depth, int w, int h,
                   float sine, float cosine, float eye_line, float pitch_sin, float pitch_cos, const unsigned char *views, int mask, unsigned char *out);
void cat_photo_yaw(const unsigned char *rgba, const float *depth, int w, int h,
                   float sine, float cosine, float eye_line, float pitch_sin, float pitch_cos, unsigned char *out);
/* Five stations (cheek, neck, waist, hip, base), each with the posed
   left/right XY relative to the seat, then resting UV half-width and Y.
   Last two floats are breath and yaw. Bounds are point X/Y and pixel W/H
   at 2x. Input and output use row-major premultiplied RGBA8. */
int cat_coat_bounds(const float *rig,int *bounds);
int cat_photo_coat(const unsigned char *rgba,int w,int h,const float *rig,unsigned char *out,int capacity);
#ifdef __cplusplus
}
#endif
#endif
