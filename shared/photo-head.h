#ifndef CAT_PHOTO_HEAD_H
#define CAT_PHOTO_HEAD_H
/* RGBA rows run top to bottom. Depth and colour buffers are owned by the caller.
   Angles are bounded by the desk pet's 0.5 radian yaw limit. No I/O or allocation. */
#define CAT_PHOTO_LIMIT 384
#ifdef __cplusplus
extern "C" {
#endif
void cat_photo_depth(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float *depth);
void cat_photo_yaw(const unsigned char *rgba, const float *depth, int w, int h,
                   float sine, float cosine, float eye_line, unsigned char *out);
#ifdef __cplusplus
}
#endif
#endif
