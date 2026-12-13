#include "photo-head.h"
#ifdef __wasm__
#define sqrtf __builtin_sqrtf
#define fabsf __builtin_fabsf
#define ceilf __builtin_ceilf
#define floorf __builtin_floorf
#else
#include <math.h>
#endif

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
void cat_photo_depth_fit(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float snout, float flat, float *depth) {
    snout=bounded(snout,0,1);
    float volume=1-.60f*bounded(flat,0,1);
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
                if(snout==1)base+=.031f*cheek;
                else base+=.031f*cheek*snout;
            }
            // Preserve the original floating-point order for saved portraits.
            if(snout==1 && volume==1)
                depth[i]=w*(base+(lx>=0?.085f:.125f)*muzzle+(lx>=0?.040f:.056f)*bridge-.10f*(1-skull));
            else depth[i]=w*(base*volume+(lx>=0?.085f:.125f)*muzzle*snout+(lx>=0?.040f:.056f)*bridge*snout-.10f*(1-skull));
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
                float slant=lx>=0 ? -.36f*side*(x-eye.x)*volume : 0;
                depth[i]+=weight*(plane+slant-depth[i])*.88f;
            }
        }
    }

}

static float section(const float *profile,float v) {
    float t=bounded(v,0,1)*15;
    int a=(int)t,b=a==15?15:a+1;
    float amount=profile[a]+(profile[b]-profile[a])*(t-a);
    return amount>=.72f && amount<=1.28f ? amount-1 : 0;
}

/* Adjust both sides of the depth field from measured horizontal sections.
   Anchor the middle of the muzzle and keep disconnected ears independent. */
void cat_photo_relief(const unsigned char *rgba,int w,int h,float eyeLine,
                      const float *profiles,int mask,float *depth) {
    if(!valid_size(w,h)||!profiles||!(mask&56))return;
    for(int y=0;y<h;y++){
        float v=((y+.5f)/h-(eyeLine>=0?eyeLine:.48f)+.245f)/.72f;
        float fade=ease(v/.26f)*ease((1-v)/.24f);
        if(fade<=0)continue;
        float left=mask&16?section(profiles+16,v):0;
        float right=mask&8?section(profiles,v):0;
        float back=mask&32?section(profiles+32,v):0;
        for(int x=0;x<w;x++){
            int i=y*w+x;
            if(rgba[4*i+3]<16)continue;
            float u=(x+.5f)/w-.5f;
            float s=ease((fabsf(u)-.12f)/.29f);
            depth[i]*=1+fade*s*(.83f*(u>0?right:left)+.17f*back);
        }
    }
}

typedef struct { float x,z,u,verticalScale,arc; } vertex;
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
    return (vertex){cam->pivot+cam->pad+(local*cam->cosine+z*cam->sine)*toScreen,newZ,u,atFront*toScreen,0};
}

static void segment(vertex a,vertex b,const unsigned char *row,int w,int out_w,
                    float *front,float *vertical,float *arcs,unsigned char *out) {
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
        if(arcs)arcs[i]=a.arc+(b.arc-a.arc)*t;
        front[i]=z; vertical[i]=a.verticalScale+(b.verticalScale-a.verticalScale)*t;
        for (int k=0;k<4;++k) out[4*i+k]=(unsigned char)(p[k]+(q[k]-p[k])*blend+.5f);
    }
}


/* Bilinear sampling in the reference patch. Keep the alpha of the original
   silhouette (including transparent ear gaps and fine stray hairs). */
static void sample_patch(const unsigned char *src,float u,float v,float rgba[4]) {
    float fx=bounded(u,0,1)*(CAT_VIEW_W-1), fy=bounded(v,0,1)*(CAT_VIEW_H-1);
    int x=(int)fx,y=(int)fy, dx=x+1<CAT_VIEW_W?4:0,dy=y+1<CAT_VIEW_H?4*CAT_VIEW_W:0;
    const unsigned char *p=src+4*(y*CAT_VIEW_W+x);
    for(int k=0;k<4;k++) {
        float a=p[k]+(fx-x)*(p[k+dx]-p[k]);
        float b=p[k+dy]+(fx-x)*(p[k+dx+dy]-p[k+dy]);
        rgba[k]=a+(fy-y)*(b-a);
    }
}

/* A registered atlas is parametrised by the actual surface: 0 at the
   outside of the orbit, .68 on the frontal silhouette, 1 behind the rim.
   Interpolate the visible triangle after the depth test, before pitch. */
static void registered_fur(const unsigned char *views,int mask,const camera *cam,
                           float v,float eyeLine,int ow,const float *arcs,unsigned char *dst) {
    int slot=cam->sine>0?1:0;
    int side=mask&(1<<slot),back=mask&4;
    float y=(v-(eyeLine>=0?eyeLine:.48f)+.245f)/.72f;
    float turn=ease(fabsf(cam->sine)/.36f);
    float strength=ease(y/.18f)*ease((1-y)/.21f)*turn;
    if(strength<=0)return;
    for(int x=0;x<ow;x++){
        unsigned char *p=dst+4*x;
        if(p[3]<176||arcs[x]<=0)continue;
        float u=bounded(arcs[x],0,1), a=strength*ease(u/.47f)*ease((p[3]-176)/78.f);
        /* A very narrow chin can cross the midline during yaw. */
        a*=ease(((slot?1:-1)*(ow/2-x))/(.085f*ow));
        float rear=ease((u-.635f)/.29f);
        float s[4],b[4],ws=0,wb=0;
        if(side){
            sample_patch(views+slot*CAT_VIEW_BYTES,(mask&(8<<slot))||slot==0?u:1-u,y,s);
            ws=s[3]/255.f;
        }
        if(back){
            float bx=.5f+(slot?1:-1)*(.48f-.39f*bounded((u-.52f)/.48f,0,1));
            sample_patch(views+2*CAT_VIEW_BYTES,bx,y,b);
            wb=b[3]/255.f*(side?rear:ease((u-.35f)/.43f));
        }
        for(int k=0;k<3;k++){
            float value=p[k];
            if(ws>0)value+=ws*(s[k]-value);
            if(wb>0)value+=wb*(b[k]-value);
            p[k]=(unsigned char)bounded(p[k]+a*(value-p[k])+.5f,0,255);
        }
    }
}

/* Map the curved, newly visible temple BEFORE pitch. The reference band is
   attached to projected skull vertices, never to a screen-space rectangle.
   A shallow turn reveals just the fur next to the face. At larger angles
   the outermost arc wraps onto the corresponding half of the rear photo. */
static void temple(const unsigned char *views,int mask,const camera *cam,
                   int left,int right,const float *z,float v,float eyeLine,
                   int w,int ow,const float *front,unsigned char *dst) {
    int dir=cam->sine>0?1:-1, slot=dir>0?1:0;
    int hasSide=mask&(1<<slot), hasRear=mask&4;
    if(!hasSide&&!hasRear)return;
    float turn=bounded(fabsf(cam->sine)/.38942f,0,1);
    float y=(v-(eyeLine>=0?eyeLine:.48f)+.245f)/.72f;
    float opacity=ease(y/.19f)*ease((1-y)/.17f)*ease(turn*1.35f)*ease(((right-left)/(float)w-.39f)/.25f);
    if(opacity<=0)return;
    int edge=dir>0?left:right, join=edge+dir*(int)(.088f*w);
    vertex rim=project(edge,z[edge],0,cam), inner=project(join,z[join],0,cam);
    float span=bounded(dir*(inner.x-rim.x)+w*.041f*turn*turn,.03f*w,.22f*w);
    float outer=rim.x-dir*w*.041f*turn*turn;
    float reach;
    int start=(int)bounded(floorf(outer)-dir,0,ow-1);
    // Follow the actual projected contour on irregular ruffs. Never leave a
    // thin uncoloured line at the tip or paint over a nearer facial feature.
    int bound=(int)bounded(rim.x+dir*span,0,ow-1);
    while(start-dir>=0 && start-dir<ow && dst[4*(start-dir)+3])start-=dir;
    while(dir*(bound-start)>0 && !dst[4*start+3])start+=dir;
    outer=(float)start;
    reach=bounded(dir*(inner.x-outer),.04f*w,.22f*w)*(.36f+.64f*turn);
    for(int x=start;x>=0&&x<ow;x+=dir) {
        float depthAlong=dir*(x-outer)/reach;
        if(depthAlong>=1)break;
        unsigned char *p=dst+4*x;
        if(p[3]<180)continue;
        float arc=1-bounded(depthAlong,0,1);
        float a=opacity*ease(arc/.57f)*ease((p[3]-180)/70.f)*ease((inner.z+.065f*w-front[x])/(.06f*w));
        float s=arc*turn, rear=ease((s-.49f)/.41f);
        float c[4], b[4];
        if(hasSide)sample_patch(views+slot*CAT_VIEW_BYTES,dir>0?1-s:s,y,c);
        if(hasRear)sample_patch(views+2*CAT_VIEW_BYTES,.5f+dir*(.49f-.37f*s),y,b);
        float ws=hasSide?(hasRear?1-rear:1)*c[3]/255.f:0;
        float wb=hasRear?(hasSide?rear:ease(s/.62f))*b[3]/255.f:0;
        for(int k=0;k<3;k++){
            float value=p[k];
            if(ws>0)value+=a*ws*(c[k]-p[k]);
            if(wb>0)value+=a*wb*(b[k]-p[k]);
            p[k]=(unsigned char)bounded(value+.5f,0,255);
        }
    }
}

void cat_photo_yaw_fit(const unsigned char *rgba, const float *depth, int w, int h,
                   float sine, float cosine, float eyeLine, float pitchSin, float pitchCos, const unsigned char *views, int mask, unsigned char *out) {
    if (!valid_size(w,h)) return;
    int pad=(w+7)/8, ow=w+2*pad;
    float front[CAT_PHOTO_LIMIT+2*((CAT_PHOTO_LIMIT+7)/8)], pivot=(w-1)*.5f;
    camera cam={pivot,sine,cosine,eyeLine>=0?w*2.2f:0,pad};
    // Untagged portraits have no eye line. Their pivot is near the middle of the face.
    if (eyeLine < 0 && pitchSin != 0) eyeLine = .48f;
    int registered=views && (mask&(32|(sine>0?16:8))) && fabsf(sine)>.001f;
    float arcs[OUT_LIMIT];
    float previousY[OUT_LIMIT],previousZ[OUT_LIMIT],vertical[OUT_LIMIT];
    unsigned char current[4*OUT_LIMIT], previous[4*OUT_LIMIT];
    if(eyeLine>=0){
        for(int i=0;i<ow*h;i++){zBuffer[i]=-1e8f;for(int c=0;c<4;c++)out[4*i+c]=0;}
        for(int i=0;i<ow;i++){for(int c=0;c<4;c++)previous[4*i+c]=0;previousY[i]=0;previousZ[i]=0;}
    }
    for (int y=0;y<h;++y) {
        const unsigned char *row=rgba+y*w*4;
        unsigned char *dst=eyeLine>=0?current:out+y*ow*4;
        for (int i=0;i<ow;++i) {front[i]=-1e8f;arcs[i]=0;for(int k=0;k<4;++k)dst[4*i+k]=0;}
        for (int x=0;x<w;) {
            while (x<w && !row[4*x+3]) ++x;
            if (x==w) break;
            int left=x;
            while (x<w && row[4*x+3]) ++x;
            int right=x-1;
            /* Continue each visible cheek round the side using only adjacent
               fur. The eye, whisker pads and patches never mirror to the far side. */
            float radius=(right-left+1)*.5f;
            float span=bounded((radius*2/w-.4f)/.3f,0,1);
            float *uv=registered && span>0 ? arcs : 0;
            int nearEdge=sine>0?left:right;
            float sideInset=bounded(radius*.11f,0,9)*bounded(fabsf(sine)*2.5f,0,1);
            for (int side=-1;side<=1;side+=2) {
                int edge=side<0?left:right;
                float z=depth[y*w+edge];
                vertex last=project(edge,z,edge-(side*sine<0?side*sideInset:0),&cam);
                if(uv&&side*sine<0)last.arc=.68f*span;
                for (int j=1;j<=6;++j) {
                    float t=j*.10f, inset=radius*.5f*t*t;
                    float seam=(side*sine<0)?sideInset:0;
                    float sample=bounded(edge-side*(seam+inset*.70f+t*1.6f),left,right);
                    vertex p=project(edge-side*inset,z-radius*.79f*t,sample,&cam);
                    if(uv&&side*sine<0)p.arc=(.68f+.80f*t)*span;
                    segment(last,p,row,w,ow,front,vertical,uv,dst);last=p;
                }
            }
            vertex last=project(left-.5f,depth[y*w+left],left,&cam);
            if(uv&&sine>0)last.arc=.68f*span;
            for (int i=left;i<=right;++i) {
                float u=(float)i;
                if (sideInset>.001f) {
                    float gap=(sine>0)?i-left:right-i;
                    u+=(sine>0?sideInset:-sideInset)*bump(gap/(3*sideInset));
                }
                vertex p=project(i,depth[y*w+i],u,&cam);
                if(uv)p.arc=.68f*span*bounded(1-fabsf((float)(i-nearEdge))/(.175f*w),0,1);
                segment(last,p,row,w,ow,front,vertical,uv,dst);last=p;
            }
            vertex edge=project(right+.5f,depth[y*w+right],right,&cam);
            edge.arc=last.arc;
            segment(last,edge,row,w,ow,front,vertical,uv,dst);
            if(!registered && views && mask && fabsf(sine)>.001f && right-left>.39f*w)
                temple(views,mask,&cam,left,right,depth+y*w,(y+.5f)/h,eyeLine,w,ow,front,dst);
        }
        if(registered)registered_fur(views,mask,&cam,(y+.5f)/h,eyeLine,ow,arcs,dst);
        if(eyeLine>=0){
            // Project vertical coordinates too. Connect neighbouring source rows,
            // retaining depth at overlaps and leaving the ear gap transparent.
            float axis=eyeLine*(h-1);
            // Rotate each yaw-projected sample about the eye line. Blend into the
            // stationary upper and lower edges to avoid cropping ears or lifting the chin.
            float t=(float)y/(h-1);
            float weight=ease(t/.24f)*ease((1-t)/.26f);
            float localY=(y-axis)*pitchCos;
            for(int x=0;x<ow;x++){
                unsigned char *cur=current+4*x,*prev=previous+4*x;
                if(cur[3]){
                    float pitched=axis+localY*vertical[x]+front[x]*pitchSin;
                    float v=y+(pitched-y)*weight;
                    float old=prev[3]?previousY[x]:v;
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

void cat_photo_depth(const unsigned char *rgba, int w, int h, float nose_x, float nose_y, float lx, float ly, float rx, float ry, float *depth) {
    cat_photo_depth_fit(rgba,w,h,nose_x,nose_y,lx,ly,rx,ry,1,0,depth);
}

void cat_photo_yaw(const unsigned char *rgba, const float *depth, int w, int h,
                   float sine, float cosine, float eye_line, float pitch_sin, float pitch_cos, unsigned char *out) {
    cat_photo_yaw_fit(rgba,depth,w,h,sine,cosine,eye_line,pitch_sin,pitch_cos,0,0,out);
}

/* The silhouette bends along two cubic curves. Bind a texel to the same
   point between those curves in every pose, independent of the visible clip.
   Only the endpoints follow the rig. UVs are computed on the resting cat. */
typedef struct {float x,y,u,v,light;} coat_vertex;
typedef struct {
    const unsigned char *tex;
    unsigned char *pixels;
    int w,h,stride,rows;
} coat_target;

static float coat_min(float a,float b){return a<b?a:b;}
static float coat_max(float a,float b){return a>b?a:b;}

int cat_coat_bounds(const float *rig,int *bounds) {
    float x=0,y=0,r=0,b=0;
    for(int i=0;i<32;i++)if(!(rig[i]>=-400 && rig[i]<=400))return 0;
    for(int i=0;i<30;i+=6){
        x=coat_min(x,coat_min(rig[i],rig[i+2]));
        y=coat_min(y,coat_min(rig[i+1],rig[i+3]));
        r=coat_max(r,coat_max(rig[i],rig[i+2]));
        b=coat_max(b,coat_max(rig[i+1],rig[i+3]));
    }
    // Snapping the backing surface (not its vertices) prevents shimmer.
    bounds[0]=(int)floorf(x)-6; bounds[1]=(int)floorf(y)-6;
    bounds[2]=2*((int)ceilf(r)+6-bounds[0]);
    bounds[3]=2*((int)ceilf(b)+6-bounds[1]);
    return bounds[2]<=512 && bounds[3]<=512;
}

static void coat_triangle(const coat_target *dst, coat_vertex a,coat_vertex b,coat_vertex c){
    float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y,det=bx*cy-by*cx;
    if(fabsf(det)<.0001f)return;
    int x0=(int)bounded(coat_min(a.x,coat_min(b.x,c.x)),0,dst->stride);
    int y0=(int)bounded(coat_min(a.y,coat_min(b.y,c.y)),0,dst->rows);
    int x1=(int)bounded(coat_max(a.x,coat_max(b.x,c.x)),0,dst->stride-1);
    int y1=(int)bounded(coat_max(a.y,coat_max(b.y,c.y)),0,dst->rows-1);
    float inv=1/det;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
        float dx=x+.5f-a.x,dy=y+.5f-a.y;
        float p=(dx*cy-dy*cx)*inv, q=(bx*dy-by*dx)*inv;
        if(p<-.0001f || q<-.0001f || p+q>1.0001f)continue;
        float u=bounded(a.u+p*(b.u-a.u)+q*(c.u-a.u),0,dst->w-1);
        float v=bounded(a.v+p*(b.v-a.v)+q*(c.v-a.v),0,dst->h-1);
        float light=a.light+p*(b.light-a.light)+q*(c.light-a.light);
        int ix=(int)u,iy=(int)v, right=ix+1<dst->w?4:0,below=iy+1<dst->h?4*dst->w:0;
        const unsigned char *src=dst->tex+4*(iy*dst->w+ix);
        unsigned char *out=dst->pixels+4*(y*dst->stride+x);
        for(int k=0;k<4;k++){
            float top=src[k]+(u-ix)*(src[k+right]-src[k]);
            float bot=src[k+below]+(u-ix)*(src[k+right+below]-src[k+below]);
            out[k]=(unsigned char)((top+(v-iy)*(bot-top))*(k==3?1:light)+.5f);
        }
    }
}

#define COAT_COLS 14
#define COAT_ROWS 19
int cat_photo_coat(const unsigned char *rgba,int w,int h,const float *rig,unsigned char *out,int capacity){
    int rect[4];
    if(w<1||h<1||w>512||h>512||!cat_coat_bounds(rig,rect))return 0;
    int count=rect[2]*rect[3]*4;
    if(count>capacity)return 0;
    coat_target dst={rgba,out,w,h,rect[2],rect[3]};
    for(int i=0;i<count;i++)out[i]=0;
    coat_vertex band[2][COAT_COLS+1];
    float breath=bounded(rig[30],-2,2),yaw=bounded(rig[31],-1,1);
    for(int row=0;row<=COAT_ROWS+1;row++){
        float t=bounded((float)row/COAT_ROWS,0,1),s=1-t;
        float section[6];
        for(int k=0;k<6;k++)section[k]=row>COAT_ROWS?rig[24+k]:
            s*s*s*rig[k]+3*s*s*t*rig[k+6]+3*s*t*t*rig[k+12]+t*t*t*rig[k+18];
        coat_vertex *cur=band[row&1],*prev=band[1-(row&1)];
        float midX=(section[0]+section[2])*.5f,midY=(section[1]+section[3])*.5f;
        float rx=(section[2]-section[0])*.5f,ry=(section[3]-section[1])*.5f;
        for(int j=0;j<=COAT_COLS;j++){
            // One guard column outside either silhouette edge covers antialiasing
            // and the curved sliver between the chord and the exact Bezier.
            float u=2.f*(j-1)/(COAT_COLS-2)-1;
            if(j==0||j==COAT_COLS)u=(j==0?-1.f:1.f)*(1+2.5f/coat_max(6,fabsf(rx)));
            float side=bounded(u,-1,1),round=1-side*side;
            // Small vertical rib expansion between fixed shoulder/hip anchors.
            // The chest is convex. Its facing side receives a soft contact shadow
            // under the chin; the moving shadow never moves the painted stripes.
            float chest=16*t*t*s*s*round;
            float lift=breath*.32f*chest;
            float under=side-.19f*yaw;
            float contact=bump((t-.32f)/.34f)*bump(under/1.12f);
            float light=1-.125f*side*side*side*side-.15f*contact;
            float x=midX+rx*u, y=midY+ry*u+lift;
            float tx=bounded(side*section[4],-71.9f,71.9f);
            cur[j]=(coat_vertex){2*(x-rect[0]),2*(y-rect[1]),
                (tx+72)*w/144.f-.5f,(section[5]+132)*h/156.f-.5f,light};
            if(row&&j){
                coat_triangle(&dst,prev[j-1],prev[j],cur[j-1]);
                coat_triangle(&dst,prev[j],cur[j],cur[j-1]);
            }
        }
    }
    return 1;
}
