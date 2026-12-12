#include "photo-head.h"
#include <math.h>

static float bounded(float x, float low, float high) {
    return x < low ? low : x > high ? high : x;
}
static float ease(float x) {
    x = bounded(x, 0, 1);
    return x*x*(3-2*x);
}
static float bump(float x) { return ease(1-x*x); }
static int valid_size(int w, int h) { return w >= 2 && h >= 2 && w <= CAT_PHOTO_LIMIT && h <= CAT_PHOTO_LIMIT; }

/* Estimate one pupil per side within a small region above the nose. A
   compact dark centre inside a lighter iris scores above a long fur stripe. */
typedef struct {int x,y;} point;
static float luma(const unsigned char *p) {
    return (p[0]*.30f+p[1]*.59f+p[2]*.11f);
}
static point find_eye(const unsigned char *rgba,int w,int h,float nx,float ny,int sign) {
    float cx=bounded(nx+sign*.205f,.12f,.88f), cy=bounded(ny-.17f,.20f,.65f);
    point best={(int)(cx*(w-1)),(int)(cy*(h-1))};
    int r=(int)bounded(w*.035f,1,11), step=w>180?2:1;
    float highest=-1e5f;
    for(int y=r;y<h-r;y+=step) for(int x=r;x<w-r;x+=step) {
        float dx=(x/(float)w-cx)/.125f,dy=(y/(float)h-cy)/.092f;
        if(dx*dx+dy*dy>1) continue;
        const unsigned char *c=rgba+(y*w+x)*4;
        if(c[3]<220) continue;
        float horizontal=(luma(c-r*4)+luma(c+r*4))*.5f;
        float vertical=(luma(c-r*w*4)+luma(c+r*w*4))*.5f;
        float score=.65f*horizontal+.35f*vertical-1.32f*luma(c)-38*(dx*dx+dy*dy);
        if(score>highest){highest=score;best=(point){x,y};}
    }
    return best;
}

/* Fit a volume to each horizontal silhouette section. Separate alpha runs let the
   two ears overlap in projection without filling the empty space between them.
   Only geometry depends on approximate facial symmetry; colours stay on their own side. */
void cat_photo_depth(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float *depth) {
    if (!valid_size(w,h)) return;
    /* A distance field keeps depth continuous where the two ear outlines
       merge at the crown. Deriving it independently per row leaves a ridge. */
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        int i=y*w+x;
        if (!rgba[4*i+3]) {depth[i]=0;continue;}
        float near=(float)(x+1 < y+1 ? x+1 : y+1);
        if (x && depth[i-1]+1 < near) near=depth[i-1]+1;
        if (y && depth[i-w]+1 < near) near=depth[i-w]+1;
        if (x && y && depth[i-w-1]+1.4142f < near) near=depth[i-w-1]+1.4142f;
        if (x+1<w && y && depth[i-w+1]+1.4142f < near) near=depth[i-w+1]+1.4142f;
        depth[i]=near;
    }
    for (int y=h-1;y>=0;--y) for (int x=w-1;x>=0;--x) {
        int i=y*w+x;
        float near=bounded(depth[i],0,(float)(w-x<h-y?w-x:h-y));
        if (x+1<w && depth[i+1]+1<near) near=depth[i+1]+1;
        if (y+1<h && depth[i+w]+1<near) near=depth[i+w]+1;
        if (x+1<w && y+1<h && depth[i+w+1]+1.4142f<near) near=depth[i+w+1]+1.4142f;
        if (x && y+1<h && depth[i+w-1]+1.4142f<near) near=depth[i+w-1]+1.4142f;
        depth[i]=near;
    }
    for (int y=0; y<h; ++y) {
        float v=(y+.5f)/h;
        float skull=ease((v-.15f)/.26f)*ease((1.16f-v)/.33f);
        for (int x=0;x<w;++x) {
            int i=y*w+x;
            float u=(x+.5f)/w, edge=1-bounded((depth[i]-.5f)*2/w,0,1);
            float roundness=sqrtf(1-edge*edge);
            float muzzle=bump((u-nose_x)/.30f)*bump((v-nose_y-.045f)/.20f);
            float bridge=bump((u-nose_x)/.13f)*bump((v-nose_y+.06f)/.20f);
            float base=roundness*(.12f+.24f*skull);
            if(lx>=0 && rx>lx){
                float mid=(lx+rx)*.5f,half=bounded((rx-lx)*1.22f,.35f,.60f);
                float uSkull=bounded((u-mid)/half,-1,1);
                float arc=sqrtf(1-uSkull*uSkull);
                float orbitalY=(ly+ry)*.5f;
                float cranium=ease((v-orbitalY+.28f)/.27f)*ease((1.12f-v)/.28f);
                base=.47f*base+.53f*(.15f+.32f*cranium)*arc;
                float cheek=bump((fabsf(u-nose_x)-.105f)/.16f)*bump((v-nose_y-.07f)/.14f);
                base+=.031f*cheek;
            }
            depth[i]=w*(base+(lx>=0?.085f:.125f)*muzzle+(lx>=0?.040f:.056f)*bridge-.10f*(1-skull));
        }
    }
    /* The surface of each eye rotates almost rigidly. Smooth the orbital
       depth locally so the pupil cannot stretch like fur across the cheek. */
    for(int side=-1;side<=1;side+=2) {
        float ex=side<0?lx:rx, ey=side<0?ly:ry;
        point eye=(ex>=0 && ex<=1 && ey>=0 && ey<=1)
            ?(point){(int)(ex*(w-1)),(int)(ey*(h-1))}
            :find_eye(rgba,w,h,nose_x,nose_y,side);
        float plane=depth[eye.y*w+eye.x];
        for(int y=0;y<h;++y) {
            int left=0,right=w-1;
            while (left<w && !rgba[4*(y*w+left)+3]) ++left;
            while (right>left && !rgba[4*(y*w+right)+3]) --right;
            for(int x=left;x<=right;++x) {
                float dx=(x-eye.x)/(.18f*w), dy=(y-eye.y)/(.12f*h);
                float inset=(float)(x-left<right-x?x-left:right-x);
                float weight=ease((1-dx*dx-dy*dy)/.76f)*ease(inset/(.135f*w));
                int i=y*w+x;
                float slant=lx>=0 ? -.36f*side*(x-eye.x) : 0;
                depth[i]+=weight*(plane+slant-depth[i])*.88f;
            }
        }
    }

}

typedef struct { float x,z,u,verticalScale; } vertex;
typedef struct { float pivot,sine,cosine,focal; int pad; } camera;
#define OUT_LIMIT (CAT_PHOTO_LIMIT+2*((CAT_PHOTO_LIMIT+7)/8))
/* One private raster scratch for this synchronous renderer. Shared with the
   offline JS port. Buffer dimensions are bounded by valid_size. */
static float zBuffer[CAT_PHOTO_LIMIT*OUT_LIMIT];

static vertex project(float x,float z,float u,const camera *cam) {
    float f=cam->focal, atFront=f>0 ? 1-z/f : 1;
    float local=(x-cam->pivot)*atFront;
    float newZ=z*cam->cosine-local*cam->sine;
    float toScreen=f>0 ? 1/(1-newZ/f) : 1;
    return (vertex){cam->pivot+cam->pad+(local*cam->cosine+z*cam->sine)*toScreen,newZ,u,atFront*toScreen};
}

static void segment(vertex a,vertex b,const unsigned char *row,int w,int out_w,
                    float *front,float *vertical,unsigned char *out) {
    if (a.x>b.x) { vertex t=a;a=b;b=t; }
    float span=b.x-a.x;
    if (span<.0001f) return;
    int start=(int)bounded(ceilf(a.x),0,out_w);
    int end=(int)bounded(floorf(b.x),-1,out_w-1);
    for (int i=start;i<=end;++i) {
        float t=(i-a.x)/span, z=a.z+(b.z-a.z)*t;
        if (z<front[i]) continue;
        float u=bounded(a.u+(b.u-a.u)*t,0,w-1);
        int x=(int)u, next=x+1<w?x+1:x; float blend=u-x;
        const unsigned char *p=row+4*x,*q=row+4*next;
        if (p[3]+(q[3]-p[3])*blend<1) continue;
        front[i]=z; vertical[i]=a.verticalScale+(b.verticalScale-a.verticalScale)*t;
        for (int k=0;k<4;++k) out[4*i+k]=(unsigned char)(p[k]+(q[k]-p[k])*blend+.5f);
    }
}

void cat_photo_yaw(const unsigned char *rgba,const float *depth,int w,int h,
                   float sine,float cosine,float eyeLine,unsigned char *out) {
    if (!valid_size(w,h)) return;
    int pad=(w+7)/8, ow=w+2*pad;
    float front[CAT_PHOTO_LIMIT+2*((CAT_PHOTO_LIMIT+7)/8)], pivot=(w-1)*.5f;
    camera cam={pivot,sine,cosine,eyeLine>=0?w*2.2f:0,pad};
    float previousY[OUT_LIMIT],previousZ[OUT_LIMIT],vertical[OUT_LIMIT];
    unsigned char current[4*OUT_LIMIT], previous[4*OUT_LIMIT];
    if(eyeLine>=0){
        for(int i=0;i<ow*h;i++){zBuffer[i]=-1e8f;for(int c=0;c<4;c++)out[4*i+c]=0;}
        for(int i=0;i<ow;i++){for(int c=0;c<4;c++)previous[4*i+c]=0;previousY[i]=0;previousZ[i]=0;}
    }
    for (int y=0;y<h;++y) {
        const unsigned char *row=rgba+y*w*4;
        unsigned char *dst=eyeLine>=0?current:out+y*ow*4;
        for (int i=0;i<ow;++i) {front[i]=-1e8f;for(int k=0;k<4;++k)dst[4*i+k]=0;}
        for (int x=0;x<w;) {
            while (x<w && !row[4*x+3]) ++x;
            if (x==w) break;
            int left=x;
            while (x<w && row[4*x+3]) ++x;
            int right=x-1;
            /* Continue each visible cheek round the side using only adjacent
               fur. The eye, whisker pads and patches never mirror to the far side. */
            float radius=(right-left+1)*.5f;
            float sideInset=bounded(radius*.11f,0,9)*bounded(fabsf(sine)*2.5f,0,1);
            for (int side=-1;side<=1;side+=2) {
                int edge=side<0?left:right;
                float z=depth[y*w+edge];
                vertex last=project(edge,z,edge-(side*sine<0?side*sideInset:0),&cam);
                for (int j=1;j<=6;++j) {
                    float t=j*.10f, inset=radius*.5f*t*t;
                    float seam=(side*sine<0)?sideInset:0;
                    float sample=bounded(edge-side*(seam+inset*.70f+t*1.6f),left,right);
                    vertex p=project(edge-side*inset,z-radius*.79f*t,sample,&cam);
                    segment(last,p,row,w,ow,front,vertical,dst);last=p;
                }
            }
            vertex last=project(left-.5f,depth[y*w+left],left,&cam);
            for (int i=left;i<=right;++i) {
                float u=(float)i;
                if (sideInset>.001f) {
                    float gap=(sine>0)?i-left:right-i;
                    u+=(sine>0?sideInset:-sideInset)*bump(gap/(3*sideInset));
                }
                vertex p=project(i,depth[y*w+i],u,&cam);
                segment(last,p,row,w,ow,front,vertical,dst);last=p;
            }
            vertex edge=project(right+.5f,depth[y*w+right],right,&cam);
            segment(last,edge,row,w,ow,front,vertical,dst);
        }
        if(eyeLine>=0){
            // Project vertical coordinates too. Connect neighbouring source rows,
            // retaining depth at overlaps and leaving the ear gap transparent.
            float axis=eyeLine*(h-1);
            for(int x=0;x<ow;x++){
                unsigned char *cur=current+4*x,*prev=previous+4*x;
                if(cur[3]){
                    float v=axis+(y-axis)*vertical[x],old=prev[3]?previousY[x]:v;
                    int from=(int)ceilf(v<old?v:old),to=(int)floorf(v>old?v:old);
                    if(to<from)from=to=(int)floorf(v+.5f);
                    for(int yy=from;yy<=to;yy++){
                        if(yy<0||yy>=h)continue;
                        float t=fabsf(v-old)>.001f?bounded((yy-old)/(v-old),0,1):1;
                        float z=prev[3]?previousZ[x]+(front[x]-previousZ[x])*t:front[x];
                        int i=yy*ow+x;
                        if(z<zBuffer[i])continue;
                        zBuffer[i]=z;
                        for(int c=0;c<4;c++)out[4*i+c]=(unsigned char)(prev[c]+(cur[c]-prev[c])*t+.5f);
                    }
                    previousY[x]=v;previousZ[x]=front[x];
                }
                for(int c=0;c<4;c++)prev[c]=cur[c];
            }
        }
    }
}
