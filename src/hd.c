#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"
#include "vid.h"
#include "vid_shadow.h"
#include "hd_flares.h"

enum
{
    BODY_COUNT = OBJECT_CAPACITY + EFFECT_CAPACITY,
    SHADOW_SIZE = 512,
    WARP_COUNT = 2,
    WARP_VERTICES = 16 * 15 * 6,
    TRAIL_COUNT = 20,
    TRAIL_SAMPLES = 10,
    TRAIL_VERTICES = TRAIL_COUNT * TRAIL_SAMPLES * 8 * 6,
    SHOT_VERTICES = EFFECT_CAPACITY * 36,
    STAR_VERTICES = STAR_COUNT * 3 * 6,
    SCREEN_BLENDS = 5
};

typedef struct HD_MESH
{
    struct HD_MESH *next;
    const MODEL_GEOMETRY *source;
    VID_GEOMETRY *geometry;
    VID_INDEX *indices;
    uint32 count, vertices;
    uint32 blend_mask, page_mask;
    sint32 dynamic;
    SVECTOR *shadow_points;
    VID_GEOMETRY *bulkhead;
} HD_MESH;

typedef struct HD_POSE
{
    QUATF rotation;
    float position[3], scale;
} HD_POSE;

typedef struct HD_BODY
{
    HD_POSE pose;
    HD_MESH *mesh;
    uint32 color, generation;
    uint32 edge_first, edge_count, flags;
    float light[4][3];
    sint32 ship;
    uint32 ring;
} HD_BODY;

typedef struct HD_WARP
{
    HD_POSE pose;
    MATRIXF basis;
    float heights[16][16];
    float red, blue;
    uint32 phase;
    uint16 page, clut;
    uint8 u, v;
} HD_WARP;

typedef struct HD_LOCAL
{
    HD_MESH *mesh;
    MATRIXF matrix;
    MATRIX light;
    float colors[4][3];
    sint32 x, y, projection;
    uint32 color;
    sint32 wire, cockpit;
    uint32 flags;
} HD_LOCAL;

typedef struct HD_TRAIL_POINT
{
    float position[3], brightness, angle;
    sint32 active;
} HD_TRAIL_POINT;

typedef struct HD_TRAIL
{
    HD_TRAIL_POINT points[TRAIL_SAMPLES];
    uint32 head, channel;
    sint32 active;
} HD_TRAIL;

typedef struct HD_TRACTOR
{
    uint32 owner, target, owner_generation, target_generation;
    float control[4][3];
    uint32 colors[2][15];
} HD_TRACTOR;

typedef struct HD_SHOT
{
    float ends[2][3], scale;
    uint32 inner, outer, generation;
} HD_SHOT;

typedef struct HD_SCENE
{
    HD_BODY bodies[BODY_COUNT];
    HD_SHOT shots[EFFECT_CAPACITY];
    HD_LOCAL local[OBJECT_CAPACITY];
    HD_TRAIL trails[TRAIL_COUNT];
    HD_TRACTOR tractors[OBJECT_CAPACITY * 2];
    uint32 tractor_count;
    uint32 sky_indices, star_vertices;
    MATRIXF sky;
    MATRIXF radar;
    float radar_center[2], radar_proj;
    uint32 local_count;
    float taps[SCENE_SUN_CAPACITY][4];
    VECTORF sun_dir[SCENE_SUN_CAPACITY];
    uint64 stamp;
    HD_WARP gates[WARP_COUNT];
    QUATF view;
    uint32 mode;
    sint32 preview, menu, loading;
    float loading_phase;
    VIDEO_VIEW projection;
    LIGHTING lights;
} HD_SCENE;

typedef struct HD_BATCH
{
    uint32 first, count, blend, split;
} HD_BATCH;

typedef struct HD_ORIGIN
{
    VECTORF direction;
    float x, y, fraction;
    uint32 active, slot, generation;
} HD_ORIGIN;

typedef struct HD_ANCHOR
{
    HD_ORIGIN origin;
    uint32 first, count;
    float offset[6][2];
} HD_ANCHOR;

typedef struct HD_COMMAND
{
    void *packet;
    uint32 sun;
    float depth;
    HD_ORIGIN origin;

    union
    {
        float points[8];

        struct
        {
            float x, y, radius;
            uint32 color;
            sint32 ring;
        } burst;
    };

    uint32 precise;
} HD_COMMAND;

typedef struct HD_COMMANDS
{
    HD_COMMAND *packets;
    uint32 count, capacity;
} HD_COMMANDS;

static struct
{
    HD_COMMANDS commands[LAYER_COUNT];
    RENDER_LAYER layer;
    MATRIXF instrument, cockpit;
    VECTORF cockpit_offset;
    HD_FLARES *flares;
    VID_SHADER *resolve;
    uint32 sun;
    float effect_depth;
    HD_ORIGIN origin;
    HD_ANCHOR *anchors;
    uint32 anchor_count, anchor_capacity;
    const HD_COMMAND *command;
    uint64 stamp;
    float sun_center[SCENE_SUN_CAPACITY][2];
    sint32 width, height;
    float aspect;
    sint32 active, capturing, ready;
    HD_SCENE scenes[3], *previous, *current, *pending;
    HD_MESH *meshes;
    VID_TEXTURE *vram;
    VID_SHADER *world_shader, *shadow_shader, *screen_shader, *gate_shader;
    VID_MATERIAL *world, *wire, *shadow, *screen[SCREEN_BLENDS], *gate;
    VID_MATERIAL *translucent[4];
    VID_GEOMETRY *edges;
    uint32 edge_capacity, edge_vertices;
    VID_TARGET *target, *background, *depth;
    VID_GEOMETRY *rings[SKY_VARIANTS], *radar;
    uint32 palette[SKY_VARIANTS][5];
    VID_MATERIAL *additive_overlay;
    VID_GEOMETRY *stars, *shots;
    uint32 shot_vertices, shot_generation[EFFECT_CAPACITY];
    VID_GEOMETRY *waves, *overlay, *sky, *trails;
    VID_INDEX *sky_indices;
    VID_MATERIAL *sky_pass, *trail_pass;
    VID_SHADER *color_shader;
    uint32 trail_vertices;
    VID_GEOMETRY *beams;
    uint32 beam_capacity, beam_vertices;
    uint32 versions[GPU_VRAM_HEIGHT], synced;
    uint32 vertices, capacity, batches;
    HD_BATCH *batch;
    sint32 x, y;
} hd;

static const char hd_decode[] = "uint wordAt(ivec2 p){uvec2 b=uvec2(texelFetch(uTex,p&ivec2(1023,511),0).rg*255.0+0.5);return b.x|(b.y<<8u);}\n"
                                "vec4 decode(vec2 st,uvec4 t){\n"
                                "  ivec2 uv=ivec2(floor(st))&255; int page=int(t.x), clut=int(t.y);\n"
                                "  int bits=min(2,(page>>7)&3); int shift=2-bits;\n"
                                "  ivec2 p=ivec2((page&15)*64+(uv.x>>shift),((page&16)<<4)+uv.y);\n"
                                "  uint w=wordAt(p);\n"
                                "  if(bits<2){int size=4<<bits; uint index=(w>>((uv.x*size)&15))&uint((1<<size)-1);\n"
                                "    w=wordAt(ivec2(((clut&63)<<4)+int(index),clut>>6));}\n"
                                "  return vec4(vec3(w&31u,(w>>5u)&31u,(w>>10u)&31u)/31.0,w==0u?0.0:(w<32768u?1.0:2.0));}\n"
                                "vec4 filtered(vec2 uv,uvec4 t,vec4 bounds){vec2 s=clamp(uv,bounds.xy,bounds.zw),f=fract(s);s=floor(s);\n"
                                "  vec4 a=decode(s,t),b=decode(s+vec2(1,0),t),c=decode(s+vec2(0,1),t),d=decode(s+1.0,t);\n"
                                "  vec4 v=mix(mix(a,b,f.x),mix(c,d,f.x),f.y);float coverage=mix(mix(min(a.a,1.0),min(b.a,1.0),f.x),mix(min(c.a,1.0),min(d.a,1.0),f.x),f.y);\n"
                                "  return vec4(v.rgb/max(coverage,0.0001),coverage);}\n";

#define HD_INPUTS \
    "layout(location=0) in vec4 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aColor;\n" \
    "layout(location=3) in vec4 aNormal; layout(location=4) in vec4 aExtra; layout(location=5) in uvec4 aTex;\n" \
    "out vec2 vUV; out vec4 vColor; out float vDepth; out vec2 vFog; flat out uvec4 tex;\n"

static const char world_vertex[] = HD_INPUTS "uniform vec4 uDraw[16]; out vec3 shadowCoord;out vec3 primary;out vec4 edge;layout(location=6) in uvec2 aBounds; flat out vec4 limits;\n"
                                             "vec3 transform(int i,vec4 p){return vec3(dot(uDraw[i],p),dot(uDraw[i+1],p),dot(uDraw[i+2],p));}\n"
                                             "void main(){vec4 p=vec4(aPos.xyz,1);vec3 q=transform(0,p);vec3 s=transform(12,p);\n"
                                             "  limits=vec4(aBounds&255u,aBounds>>8u);shadowCoord=s*0.5+0.5;vec4 proj=uDraw[3];\n"
                                             "  gl_Position=uDraw[15].x>0.0?vec4(s,1):vec4(q.xy*proj.xy+q.z*proj.zw,q.z-2.0*uDraw[15].y,q.z);\n"
                                             "  vec3 light=max(transform(4,vec4(aNormal.xyz/4096.0,0)),vec3(0));\n"
                                             "  vec3 base=((aTex.z&4u)!=0u && aTex.w==0u)?uDraw[11].rgb:aColor.rgb;\n"
                                             "  primary=base*light.x*uDraw[7].rgb;\n"
                                             "  vColor=vec4(base*(uDraw[10].rgb+light.y*uDraw[8].rgb+light.z*uDraw[9].rgb),1);\n"
                                             "  if(aTex.w==2u){primary=vec3(0);vColor=vec4(base,1);} edge=aExtra;vUV=aUV;tex=aTex;vDepth=q.z;vFog=vec2(0);}\n";

static const char world_fragment[] = VID_SHADOW_SAMPLING_GLSL "uniform highp sampler2DArrayShadow uAux0;uniform vec4 uDraw[16];\n"
                                                              "in vec3 shadowCoord;in vec3 primary;in vec4 edge;flat in uvec4 tex;flat in vec4 limits;\n"
                                                              "void main(){vec2 grad=vidShadowGradient(dFdx(shadowCoord),dFdy(shadowCoord));\n"
                                                              " if(uDraw[11].w>0.0){vec3 p=edge.xyz;if(edge.w>0.5)p.xy=min(p.xy,1.0-p.xy);vec3 distanceToEdge=p/max(fwidth(edge.xyz),vec3(0.00001));float d=min(distanceToEdge.x,min(distanceToEdge.y,distanceToEdge.z)); if(d>1.0)discard;outColor=vec4(uDraw[11].rgb/255.0,1.0-smoothstep(0.4,1.0,d));return;} float lit=1.0;\n"
                                                              " float bias=0.00005+min(0.012,dot(abs(grad),vec2(uDraw[15].w)));\n"
                                                              " if(uDraw[15].z>0.0)lit=vidShadowTent3Array(uAux0,shadowCoord-vec3(0,0,bias),uDraw[15].z-1.0,vec2(uDraw[15].w),grad);\n"
                                                              " vec3 c=min(vColor.rgb+primary*lit,vec3(255));\n"
                                                              " uint pass=uint(uDraw[5].w);float alpha=1.0;uint mode=0u;\n"
                                                              " if((tex.z&4u)!=0u){uint flags=tex.z|uint(uDraw[4].w);\n"
                                                              " if((flags&2u)!=0u && decode(clamp(vUV,limits.xy,limits.zw),tex).a>1.0)mode=1u+((tex.x>>5u)&3u);\n"
                                                              " if(mode!=pass)discard;vec4 sampleColor=filtered(vUV,tex,limits);if(sampleColor.a<0.5)discard;\n"
                                                              " c=sampleColor.rgb*((flags&1u)!=0u?vec3(1):c/128.0);\n"
                                                              " if(mode==1u)alpha=0.5;if(mode==4u)c*=0.25;}else{if(pass!=0u)discard;c/=255.0;}\n"
                                                              " if(uDraw[15].z>1.5)c*=mix(0.58,1.0,lit);outColor=vec4(c,alpha);}\n";

static const char shadow_fragment[] = "flat in vec4 limits;flat in uvec4 tex;void main(){if((tex.z&4u)!=0u && filtered(vUV,tex,limits).a<0.5)discard;outColor=vec4(1);}\n";

static const char screen_vertex[] = HD_INPUTS "uniform vec4 uDraw[1];void main(){gl_Position=vec4((aPos.xy+aExtra.xy)*uDraw[0].xy+vec2(-1,1),aExtra.z,1);if(aExtra.w<=0.0)gl_Position.x*=uDraw[0].w;\n"
                                              " vUV=aUV;vColor=aColor;tex=aTex;vDepth=aExtra.w;vFog=vec2(0);}\n";

static const char resolve_fragment[] = "uniform vec4 uDraw[5];uniform sampler2D uAux0;\n"
                                       "void main(){int slot=int(gl_FragCoord.x);vec4 tap=uDraw[slot];float count=0.0;\n"
                                       " if(tap.z>0.0){for(int i=0;i<16;++i){float a=float(i)*0.3926990817;\n"
                                       " vec2 p=tap.xy+floor(tap.zw*vec2(sin(a),cos(a))+0.00001);\n"
                                       " if(p.y<0.0||p.y>=256.0)continue;\n"
                                       " vec2 uv=uDraw[4].xy+(p+0.5)*uDraw[4].zw;if(uv.x<0.0||uv.x>=1.0)continue;vec3 c=texture(uTex,uv).rgb;\n"
                                       " if(all(greaterThanEqual(c,vec3(248.0/255.0))))count+=1.0;}}\n"
                                       " outColor=vec4(count/16.0,0,0,1); }\n";

static const char screen_fragment[] = "uniform sampler2D uAux0;uniform vec4 uDraw[1];\n"
                                      "flat in uvec4 tex;void main(){vec3 c=vColor.rgb/255.0;float alpha=1.0;bool blend=(tex.z&2u)!=0u;\n"
                                      " if(vDepth<0.0){float r=length(vUV)*(vDepth< -1.5?1.125:1.0);float aa=clamp(fwidth(r),0.0001,0.125);\n"
                                      " float gain=vDepth< -1.5 ? smoothstep(0.5,0.98,r)*(1.0-smoothstep(1.0-aa,1.0+aa,r)) : max(0.0,1.0-r);\n"
                                      " outColor=vec4(c*gain,1);return;}\n"
                                      " if((tex.z&4u)!=0u){ivec2 mask=ivec2(tex.w&31u,(tex.w>>5u)&31u)*8;\n"
                                      " ivec2 off=ivec2((tex.w>>10u)&31u,(tex.z>>8u)&31u)*8;\n"
                                      " vec4 col=decode(vec2((ivec2(floor(vUV))&(~mask))|(off&mask)),tex);if(col.a==0.0)discard;\n"
                                      " if((uDraw[0].z<0.0 && col.a>1.0)||(uDraw[0].z>0.0 && col.a<=1.0))discard;\n"
                                      " blend=blend && col.a>1.0;c=col.rgb*((tex.z&1u)!=0u?vec3(1):vColor.rgb/128.0);}\n"
                                      " if(blend){uint mode=(tex.x>>5u)&3u;if(mode==0u)alpha=0.5;if(mode==3u)c*=0.25;}uint sun=tex.z>>13u;if(sun>0u){float taps=round(texelFetch(uAux0,ivec2(int(sun)-1,0),0).r*16.0);if(taps==0.0)discard;c*=(15.0+15.0*taps)/255.0;}outColor=vec4(c,alpha);}\n";

static const char color_vertex[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;layout(location=2) in vec4 aColor;\n"
                                   "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;uniform vec4 uDraw[5];\n"
                                   "void main(){vec4 p=vec4(aPos.xyz,1);vec3 q=vec3(dot(uDraw[0],p),dot(uDraw[1],p),dot(uDraw[2],p));\n"
                                   " vec2 offset=vec2(cos(aUV.x),sin(aUV.x))*aUV.y*uDraw[4].xy;\n"
                                   " if(uDraw[4].w>0.0)offset=aUV*uDraw[4].xy*q.z; if(uDraw[4].w<0.0)offset=aUV*uDraw[4].xy*aColor.a*q.z;\n"
                                   " gl_Position=vec4(q.xy*uDraw[3].xy+q.z*uDraw[3].zw+offset,q.z-2.0*uDraw[4].z,q.z);\n"
                                   " vUV=aUV;vColor=aColor;vDepth=q.z;vFog=vec2(0); }\n";

static const char color_fragment[] = "uniform vec4 uDraw[5]; void main(){if(uDraw[4].w<0.0){float r=length(vUV);float aa=min(fwidth(r),0.42);float core=1.0-smoothstep(0.55-aa,0.64+aa,r);float halo=1.0-smoothstep(0.1,1.0,r);outColor=vec4(vColor.rgb*(0.78*core+0.22*halo),1.0);}else outColor=vColor;}\n";

static const char gate_vertex[] = HD_INPUTS "uniform vec4 uDraw[5];out vec2 radial;void main(){vec4 p=vec4(aExtra.xyz,1);\n"
                                            " vec3 q=vec3(dot(uDraw[0],p),dot(uDraw[1],p),dot(uDraw[2],p));\n"
                                            " gl_Position=vec4(q.xy*uDraw[3].xy+q.z*uDraw[3].zw,q.z-2.0*uDraw[4].z,q.z);\n"
                                            " radial=p.xy/1024.0;vDepth=q.z;vUV=aUV;vColor=aColor;tex=aTex;vFog=vec2(0);}\n";

static const char gate_fragment[] = "uniform sampler2D uAux0;uniform vec4 uDraw[5];flat in uvec4 tex;in vec2 radial;\n"
                                    "void main(){float r=length(radial);float edge=1.0-smoothstep(0.65,1.0,r);\n"
                                    " vec2 uv=gl_FragCoord.xy*uDraw[4].xy;float angle=uDraw[4].w;\n"
                                    " vec2 tangent=vec2(-radial.y,radial.x);vec2 wave=vec2(dFdx(r),dFdy(r));\n"
                                    " vec2 offset=(0.026*tangent+0.014*wave/max(length(wave),0.00001)*sin(21.0*r-angle))*edge*(vColor.b/255.0);\n"
                                    " vec3 scene=texture(uAux0,clamp(uv+offset,vec2(0),vec2(1))).rgb;\n"
                                    " vec4 glow=filtered(vUV,tex,vec4(0,0,255,255));outColor=vec4(scene+glow.rgb*glow.a*vColor.rgb/128.0,1);}\n";

static VID_SHADER *hd_shader(const char *vertex, const char *fragment)
{
    size_t bytes = sizeof(hd_decode) + strlen(fragment);
    char *source = malloc(bytes);
    if (!source)
        abort();
    memcpy(source, hd_decode, sizeof(hd_decode) - 1);
    memcpy(source + sizeof(hd_decode) - 1, fragment, strlen(fragment) + 1);
    VID_SHADER *shader = vid_shader_create(vertex, source);
    free(source);
    if (!shader)
        abort();
    return shader;
}

static VID_MATERIAL *hd_material(VID_SHADER *shader, uint32 blend, uint32 test, uint32 write, VID_TARGET *aux)
{
    VID_MATERIAL *material = vid_mat_create();
    if (!material)
        abort();
    VID_MATERIAL_DATA *data = vid_mat_data(material);
    data->texture = hd.vram;
    data->shader = shader;
    data->blend = blend;
    data->depth_test = test;
    data->depth_write = write;
    if (aux)
    {
        data->aux[0] = vid_target_texture(aux);
        data->aux_filter[0] = VID_FILTER_LINEAR;
    }
    vid_mat_commit(material);
    return material;
}

void hd_stop(void)
{
    if (!hd.active)
        return;
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(1);
    while (hd.meshes)
    {
        HD_MESH *mesh = hd.meshes;
        hd.meshes = mesh->next;
        vid_mesh_free(mesh->geometry);
        vid_index_free(mesh->indices);
        vid_mesh_free(mesh->bulkhead);
        free(mesh->shadow_points);
        free(mesh);
    }
    for (uint32 i = 0; i < LAYER_COUNT; ++i)
    {
        free(hd.commands[i].packets);
    }
    free(hd.batch);
    free(hd.anchors);
    vid_mesh_free(hd.edges);
    for (uint32 i = 0; i < 4; ++i)
    {
        vid_mat_free(hd.translucent[i]);
    }
    vid_mesh_free(hd.overlay);
    for (uint32 i = 0; i < SKY_VARIANTS; ++i)
    {
        vid_mesh_free(hd.rings[i]);
    }
    vid_mesh_free(hd.radar);
    vid_mat_free(hd.additive_overlay);
    vid_mesh_free(hd.waves);
    vid_mesh_free(hd.trails);
    vid_mesh_free(hd.beams);
    vid_mesh_free(hd.shots);
    vid_mesh_free(hd.stars);
    vid_mesh_free(hd.sky);
    vid_index_free(hd.sky_indices);
    vid_mat_free(hd.sky_pass);
    vid_mat_free(hd.trail_pass);
    vid_shader_free(hd.color_shader);
    for (uint32 i = 0; i < SCREEN_BLENDS; ++i)
    {
        vid_mat_free(hd.screen[i]);
    }
    vid_mat_free(hd.wire);
    vid_mat_free(hd.world);
    vid_mat_free(hd.shadow);
    vid_mat_free(hd.gate);
    hd_flares_free(hd.flares);
    vid_shader_free(hd.resolve);
    vid_shader_free(hd.world_shader);
    vid_shader_free(hd.shadow_shader);
    vid_shader_free(hd.screen_shader);
    vid_shader_free(hd.gate_shader);
    vid_target_free(hd.depth);
    vid_target_free(hd.background);
    vid_target_free(hd.target);
    vid_tex_free(hd.vram);
    memset(&hd, 0, sizeof(hd));
}

void hd_start(void)
{
    static const uint32 blends[] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
    if (hd.active)
        return;
    hd.active = 1;
    hd.aspect = 1;
    hd.current = &hd.scenes[0];
    hd.previous = &hd.scenes[1];
    hd.pending = &hd.scenes[2];
    hd.vram = vid_tex_create(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT);
    hd.target = vid_target_create();
    hd.background = vid_target_create();
    hd.depth = vid_target_create_depth_array(SHADOW_SIZE, 2);
    hd.waves = vid_mesh_create_16(WARP_COUNT * WARP_VERTICES);
    if (!hd.vram || !hd.depth || !hd.target || !hd.background || !hd.waves)
        abort();
    hd.resolve = vid_shader_create(hd_flares_vertex_shader(), resolve_fragment);
    HD_FLARES_CONFIG config = {HD_FLARES_GPU, SCENE_SUN_CAPACITY, 1, VID_RGBA8, hd.resolve, 0};
    hd.flares = hd_flares_create(&config);
    if (!hd.resolve || !hd.flares)
        abort();
    hd.color_shader = vid_shader_create(color_vertex, color_fragment);
    hd.shots = vid_mesh_create(SHOT_VERTICES);
    hd.stars = vid_mesh_create(STAR_VERTICES);
    hd.trails = vid_mesh_create(TRAIL_VERTICES);
    if (!hd.color_shader || !hd.trails || !hd.stars || !hd.shots)
        abort();
    hd.sky_pass = hd_material(hd.color_shader, 0, 0, 0, NULL);
    hd.additive_overlay = hd_material(hd.color_shader, VID_BLEND_ADD, 0, 0, NULL);
    hd.trail_pass = hd_material(hd.color_shader, VID_BLEND_ADD, 1, 0, NULL);
    hd.world_shader = hd_shader(world_vertex, world_fragment);
    hd.shadow_shader = hd_shader(world_vertex, shadow_fragment);
    hd.screen_shader = hd_shader(screen_vertex, screen_fragment);
    hd.gate_shader = hd_shader(gate_vertex, gate_fragment);
    hd.wire = hd_material(hd.world_shader, VID_BLEND_ADD, 1, 0, hd.depth);
    hd.world = hd_material(hd.world_shader, 0, 1, 1, hd.depth);
    for (uint32 i = 0; i < 4; ++i)
    {
        hd.translucent[i] = hd_material(hd.world_shader, blends[i + 1], 1, 0, hd.depth);
    }
    hd.shadow = hd_material(hd.shadow_shader, 0, 1, 1, NULL);
    hd.gate = hd_material(hd.gate_shader, 0, 1, 0, hd.background);
    for (uint32 i = 0; i < SCREEN_BLENDS; ++i)
    {
        hd.screen[i] = hd_material(hd.screen_shader, blends[i], 1, 0, NULL);
    }
    gpu_set_raster(0);
}

static void hd_sync_vram(void)
{
    uint8 *bytes = vid_tex_data(hd.vram);
    uint32 first = GPU_VRAM_HEIGHT, last = 0;
    for (uint32 y = 0; y < GPU_VRAM_HEIGHT; ++y)
    {
        uint32 version = gpu_vram_row_version(y);
        if (hd.synced && hd.versions[y] == version)
            continue;
        hd.versions[y] = version;
        if (first > y)
            first = y;
        last = y;
        for (uint32 x = y * GPU_VRAM_WIDTH; x < (y + 1) * GPU_VRAM_WIDTH; ++x)
        {
            bytes[4 * x] = (uint8)VRAM[x];
            bytes[4 * x + 1] = (uint8)(VRAM[x] >> 8);
            bytes[4 * x + 2] = 0;
            bytes[4 * x + 3] = 255;
        }
    }
    if (first <= last)
        vid_tex_commit_rows(hd.vram, first, last - first + 1);
    hd.synced = 1;
}

static void hd_color(VID_VERTEX16 *v, uint32 color)
{
    for (uint32 c = 0; c < 3; ++c)
    {
        v->color[c] = (uint8)(color >> (8 * c));
    }
    v->color[3] = 255;
}

void hd_forget_mesh(const MODEL_GEOMETRY *source)
{
    for (HD_MESH *m = hd.meshes; m; m = m->next)
    {
        if (m->source == source)
            m->source = NULL;
    }
}

static void hd_collect_meshes(void)
{
    HD_MESH **next = &hd.meshes;
    while (*next)
    {
        HD_MESH *m = *next;
        if (!m->source)
        {
            sint32 used = 0;
            HD_SCENE *frames[] = {hd.previous, hd.current};
            for (uint32 f = 0; f < 2; ++f)
            {
                for (uint32 i = 0; i < BODY_COUNT; ++i)
                {
                    if (frames[f]->bodies[i].mesh == m)
                        used = 1;
                }
                for (uint32 i = 0; i < frames[f]->local_count; ++i)
                {
                    if (frames[f]->local[i].mesh == m)
                        used = 1;
                }
            }
            if (!used)
            {
                *next = m->next;
                vid_mesh_free(m->geometry);
                vid_index_free(m->indices);
                vid_mesh_free(m->bulkhead);
                free(m->shadow_points);
                free(m);
                continue;
            }
        }
        next = &m->next;
    }
}

// the rear closure is opaque only in the cockpit depth pass
static void hd_bulkhead(HD_MESH *mesh)
{
    sint32 low[3] = {32767, 32767, 32767}, high[3] = {-32768, -32768, -32768};
    for (uint32 i = 0; i < mesh->vertices; ++i)
    {
        const SVECTOR *p = mesh->shadow_points + i;
        const sint32 xyz[] = {p->vx, p->vy, p->vz};
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (xyz[axis] < low[axis])
                low[axis] = xyz[axis];
            if (xyz[axis] > high[axis])
                high[axis] = xyz[axis];
        }
    }
    sint32 margin = 1 + (high[2] - low[2]) / 16;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        low[axis] -= margin;
        high[axis] += margin;
        if (low[axis] < -32768)
            low[axis] = -32768;
        if (high[axis] > 32767)
            high[axis] = 32767;
    }
    SVECTOR *corners = mesh->shadow_points + mesh->vertices;
    for (uint32 i = 0; i < 4; ++i)
    {
        corners[i] = (SVECTOR){(sint16)((i & 1) ? high[0] : low[0]), (sint16)((i & 2) ? high[1] : low[1]), (sint16)low[2], 0};
    }
    mesh->bulkhead = vid_mesh_create_16(6);
    if (!mesh->bulkhead)
        abort();
    VID_VERTEX16 *v = vid_mesh_data_16(mesh->bulkhead);
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    for (uint32 i = 0; i < 6; ++i)
    {
        const SVECTOR *p = corners + order[i];
        v[i] = (VID_VERTEX16){0};
        v[i].pos[0] = p->vx;
        v[i].pos[1] = p->vy;
        v[i].pos[2] = p->vz;
    }
    vid_mesh_commit_range(mesh->bulkhead, 0, 6);
    vid_mesh_static(mesh->bulkhead);
}

// retain only submitted positions independently of the GPU buffer lifetime
static void hd_shadow_points(HD_MESH *mesh, const VID_VERTEX16 *vertices)
{
    if (mesh->shadow_points || !mesh->vertices)
        return;
    mesh->shadow_points = malloc(sizeof(SVECTOR) * (mesh->vertices + (mesh->dynamic ? 4 : 0)));
    if (!mesh->shadow_points)
        abort();
    for (uint32 i = 0; i < mesh->vertices; ++i)
    {
        const sint16 *p = vertices[i].pos;
        mesh->shadow_points[i] = (SVECTOR){p[0], p[1], p[2], 0};
    }
    if (mesh->dynamic)
        hd_bulkhead(mesh);
}

static HD_MESH *hd_mesh_for_pass(const MODEL_GEOMETRY *source, sint32 dynamic, sint32 caster)
{
    if (!source || !source->vertices || (!dynamic && !source->n_vectors))
        return NULL;
    for (HD_MESH *m = hd.meshes; m; m = m->next)
    {
        if (m->source == source && m->dynamic == dynamic && (!caster || m->shadow_points || !m->count))
            return m;
    }
    uint32 count = source->faces ? source->face_count : source->prim_count;
    if (!count || (!source->faces && !source->prims))
        return NULL;
    HD_MESH *m = calloc(1, sizeof(*m));
    if (!m || count > 0xFFFFFFFFu / (4 * sizeof(VID_VERTEX16)))
        abort();
    m->geometry = vid_mesh_create_16(count * 4);
    m->indices = vid_index_create(count * 6);
    if (!m->geometry || !m->indices)
        abort();
    m->dynamic = dynamic;
    m->source = source;
    m->next = hd.meshes;
    hd.meshes = m;
    VID_VERTEX16 *vertices = vid_mesh_data_16(m->geometry);
    uint32 *indices = vid_index_data(m->indices);
    uint32 base = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        const MOD_FACE *face = source->faces ? source->faces + i : NULL;
        const TMD_PRIMITIVE *prim = face ? NULL : source->prims + i;
        uint32 code = face ? (i < source->triangle_count ? 0x24 : 0x2C) : prim->code;
        if ((code & 0xE0) != 0x20)
            continue;
        uint32 corners = (code & 8) ? 4 : 3;
        uint32 j;
        for (j = 0; j < corners; ++j)
        {
            uint32 idx = face ? face->vertex[j] : prim->vertex[j];
            uint32 normal = face ? face->n_idx : prim->n_idx[(code & 16) ? j : 0];
            if (idx >= source->vertex_count || (!dynamic && normal >= source->n_count))
                break;
            VID_VERTEX16 *v = vertices + base + j;
            *v = (VID_VERTEX16){0};
            static const SVECTOR zero = {0};
            const SVECTOR *p = source->vertices + idx, *n = source->n_vectors && normal < source->n_count ? source->n_vectors + normal : &zero;
            v->extra[0] = (float)(j & 1);
            v->extra[1] = (float)(j >> 1);
            v->extra[2] = (float)(j == 0);
            if (corners == 4)
            {
                v->extra[2] = 1.0f;
                v->extra[3] = 1.0f;
            }
            v->pos[0] = p->vx;
            v->pos[1] = p->vy;
            v->pos[2] = p->vz;
            v->n[0] = n->vx;
            v->n[1] = n->vy;
            v->n[2] = n->vz;

            UV uv = face ? face->uv[j] : prim->tex[j].uv;
            v->uv[0] = uv.u;
            v->uv[1] = uv.v;
            v->tex[0] = face ? face->page : prim->tex[1].attribute;
            v->tex[1] = face ? face->clut : prim->tex[0].attribute;
            v->tex[2] = (uint16)code;
            v->tex[3] = face ? (dynamic && (face->color >> 24) ? 2 : 1) : 0;
            hd_color(v, face ? face->color : prim->color);
        }
        if (j != corners)
            continue;
        if (code & 4)
        {
            uint32 mode = 1u << ((vertices[base].tex[0] >> 5) & 3);
            m->page_mask |= mode;
            if (code & 2)
                m->blend_mask |= mode;
        }
        for (uint32 axis = 0; axis < 2; ++axis)
        {
            uint32 low = 255, high = 0;
            for (j = 0; j < corners; ++j)
            {
                uint32 uv = (uint16)vertices[base + j].uv[axis];
                if (uv < low)
                    low = uv;
                if (uv > high)
                    high = uv;
            }
            for (j = 0; j < corners; ++j)
            {
                vertices[base + j].rect[axis] = (uint16)(low | (high << 8));
            }
        }
        static const uint32 order[] = {0, 1, 2, 2, 1, 3};
        for (j = 0; j < (corners == 4 ? 6u : 3u); ++j)
        {
            indices[m->count++] = base + order[j];
        }
        base += corners;
    }
    if (m->count)
    {
        vid_mesh_commit_range(m->geometry, 0, base);
        m->vertices = base;
        if (caster)
            hd_shadow_points(m, vertices);
        if (!dynamic)
            vid_mesh_static(m->geometry);
        vid_index_commit(m->indices, m->count);
        vid_index_static(m->indices);
    }
    return m;
}

static HD_MESH *hd_mesh(const MODEL_GEOMETRY *source)
{
    return hd_mesh_for_pass(source, 0, 0);
}

static void hd_light_colors(float light[4][3])
{
    MATRIX colors;
    ReadColorMatrix(&colors);
    for (uint32 i = 0; i < 3; ++i)
    {
        light[3][i] = (float)(sint32)xport_gte_read_control(13 + i) / 4096.0f;
        for (uint32 j = 0; j < 3; ++j)
        {
            light[j][i] = (float)colors.m[i][j] / 4096.0f;
        }
    }
}

void hd_local(const MODEL_GEOMETRY *source, sint32 wire, uint32 color, const MATRIXF *transform)
{
    HD_SCENE *s = hd.pending;
    HD_MESH *m = hd_mesh_for_pass(source, 1, 0);
    if (!m || !m->count)
        return;
    if (s->local_count >= OBJECT_CAPACITY)
        abort();
    HD_LOCAL *item = &s->local[s->local_count++];
    item->mesh = m;
    item->wire = wire;
    item->flags = source->faces ? mesh_draw_state.tex_semi_trans : mesh_draw_state.prim_flags >> 24;
    item->color = color;
    ReadGeomOffset(&item->x, &item->y);
    item->projection = ReadGeomScreen();
    ReadLightMatrix(&item->light);
    hd_light_colors(item->colors);
    if (transform)
        item->matrix = *transform;
    else
    {
        MATRIX matrix;
        ReadRotMatrix(&matrix);
        for (uint32 i = 0; i < 3; ++i)
        {
            item->matrix.t[i] = (float)matrix.t[i];
            for (uint32 j = 0; j < 3; ++j)
            {
                item->matrix.m[i][j] = (float)matrix.m[i][j] / 4096.0f;
            }
        }
    }
    if (!wire && source->faces)
    {
        VID_VERTEX16 *v = vid_mesh_data_16(m->geometry);
        uint32 cursor = 0;
        for (uint32 i = 0; i < source->face_count; ++i)
        {
            const MOD_FACE *face = source->faces + i;
            uint32 corners = i < source->triangle_count ? 3 : 4;
            uint32 valid = 0;
            while (valid < corners && face->vertex[valid] < source->vertex_count)
            {
                ++valid;
            }
            if (valid < corners)
                continue;
            if (cursor + corners > m->vertices)
                break;
            for (uint32 j = 0; j < corners; ++j)
            {
                v[cursor].tex[1] = face->clut;
                v[cursor].tex[3] = (face->color >> 24) ? 2 : 1;
                hd_color(v + cursor, face->color);
                ++cursor;
            }
        }
        vid_mesh_commit_range(m->geometry, 0, m->vertices);
    }
}

void hd_cockpit_view(const MATRIX *rotation, const MATRIX *camera)
{
    MATRIXF base = {0}, delta = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        float aspect = i == 0 ? 1.6f : i == 1 && video_standard ? (float)video_pal_scale_numerator / 240.0f : 1.0f;
        for (uint32 j = 0; j < 3; ++j)
        {
            base.m[i][j] = (float)rotation->m[i][j] * (aspect / 4096.0f);
        }
    }
    const float unit = RAD12 / 256.0f;
    VECTORF angles = {(float)(sint32)game_flight.pitch.view_offset * unit, (float)(sint32)game_flight.yaw.view_offset * unit, (float)(sint32)game_flight.roll.view_offset * unit};
    RotMatrixf(&angles, &delta);
    MulMatrix0f(&base, &delta, &hd.cockpit);
    angles.vx *= 0.5f;
    angles.vy *= 0.5f;
    angles.vz *= 0.5f;
    RotMatrixf(&angles, &delta);
    MulMatrix0f(&base, &delta, &hd.instrument);
    hd.cockpit_offset = (VECTORF){(float)camera->t[0], (float)camera->t[1], (float)camera->t[2]};
}

void hd_instrument(const MODEL_GEOMETRY *mesh, HD_INSTRUMENT instrument, uint32 color)
{
    MATRIXF matrix = {0}, delta = {0};
    VECTORF pos, t, angles = {0};
    sint32 wire = instrument == HD_PRIMARY || instrument == HD_SECONDARY;
    if (instrument == HD_COCKPIT)
    {
        matrix = hd.cockpit;
        pos = (VECTORF){0, -1000, 13000};
        ApplyMatrixf(&matrix, &pos, &t);
        t.vx += hd.cockpit_offset.vx;
        t.vy += hd.cockpit_offset.vy;
        t.vz += hd.cockpit_offset.vz;
    }
    else
    {
        if (wire)
        {
            float turn = (float)(frame_number & 4095) * RAD12;
            pos = (VECTORF){instrument == HD_PRIMARY ? -900.0f : 900.0f, 850, 1800};
            angles.vy = (instrument == HD_PRIMARY ? -64.0f : 64.0f) * turn;
            angles.vz = 8.0f * turn;
        }
        else
        {
            float slide = frame_number < 32 ? 1024.0f - (float)frame_number * 32.0f : 0.0f;
            pos = (VECTORF){instrument == HD_PLAYER_PANEL ? -2500.0f : 2500.0f + slide * 1.5f, 650, 2500};
            angles.vx = (slide - 130.0f) * RAD12;
            angles.vy = (instrument == HD_PLAYER_PANEL ? -1.0f : 1.25f) * slide * RAD12;
        }
        ApplyMatrixf(&hd.instrument, &pos, &t);
        RotMatrixf(&angles, &delta);
        MulMatrix0f(&delta, &hd.instrument, &matrix);
        if (wire)
        {
            for (uint32 j = 0; j < 3; ++j)
            {
                matrix.m[0][j] *= 1.6f;
            }
        }
    }
    TransMatrixf(&matrix, &t);
    uint32 index = hd.pending->local_count;
    hd_local(mesh, wire, color, &matrix);
    if (instrument == HD_COCKPIT && hd.pending->local_count > index)
    {
        HD_LOCAL *item = hd.pending->local + index;
        item->cockpit = 1;
        hd_shadow_points(item->mesh, vid_mesh_data_16(item->mesh->geometry));
    }
}

static void hd_rotation(const MATRIX *src, QUATF *dst)
{
    MATRIXF matrix = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            matrix.m[i][j] = (float)src->m[i][j] / 4096.0f;
        }
    }
    // the view matrix includes the original horizontal pixel aspect
    if (src == &camera_state.view && video_view.width)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            matrix.m[0][j] *= 320.0f / (float)video_view.width;
        }
    }
    MatrixQuatf(&matrix, dst);
}

static float hd_scale(sint32 shift)
{
    return shift < 0 ? 1.0f / (float)(1u << ((0u - (uint32)shift) & 31)) : (float)(1u << (shift & 31));
}

static void hd_pose(HD_POSE *pose, const uint32 pos[3], const MATRIX *rotation, float scale)
{
    hd_rotation(rotation, &pose->rotation);
    for (uint32 i = 0; i < 3; ++i)
    {
        pose->position[i] = (float)(sint32)(pos[i] - camera_state.active->coords[i]);
    }
    pose->scale = scale;
}

sint32 hd_selected(void)
{
    return hd.active;
}

void hd_reseed(void)
{
    if (!hd.active)
        return;
    if (hd.ready)
        *hd.previous = *hd.current;
    hd_flares_reset(hd.flares);
}

sint32 hd_active(void)
{
    return hd.capturing;
}

void hd_begin_step(void)
{
    hd_collect_meshes();
    hd_clear_origin();
    hd.edge_vertices = 0;
    memset(hd.pending, 0, sizeof(*hd.pending));
    hd.capturing = 1;
    for (uint32 i = 0; i < LAYER_COUNT; ++i)
    {
        hd.commands[i].count = 0;
    }
}

void hd_cancel_step(void)
{
    hd.capturing = 0;
    hd.ready = 0;
    hd_flares_reset(hd.flares);
}

void hd_end_step(void)
{
    if (hd.edge_vertices)
        vid_mesh_commit_range(hd.edges, 0, hd.edge_vertices);
    HD_SCENE *s = hd.pending;
    if (s->star_vertices)
        vid_mesh_commit_range(hd.stars, 0, s->star_vertices);
    hd.pending = hd.previous;
    hd.previous = hd.current;
    hd.current = s;
    hd.capturing = 0;
    if (s->menu && !video_view.width)
        s->view.w = 1.0f;
    else
        hd_rotation(&camera_state.view, &s->view);
    s->stamp = ++hd.stamp;
    s->mode = camera_state.mode;
    s->lights = lighting;
    s->projection = video_view;
    if (s->menu)
    {
        s->projection.width = 640;
        s->projection.height = video_standard ? 512 : 480;
    }
    if (!hd.ready || s->preview != hd.previous->preview || s->mode != hd.previous->mode || s->menu != hd.previous->menu || s->loading != hd.previous->loading || s->projection.proj != hd.previous->projection.proj || s->projection.width != hd.previous->projection.width || s->projection.height != hd.previous->projection.height)
    {
        *hd.previous = *s;
        hd_flares_reset(hd.flares);
    }
    hd.ready = 1;
}

void hd_begin_menu(void)
{
    hd_begin_step();
    hd.pending->menu = 1;
}

static void hd_body_material(HD_BODY *body, uint32 flags)
{
    hd_light_colors(body->light);
    body->flags = flags;
}

void hd_capture_loading(const LOADING_MODEL *model)
{
    sint32 ship = model == &scene_loading.ship;
    HD_BODY *body = hd.pending->bodies + ship;
    hd.pending->loading = 1;
    body->mesh = hd_mesh_for_pass(&model->geometry, 0, ship);
    hd_body_material(body, mesh_draw_state.tex_semi_trans);
    body->ship = ship;
    body->color = model->render.color;
    hd_pose(&body->pose, model->pos.coords, &model->matrix, hd_scale((sint32)model->render.scale_shift));
}

void hd_capture_object(const GAME_OBJECT *obj)
{
    if (!hd.capturing || hd.pending->menu || obj->model_idx >= MODEL_CAPACITY)
        return;
    // procedural projectiles share slot zero with real models
    if (obj->draw.with_result == game_draw_laser_projectile)
        return;
    const MODEL_GEOMETRY *source = (obj->flags & 0x20) || obj->lod_distances ? &model_table.recs[obj->model_idx].mesh : obj->mesh;
    if ((uintptr)obj < (uintptr)object_pool.slots || (uintptr)obj >= (uintptr)(object_pool.slots + OBJECT_CAPACITY))
        return;
    HD_BODY *body = hd.pending->bodies + (obj - object_pool.slots);
    body->mesh = hd_mesh_for_pass(source, 0, obj == object_pool.player_view);
    uint32 flags = (obj->render.flags & 4 ? 1u : 0u) | (mesh_draw_state.next_semitransparency ? 2u : 0u);
    hd_body_material(body, source && source->faces ? mesh_draw_state.tex_semi_trans : flags);
    body->color = obj->render.color;
    body->generation = obj->generation;
    body->ship = obj == object_pool.player_view;
    hd_pose(&body->pose, obj->motion.coords, &obj->rot, hd_scale((sint32)obj->render.scale_shift));
    if (!(obj->render.flags & 8))
    {
        body->pose.rotation = (QUATF){.w = 1.0f};
    }
}

void hd_debris_edge(const GAME_OBJECT *object, uint32 face, uint32 extension, uint32 color)
{
    const MODEL_GEOMETRY *source = object->mesh;
    if (face >= source->face_count)
        return;
    const MOD_FACE *f = &source->faces[face];
    for (uint32 i = 0; i < 3; ++i)
    {
        if (f->vertex[i] >= source->vertex_count)
            return;
    }
    if (hd.edge_vertices + 6 > hd.edge_capacity)
    {
        uint32 capacity = hd.edge_capacity ? hd.edge_capacity * 2 : 384;
        VID_GEOMETRY *edges = vid_mesh_create(capacity);
        if (!edges)
            abort();
        if (hd.edge_vertices)
            memcpy(vid_mesh_data(edges), vid_mesh_data(hd.edges), hd.edge_vertices * sizeof(VID_VERTEX));
        vid_mesh_free(hd.edges);
        hd.edges = edges;
        hd.edge_capacity = capacity;
    }
    HD_BODY *body = hd.pending->bodies + (object - object_pool.slots);
    if (!body->edge_count)
        body->edge_first = hd.edge_vertices;
    body->edge_count += 6;
    const SVECTOR *pivot = source->vertices + f->vertex[2];
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    VID_VERTEX *v = vid_mesh_data(hd.edges) + hd.edge_vertices;
    hd.edge_vertices += 6;
    for (uint32 i = 0; i < 6; ++i)
    {
        uint32 index = order[i];
        const SVECTOR *p = source->vertices + f->vertex[index & 1];
        float factor = index < 2 ? (float)extension / 256.0f : 1.0f;
        v[i] = (VID_VERTEX){0};
        v[i].pos[0] = pivot->vx + (p->vx - pivot->vx) * factor;
        v[i].pos[1] = pivot->vy + (p->vy - pivot->vy) * factor;
        v[i].pos[2] = pivot->vz + (p->vz - pivot->vz) * factor;
        for (uint32 c = 0; c < 3; ++c)
        {
            v[i].color[c] = index < 2 ? 0 : (float)((color >> (8 * c)) & 255) / 255.0f;
        }
        v[i].color[3] = 1;
    }
}

void hd_preview(const MODEL_GEOMETRY *mesh, const MATRIX *rotation, const VECTOR *position, uint32 scale, uint32 color)
{
    HD_BODY *body = hd.pending->bodies;
    hd.pending->preview = 1;
    body->mesh = hd_mesh_for_pass(mesh, 0, 1);
    hd_body_material(body, mesh->faces ? mesh_draw_state.tex_semi_trans : mesh_draw_state.prim_flags >> 24);
    body->ship = 1;
    body->color = color;
    hd_rotation(rotation, &body->pose.rotation);
    body->pose.position[0] = (float)position->vx * 320.0f / (float)video_view.width;
    body->pose.position[1] = (float)position->vy;
    body->pose.position[2] = (float)position->vz;
    body->pose.scale = (float)scale / 4096.0f;
}

sint32 hd_menu_active(void)
{
    return hd.capturing && hd.pending->menu;
}

void hd_capture_effect(const EFFECT *effect)
{
    if (!hd.capturing)
        return;
    HD_BODY *body = hd.pending->bodies + OBJECT_CAPACITY + (effect - effect_pool.nodes);
    if (effect->model.detail_distances && effect->model.base_idx >= MODEL_CAPACITY)
        return;
    const MODEL_GEOMETRY *mesh = effect->model.detail_distances ? &model_table.recs[effect->model.base_idx].mesh : effect->model.mesh;
    body->mesh = hd_mesh(mesh);
    hd_body_material(body, 0);
    body->color = 0x808080;
    uint32 pos[] = {(uint32)effect->pos.vx, (uint32)effect->pos.vy, (uint32)effect->pos.vz};
    hd_pose(&body->pose, pos, &effect->model.rot, hd_scale((sint16)effect->scale));
}

void hd_reset_effect(const EFFECT *effect)
{
    if (hd.active)
    {
        uint32 index = (uint32)(effect - effect_pool.nodes);
        hd.current->bodies[OBJECT_CAPACITY + index].mesh = NULL;
        ++hd.shot_generation[index];
    }
}

void hd_reset_warp(uint32 slot)
{
    if (hd.active)
        hd.current->gates[slot].pose.scale = 0;
}

static void hd_warp_texture(HD_WARP *gate)
{
    gate->u = mesh_effect_tex[30].u;
    gate->v = mesh_effect_tex[30].v;
    gate->page = GetTPage(0, 1, mesh_effect_tex[30].page_x, mesh_effect_tex[30].page_y);
    gate->clut = GetClut(mesh_effect_tex[30].clut_x, mesh_effect_tex[30].clut_y);
}

void hd_capture_warp(uint32 slot, uint32 scale, uint32 red, uint32 blue)
{
    WARP_GRID *grid = &game_flight.warp[slot];
    HD_WARP *gate = &hd.pending->gates[slot];
    // departure gates reverse the second basis column, which a quaternion cannot encode
    gate->pose.scale = (float)scale * 0.25f;
    for (uint32 i = 0; i < 3; ++i)
    {
        gate->pose.position[i] = (float)(sint32)(grid->pos.coords[i] - camera_state.active->coords[i]);
        for (uint32 j = 0; j < 3; ++j)
        {
            gate->basis.m[i][j] = (float)grid->matrix.m[i][j] / 4096.0f;
        }
    }
    gate->phase = grid->phase;
    gate->red = (float)red;
    gate->blue = (float)blue;
    hd_warp_texture(gate);
    for (uint32 row = 0; row < 16; ++row)
    {
        for (uint32 column = 0; column < 16; ++column)
        {
            gate->heights[row][column] = (float)grid->vertices[row][column].vz;
        }
    }
}

void hd_enqueue(void *packet, RENDER_LAYER layer, sint32 depth)
{
    float z = -1.0f;
    if (depth > video_view.near_depth && video_view.near_depth > 0)
        z = 1.0f - 2.0f * (float)video_view.near_depth / (float)depth;
    HD_COMMANDS *list = hd.commands + layer;
    if (list->count == list->capacity)
    {
        list->capacity = list->capacity ? list->capacity * 2 : 128;
        HD_COMMAND *packets = realloc(list->packets, list->capacity * sizeof(*packets));
        if (!packets)
            abort();
        list->packets = packets;
    }
    list->packets[list->count++] = (HD_COMMAND){packet, hd.sun, z, hd.origin};
}

void hd_clear_origin(void)
{
    hd.origin = (HD_ORIGIN){0};
}

void hd_sun_origin(const SVECTOR *dir, sint32 x, sint32 y, float fraction)
{
    hd.origin = (HD_ORIGIN){
        {(float)dir->vx, (float)dir->vy, (float)dir->vz},
        (float)x, (float)y, fraction, 1
    };
}

void hd_target_origin(const GAME_OBJECT *obj, sint32 x, sint32 y)
{
    const uint32 *p = obj->motion.coords, *c = camera_state.active->coords;
    hd.origin = (HD_ORIGIN){
        {(float)(sint32)(p[0] - c[0]), (float)(sint32)(p[1] - c[1]), (float)(sint32)(p[2] - c[2])},
        (float)x, (float)y, 0, 1
    };
    hd.origin.slot = (uint32)(obj - object_pool.slots) + 1;
    hd.origin.generation = obj->generation;
}

float hd_project_point(const SVECTOR *p, float *screen)
{
    VECTORF v = {(float)p->vx, (float)p->vy, (float)p->vz}, q;
    MATRIXF view = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            view.m[i][j] = (float)camera_state.view.m[i][j] / 4096.0f;
        }
    }
    ApplyMatrixf(&view, &v, &q);
    if (q.vz < 1.0f)
        return 0.0f;
    float scale = (float)video_view.proj / q.vz;
    float x = video_view.geom_x + q.vx * scale, y = video_view.geom_y + q.vy * scale;
    if (x < -2048 || x > 2048 || y < -2048 || y > 2048)
        return 0.0f;
    screen[0] = x;
    screen[1] = y;
    return q.vz;
}

void hd_star(const SVECTOR *point, uint32 color, sint32 bright)
{
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    HD_SCENE *s = hd.pending;
    if (s->star_vertices + 6 > STAR_VERTICES)
        abort();
    VID_VERTEX *v = vid_mesh_data(hd.stars) + s->star_vertices;
    for (uint32 i = 0; i < 6; ++i)
    {
        uint32 corner = order[i];
        v[i] = (VID_VERTEX){
            {(float)point->vx, (float)point->vy, (float)point->vz, 1},
            {(corner & 1) ? 1.0f : -1.0f, (corner & 2) ? 1.0f : -1.0f},
            {(color & 255) / 255.0f, ((color >> 8) & 255) / 255.0f, ((color >> 16) & 255) / 255.0f, bright ? 1.55f : 0.92f}
        };
    }
    s->star_vertices += 6;
}

void hd_screen_points(RENDER_LAYER layer, const float *points)
{
    HD_COMMANDS *list = hd.commands + layer;
    HD_COMMAND *command = list->packets + list->count - 1;
    command->precise = 1;
    memcpy(command->points, points, sizeof(command->points));
}

HD_POINT hd_project_xyz(float x, float y, float z)
{
    MATRIX m;
    sint32 ox, oy;
    ReadRotMatrix(&m);
    ReadGeomOffset(&ox, &oy);
    float q[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        q[i] = m.t[i] + (m.m[i][0] * x + m.m[i][1] * y + m.m[i][2] * z) / 4096.0f;
    }
    if (q[2] <= 0)
        return (HD_POINT){0, 0, -1};
    float scale = (float)ReadGeomScreen() / q[2];
    return (HD_POINT){ox + q[0] * scale, oy + q[1] * scale, q[2]};
}

HD_POINT hd_project_vector(const SVECTOR *v)
{
    return hd_project_xyz((float)v->vx, (float)v->vy, (float)v->vz);
}

HD_POINT hd_offset(HD_POINT p, float x, float y)
{
    return (HD_POINT){p.x + x, p.y + y, p.z};
}

void hd_polygon(RENDER_LAYER layer, HD_POINT a, HD_POINT b, HD_POINT c, HD_POINT d)
{
    if (a.z < 0 || b.z < 0 || c.z < 0 || d.z < 0)
    {
        --hd.commands[layer].count;
        return;
    }
    const float points[] = {a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y};
    hd_screen_points(layer, points);
}

// move only the depth test towards the viewer, keeping nearby occluders
sint32 hd_flash_depth(float z, float advance)
{
    if (advance > z * 0.25f)
        advance = z * 0.25f;
    return z > 0 ? (sint32)(z - advance) : 0;
}

void hd_burst(HD_POINT center, float radius, uint32 color, sint32 ring)
{
    if (center.z <= 0 || radius <= 0)
        return;
    if (radius > 360)
        radius = 360;
    float advance = 128.0f + radius * center.z / (float)(video_view.proj > 0 ? video_view.proj : 1);
    hd_enqueue(NULL, LAYER_EFFECT, hd_flash_depth(center.z, advance));
    HD_COMMANDS *list = hd.commands + LAYER_EFFECT;
    HD_COMMAND *cmd = list->packets + list->count - 1;
    cmd->burst.x = center.x;
    cmd->burst.y = center.y;
    cmd->burst.radius = radius;
    cmd->burst.color = color;
    cmd->burst.ring = ring;
}

void hd_sprite(HD_POINT center, float rx, float ry)
{
    hd_polygon(LAYER_EFFECT, hd_offset(center, -rx, -ry), hd_offset(center, rx, -ry), hd_offset(center, -rx, ry), hd_offset(center, rx, ry));
}

static void hd_project_overlay(const MATRIXF *view, float phase)
{
    if (!hd.anchor_count)
        return;
    VID_VERTEX16 *vertices = vid_mesh_data_16(hd.overlay);
    const VIDEO_VIEW *p = &hd.current->projection;
    for (uint32 i = 0; i < hd.anchor_count; ++i)
    {
        const HD_ANCHOR *a = hd.anchors + i;
        const HD_ORIGIN *o = &a->origin;
        VECTORF q;
        VECTORF dir = o->direction;
        if (o->slot && o->slot <= OBJECT_CAPACITY)
        {
            const HD_BODY *prev = hd.previous->bodies + o->slot - 1;
            const HD_BODY *cur = hd.current->bodies + o->slot - 1;
            if (prev->mesh && cur->mesh && prev->generation == o->generation && cur->generation == o->generation)
            {
                dir.vx += (prev->pose.position[0] - cur->pose.position[0]) * (1 - phase);
                dir.vy += (prev->pose.position[1] - cur->pose.position[1]) * (1 - phase);
                dir.vz += (prev->pose.position[2] - cur->pose.position[2]) * (1 - phase);
            }
        }
        ApplyMatrixf(view, &dir, &q);
        float x = -65536.0f, y = -65536.0f;
        if (q.vz > 0.001f)
        {
            float scale = (1.0f - o->fraction) * p->proj / q.vz;
            x = (float)p->geom_x + q.vx * scale * ((float)p->width / 320.0f) - o->x;
            y = (float)p->geom_y + q.vy * scale - o->y;
        }
        for (uint32 j = 0; j < a->count; ++j)
        {
            VID_VERTEX16 *v = vertices + a->first + j;
            v->extra[0] = x + a->offset[j][0];
            v->extra[1] = y + a->offset[j][1];
        }
    }
    vid_mesh_commit_range(hd.overlay, 0, hd.vertices);
}

static VID_VERTEX16 *hd_screen_batch(uint32 count, uint32 blend, uint32 split)
{
    if (hd.vertices + count > hd.capacity)
    {
        uint32 capacity = hd.capacity ? hd.capacity * 2 : 8192;
        VID_GEOMETRY *next = vid_mesh_create_16(capacity);
        HD_BATCH *batch = realloc(hd.batch, sizeof(*batch) * capacity);
        if (!next || !batch)
            abort();
        if (hd.vertices)
            memcpy(vid_mesh_data_16(next), vid_mesh_data_16(hd.overlay), hd.vertices * sizeof(VID_VERTEX16));
        vid_mesh_free(hd.overlay);
        hd.overlay = next;
        hd.capacity = capacity;
        hd.batch = batch;
    }
    if (!hd.batches || split || hd.batch[hd.batches - 1].split || hd.batch[hd.batches - 1].blend != blend)
        hd.batch[hd.batches++] = (HD_BATCH){hd.vertices, 0, blend, split};
    hd.batch[hd.batches - 1].count += count;
    return vid_mesh_data_16(hd.overlay) + hd.vertices;
}

static void hd_burst_quad(const HD_COMMAND *cmd, float rx, float ry)
{
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    VID_VERTEX16 *v = hd_screen_batch(6, SCREEN_BLENDS + 2, 0);
    for (uint32 i = 0; i < 6; ++i)
    {
        sint16 x = (order[i] & 1) ? 1 : -1, y = (order[i] & 2) ? 1 : -1;
        v[i] = (VID_VERTEX16){0};
        v[i].uv[0] = x;
        v[i].uv[1] = y;
        v[i].extra[0] = cmd->burst.x + x * rx;
        v[i].extra[1] = cmd->burst.y + y * ry;
        v[i].extra[2] = cmd->depth;
        v[i].extra[3] = cmd->burst.ring ? -2.0f : -1.0f;
        hd_color(v + i, cmd->burst.color);
    }
    hd.vertices += 6;
}

static void hd_observe(void *context, const GpuDrawPrimitive *draw)
{
    if (!draw || draw->count < 2 || draw->count > 4)
        return;
    uint32 count = draw->count == 3 ? 3 : 6;
    uint32 layer = hd.layer <= LAYER_BACKGROUND ? 0 : hd.layer == LAYER_EFFECT ? SCREEN_BLENDS : 2 * SCREEN_BLENDS;
    uint32 blend = layer + ((draw->flags & GPU_DRAW_BLEND) ? 1 + ((draw->page >> 5) & 3) : 0);
    // keep opaque texels in primitive order when the blend equation cannot overwrite
    uint32 split = (draw->flags & GPU_DRAW_TEXTURE) && blend - layer > 1;
    VID_VERTEX16 *v = hd_screen_batch(count, blend, split);
    if (hd.command->origin.active)
    {
        if (hd.anchor_count == hd.anchor_capacity)
        {
            hd.anchor_capacity = hd.anchor_capacity ? hd.anchor_capacity * 2 : 256;
            hd.anchors = realloc(hd.anchors, hd.anchor_capacity * sizeof(*hd.anchors));
            if (!hd.anchors)
                abort();
        }
        hd.anchors[hd.anchor_count++] = (HD_ANCHOR){hd.command->origin, hd.vertices, count};
    }
    sint32 fill = draw->count == 4 && !(draw->flags & GPU_DRAW_TEXTURE) && draw->vertex[0].x <= hd.x && draw->vertex[0].y <= hd.y && draw->vertex[3].x - hd.x >= (sint32)video_view.width && draw->vertex[3].y - hd.y >= (sint32)video_view.height;
    hd.vertices += count;
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 j = order[i];
        const GpuDrawVertex *p = draw->vertex + (draw->count == 2 ? j & 1 : j);
        sint32 x = p->x - hd.x, y = p->y - hd.y;
        if (draw->count == 2 && j >= 2)
        {
            if (abs(draw->vertex[1].x - draw->vertex[0].x) > abs(draw->vertex[1].y - draw->vertex[0].y))
                ++y;
            else
                ++x;
        }
        v[i] = (VID_VERTEX16){0};
        v[i].pos[0] = (sint16)x;
        v[i].pos[1] = (sint16)y;
        if (hd.command->precise)
        {
            uint32 k = draw->count == 2 ? j & 1 : j;
            v[i].extra[0] = hd.command->points[2 * k] - (float)(p->x - hd.x);
            v[i].extra[1] = hd.command->points[2 * k + 1] - (float)(p->y - hd.y);
        }
        if (hd.command->origin.active)
            memcpy(hd.anchors[hd.anchor_count - 1].offset[i], v[i].extra, 2 * sizeof(float));
        v[i].extra[2] = hd.effect_depth;
        v[i].extra[3] = fill ? 1.0f : 0.0f;
        v[i].uv[0] = (sint16)p->u;
        v[i].uv[1] = (sint16)p->v;
        v[i].tex[0] = draw->page;
        v[i].tex[1] = draw->clut;
        v[i].tex[2] = (uint16)(draw->flags | (((draw->texture_window >> 15) & 31) << 8) | (hd.sun << 13));
        v[i].tex[3] = (uint16)draw->texture_window;
        hd_color(v + i, ((p->rgb & 255) << 16) | (p->rgb & 0xff00) | ((p->rgb >> 16) & 255));
    }
}

void hd_submit_screen(const DRAWENV *draw)
{
    hd.anchor_count = hd.vertices = hd.batches = 0;
    hd.x = draw->clip.x;
    hd.y = draw->clip.y;
    gpu_set_draw_observer(hd_observe, NULL);
    for (uint32 i = 0; i < LAYER_COUNT; ++i)
    {
        hd.layer = (RENDER_LAYER)i;
        HD_COMMANDS *list = hd.commands + i;
        for (uint32 j = list->count; j > 0; --j)
        {
            hd.command = list->packets + j - 1;
            hd.sun = list->packets[j - 1].sun;
            hd.effect_depth = list->packets[j - 1].depth;
            uint32 *packet = list->packets[j - 1].packet;
            if (!packet)
            {
                float r = hd.command->burst.radius;
                if (hd.command->burst.ring)
                    hd_burst_quad(hd.command, r * 1.125f, r * 0.5625f);
                else
                {
                    hd_burst_quad(hd.command, r * 1.5f, r * 0.75f);
                    hd_burst_quad(hd.command, r * 2, r * 0.5f);
                }
                continue;
            }
            DrawPrimNative(packet, (1 + (*packet >> 24)) * sizeof(uint32));
        }
    }
    hd.sun = 0;
    gpu_set_draw_observer(NULL, NULL);
    if (hd.vertices && !hd.anchor_count)
        vid_mesh_commit_range(hd.overlay, 0, hd.vertices);
}

static void hd_layer(uint32 layer)
{
    float uniforms[4] = {2.0f / (float)hd.current->projection.width, -2.0f / (float)hd.current->projection.height, 0, hd.aspect};
    vid_uniforms(uniforms, 1);
    for (uint32 i = 0; i < hd.batches; ++i)
    {
        HD_BATCH *batch = hd.batch + i;
        if (batch->blend / SCREEN_BLENDS != layer)
            continue;
        if (batch->split)
        {
            uniforms[2] = -1.0f;
            vid_uniforms(uniforms, 1);
            vid_pass(hd.screen[0]);
            vid_submit(hd.overlay, NULL, batch->first, batch->count);
            uniforms[2] = 1.0f;
            vid_uniforms(uniforms, 1);
        }
        else if (uniforms[2] != 0.0f)
        {
            uniforms[2] = 0.0f;
            vid_uniforms(uniforms, 1);
        }
        vid_pass(hd.screen[batch->blend % SCREEN_BLENDS]);
        vid_submit(hd.overlay, NULL, batch->first, batch->count);
    }
}

static float hd_mix(float a, float b, float phase)
{
    return a + (b - a) * phase;
}

static void hd_transform(float u[][4], const MATRIXF *view, const HD_POSE *a, const HD_POSE *b, float phase, const MATRIXF *rotation)
{
    MATRIXF model_view = {0};
    MulMatrix0f(view, rotation, &model_view);
    float scale = hd_mix(a->scale, b->scale, phase);
    for (uint32 i = 0; i < 3; ++i)
    {
        u[i][3] = 0;
        for (uint32 j = 0; j < 3; ++j)
        {
            u[i][j] = model_view.m[i][j] * scale;
            u[i][3] += view->m[i][j] * hd_mix(a->position[j], b->position[j], phase);
        }
    }
    const VIDEO_VIEW *p = &hd.current->projection;
    u[3][0] = hd.aspect * 2.0f * (float)p->proj / 320.0f;
    u[3][1] = -2.0f * (float)p->proj / (float)p->height;
    u[3][2] = hd.aspect * (2.0f * (float)p->geom_x / (float)p->width - 1.0f);
    u[3][3] = 1.0f - 2.0f * (float)p->geom_y / (float)p->height;
}

static void hd_shadow_basis(float u[16][4], const HD_MESH *mesh, uint32 layer)
{
    if (!mesh->shadow_points || !mesh->vertices)
        return;
    VECTORF dir = {u[4][0], u[4][1], u[4][2]};
    if (dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz < 0.0001f)
        return;
    VECTORF axis = {0, 1, 0}, right, up;
    NormalizeVectorf(&dir, &dir);
    if (fabsf(dir.vy) > 0.95f)
        axis = (VECTORF){1, 0, 0};
    OuterProductf(&axis, &dir, &right);
    NormalizeVectorf(&right, &right);
    OuterProductf(&dir, &right, &up);

    const VECTORF basis[] = {
        right, up, {-dir.vx, -dir.vy, -dir.vz}
    };
    for (uint32 i = 0; i < 3; ++i)
    {
        // fit each light-space axis separately, leaving three texels for the filter
        float lo = 1e10f, hi = -1e10f;
        // keep the full receiver resolution and extend only the depth interval
        uint32 count = mesh->vertices;
        if (i == 2 && layer == 1 && dir.vz < 0 && mesh->bulkhead)
            count += 4;
        for (uint32 k = 0; k < count; ++k)
        {
            const SVECTOR *p = mesh->shadow_points + k;
            float d = basis[i].vx * p->vx + basis[i].vy * p->vy + basis[i].vz * p->vz;
            if (d < lo)
                lo = d;
            if (d > hi)
                hi = d;
        }
        float extent = hi - lo;
        if (extent < 1.0f)
            extent = 1.0f;
        float scale = 2.0f * (1.0f - 6.0f / SHADOW_SIZE) / extent;
        u[12 + i][0] = basis[i].vx * scale;
        u[12 + i][1] = basis[i].vy * scale;
        u[12 + i][2] = basis[i].vz * scale;
        u[12 + i][3] = -0.5f * (lo + hi) * scale;
    }
    u[15][2] = (float)(layer + 1);
    u[15][3] = 1.0f / SHADOW_SIZE;
}

static void hd_body(float u[16][4], const MATRIXF *view, uint32 index, float phase)
{
    const HD_BODY *b = &hd.current->bodies[index], *a = &hd.previous->bodies[index];
    if (a->mesh != b->mesh || a->generation != b->generation)
        a = b;
    MATRIXF rotation = {0};
    QUATF q;
    SlerpQuatf(&a->pose.rotation, &b->pose.rotation, phase, &q);
    QuatMatrixf(&q, &rotation);
    hd_transform(u, view, &a->pose, &b->pose, phase, &rotation);
    if (hd.current->preview)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            u[j][3] = hd_mix(a->pose.position[j], b->pose.position[j], phase);
        }
    }
    const LIGHTING *light = &hd.current->lights;
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            for (uint32 k = 0; k < 3; ++k)
            {
                u[4 + i][j] += (float)light->dir_matrix.m[i][k] * (1.0f / 4096.0f) * rotation.m[k][j];
            }
            u[7 + i][j] = b->light[i][j];
        }
        u[10][i] = b->light[3][i];
        u[11][i] = (float)((b->color >> (8 * i)) & 255);
    }
    u[4][3] = (float)b->flags;
    u[15][1] = hd.current->projection.near_depth > 0 ? (float)hd.current->projection.near_depth : 1.0f;
    if (b->ship)
        hd_shadow_basis(u, b->mesh, 0);
}

enum
{
    BAND_SECTORS = 128,
    BAND_VERTICES = BAND_SECTORS * 4 * 6
};

// use the same local planes as the original gradient strips and radar quadrants
static VID_GEOMETRY *hd_bands(const float radius[5], const uint32 colors[5], uint32 planes)
{
    VID_GEOMETRY *mesh = vid_mesh_create(planes * BAND_VERTICES);
    if (!mesh)
        abort();
    VID_VERTEX *v = vid_mesh_data(mesh);
    static const uint32 axes[3][2] = {
        {0, 2},
        {1, 2},
        {0, 1},
    };
    static const uint32 order[] = {0, 1, 2, 2, 1, 3};
    for (uint32 plane = 0; plane < planes; ++plane)
    {
        for (uint32 sector = 0; sector < BAND_SECTORS; ++sector)
        {
            for (uint32 band = 0; band < 4; ++band)
            {
                for (uint32 j = 0; j < 6; ++j, ++v)
                {
                    uint32 b = band + (order[j] >> 1);
                    float angle = (float)((sector + (order[j] & 1)) % BAND_SECTORS) * (4096.0f * RAD12 / BAND_SECTORS);
                    *v = (VID_VERTEX){0};
                    v->pos[axes[plane][0]] = radius[b] * sinf(angle);
                    v->pos[axes[plane][1]] = -radius[b] * cosf(angle);
                    for (uint32 k = 0; k < 3; ++k)
                    {
                        v->color[k] = (float)((colors[b] >> (8 * k)) & 255) / 255.0f;
                    }
                    v->color[3] = 1;
                }
            }
        }
    }
    vid_mesh_commit(mesh);
    vid_mesh_static(mesh);
    return mesh;
}

void hd_planet_ring(const GAME_OBJECT *object, uint32 variant)
{
    static const float radius[] = {3000, 3500, 4200, 4500, 5400};
    if (variant >= SKY_VARIANTS)
        abort();
    HD_BODY *body = hd.pending->bodies + (object - object_pool.slots);
    const POLY_G4 *strip = sky_mesh.packets[frame_number & 1][variant];
    uint32 colors[5] = {0};
    for (uint32 i = 1; i < 4; ++i)
    {
        colors[i] = strip[32 * i].p[0].rgbc.rgbc & 0xffffff;
    }
    if (!hd.rings[variant] || memcmp(hd.palette[variant], colors, sizeof(colors)))
    {
        vid_mesh_free(hd.rings[variant]);
        hd.rings[variant] = hd_bands(radius, colors, 1);
        memcpy(hd.palette[variant], colors, sizeof(colors));
    }
    body->ring = variant + 1;
}

static void hd_draw_rings(const MATRIXF *view, float phase)
{
    for (uint32 i = 0; i < OBJECT_CAPACITY; ++i)
    {
        const HD_BODY *b = hd.current->bodies + i;
        if (!b->ring || !b->mesh)
            continue;
        float u[16][4] = {0};
        hd_body(u, view, i, phase);
        float near_plane = u[15][1];
        memset(u[4], 0, sizeof(u[4]));
        u[4][2] = near_plane;
        vid_uniforms(u[0], 5);
        vid_pass(hd.trail_pass);
        vid_submit(hd.rings[b->ring - 1], NULL, 0, BAND_VERTICES);
    }
}

void hd_radar(void)
{
    static const float radius[] = {0, 325, 435, 487, 500};
    static const uint32 colors[] = {0x020000, 0x0b0001, 0x430002, 0x56004c, 0};
    if (!hd.radar)
        hd.radar = hd_bands(radius, colors, 3);
    HD_SCENE *s = hd.pending;
    MATRIXF player = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            player.m[i][j] = (float)object_pool.player->rot.m[i][j] / 4096.0f;
        }
    }
    MulMatrix0f(&hd.instrument, &player, &s->radar);
    for (uint32 i = 0; i < 3; ++i)
    {
        s->radar.t[i] = hd.instrument.m[i][1] * 900.0f + hd.instrument.m[i][2] * 2800.0f;
    }
    s->radar_center[0] = (float)video_view.geom_x;
    s->radar_center[1] = (float)video_view.geom_y;
    s->radar_proj = (float)ReadGeomScreen();
}

uint32 hd_radar_point(float x, float y, float z, float *screen)
{
    const HD_SCENE *s = hd.pending;
    VECTORF p = {x, y, z}, q;
    ApplyMatrixf(&s->radar, &p, &q);
    float scale = s->radar_proj / (q.vz + s->radar.t[2]);
    screen[0] = s->radar_center[0] + (q.vx + s->radar.t[0]) * scale;
    screen[1] = s->radar_center[1] + (q.vy + s->radar.t[1]) * scale;
    const sint16 *forward = object_pool.player->rot.m[2];
    return x * forward[0] + y * forward[1] + z * forward[2] >= 0;
}

static void hd_draw_radar(void)
{
    const HD_SCENE *s = hd.current;
    if (!s->radar_proj)
        return;
    float u[5][4] = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(u[i], s->radar.m[i], 3 * sizeof(float));
        u[i][3] = s->radar.t[i];
    }
    float x = 2.0f / s->projection.width, y = -2.0f / s->projection.height;
    u[3][0] = hd.aspect * x * s->radar_proj;
    u[3][1] = y * s->radar_proj;
    u[3][2] = hd.aspect * (x * s->radar_center[0] - 1);
    u[3][3] = y * s->radar_center[1] + 1;
    u[4][2] = 1;
    vid_uniforms(u[0], 5);
    vid_pass(hd.additive_overlay);
    vid_submit(hd.radar, NULL, 0, 3 * BAND_VERTICES);
}

void hd_capture_sky(void)
{
    if (!hd.sky)
    {
        hd.sky = vid_mesh_create(1024);
        hd.sky_indices = vid_index_create(31 * 32 * 6);
        if (!hd.sky || !hd.sky_indices)
            abort();
        VID_VERTEX *v = vid_mesh_data(hd.sky);
        uint32 *indices = vid_index_data(hd.sky_indices);
        for (uint32 i = 0; i < 1024; ++i)
        {
            SVECTOR p = sky_mesh.environment[i];
            uint32 color = sky_mesh.colors[i];
            v[i] = (VID_VERTEX){
                {(float)p.vx, (float)p.vy, (float)p.vz, 1},
                {0, 0},
                {(float)(color & 255) / 255.0f, (float)((color >> 8) & 255) / 255.0f, (float)((color >> 16) & 255) / 255.0f, 1}
            };
            if (i < 31 * 32)
            {
                uint32 right = (i & ~31u) | ((i + 1) & 31);
                uint32 quad[] = {i, right, i + 32, i + 32, right, right + 32};
                memcpy(indices + 6 * i, quad, sizeof(quad));
            }
        }
        vid_mesh_commit(hd.sky);
        vid_mesh_static(hd.sky);
        vid_index_commit(hd.sky_indices, 31 * 32 * 6);
        vid_index_static(hd.sky_indices);
    }
    hd.pending->sky_indices = (radial_mesh_active ? 23 : 31) * 32 * 6;
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            hd.pending->sky.m[i][j] = (float)sky_mesh.environment_matrix.m[i][j] / 4096.0f;
        }
    }
}

void hd_trail_reset(uint32 slot)
{
    if (hd.active)
        hd.current->trails[slot].active = 0;
}

void hd_trail_point(uint32 slot, uint32 head, uint32 channel, uint32 index, uint32 x, uint32 y, uint32 z, uint32 brightness, uint32 angle, sint32 active)
{
    HD_TRAIL *trail = hd.pending->trails + slot;
    trail->head = head;
    trail->active = 1;
    trail->channel = channel;
    HD_TRAIL_POINT *p = trail->points + index;
    p->active = active;
    p->position[0] = (float)(sint32)(x - camera_state.active->coords[0]);
    p->position[1] = (float)(sint32)(y - camera_state.active->coords[1]);
    p->position[2] = (float)(sint32)(z - camera_state.active->coords[2]);
    p->brightness = (float)brightness / 255.0f;
    p->angle = (float)(angle & 4095) * RAD12;
}

static void hd_prepare_trails(float phase)
{
    hd.trail_vertices = 0;
    VID_VERTEX *v = vid_mesh_data(hd.trails);
    for (uint32 slot = 0; slot < TRAIL_COUNT; ++slot)
    {
        const HD_TRAIL *b = hd.current->trails + slot, *a = hd.previous->trails + slot;
        if (!a->active && !b->active)
            continue;
        float fade = b->active ? 1.0f : 1.0f - phase;
        if (!b->active)
            b = a;
        if (!a->active)
            a = b;
        // match samples by age so the tail ends at the next surviving point
        for (uint32 age = 1; age < TRAIL_SAMPLES - 1; ++age)
        {
            uint32 bi = (b->head + TRAIL_SAMPLES - 1 - age) % TRAIL_SAMPLES;
            uint32 ai = (a->head + TRAIL_SAMPLES - 1 - age) % TRAIL_SAMPLES;
            if (!b->points[bi].active)
                continue;
            const HD_TRAIL_POINT *start = b->points + bi;
            const HD_TRAIL_POINT *previous = a->points + ai;
            if (!previous->active)
                previous = a->points + (a->head + TRAIL_SAMPLES - 1) % TRAIL_SAMPLES;
            float delta = start->angle - previous->angle;
            if (delta > 2048.0f * RAD12)
                delta -= 4096.0f * RAD12;
            if (delta < -2048.0f * RAD12)
                delta += 4096.0f * RAD12;
            float base_angle = previous->angle + phase * delta;
            for (uint32 pass = 0; pass < 8; ++pass)
            {
                static const uint32 order[] = {0, 1, 2, 2, 1, 3};
                for (uint32 j = 0; j < 6; ++j)
                {
                    uint32 end = order[j] >> 1;
                    const HD_TRAIL_POINT *q = b->points + (bi + end) % TRAIL_SAMPLES;
                    const HD_TRAIL_POINT *p = a->points + (ai + end) % TRAIL_SAMPLES;
                    if (!a->points[ai].active)
                        p = a->points + (a->head + TRAIL_SAMPLES - 1) % TRAIL_SAMPLES;
                    VID_VERTEX *vertex = v + hd.trail_vertices++;
                    *vertex = (VID_VERTEX){0};
                    // the end angle advances within the segment even when its index wraps
                    float angle = base_angle + (float)end * 204.0f * RAD12;
                    vertex->uv[0] = pass < 4 ? angle + 1024.0f * RAD12 : -angle;
                    sint32 side = (order[j] & 1) == (pass & 1);
                    float radius = (pass & 2) ? 128000.0f : 16000.0f;
                    vertex->uv[1] = side ? ((pass & 1) ? -radius : radius) : 0;
                    for (uint32 k = 0; k < 3; ++k)
                    {
                        vertex->pos[k] = hd_mix(p->position[k], q->position[k], phase);
                        if (!side && (!(pass & 2) || k == b->channel))
                        {
                            float intensity = !(pass & 2) && k != 0 ? hd_mix(previous->brightness, start->brightness, phase) : hd_mix(p->brightness, q->brightness, phase);
                            vertex->color[k] = intensity * fade;
                        }
                    }
                    vertex->color[3] = 1;
                }
            }
        }
    }
    if (hd.trail_vertices)
        vid_mesh_commit_range(hd.trails, 0, hd.trail_vertices);
}

void hd_capture_tractor(const VECTOR *points, sint32 amplitude, const GAME_OBJECT *owner, const GAME_OBJECT *target)
{
    HD_SCENE *s = hd.pending;
    if (s->tractor_count >= OBJECT_CAPACITY * 2)
        abort();
    HD_TRACTOR *beam = s->tractors + s->tractor_count++;
    beam->owner = (uint32)(owner - object_pool.slots);
    beam->target = (uint32)(target - object_pool.slots);
    beam->owner_generation = owner->generation;
    beam->target_generation = target->generation;
    float phase = (float)(frame_number & 63) * (64.0f * RAD12);
    float x = sinf(phase), y = cosf(phase * 2), z = sinf(phase * 4);
    float wave[2][3] = {
        {x,  -y, -z},
        {-z, y,  x },
    };
    const uint32 *camera = camera_state.active->coords;
    uint32 start[] = {(uint32)points[0].vx, (uint32)points[0].vy, (uint32)points[0].vz};
    uint32 end[] = {(uint32)points[3].vx, (uint32)points[3].vy, (uint32)points[3].vz};
    for (uint32 j = 0; j < 3; ++j)
    {
        float a = (float)(sint32)(start[j] - camera[j]);
        float b = (float)(sint32)(end[j] - camera[j]);
        beam->control[0][j] = a;
        beam->control[3][j] = b;
        for (uint32 i = 0; i < 2; ++i)
        {
            beam->control[i + 1][j] = hd_mix(a, b, (i + 1) * (20.0f / 64.0f)) + wave[i][j] * (float)amplitude * 0.25f;
        }
    }
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        for (uint32 i = 0; i < 15; ++i)
        {
            beam->colors[pass][i] = curve_tables.colors[pass][(game_flight.targeting.link_phase + i) & 15];
        }
    }
}

static void hd_prepare_beams(const MATRIXF *view, float phase)
{
    hd.beam_vertices = 0;
    uint32 count = hd.current->tractor_count;
    if (!count)
        return;
    if (count > hd.beam_capacity)
    {
        vid_mesh_free(hd.beams);
        hd.beam_capacity = count;
        hd.beams = vid_mesh_create(count * 15 * 5 * 6);
        if (!hd.beams)
            abort();
    }
    VID_VERTEX *vertices = vid_mesh_data(hd.beams);
    for (uint32 i = 0; i < count; ++i)
    {
        const HD_TRACTOR *b = hd.current->tractors + i, *a = b;
        for (uint32 j = 0; j < hd.previous->tractor_count; ++j)
        {
            const HD_TRACTOR *p = hd.previous->tractors + j;
            if (p->owner == b->owner && p->target == b->target && p->owner_generation == b->owner_generation && p->target_generation == b->target_generation)
            {
                a = p;
                break;
            }
        }
        float points[16][3] = {0};
        VECTORF camera[16];
        for (uint32 j = 0; j < 16; ++j)
        {
            float t = (float)j / 15.0f, r = 1.0f - t;
            float w[] = {r * r * r, 3.0f * r * r * t, 3.0f * r * t * t, t * t * t};
            for (uint32 k = 0; k < 4; ++k)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    points[j][axis] += w[k] * hd_mix(a->control[k][axis], b->control[k][axis], phase);
                }
            }
            VECTORF point = {points[j][0], points[j][1], points[j][2]};
            ApplyMatrixf(view, &point, camera + j);
        }
        for (uint32 j = 0; j < 15; ++j)
        {
            VECTORF p = camera[j], q = camera[j + 1];
            float dx = (q.vx * p.vz - p.vx * q.vz) * (float)hd.current->projection.width / 320.0f;
            float dy = q.vy * p.vz - p.vy * q.vz;
            float len = sqrtf(dx * dx + dy * dy);
            if (len <= 0.0f)
                continue;
            for (uint32 line = 0; line < 5; ++line)
            {
                static const float offsets[5][2] = {
                    {0,  0 },
                    {-1, 0 },
                    {1,  0 },
                    {0,  -1},
                    {0,  1 },
                };
                static const uint32 order[] = {0, 1, 2, 2, 1, 3};
                uint32 color = b->colors[line != 0][j];
                for (uint32 k = 0; k < 6; ++k)
                {
                    VID_VERTEX *v = vertices + hd.beam_vertices++;
                    *v = (VID_VERTEX){0};
                    memcpy(v->pos, points[j + (order[k] >> 1)], 3 * sizeof(float));
                    float side = (order[k] & 1) ? 0.5f : -0.5f;
                    v->uv[0] = offsets[line][0] - side * dy / len;
                    v->uv[1] = offsets[line][1] + side * dx / len;
                    for (uint32 c = 0; c < 3; ++c)
                    {
                        v->color[c] = (float)((color >> (c * 8)) & 255) / 255.0f;
                    }
                    v->color[3] = 1;
                }
            }
        }
    }
    if (hd.beam_vertices)
        vid_mesh_commit_range(hd.beams, 0, hd.beam_vertices);
}

void hd_shot(const EFFECT *effect, uint32 inner, uint32 outer, uint32 shift)
{
    uint32 index = (uint32)(effect - effect_pool.nodes);
    HD_SHOT *shot = hd.pending->shots + index;
    const uint32 *eye = camera_state.active->coords;
    const sint32 p[] = {effect->pos.vx, effect->pos.vy, effect->pos.vz};
    for (uint32 i = 0; i < 3; ++i)
    {
        shot->ends[0][i] = (float)(sint32)((uint32)p[i] - eye[i]);
        shot->ends[1][i] = shot->ends[0][i] + (float)(sint32)effect->streak.coords[i];
    }
    shot->scale = 8.0f / (float)(1u << (effect->scale & 31));
    shot->inner = shift <= 3 ? inner : 0;
    shot->outer = outer;
    shot->generation = hd.shot_generation[index];
}

static void hd_prepare_shots(const MATRIXF *view, float phase)
{
    hd.shot_vertices = 0;
    float near_plane = (float)hd.current->projection.near_depth;
    if (near_plane < 1)
        near_plane = 1;
    for (uint32 index = 0; index < EFFECT_CAPACITY; ++index)
    {
        const HD_SHOT *b = hd.current->shots + index, *a = hd.previous->shots + index;
        if (!b->scale)
            continue;
        if (!a->scale || a->generation != b->generation)
            a = b;
        VECTORF p[2];
        for (uint32 end = 0; end < 2; ++end)
        {
            float v[3];
            for (uint32 j = 0; j < 3; ++j)
            {
                v[j] = hd_mix(a->ends[end][j], b->ends[end][j], phase);
            }
            VECTORF relative = {v[0], v[1], v[2]};
            ApplyMatrixf(view, &relative, p + end);
        }
        if (p[0].vz < near_plane && p[1].vz < near_plane)
            continue;
        if (p[0].vz < near_plane || p[1].vz < near_plane)
        {
            VECTORF *start = p + (p[1].vz < near_plane), *end = p + (p[0].vz < near_plane);
            float t = (near_plane - start->vz) / (end->vz - start->vz);
            start->vx = hd_mix(start->vx, end->vx, t);
            start->vy = hd_mix(start->vy, end->vy, t);
            start->vz = near_plane;
        }
        float dx = (p[1].vx / p[1].vz - p[0].vx / p[0].vz) * hd.current->projection.width / 320.0f;
        float dy = p[1].vy / p[1].vz - p[0].vy / p[0].vz;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.000001f)
        {
            dx /= len;
            dy /= len;
        }
        else
        {
            dx = 1;
            dy = 0;
        }
        // two fading sides, four end triangles and a narrower core
        static const uint32 order[] = {0, 1, 2, 2, 1, 3, 0, 1, 4, 4, 1, 5, 0, 2, 6, 0, 4, 6, 1, 3, 7, 1, 5, 7};
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            uint32 color = pass ? b->inner : b->outer;
            if (!color)
                continue;
            for (uint32 j = 0; j < (pass ? 12u : 24u); ++j)
            {
                uint32 corner = order[j];
                const VECTORF *q = p + (corner & 1);
                float size = 128000.0f * b->scale / q->vz;
                if (pass)
                    size = size < 4 ? 1.0f : size * 0.25f;
                else if (size < 1)
                    size = 1;
                float side = corner < 2 || corner >= 6 ? 0 : corner < 4 ? size : -size;
                float cap = corner == 6 ? -size : corner == 7 ? size : 0;
                VID_VERTEX *v = vid_mesh_data(hd.shots) + hd.shot_vertices++;
                *v = (VID_VERTEX){
                    {q->vx, q->vy, q->vz, 1},
                    {cap * dx - side * dy, (cap * dy + side * dx) * 0.5f},
                    {0, 0, 0, 1}
                };
                if (corner < 2)
                {
                    for (uint32 c = 0; c < 3; ++c)
                    {
                        v->color[c] = (float)((color >> (c * 8)) & 255) / 255.0f;
                    }
                }
            }
        }
    }
    if (hd.shot_vertices)
        vid_mesh_commit_range(hd.shots, 0, hd.shot_vertices);
}

static void hd_color_pass(const MATRIXF *view, sint32 sky)
{
    if (sky ? !hd.current->sky_indices && !hd.current->star_vertices : !hd.trail_vertices && !hd.beam_vertices && !hd.shot_vertices)
        return;
    MATRIXF basis = *view;
    if (sky)
        MulMatrix0f(view, &hd.current->sky, &basis);
    float u[5][4] = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(u[i], basis.m[i], 3 * sizeof(float));
    }
    const VIDEO_VIEW *p = &hd.current->projection;
    u[3][0] = hd.aspect * 2.0f * (float)p->proj / 320.0f;
    u[3][1] = -2.0f * (float)p->proj / (float)p->height;
    u[3][2] = hd.aspect * (2.0f * (float)p->geom_x / (float)p->width - 1.0f);
    u[3][3] = 1.0f - 2.0f * (float)p->geom_y / (float)p->height;
    u[4][0] = hd.aspect * 2.0f / (float)p->width;
    u[4][1] = -2.0f / (float)p->height;
    u[4][2] = sky ? 1.0f : (float)p->near_depth;
    vid_uniforms(u[0], 5);
    vid_pass(sky ? hd.sky_pass : hd.trail_pass);
    if (sky ? hd.current->sky_indices : hd.trail_vertices)
        vid_submit(sky ? hd.sky : hd.trails, sky ? hd.sky_indices : NULL, 0, sky ? hd.current->sky_indices : hd.trail_vertices);
    if (sky && hd.current->star_vertices)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            memcpy(u[i], view->m[i], 3 * sizeof(float));
        }
        u[4][0] = hd.aspect * 1.5f / (float)p->height;
        u[4][3] = -1;
        vid_uniforms(u[0], 5);
        vid_pass(hd.additive_overlay);
        vid_submit(hd.stars, NULL, 0, hd.current->star_vertices);
    }
    if (!sky && hd.beam_vertices)
    {
        u[4][3] = 1;
        vid_uniforms(u[0], 5);
        vid_submit(hd.beams, NULL, 0, hd.beam_vertices);
    }
    if (!sky && hd.shot_vertices)
    {
        memset(u, 0, 3 * sizeof(u[0]));
        u[0][0] = u[1][1] = u[2][2] = 1;
        u[4][3] = 1;
        vid_uniforms(u[0], 5);
        vid_submit(hd.shots, NULL, 0, hd.shot_vertices);
    }
}

static void hd_shadow_capture(float u[16][4], const HD_MESH *mesh, uint32 layer)
{
    if (!u[15][2] || !vid_begin(0, 0, 0))
        return;
    if (!vid_target_select_depth_layer(hd.depth, layer))
    {
        vid_cancel();
        return;
    }
    vid_viewport((VID_RECT){0, 0, SHADOW_SIZE, SHADOW_SIZE});
    u[15][0] = 1;
    vid_uniforms(u[0], 16);
    vid_pass(hd.shadow);
    vid_submit(mesh->geometry, mesh->indices, 0, mesh->count);
    if (layer == 1 && u[4][2] < 0 && mesh->bulkhead)
        vid_submit(mesh->bulkhead, NULL, 0, 6);
    vid_end();
}

static void hd_cockpit_shadow(float u[16][4], const HD_LOCAL *item)
{
    for (uint32 j = 0; j < 3; ++j)
    {
        u[4][j] = (float)item->light.m[0][j] / 4096.0f;
    }
    hd_shadow_basis(u, item->mesh, 1);
}

static void hd_prepare_shadow(const MATRIXF *view, float phase)
{
    for (uint32 i = 0; i < OBJECT_CAPACITY; ++i)
    {
        HD_BODY *b = hd.current->bodies + i;
        if (!b->ship || !b->mesh || !b->mesh->count)
            continue;
        float u[16][4] = {0};
        hd_body(u, view, i, phase);
        hd_shadow_capture(u, b->mesh, 0);
        break;
    }
    for (uint32 i = 0; i < hd.current->local_count; ++i)
    {
        const HD_LOCAL *item = hd.current->local + i;
        if (!item->cockpit)
            continue;
        float u[16][4] = {0};
        hd_cockpit_shadow(u, item);
        hd_shadow_capture(u, item->mesh, 1);
        break;
    }
}

static void hd_prepare_gates(float phase)
{
    VID_VERTEX16 *v = vid_mesh_data_16(hd.waves);
    for (uint32 slot = 0; slot < WARP_COUNT; ++slot)
    {
        HD_WARP *b = hd.current->gates + slot, *a = hd.previous->gates + slot;
        if (!b->pose.scale)
            continue;
        if (!a->pose.scale)
            a = b;
        uint32 idx = slot * WARP_VERTICES;
        for (uint32 row = 0; row < 16; ++row)
        {
            for (uint32 col = 0; col < 15; ++col)
            {
                static const uint32 order[] = {0, 1, 2, 2, 1, 3};
                for (uint32 i = 0; i < 6; ++i)
                {
                    uint32 r = (row + (order[i] & 1)) & 15, c = col + (order[i] >> 1);
                    float angle = (float)r * (256.0f * RAD12);
                    float radius = (float)(c + 1) * 64.0f;
                    VID_VERTEX16 *p = v + idx++;
                    *p = (VID_VERTEX16){0};
                    p->extra[0] = radius * sinf(angle);
                    p->extra[1] = radius * cosf(angle);
                    p->extra[2] = hd_mix(a->heights[r][c], b->heights[r][c], phase);
                    p->uv[0] = (sint16)(b->u + (p->extra[0] + 1024.0f) * (191.0f / 2048.0f));
                    p->uv[1] = (sint16)(b->v + (p->extra[1] + 1024.0f) * (191.0f / 2048.0f));
                    p->tex[0] = b->page;
                    p->tex[1] = b->clut;
                    p->color[0] = (uint8)hd_mix(a->red, b->red, phase);
                    p->color[2] = (uint8)hd_mix(a->blue, b->blue, phase);
                }
            }
        }
        vid_mesh_commit_range(hd.waves, slot * WARP_VERTICES, WARP_VERTICES);
    }
}

static void hd_gates(const MATRIXF *view, float phase, sint32 width, sint32 height)
{
    if (!hd.current->gates[0].pose.scale && !hd.current->gates[1].pose.scale)
        return;
    if (!vid_capture_target_color(hd.background))
        return;
    for (uint32 slot = 0; slot < WARP_COUNT; ++slot)
    {
        HD_WARP *b = hd.current->gates + slot, *a = hd.previous->gates + slot;
        if (!b->pose.scale)
            continue;
        if (!a->pose.scale)
            a = b;
        float angle = ((float)(a->phase & 4095) + (float)(sint32)(b->phase - a->phase) * phase) * RAD12;
        float u[5][4] = {0};
        hd_transform(u, view, &a->pose, &b->pose, phase, &b->basis);
        for (uint32 i = 0; i < 3; ++i)
        {
            float x = u[i][0], y = u[i][1];
            u[i][0] = x * cosf(angle) + y * sinf(angle);
            u[i][1] = y * cosf(angle) - x * sinf(angle);
        }
        u[4][0] = 1.0f / (float)width;
        u[4][1] = 1.0f / (float)height;
        u[4][2] = (float)hd.current->projection.near_depth;
        u[4][3] = angle;
        vid_uniforms(u[0], 5);
        vid_pass(hd.gate);
        vid_submit(hd.waves, NULL, slot * WARP_VERTICES, WARP_VERTICES);
    }
}

static void hd_blend_mesh(const HD_MESH *mesh, uint32 flags, float u[16][4])
{
    uint32 mask = flags & 2 ? mesh->page_mask : mesh->blend_mask;
    for (uint32 i = 0; i < 4; ++i)
    {
        if (!(mask & (1u << i)))
            continue;
        u[5][3] = (float)(i + 1);
        vid_uniforms(u[0], 16);
        vid_pass(hd.translucent[i]);
        vid_submit(mesh->geometry, mesh->indices, 0, mesh->count);
    }
}

static void hd_world_effects(const MATRIXF *view, float phase)
{
    for (uint32 i = 0; i < BODY_COUNT; ++i)
    {
        const HD_BODY *b = hd.current->bodies + i;
        if (!b->mesh || (!(b->flags & 2) && !b->mesh->blend_mask && !b->edge_count))
            continue;
        float u[16][4] = {0};
        hd_body(u, view, i, phase);
        hd_blend_mesh(b->mesh, b->flags, u);
        if (b->edge_count)
        {
            u[4][0] = u[4][1] = 0;
            u[4][2] = u[15][1];
            vid_uniforms(u[0], 5);
            vid_pass(hd.trail_pass);
            vid_submit(hd.edges, NULL, b->edge_first, b->edge_count);
        }
    }
}

static void hd_draw_local(float phase)
{
    HD_SCENE *s = hd.current;
    if (!s->local_count)
        return;
    vid_clear_depth();
    for (uint32 i = s->local_count; i > 0; --i)
    {
        HD_LOCAL *b = &s->local[i - 1], *a = &hd.previous->local[i - 1];
        if (i > hd.previous->local_count || a->mesh != b->mesh || a->projection != b->projection || a->wire != b->wire)
            a = b;
        float u[16][4] = {0};
        for (uint32 j = 0; j < 3; ++j)
        {
            for (uint32 k = 0; k < 3; ++k)
            {
                u[j][k] = hd_mix(a->matrix.m[j][k], b->matrix.m[j][k], phase);
                u[4 + j][k] = (float)b->light.m[j][k] / 4096.0f;
                u[7 + j][k] = b->colors[j][k];
            }
            u[j][3] = hd_mix(a->matrix.t[j], b->matrix.t[j], phase);
            u[10][j] = b->colors[3][j];
            u[11][j] = (float)((b->color >> (8 * j)) & 255);
        }
        float width = (float)s->projection.width, height = (float)s->projection.height;
        u[3][0] = hd.aspect * 2.0f * (float)b->projection / width;
        u[3][1] = -2.0f * (float)b->projection / height;
        u[3][2] = hd.aspect * (2.0f * (float)b->x / width - 1.0f);
        u[3][3] = 1.0f - 2.0f * (float)b->y / height;
        u[11][3] = (float)b->wire;
        u[4][3] = (float)b->flags;
        u[15][1] = 1.0f;
        if (b->cockpit)
            hd_cockpit_shadow(u, b);
        vid_uniforms(u[0], 16);
        vid_pass(b->wire ? hd.wire : hd.world);
        vid_submit(b->mesh->geometry, b->mesh->indices, 0, b->mesh->count);
        if (!b->wire)
            hd_blend_mesh(b->mesh, b->flags, u);
    }
}

void hd_sample_sun(uint32 slot, sint32 quarter, sint32 eighth)
{
    float *tap = hd.pending->taps[slot];
    tap[0] = hd.sun_center[slot][0];
    tap[1] = hd.sun_center[slot][1];
    tap[2] = (float)quarter;
    tap[3] = (float)eighth;
    hd.pending->sun_dir[slot] = hd.origin.direction;
    hd.sun = slot + 1;
}

void hd_finish_sun(void)
{
    hd.sun = 0;
}

static void hd_resolve_suns(sint32 width, sint32 height)
{
    HD_FLARES_RESULT result = {0};
    if (hd.width != width || hd.height != height || hd.current->preview || hd.current->menu || hd.current->loading)
    {
        hd_flares_reset(hd.flares);
        hd.width = width;
        hd.height = height;
        return;
    }
    sint32 visible = 0;
    float u[SCENE_SUN_CAPACITY + 1][4] = {0};
    for (uint32 i = 0; i < SCENE_SUN_CAPACITY; ++i)
    {
        memcpy(u[i], hd.current->taps[i], sizeof(u[i]));
        if (u[i][2] > 0)
            visible = 1;
    }
    if (!visible)
        return;
    VID_RECT rect = vid_best_fit(width, height);
    float *layout = u[SCENE_SUN_CAPACITY];
    layout[0] = (float)rect.x / (float)width;
    layout[1] = 1.0f - (float)rect.y / (float)height;
    layout[2] = (float)rect.w / ((float)width * (float)hd.current->projection.width);
    layout[3] = -(float)rect.h / ((float)height * (float)hd.current->projection.height);
    HD_FLARES_FRAME frame = {0};
    frame.stamp = hd.current->stamp;
    frame.texture = vid_target_texture(hd.target);
    frame.uniforms = u[0];
    frame.uniform_vectors = SCENE_SUN_CAPACITY + 1;
    if (!hd_flares_resolve(hd.flares, &frame, &result))
        return;
    for (uint32 i = 0; i < SCREEN_BLENDS; ++i)
    {
        VID_MATERIAL_DATA *data = vid_mat_data(hd.screen[i]);
        if (data->aux[0] != result.previous)
        {
            data->aux[0] = result.previous;
            vid_mat_commit(hd.screen[i]);
        }
    }
}

static float hd_loading_phase(HD_SCENE *scene, float phase)
{
    // resizing can rebase the field clock between redraws of the same pose
    if (!scene->loading)
        return phase;
    if (phase > scene->loading_phase)
        scene->loading_phase = phase;
    return scene->loading_phase;
}

void hd_present(float phase)
{
    sint32 width, height;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return;
    if (!hd.ready)
    {
        if (vid_begin(0, 0, 0))
            vid_end();
        return;
    }
    QUATF q;
    MATRIXF view = {0};
    phase = hd_loading_phase(hd.current, phase);
    SlerpQuatf(&hd.previous->view, &hd.current->view, phase, &q);
    QuatMatrixf(&q, &view);
    VID_RECT viewport = vid_best_fit(width, height);
    hd.aspect = 1;
    if (!hd.current->menu && viewport.w < width)
    {
        hd.aspect = (float)height * 4.0f / ((float)width * 3.0f);
        viewport = (VID_RECT){0, 0, width, height};
    }
    hd_sync_vram();
    hd_project_overlay(&view, phase);
    hd_prepare_shadow(&view, phase);
    hd_prepare_gates(phase);
    hd_prepare_trails(phase);
    hd_prepare_beams(&view, phase);
    hd_prepare_shots(&view, phase);
    if (!vid_prepare_target(hd.background, width, height))
        return;
    hd_resolve_suns(width, height);
    for (uint32 i = 0; i < SCENE_SUN_CAPACITY; ++i)
    {
        VECTORF q;
        ApplyMatrixf(&view, &hd.current->sun_dir[i], &q);
        const VIDEO_VIEW *p = &hd.current->projection;
        hd.sun_center[i][0] = q.vz > 0 ? p->geom_x + q.vx * p->proj * ((float)p->width / 320.0f) / q.vz : -65536;
        hd.sun_center[i][1] = q.vz > 0 ? p->geom_y + q.vy * p->proj / q.vz : -65536;
    }
    if (!vid_begin(0, 0, 0))
    {
        hd_flares_finish(hd.flares, 0);
        return;
    }
    if (!vid_target_select(hd.target))
    {
        vid_cancel();
        hd_flares_finish(hd.flares, 0);
        return;
    }
    vid_viewport(viewport);
    hd_color_pass(&view, 1);
    hd_layer(0);
    vid_pass(hd.world);
    for (uint32 i = 0; i < BODY_COUNT; ++i)
    {
        HD_BODY *b = hd.current->bodies + i;
        if (!b->mesh || !b->mesh->count)
            continue;
        float u[16][4] = {0};
        hd_body(u, &view, i, phase);
        vid_uniforms(u[0], 16);
        vid_submit(b->mesh->geometry, b->mesh->indices, 0, b->mesh->count);
    }
    hd_draw_rings(&view, phase);
    hd_world_effects(&view, phase);
    hd_color_pass(&view, 0);
    hd_gates(&view, phase, width, height);
    hd_layer(1);
    hd_draw_local(phase);
    hd_draw_radar();
    hd_layer(2);
    hd_flares_finish(hd.flares, vid_end());
}
