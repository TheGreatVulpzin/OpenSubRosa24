/* Records of the game. Plain source: edit it directly.
 * A new name goes here and into analysis/structs/names.csv. Then run
 * `python -I tools/re/check_types.py`.
 *
 * 32-bit layout of Sub Rosa 0.24 (equal in the i386 Mach-O and in the 024d PE).
 * unk_XXXX fields: the game accesses the offset, but the meaning is not known yet.
 *
 * Each record is a union of its fields and lf_raw, the raw bytes. Ghidra keeps the unknown
 * bytes (pad_ and byte arrays) without a field and prints "&x->field_0x28" for them. The
 * lifter prints lf_raw[0x28] (instrumentation/ghidra/ApplyTypes.java, LiftExport.java).
 */
#ifndef SR_TYPES_H
#define SR_TYPES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#define SR_STATIC_ASSERT static_assert
#else
#define SR_STATIC_ASSERT _Static_assert
#endif

#pragma pack(push, 1)

typedef struct vec3 { float x, y, z; } vec3;

/* Body bone (ragdoll). 15 per Human, starting at Human+0xc8.
 * Source: createhuman and bondsimulation2 (Mach-O). */
typedef union Bone { struct {
    vec3 pos;           /* +0x00 createhuman: position */
    vec3 pos_prev;      /* +0x0c createhuman: copy of the position */
    vec3 vel;           /* +0x18 bondsetupcopy copies it to BondBone.vel */
    uint8_t unk_24[0xc];
    vec3 rot[3];        /* +0x30 createhuman: matrix from parameter 2; bondsimulation2 uses all 3 rows */
    vec3 ang_momentum;  /* +0x54 the angular momentum; bondsetupcopy copies it to BondBone.ang_momentum */
    vec3 w;             /* +0x60 the angular velocity; bondsetupcopy copies it to BondBone.w */
    uint8_t unk_6c[0xc];
    float radius;       /* +0x78 createhuman: Body.radius */
    float fixed_7c;     /* +0x7c createhuman writes 0.3125; no other code reads it */
    vec3 half_size;     /* +0x80 createhuman: Body.half_size */
    float mass;         /* +0x8c bondsimulation2: mass ratio with Item.mass */
    vec3 inertia;       /* +0x90 along each row of rot: humansimulation makes ang_momentum = inertia * w */
    vec3 inv_inertia;   /* +0x9c bondsetupcopy copies it to the BondBone axes: bondtest makes w from ang_momentum */
    vec3 target_rot[3]; /* +0xa8 bondsetup type 9: the rotation the muscle holds; identity for a dead human */
    float in_solver;    /* +0xcc humansimulation writes 1 (0 for some bones in a vehicle); bondsetupcopy: in BondHuman.mask when above 0 */
    vec3 joint_angles;  /* +0xd0 humansimulation: the turn from the parent bone (atan2 of the relative rotation) */
    int bond;           /* +0xdc deletebond: the type 9 bond of the bone */
}; uint8_t lf_raw[0xe0]; } Bone;

/* Joint bond of a Human (createjointbond): the bond, the bone and the body it holds. */
typedef union HumanJoint { struct {
    int bond;       /* +0x00 index into bond[] */
    int bone;       /* +0x04 createjointbond: parameter 2 */
    int body;       /* +0x08 createjointbond: parameter 3, index into body[] */
}; uint8_t lf_raw[0xc]; } HumanJoint;

/* Muscle of a Human (human_createmuscleball). Only the bond is known. */
typedef union HumanMuscle { struct {
    int bond;       /* +0x00 index into bond[] */
    int parent;     /* +0x04 human_createmuscleball: the parent bone */
    int bone;       /* +0x08 human_createmuscleball: parameter 3; humansimulation: a bone index (0 to 14) */
    uint8_t unk_0c[0x18];
    vec3 pos;       /* +0x24 human_createmuscleball: the joint, in the frame of the parent bone */
}; uint8_t lf_raw[0x30]; } HumanMuscle;

/* The target of a hand on a held door (Human.hand_grips). */
typedef union HandGrip { struct {
    vec3 pos;           /* +0x00 human_itemsimulation: the hand target in world space */
    float axis;         /* +0x0c human_itemsimulation: input_axes[0] */
}; uint8_t lf_raw[0x10]; } HandGrip;

/* A solid wheel of an object (Object.wheel_bodies, a car with wheel bodies). */
typedef union WheelBody { struct {
    vec3 pos;           /* +0x00 objectwheelsimulation2: the center of the body */
    vec3 vel;           /* +0x0c bondsimulation2 type 15: the velocity of the body */
    vec3 dv;            /* +0x18 bondsimulation2 clears it at the start of each pass */
    vec3 rot[3];        /* +0x24 bondsimulation2 projects ang_momentum on each row */
    vec3 ang_momentum;  /* +0x48 bondsimulation2 adds dw to it each pass */
    vec3 w;             /* +0x54 the angular velocity: bondsimulation2 makes it from ang_momentum, rot and inv_inertia */
    vec3 dw;            /* +0x60 bondsimulation2 clears it at the start of each pass */
    float axle_inv_inertia; /* +0x6c objectwheelsimulation2: the inverse inertia of the axle */
    float axle_inv_inertia_y; /* +0x70 createobject writes the three values of the axle */
    float axle_inv_inertia_z; /* +0x74 */
    vec3 inv_inertia;   /* +0x78 bondsimulation2: the factor of each row of rot */
    float mass;         /* +0x84 objectwheelsimulation2: the mass of the body */
    float radius;       /* +0x88 objectwheelcollision2: the radius of the tire */
    float half_width;   /* +0x8c objectwheelcollision2: half the width of the tire */
    int particles[4];   /* +0x90 indexes into Object.particles: the hub */
    float weights[4];   /* +0xa0 the weight of each hub particle */
    float side;         /* +0xb0 createobject: the side of the hub anchor, -0.125 for an even body */
    uint8_t unused_b4[8];
    int steer_particles[4]; /* +0xbc createobject: the particles of the steered anchor */
    float steer_weights[4]; /* +0xcc objectsimulation_car: the weights of a steered body (no server code reads them) */
    float steer_side;   /* +0xdc objectsimulation_car: 0.125 for body 0, -0.125 for body 1 */
    uint8_t unk_e0[8];
}; uint8_t lf_raw[0xe8]; } WheelBody;

/* A point of a rotor (Object.rotor): the blade tips, the hub and the tail. */
typedef union RotorPoint { struct {
    vec3 pos;           /* +0x00 object_rotorsimulation: the place of the point */
    vec3 vel;           /* +0x0c object_rotorsimulation: the velocity */
    vec3 vel_prev;      /* +0x18 object_rotorsimulation: the velocity of the last pass */
}; uint8_t lf_raw[0x24]; } RotorPoint;

/* A point made of 4 particles of an object type (ObjectType.quads). */
typedef union TypeQuad { struct {
    int particles[4];   /* +0x00 objectsimulation: indexes into Object.particles */
    float weights[4];   /* +0x10 objectsimulation: the weight of each particle */
}; uint8_t lf_raw[0x20]; } TypeQuad;

/* A particle of an object type (ObjectType.particles). */
typedef union TypeParticle { struct {
    uint8_t pad_00[4];
    vec3 pos;           /* +0x04 objecttype_addparticle */
    float mass;         /* +0x10 setupobjecttypeweight divides it by the sum */
}; uint8_t lf_raw[0x14]; } TypeParticle;

/* A bond of an object type (ObjectType.bonds). createobject makes a Bond from it. */
typedef union TypeBond { struct {
    int subtype;        /* +0x00 */
    int particle_a;     /* +0x04 */
    int particle_b;     /* +0x08 */
}; uint8_t lf_raw[0xc]; } TypeBond;

/* A face of an object type (ObjectType.faces). */
typedef union TypeFace { struct {
    int corners;        /* +0x00 3 or 4 */
    int verts[4];       /* +0x04 */
    int links[4];       /* +0x14 -1 none. The setups write them after objecttype_addface */
    float link_weights[4]; /* +0x24 */
    float extra;        /* +0x34 objecttype_addface parameter 7, always 1.0. createobject does not copy it */
    float armor;        /* +0x38 createobject copies it to ObjectFace.armor */
    int is_window;      /* +0x3c createobject copies it to ObjectFace.is_window */
}; uint8_t lf_raw[0x40]; } TypeFace;

/* A wheel of an object type (ObjectType.wheels). createobject copies it to Object.wheels. */
typedef union TypeWheel { struct {
    int popped;         /* +0x00 */
    int particle_a;     /* +0x04 */
    int particle_b;     /* +0x08 */
    float weight_a;     /* +0x0c */
    float weight_b;     /* +0x10 */
    float mass;         /* +0x14 */
    float radius;       /* +0x18 */
    float inv_inertia;  /* +0x1c */
    vec3 pos;           /* +0x20 objecttype_addwheel: on the line between the two particles. setupobjecttypeweight centers it */
    float ride_height;  /* +0x2c objecttype_addwheel adds it to pos.y. createobject copies it to Wheel.ride_height */
    float suspension[3]; /* +0x30 createobject copies it to Wheel.spring, damper and vertical */
    uint8_t pad_3c[4];
    int deflated;       /* +0x40 createobject copies it to Wheel.deflated */
}; uint8_t lf_raw[0x44]; } TypeWheel;

/* A road point of an AI car (Player.waypoints). */
/* Parameters and a name for one surface material. */
typedef union MaterialRec { struct {
    float parameters[4];
    int flags;
    char name[68];
}; uint8_t lf_raw[0x58]; } MaterialRec;
SR_STATIC_ASSERT(sizeof(MaterialRec) == 0x58, "MaterialRec");
SR_STATIC_ASSERT(offsetof(MaterialRec, name) == 0x14, "MaterialRec.name");

typedef union AiWaypoint { struct {
    vec3 pos;           /* +0x00 playerai walks to this position */
    int road;           /* +0x0c index into City.roads, -1 none */
    int dir;            /* +0x10 0: from ends[0] to ends[1] */
    int lane;           /* +0x14 */
    int turn;           /* +0x18 -1, 0 or 1 */
}; uint8_t lf_raw[0x1c]; } AiWaypoint;

/* A crossing of the city (City.intersections). */
typedef union CityIntersection { struct {
    int x;              /* +0x00 block */
    int y;              /* +0x04 */
    int z;              /* +0x08 */
    vec3 pos;           /* +0x0c x * 4, (y + 1) * 4, z * 4 */
    int roads[4];       /* +0x18 index into City.roads, -1 none */
    int extent[4];      /* +0x28 how far the roads reach on each side, same order as roads */
    int light;          /* +0x38 */
    int light_max;      /* +0x3c */
    int light_timer;    /* +0x40 */
    uint8_t pad_44[4];
    int red[4];         /* +0x48 nonzero: cars stop at this side */
    uint8_t pad_58[0x10];
}; uint8_t lf_raw[0x68]; } CityIntersection;

/* A road of the city (City.roads). */
typedef union CityRoad { struct {
    int ends[2];        /* +0x00 index into City.intersections */
    int kind;           /* +0x08 0 along x, 1 along z */
    int width[2];       /* +0x0c lanes on the two sides */
    vec3 dir;           /* +0x14 unit vector from ends[0] to ends[1] */
    vec3 side;          /* +0x20 */
    char name[32];      /* +0x2c */
}; uint8_t lf_raw[0x4c]; } CityRoad;

/* A city block and its inner dimensions. */
typedef struct CityBlock {
    int x, z;
    int size_x, height, size_z;
    int inner_x, inner_z;
    int reserved;
    uint8_t pad_20[0x10];
} CityBlock;

/* Records of the level editor. */
typedef struct LevelIntersection {
    int x, y, z;
} LevelIntersection;

typedef struct LevelStreet {
    int a, b;
    int axis;
    int lanes_a, lanes_b;
    char name[32];
} LevelStreet;

typedef struct LevelBuilding {
    char name[64];
    int x, y, z;
    int turns;
    uint8_t unsaved[4]; /* the client keeps the type index of the next building here */
} LevelBuilding;

/* The name and the size of a building file, for the level editor. */
typedef struct LevelBuildingType {
    char name[64];
    int size_x, size_z, floors;
} LevelBuildingType;

/* Vertex indices of the temporary mesh. */
typedef struct MeshQuad { int verts[4]; } MeshQuad;
typedef struct MeshTri { int verts[3]; } MeshTri;

/* Parts of the debug record (Debug): a line of a debug cross, and a named value of the debug display. */
typedef struct DebugLine { vec3 from, to; } DebugLine;
typedef struct DebugValue { int is_float; int int_value; float float_value; char name[32]; } DebugValue;
/* A message of the chat display. Only the time to live is known. */
typedef struct ChatMessage { int kind; uint8_t pad_04[4]; int timer; int delay; int target; int style; char text[128]; } ChatMessage;

/* Parts of a client model (ModelTemp, Model). */
typedef struct TexCoord { float u, v; } TexCoord;
typedef struct TriTexCoords { TexCoord corners[3]; } TriTexCoords;
typedef struct QuadTexCoords { TexCoord corners[4]; } QuadTexCoords;
typedef struct MeshLine { int verts[2]; } MeshLine;
/* The vertices of one landscape sector and its place in the grid of sectors. */
typedef struct LandSector { vec3 *verts; int x, y, z; uint8_t pad_10[4]; } LandSector;
/* A list of triangles of a landscape sector: indexes into the 65 x 65 vertices. */
typedef struct LandIndexList { int num_tris; MeshTri *tris; } LandIndexList;
/* An OpenGL buffer of the client. */
typedef struct VboRec { uint32_t gl_name; uint8_t pad_04[4]; } VboRec;
/* The detail of a landscape sector in a frame: its level and the level at each of its 4 sides. */
typedef struct LandSectorLod { int level; int edge_level[4]; } LandSectorLod;
/* One level of the sphere mesh. */
typedef struct SphereLevel { int num_verts; vec3 *verts; int num_tris; MeshTri *tris; } SphereLevel;
/* A window of a building type: the lit rectangle inside one tile of 64 x 64 texels. The
 * four numbers are fractions of the tile. A clear window is drawn as grey glass. */
typedef struct WindowRect { int clear; float left, width, top, height; uint8_t pad_14[4]; } WindowRect;
/* The windows that the window texture holds: each cell is a tile of 128 x 128 pixels. */
typedef struct WindowCell { int material; int window; } WindowCell;
typedef struct WindowAtlas { int num_cells; WindowCell cells[64]; } WindowAtlas;
/* The look values of the last texture that was made for a human. */
typedef struct HumanLook { int team, look_b, look_c, look_a, look_d; } HumanLook;
/* A shader program: the OpenGL objects, the flag set once it linked, and the places of its uniform variables. */
/* A piece that flies and lands: a shell casing (kind 0) or a piece of debris (kind 1). */
typedef struct SpriteModel { int kind; int life; int active; vec3 pos; vec3 vel; vec3 rot[3]; vec3 spin; uint8_t pad_54[4]; float gravity; float drag; uint8_t pad_60[8]; } SpriteModel;
/* A vertex of the lists that the sprite models draw. */
typedef struct SpriteVertex { vec3 pos; float texcoord[2]; vec3 normal; } SpriteVertex;


/* The render options in the client option record. */
typedef struct ClientRenderOptions { uint8_t pad_00[0x108]; int framebuffer; uint8_t pad_10c[0x14]; int ambient_occlusion; } ClientRenderOptions;
SR_STATIC_ASSERT(offsetof(ClientRenderOptions, framebuffer) == 0x108, "ClientRenderOptions.framebuffer");
SR_STATIC_ASSERT(offsetof(ClientRenderOptions, ambient_occlusion) == 0x120, "ClientRenderOptions.ambient_occlusion");
/* A car window of the frame list. The facing flag is 1 when the camera sees the front side. */
typedef struct WindowQuad { vec3 corners[4]; vec3 normal; float distance; int facing; } WindowQuad;
SR_STATIC_ASSERT(sizeof(WindowQuad) == 0x44, "WindowQuad");
/* A framebuffer and its depth renderbuffer. */
typedef struct ClientFramebuffer { uint32_t framebuffer; uint32_t renderbuffer; } ClientFramebuffer;
SR_STATIC_ASSERT(sizeof(ClientFramebuffer) == 8, "ClientFramebuffer");
/* A sphere of the world debug view. */
typedef struct DebugSphere { vec3 pos; vec3 color; float radius; } DebugSphere;
SR_STATIC_ASSERT(sizeof(DebugSphere) == 0x1c, "DebugSphere");
/* The areas of one team in the client game record. */
typedef union ClientTeamArea { struct { vec3 base_min, base_max, safe_min, safe_max; }; uint8_t raw[0x117c]; } ClientTeamArea;
/* The client game record. From 0x48 on, its fields sit 4 bytes before the server fields. */
typedef struct ClientGameView { uint8_t pad_00[0x48]; float sun_tilt; float sun_heading; uint8_t pad_50[4];
    ClientTeamArea teams[5]; uint8_t pad_57c0[0x257dc - 0x57c0];
    int death_view_timer; /* the camera stays on the dead human while it counts down */
    uint8_t pad_257e0[0x257ec - 0x257e0]; int num_checkpoints; vec3 checkpoints[32]; } ClientGameView;
SR_STATIC_ASSERT(offsetof(ClientGameView, teams) == 0x54, "ClientGameView.teams");
SR_STATIC_ASSERT(offsetof(ClientGameView, death_view_timer) == 0x257dc, "ClientGameView.death_view_timer");
SR_STATIC_ASSERT(offsetof(ClientGameView, num_checkpoints) == 0x257ec, "ClientGameView.num_checkpoints");
/* A model entry in the sorted frame list. */
typedef struct FrameEntry { int model; uint8_t pad_04[4]; uint32_t flags; int textures[4]; vec3 pos; vec3 rot[3]; vec3 scale; vec3 color; } FrameEntry;
typedef struct VideoMode { int width; int height; int bits; } VideoMode;
SR_STATIC_ASSERT(sizeof(FrameEntry) == 0x64, "FrameEntry");
SR_STATIC_ASSERT(offsetof(FrameEntry, pos) == 0x1c, "FrameEntry.pos");
SR_STATIC_ASSERT(offsetof(FrameEntry, scale) == 0x4c, "FrameEntry.scale");
SR_STATIC_ASSERT(offsetof(FrameEntry, color) == 0x58, "FrameEntry.color");
SR_STATIC_ASSERT(sizeof(VideoMode) == 12, "VideoMode");
/* A particle, a glass shard or a three corner piece with springs. */
typedef struct ClientSprite { int kind; int life; float gravity; vec3 pos; vec3 vel; uint8_t pad_24[12]; vec3 rot[3]; vec3 corner_vel[3]; vec3 spin; float spin_rate; float drag; float size; float size2; } ClientSprite;
typedef struct SpriteDecalVertex { vec3 pos; float texcoord[2]; } SpriteDecalVertex;
typedef struct GlassVertex { vec3 pos; vec3 normal; } GlassVertex;
typedef struct TiremarkVertex { vec3 pos; float alpha; } TiremarkVertex;
typedef struct Tiremark { uint8_t pad_00[4]; TiremarkVertex corners[4]; } Tiremark;
typedef struct ModelWindow { vec3 corners[4]; int face; } ModelWindow;
typedef struct RenderCheckpoint { vec3 low; vec3 high; int side; } RenderCheckpoint;
SR_STATIC_ASSERT(sizeof(ClientSprite) == 0x94, "ClientSprite");
SR_STATIC_ASSERT(sizeof(SpriteDecalVertex) == 0x14, "SpriteDecalVertex");
SR_STATIC_ASSERT(sizeof(GlassVertex) == 0x18, "GlassVertex");
SR_STATIC_ASSERT(sizeof(Tiremark) == 0x44, "Tiremark");
SR_STATIC_ASSERT(sizeof(ModelWindow) == 0x34, "ModelWindow");
SR_STATIC_ASSERT(sizeof(RenderCheckpoint) == 0x1c, "RenderCheckpoint");
/* Where a line hit the level: the point and the normal of the surface. */
typedef struct LevelHit { vec3 pos; vec3 normal; } LevelHit;
typedef struct SectorEntry { int sector; float distance; } SectorEntry;
typedef struct ScoreEntry { int player; int worth; } ScoreEntry;
/* A run of triangles of a sector interior with one material. */
typedef struct SectorPart { uint8_t material; uint8_t num_triangles; uint8_t pad_02[2]; int first_index; } SectorPart;
typedef struct InteriorPart { uint8_t material; uint8_t pad_01[3]; int num_triangles; int first_triangle; } InteriorPart;
/* A vertex of an interior mesh (InteriorMesh.vertices). */
typedef struct InteriorVertex { vec3 pos; vec3 normal; vec3 tangent; float uv[2]; vec3 color; uint8_t pad_38[8]; } InteriorVertex;
SR_STATIC_ASSERT(sizeof(InteriorVertex) == 0x40, "InteriorVertex");
/* A lamp (type 4) or a traffic light (type 5) of an interior. A traffic light shows the state of one side of an intersection. */
typedef struct InteriorFixture { int type; int intersection; int side; vec3 pos; vec3 rot[3]; } InteriorFixture;
typedef struct InteriorMesh { uint8_t pad_00[4]; int sector; int slot; int num_verts; void *vertices; int num_triangles; void *indices; int *triangle_material; vec3 *triangle_plane; int (*neighbors)[3]; vec3 *edge_normals; int num_fixtures; InteriorFixture fixtures[128]; int num_parts; InteriorPart parts[255]; uint8_t pad_2a28[8]; } InteriorMesh;
SR_STATIC_ASSERT(sizeof(InteriorFixture) == 0x3c, "InteriorFixture");
SR_STATIC_ASSERT(offsetof(InteriorMesh, fixtures) == 0x30, "InteriorMesh.fixtures");
SR_STATIC_ASSERT(offsetof(InteriorMesh, num_parts) == 0x1e30, "InteriorMesh.num_parts");
typedef struct ProgramObject { uint32_t program; uint32_t vertex_shader; uint32_t fragment_shader; int linked; int uniforms[16]; } ProgramObject;
/* A vertex of the human model with the bone that moves it. A vertex with bone 0 follows no bone. */
typedef struct BoneVert { int bone; int mode; uint8_t pad_08[8]; vec3 pos; } BoneVert;
/* A vertex as the renderer reads it: 8 floats. */
typedef struct ModelVertex { vec3 pos; TexCoord texcoord; vec3 normal; } ModelVertex;

/* A wheel of an object (Object.wheels). Two particles of the object hold the hub. */
typedef union Wheel { struct {
    int popped;         /* +0x00 bulletsimulation writes 1 when health is gone; objectwheelcollision then uses friction 0.3 */
    int deflated;       /* +0x04 bulletsimulation writes 1 with popped (likely: the client) */
    int health;         /* +0x08 bulletsimulation subtracts the damage of a hit */
    int particle_a;     /* +0x0c index into Object.particles */
    int particle_b;     /* +0x10 index into Object.particles */
    float weight_a;     /* +0x14 objectwheelcollision copies it to Bond.weights[0] */
    float weight_b;     /* +0x18 objectwheelcollision copies it to Bond.weights[1] */
    float mass;         /* +0x1c objectwheelsimulation2: share = mass / (mass + the mass of the particles) */
    float radius;       /* +0x20 objectwheelcollision: the circle against the level; bulletsimulation writes 0.25 for a popped tire */
    float inv_inertia;  /* +0x24 objectenginesimulation2: spin += inv_inertia * dspin */
    float dspin;        /* +0x28 bondsimulation2 type 5 subtracts the push along Bond.roll_dir times the radius */
    float spin;         /* +0x2c the angular speed: bondsimulation2 type 5 rolls the ground contact with spin * radius */
    float angle;        /* +0x30 the turn of the wheel; objectsimulation_heli turns wheel 0 as the rotor; the packets send it */
    float steer;        /* +0x34 objectwheelcollision turns the axle around Object.rot[1] by this angle */
    vec3 pos;           /* +0x38 objectwheelcollision: the center of the circle */
    vec3 vel;           /* +0x44 bondsimulation2 type 5: the velocity of the hub */
    vec3 dv;            /* +0x50 bondsimulation2 type 5 adds the change of vel */
    float travel;       /* +0x5c objectsimulation: the offset of the hub along rot[1]; the packets send it as a signed scalar of 6 bits */
    float ride_height;  /* +0x60 objectwheelsimulation2: the height of the hub above the body */
    float spring;       /* +0x64 objectwheelsimulation2: the spring force of the wheel */
    float damper;       /* +0x68 objectwheelsimulation2: the damping force of the wheel */
    float vertical;     /* +0x6c objectwheelsimulation2: the gain of the spring and the damper along rot[1] */
    float slip;         /* +0x70 bondsimulation2 type 5 adds the return of calculatefriction; the packets send it */
    vec3 mark_pos;      /* +0x74 the position of the preceding tire strip */
    float mark_slip;    /* +0x80 the opacity of the preceding tire strip */
    float share_wheel;  /* +0x84 objectwheelsimulation2: the share of the wheel in the push (pass 0 writes it) */
    float share_body;   /* +0x88 objectwheelsimulation2: the share of the particles in the push (pass 0 writes it) */
    vec3 spring_offset; /* +0x8c objectwheelsimulation2: the spring offset of the hub (pass 0 writes it) */
}; uint8_t lf_raw[0x98]; } Wheel;

/* A city object (an elevator, a door): the global cityobject holds 1024 records of 0x54 bytes. */
typedef union CityObjectRec { struct {
    int active;         /* +0x00 createcityobject writes 1; the line tests skip a record with 0 */
    int type;           /* +0x04 index into the cityobjecttype records */
    vec3 pos;           /* +0x08 lineintersectcityobject: the mesh of the type moves to it */
    vec3 vel;           /* +0x14 lineintersectlevel copies it to Intersect.surface_vel on a hit */
    vec3 rot[3];        /* +0x20 lineintersectcityobject: the mesh of the type turns by it */
    int building;       /* +0x44 index of the city building record (0x9dc bytes) */
    int floor;          /* +0x48 human_itemsimulation writes the target floor when it is below num_floors */
    int num_floors;     /* +0x4c */
    float net_scalar;    /* +0x50 the packets send it as a signed scalar of 6 bits */
}; uint8_t lf_raw[0x54]; } CityObjectRec;

/* A face of the mesh of an object (Object.faces): a triangle or a quad of Object.verts. */
typedef union ObjectFace { struct {
    int corners;        /* +0x00 3 or 4 */
    int verts[4];       /* +0x04 indexes into Object.verts */
    int links[4];       /* +0x14 createobject copies it from the type: a particle of a neighbor face, -1 none */
    float link_weights[4]; /* +0x24 the weight of each link */
    float armor;        /* +0x34 bulletsimulation: a window face loses 8 - armor health per hit when armor < 8 */
    int is_window;      /* +0x38 bulletsimulation, playerai: 1 for a window face */
    int health;         /* +0x3c createobject writes 8; bullets lower it; an object of type 12 skips a face at 0 */
}; uint8_t lf_raw[0x40]; } ObjectFace;

/* A piece of the track (the rails): the global track holds 4096 records of 0x578 bytes. */
typedef union TrackPiece { struct {
    int type;           /* +0x00 createtrack; lineintersecttrack tests all the triangles of type 1, else the first 14 */
    vec3 pos;           /* +0x04 the center: lineintersecttrackrail tests only a line that starts within 64 of it */
    int num_verts;      /* +0x10 the number of vertices */
    vec3 verts[48];     /* +0x14 createtrack: the corners of the triangles */
    int num_tris;       /* +0x254 createtrack: the number of triangles */
    int tris[48][3];    /* +0x258 indexes into verts; triangles 14 on are the rails */
    vec3 center[8];     /* +0x498 the midpoint between the two edges */
    vec3 across[8];     /* +0x4f8 the unit direction from edge B to edge A */
    uint8_t pad_558[8];
    vec3 box_min;       /* +0x560 createtrack: the box of the corners; objecttrainsimulation tests it */
    vec3 box_max;       /* +0x56c createtrack: the box of the corners */
}; uint8_t lf_raw[0x578]; } TrackPiece;

/* A face of the mesh of a city object type (CityObjectTypeRec.faces). */
typedef union CityFace { struct {
    int corners;        /* +0x00 3 or 4 */
    int verts[4];       /* +0x04 indexes into CityObjectTypeRec.verts */
    int grid;           /* +0x14 lineintersectcityobject: above 0, a hit gets Intersect.face_u and face_v */
}; uint8_t lf_raw[0x18]; } CityFace;

/* A city object type (an elevator, a door): the global cityobjecttype holds 256 records of
 * 0x2418 bytes. The mesh is in the frame of the object. */
typedef union CityObjectTypeRec { struct {
    float radius;       /* +0x00 sphereintersectcityobjecttype: the half size of the box around the mesh */
    int num_verts;      /* +0x04 */
    vec3 verts[256];    /* +0x08 the corners of the faces */
    int num_faces;      /* +0xc08 */
    CityFace faces[256]; /* +0xc0c */
    vec3 block_offset;  /* +0x240c the place of the mesh in a block of an area */
}; uint8_t lf_raw[0x2418]; } CityObjectTypeRec;

/* A byte view of the complete block-type table. */
typedef union BuildBlockType { struct {
    uint8_t pad_0000[0x1a80];
}; uint8_t lf_raw[0x1a80]; } BuildBlockType;

/* A window or parking opening within one block. */
typedef union BuildPiece { struct {
    int kind;
    float x, width, y, height;
    int flags;
    int index;
}; uint8_t lf_raw[0x1c]; } BuildPiece;
SR_STATIC_ASSERT(sizeof(BuildPiece) == 0x1c, "BuildPiece");
SR_STATIC_ASSERT(offsetof(BuildPiece, flags) == 0x14, "BuildPiece.flags");
SR_STATIC_ASSERT(offsetof(BuildPiece, index) == 0x18, "BuildPiece.index");

/* A cell in a building file and its working copies. */
typedef union BuildingCell { struct {
    uint32_t outer, inner;
    int wall_row, wall_col;
    int interior_bit18, interior_bit16;
    int16_t tex_outer[8], tex_inner[8];
    int spare, color, guard_dir, prize;
}; uint8_t lf_raw[0x48]; } BuildingCell;

/* A cell ready for placement in the world. */
typedef union FloorplanCell { struct {
    uint32_t outer, inner;
    int wall_row, wall_col;
    int interior_bit18, interior_bit16, interior_bit17;
    int16_t tex_outer[8], tex_inner[8];
    int color, guard_dir, prize;
}; uint8_t lf_raw[0x48]; } FloorplanCell;

typedef union BuildingArea { struct {
    int x, y, z;
    int size_x, size_y, size_z;
}; uint8_t lf_raw[0x18]; } BuildingArea;

typedef union BuildPieceCopy { struct {
    int kind;
    float x, width, y, height;
    int flags;
}; uint8_t lf_raw[0x18]; } BuildPieceCopy;

/* The colors of a building part. Colors 4 to 8 are the team colors. */
typedef union BuildingPart { struct {
    vec3 colors[64];
}; uint8_t lf_raw[0x300]; } BuildingPart;

typedef union Newspaper { struct {
    int num_lines;
    char lines[1024][256];
    int texture_done;   /* +0x40004 the client writes 1 after it draws the texture. A new text writes 0 */
}; uint8_t lf_raw[0x40008]; } Newspaper;

SR_STATIC_ASSERT(sizeof(BuildingCell) == 0x48, "BuildingCell");
SR_STATIC_ASSERT(offsetof(BuildingCell, tex_outer) == 0x18, "BuildingCell.tex_outer");
SR_STATIC_ASSERT(sizeof(FloorplanCell) == 0x48, "FloorplanCell");
SR_STATIC_ASSERT(offsetof(FloorplanCell, tex_inner) == 0x2c, "FloorplanCell.tex_inner");
SR_STATIC_ASSERT(sizeof(BuildingArea) == 0x18, "BuildingArea");
SR_STATIC_ASSERT(sizeof(BuildPieceCopy) == 0x18, "BuildPieceCopy");
SR_STATIC_ASSERT(sizeof(BuildingPart) == 0x300, "BuildingPart");
SR_STATIC_ASSERT(sizeof(Newspaper) == 0x40008, "Newspaper");

typedef struct BlockSurface {
    int unused_00;
    int nu, nv, tu, tv;
    vec3 ctrl[16];
    float uv[16][2];
    int slot, auto_side;
} BlockSurface;

typedef struct BlockBox {
    vec3 verts[8];
    int slots[6];
    int faces;
} BlockBox;

/* A chunk of an area: 8 x 8 x 8 sectors (Area.chunks). */
typedef union AreaChunk { struct {
    int used;           /* +0x000 area_getnextchunk takes a chunk with 0 */
    int sectors[512];   /* +0x004 the BlockSector of each sector, or -1: index x + 8 * z + 64 * y */
}; uint8_t lf_raw[0x804]; } AreaChunk;

/* A vertex of the outer mesh of a sector (BlockSector.verts). */
typedef struct SectorVertex {
    vec3 pos;
    vec3 normal;
    vec3 tangent;
    vec3 uv;            /* u, v and the layer of the texture */
    vec3 color;
    uint8_t pad_3c[4];
} SectorVertex;

/* A sector of 8 x 8 x 8 blocks of an area: the global area_sector holds 8192 records of
 * 0x6068 bytes after its first 0x40 bytes. Each block list has index x + 8 * z + 64 * y.
 * A block word: the high 3 bits give the kind (2 normal, 4 special, 6 link to the block at
 * x - bits 0..7, y - bits 16..23, z - bits 8..15). */
typedef union BlockSector { struct {
    int used;           /* +0x0000 area_getnextsector takes a sector with 0 */
    uint32_t blocks[512];           /* +0x0004 the outer blocks */
    uint16_t textures[512][8];      /* +0x0804 area_getblocktexture: one for each face of a block */
    uint32_t colors[512];
    uint32_t interior[512];         /* +0x3004 the blocks of the interiors */
    uint8_t interior_textures[512][8]; /* +0x3804 area_interior_getblocktexture */
    uint32_t cityobjects[512];      /* +0x4804 above 0: a city object type in bits 0..9, a turn of 90 degrees times bits 10..11 */
    int interior_models[4];
    int area;           /* +0x5014 area_createsector: the area of the sector */
    int pos[3];         /* +0x5018 area_createsector: the place of the sector in its chunk */
    int dirty;
    int num_verts;                  /* +0x5028 the outer mesh of the sector */
    SectorVertex *verts;            /* +0x502c */
    int num_tris;                   /* +0x5030 */
    int (*tris)[3];                 /* +0x5034 */
    int *tri_slots;                 /* +0x5038 the material of each triangle */
    vec3 *tri_normals;              /* +0x503c */
    int (*neighbors)[3];            /* +0x5040 the triangle on the other side of each edge, or -1 */
    vec3 (*edge_normals)[3];        /* +0x5044 the normal of that triangle, or zero */
    int num_meshes;
    SectorPart parts[256];          /* +0x504c the runs of triangles of the interior meshes */
    int unused_584c;
    uint8_t unk_5850[0x804];
    int near_camera;                /* +0x6054 not 0 when the sector is within 32 units of the camera */
    int interior_used[4];           /* +0x6058 not 0 when the interior of the slot is in use */
}; uint8_t lf_raw[0x6068]; } BlockSector;

SR_STATIC_ASSERT(offsetof(BlockSector, edge_normals) == 0x5044, "BlockSector.edge_normals");
/* The mesh pointers occupy the client part of a sector. */
typedef struct SectorShadowMesh {
    uint8_t pad_00[0x502c];
    uint8_t *vertices;
    int num_triangles;
    int (*triangles)[3];
    int *triangle_material;
    vec3 *normals;
    uint8_t pad_5040[4];
    vec3 (*edge_normals)[3];
    uint8_t pad_5048[0x1020];
} SectorShadowMesh;
SR_STATIC_ASSERT(sizeof(SectorShadowMesh) == sizeof(BlockSector), "SectorShadowMesh");
SR_STATIC_ASSERT(offsetof(SectorShadowMesh, edge_normals) == 0x5044, "SectorShadowMesh.edge_normals");


/* A corner of the mesh of an object (Object.verts). */
typedef union ObjectVertex { struct {
    vec3 pos;           /* +0x00 the world position (objectsimulation moves it with the particle) */
    int particle;       /* +0x0c index into Object.particles */
}; uint8_t lf_raw[0x10]; } ObjectVertex;

/* An axis of a BondBone: a row of Bone.rot and its Bone.axis_k. */
typedef union BondAxis { struct {
    vec3 dir;
    float k;
}; uint8_t lf_raw[0x10]; } BondAxis;

/* Bone record of the bond solver (BondHuman.bones). The solver copies the velocities of the
 * Bone here, adds the changes of each pass, and writes them back. */
typedef union BondBone { struct {
    vec3 vel;           /* +0x00 bondsimulation2 copies Bone+0x18 */
    float pad_0c;
    vec3 dv;            /* +0x10 bond_bodybody adds the change of vel */
    float pad_1c;
    vec3 ang_momentum;  /* +0x20 bondsetupcopy copies Bone.ang_momentum; the bonds add dw, bondhuman the balance turn */
    float pad_2c;
    vec3 w;             /* +0x30 the angular velocity: bondtest makes it from ang_momentum and the axes */
    float pad_3c;
    vec3 dw;            /* +0x40 bond_bodybody adds the change of w */
    float pad_4c;
    BondAxis axes[3];   /* +0x50 bondsetupcopy: Bone.rot[k] and Bone.axis_k[k] */
}; uint8_t lf_raw[0x80]; } BondBone;

/* Inventory slot. 8 per Human. */
typedef union InventorySlot { struct {
    int count;      /* +0x00 manager: quantity */
    int items[8];   /* +0x04 item_addhumanlink writes items[count]; manager: index into items[] */
}; uint8_t lf_raw[0x24]; } InventorySlot;

/* Account saved in user/server.srk (docs/formatos.md). */
typedef union Account { struct {
    uint32_t id[2];     /* +0x00 equal to Player.account_id */
    char name[32];      /* +0x08 */
    int name_locked;    /* +0x28 not saved to the file; createaccount writes 5 */
    int money;          /* +0x2c new account: 1000 */
    int playtime;       /* +0x30 logicsimulation_world adds 5 for each human; the stats file shows it divided by 10 */
    int look_a;        /* +0x34 rand() % 3 */
    int look_b;         /* +0x38 rand() & 7 */
    int look_c;         /* +0x3c rand() & 3 */
    uint8_t unk_40[8];
    int ban_time;       /* +0x48 serverrecv: above 0 drops the player. server_playermessage /bany writes it */
}; uint8_t lf_raw[0x4c]; } Account;

/* A voice slot of a Connection: one speaker that the client hears. */
typedef union VoiceSlot { struct {
    int active;         /* +0x00 */
    int player;         /* +0x04 the speaker */
    int human;          /* +0x08 the body of the speaker, -1 for a radio */
    int item;           /* +0x0c the radio item, -1 for a direct voice */
    uint8_t unk_10[0xc];
    float distance;     /* +0x1c calculateplayervoice writes it, addvoice reads it */
}; uint8_t lf_raw[0x20]; } VoiceSlot;

/* The score of a human or an object for a connection: it grows each tick until the entry is sent. */
typedef union NetPriority { struct {
    int score;          /* +0x00 packobjectpacket */
    uint8_t unk_04[0x18];
}; uint8_t lf_raw[0x1c]; } NetPriority;

/* An action of a player that the client sends: a menu choice, a chat text or an item action. */
typedef union PlayerAction { struct {
    int kind;           /* +0x00 0 menu, 1 chat, 2 item */
    int arg_a;          /* +0x04 menu id (8 bits), text length (6 bits), item a (16 bits) */
    int arg_b;          /* +0x08 menu value, chat mode (4 bits), item b (16 bits) */
    uint8_t unk_0c[8];
    char text[64];      /* +0x14 */
}; uint8_t lf_raw[0x54]; } PlayerAction;

/* An entry of a list of ObjectPacket: an id and the mode it is sent in. */
typedef union NetEntry { struct {
    int id;
    int mode;
}; uint8_t lf_raw[8]; } NetEntry;

/* packobjectpacket2: a human or an object that can go in the packet. */
typedef union NetCandidate { struct {
    int kind;           /* +0x00 0 human, 1 object */
    int id;
    int score;
}; uint8_t lf_raw[0xc]; } NetCandidate;

/* A door of a team record: the block it opens and its turn. */
typedef union DoorBlock { struct {
    int x, y, z;
    int turn;
}; uint8_t lf_raw[0x10]; } DoorBlock;

/* A stock of the market (createevent_updatestocks). */
typedef union Stock { struct {
    int shares;
    float price;        /* +0x04 */
    float open_price;
    int price_int;      /* +0x0c createevent_updatestocks writes (int)price */
    int stake;
}; uint8_t lf_raw[0x14]; } Stock;

/* A mission of a team. */
typedef union Mission { struct {
    int active;
    int scenario;
    int kind;
    int item;
    int partner;
    int partner_detail; /* The high partner nibble of a mission event. */
    uint8_t pad_18[8];
    int item_type;
    int cash;
    int expire;
    int site;
    int stake;
    int stake_min;
    float own_growth;
    float other_growth;
}; uint8_t lf_raw[0x40]; } Mission;

/* A car place at a team base. */
typedef union TeamCarSpot { struct {
    int used;
    vec3 pos;
    vec3 rot[3];
}; uint8_t lf_raw[0x34]; } TeamCarSpot;

/* An item in a saved inventory slot. */
typedef union SavedItem { struct {
    int type;
    int a;
    int b;
}; uint8_t lf_raw[0xc]; } SavedItem;

typedef union SavedSlot { struct {
    int count;
    SavedItem items[8];
}; uint8_t lf_raw[0x64]; } SavedSlot;

/* A threat seen by an AI player. */
typedef union Threat { struct {
    int human;
    vec3 pos;
    float level;
    int timer;
}; uint8_t lf_raw[0x18]; } Threat;

/* A guard place in a building. */
typedef union GuardSpot { struct {
    vec3 pos;
    int dir;
}; uint8_t lf_raw[0x10]; } GuardSpot;

/* One list of file names (listfiles): up to 1024 names of 64 bytes. */
typedef union FileListSlot { struct {
    int count;
    char name[1024][64];
}; uint8_t lf_raw[0x10004]; } FileListSlot;

/* The voice frames of one player (Speex.voice_ring): a ring of 64 frames that the client sends. */
typedef union VoiceRing { struct {
    int16_t samples[64][160]; /* +0x0000 */
    int head;           /* +0x5000 the next frame index */
    int unk_5004;
    int size[64];       /* +0x5008 */
    int mode[64];       /* +0x5108 */
    uint8_t data[64][256]; /* +0x5208 */
    int silence_ticks;  /* +0x9208 */
    int voice_off;      /* +0x920c 1 bit from the client: a speaker with it set is not heard */
}; uint8_t lf_raw[0x9210]; } VoiceRing;

/* A voice channel of the client: one of the 8 speakers that the client plays (global at RVA
 * 0xeca4bc0). The frames are in a ring of 64 as in VoiceRing. */
typedef union VoiceChannel { struct {
    int active;         /* +0x00 */
    int unk_04;
    int human;          /* +0x08 the body of the speaker, -1 for a radio */
    int item;           /* +0x0c the radio item, -1 for a direct voice */
    uint8_t unk_10[0x5010];
    int head;           /* +0x5020 the next frame index */
    int unk_5024;
    int size[64];       /* +0x5028 */
    int mode[64];       /* +0x5128 */
    uint8_t data[64][256]; /* +0x5228 */
    uint8_t unk_9228[0x20000];
}; uint8_t lf_raw[0x29228]; } VoiceChannel;



SR_STATIC_ASSERT(sizeof(vec3) == 12, "vec3");
SR_STATIC_ASSERT(sizeof(Bone) == 0xe0, "Bone");
SR_STATIC_ASSERT(offsetof(Bone, rot) == 0x30, "Bone.rot");
SR_STATIC_ASSERT(offsetof(Bone, mass) == 0x8c, "Bone.mass");
SR_STATIC_ASSERT(sizeof(InventorySlot) == 0x24, "InventorySlot");
SR_STATIC_ASSERT(sizeof(HumanJoint) == 0xc, "HumanJoint");
SR_STATIC_ASSERT(sizeof(HumanMuscle) == 0x30, "HumanMuscle");
SR_STATIC_ASSERT(sizeof(BondBone) == 0x80, "BondBone");
SR_STATIC_ASSERT(sizeof(BondAxis) == 0x10, "BondAxis");
SR_STATIC_ASSERT(sizeof(WheelBody) == 0xe8, "WheelBody");
SR_STATIC_ASSERT(sizeof(Wheel) == 0x98, "Wheel");
SR_STATIC_ASSERT(sizeof(CityObjectRec) == 0x54, "CityObjectRec");
SR_STATIC_ASSERT(sizeof(ObjectFace) == 0x40, "ObjectFace");
SR_STATIC_ASSERT(sizeof(ObjectVertex) == 0x10, "ObjectVertex");
SR_STATIC_ASSERT(sizeof(TrackPiece) == 0x578, "TrackPiece");
SR_STATIC_ASSERT(sizeof(CityBlock) == 0x30, "CityBlock");
SR_STATIC_ASSERT(sizeof(LevelIntersection) == 0xc, "LevelIntersection");
SR_STATIC_ASSERT(sizeof(LevelStreet) == 0x34, "LevelStreet");
SR_STATIC_ASSERT(sizeof(LevelBuildingType) == 0x4c, "LevelBuildingType");
SR_STATIC_ASSERT(sizeof(LevelBuilding) == 0x54, "LevelBuilding");
SR_STATIC_ASSERT(sizeof(MeshQuad) == 0x10, "MeshQuad");
SR_STATIC_ASSERT(sizeof(MeshTri) == 0xc, "MeshTri");
SR_STATIC_ASSERT(sizeof(TriTexCoords) == 0x18, "TriTexCoords");
SR_STATIC_ASSERT(sizeof(QuadTexCoords) == 0x20, "QuadTexCoords");
SR_STATIC_ASSERT(sizeof(ModelVertex) == 0x20, "ModelVertex");
SR_STATIC_ASSERT(sizeof(LandSector) == 0x14, "LandSector");
SR_STATIC_ASSERT(sizeof(LandIndexList) == 8, "LandIndexList");
SR_STATIC_ASSERT(sizeof(CityFace) == 0x18, "CityFace");
SR_STATIC_ASSERT(sizeof(CityObjectTypeRec) == 0x2418, "CityObjectTypeRec");
SR_STATIC_ASSERT(sizeof(AreaChunk) == 0x804, "AreaChunk");
SR_STATIC_ASSERT(sizeof(BlockSector) == 0x6068, "BlockSector");
SR_STATIC_ASSERT(offsetof(BlockSector, cityobjects) == 0x4804, "BlockSector.cityobjects");
SR_STATIC_ASSERT(offsetof(BlockSector, area) == 0x5014, "BlockSector.area");
SR_STATIC_ASSERT(offsetof(CityObjectTypeRec, faces) == 0xc0c, "CityObjectTypeRec.faces");
SR_STATIC_ASSERT(offsetof(TrackPiece, tris) == 0x258, "TrackPiece.tris");
SR_STATIC_ASSERT(offsetof(TrackPiece, center) == 0x498, "TrackPiece.center");
SR_STATIC_ASSERT(offsetof(TrackPiece, across) == 0x4f8, "TrackPiece.across");
SR_STATIC_ASSERT(offsetof(Wheel, slip) == 0x70, "Wheel.slip");
SR_STATIC_ASSERT(sizeof(RotorPoint) == 0x24, "RotorPoint");
SR_STATIC_ASSERT(offsetof(WheelBody, inv_inertia) == 0x78, "WheelBody.inv_inertia");
SR_STATIC_ASSERT(offsetof(WheelBody, particles) == 0x90, "WheelBody.particles");
SR_STATIC_ASSERT(offsetof(WheelBody, steer_side) == 0xdc, "WheelBody.steer_side");
SR_STATIC_ASSERT(offsetof(TrackPiece, box_min) == 0x560, "TrackPiece.box_min");
SR_STATIC_ASSERT(offsetof(TrackPiece, box_max) == 0x56c, "TrackPiece.box_max");
SR_STATIC_ASSERT(sizeof(Account) == 0x4c, "Account");
SR_STATIC_ASSERT(offsetof(Account, money) == 0x2c, "Account.money");
SR_STATIC_ASSERT(sizeof(VoiceSlot) == 0x20, "VoiceSlot");
SR_STATIC_ASSERT(sizeof(NetPriority) == 0x1c, "NetPriority");
SR_STATIC_ASSERT(sizeof(PlayerAction) == 0x54, "PlayerAction");
SR_STATIC_ASSERT(offsetof(PlayerAction, text) == 0x14, "PlayerAction.text");
SR_STATIC_ASSERT(sizeof(NetEntry) == 8, "NetEntry");
SR_STATIC_ASSERT(sizeof(NetCandidate) == 0xc, "NetCandidate");
SR_STATIC_ASSERT(sizeof(DoorBlock) == 0x10, "DoorBlock");
SR_STATIC_ASSERT(sizeof(Stock) == 0x14, "Stock");
SR_STATIC_ASSERT(sizeof(Mission) == 0x40, "Mission");
SR_STATIC_ASSERT(offsetof(Mission, item_type) == 0x20, "Mission.item_type");
SR_STATIC_ASSERT(offsetof(Mission, other_growth) == 0x3c, "Mission.other_growth");
SR_STATIC_ASSERT(sizeof(TeamCarSpot) == 0x34, "TeamCarSpot");
SR_STATIC_ASSERT(sizeof(SavedItem) == 0xc, "SavedItem");
SR_STATIC_ASSERT(sizeof(SavedSlot) == 0x64, "SavedSlot");
SR_STATIC_ASSERT(sizeof(Threat) == 0x18, "Threat");
SR_STATIC_ASSERT(sizeof(GuardSpot) == 0x10, "GuardSpot");
SR_STATIC_ASSERT(sizeof(FileListSlot) == 0x10004, "FileListSlot");
SR_STATIC_ASSERT(sizeof(VoiceRing) == 0x9210, "VoiceRing");
SR_STATIC_ASSERT(offsetof(VoiceRing, voice_off) == 0x920c, "VoiceRing.voice_off");
SR_STATIC_ASSERT(sizeof(VoiceChannel) == 0x29228, "VoiceChannel");
SR_STATIC_ASSERT(offsetof(VoiceChannel, head) == 0x5020, "VoiceChannel.head");
SR_STATIC_ASSERT(offsetof(VoiceSlot, distance) == 0x1c, "VoiceSlot.distance");
SR_STATIC_ASSERT(offsetof(Account, ban_time) == 0x48, "Account.ban_time");


/* scenario_event_data[]: record of 0x50 bytes. */
typedef union ScenarioEventData { struct {
    int first_low;                       /* +0x0000 Low part of the first scenario event word. */
    int second_low;                      /* +0x0004 Low part of the second scenario event word. */
    int second_high;                     /* +0x0008 High part of the second scenario event word. */
    int third;                           /* +0x000c Third scenario event word. */
    uint8_t pad_0010[0x34];
    int first_high;                      /* +0x0044 High part of the first scenario event word. */
    uint8_t pad_0048[0x8];
}; uint8_t lf_raw[0x50]; } ScenarioEventData;
SR_STATIC_ASSERT(sizeof(ScenarioEventData) == 0x50, "ScenarioEventData");
SR_STATIC_ASSERT(offsetof(ScenarioEventData, first_low) == 0x0, "ScenarioEventData.first_low");
SR_STATIC_ASSERT(offsetof(ScenarioEventData, second_low) == 0x4, "ScenarioEventData.second_low");
SR_STATIC_ASSERT(offsetof(ScenarioEventData, second_high) == 0x8, "ScenarioEventData.second_high");
SR_STATIC_ASSERT(offsetof(ScenarioEventData, third) == 0xc, "ScenarioEventData.third");
SR_STATIC_ASSERT(offsetof(ScenarioEventData, first_high) == 0x44, "ScenarioEventData.first_high");

/* editor_view[]: record of 0x48 bytes. */
typedef union EditorView { struct {
    float x;                             /* +0x0000 buildingedit_setup and leveledit_setup: the viewport of the editor, 32 */
    float y;                             /* +0x0004 the viewport: 32 */
    float width;                         /* +0x0008 the viewport: 768 */
    float height;                        /* +0x000c the viewport: 576 */
    vec3 camera;                         /* +0x0010 the camera place: 12 0 9 for the building editor, 160 0 160 for the level editor */
    float orientation[9];                /* +0x001c the camera turns by pi/2 about its first row: it looks down */
    float zoom;                          /* +0x0040 12 for the building editor, 64 for the level editor */
    float scale;                         /* +0x0044 0.75 */
}; uint8_t lf_raw[0x48]; } EditorView;
SR_STATIC_ASSERT(sizeof(EditorView) == 0x48, "EditorView");
SR_STATIC_ASSERT(offsetof(EditorView, x) == 0x0, "EditorView.x");
SR_STATIC_ASSERT(offsetof(EditorView, y) == 0x4, "EditorView.y");
SR_STATIC_ASSERT(offsetof(EditorView, width) == 0x8, "EditorView.width");
SR_STATIC_ASSERT(offsetof(EditorView, height) == 0xc, "EditorView.height");
SR_STATIC_ASSERT(offsetof(EditorView, camera) == 0x10, "EditorView.camera");
SR_STATIC_ASSERT(offsetof(EditorView, orientation) == 0x1c, "EditorView.orientation");
SR_STATIC_ASSERT(offsetof(EditorView, zoom) == 0x40, "EditorView.zoom");
SR_STATIC_ASSERT(offsetof(EditorView, scale) == 0x44, "EditorView.scale");

/* player[]: record of 0x2408 bytes. */
typedef union Player { struct {
    int active;                          /* +0x0000 createplayer writes 1 */
    char name[32];                       /* +0x0004 createaccount copies 32 bytes to the account */
    uint32_t account_id[2];              /* +0x0024 createaccount compares with account+0x00 and +0x04 */
    int is_admin;                        /* +0x002c server_playermessage /admin */
    int admin_tries;                     /* +0x0030 server_playermessage /admin: fewer than 5 tries */
    int account;                         /* +0x0034 serverrecv: createaccount result, an index into the accounts */
    int chat_block;                      /* +0x0038 server_playermessage returns 1 when above 0 (likely a mute) */
    int ready;                           /* +0x003c economysimulation pays it when above 0; menu 2 value 5 writes 1; resetgame writes 0; logicsimulation_round starts the round when all humans have it */
    int money;                           /* +0x0040 createplayer writes 50000; manager (black_market.c) uses it as the balance; logic_gunstore_buy */
    int godmode;                         /* +0x0044 server_playermessage /godmode xors it; bulletsimulation: no hit on the human of a player with it */
    int net_worth;                       /* +0x0048 drawplayerinfo writes the money plus the value of the stocks; the player list shows it */
    int num_purchases;                   /* +0x004c logic_gunstore_buy and logic_playeractions: limit < 10 */
    int num_cars;                        /* +0x0050 logic_cardealer_buy: limit < 3, adds 1; the day reset subtracts 1 */
    int small_bills;                     /* +0x0054 logic_playeractions menus 11 and 12: bills 1 and 2 add 1, limit < 40; the day reset writes 0 */
    int checkpoints;                     /* +0x0058 logicsimulation_driving: the number of checkpoints reached; resetgame writes 0 */
    uint32_t checkpoint_mask;            /* +0x005c logicsimulation_driving: bit i = checkpoint i reached */
    int round_points;                    /* +0x0060 resetgame writes 0; drawdisplay shows it as the left number of the round score line */
    int team;                            /* +0x0064 createplayer writes 7; createhuman copies it to human.team; logic_addteamcash */
    int countdown;                       /* +0x0068 logicsimulation_round subtracts 1 while above 0 (no group 6 code writes it) */
    int stocks;                          /* +0x006c playerbuystock/playersellstock; economysimulation */
    int top_of_team;                     /* +0x0070 economysimulation: 1 for the player with the most assets of each team; itemweaponsimulation lets only this player shoot outside game state 2 */
    int unused_74;                       /* +0x0074 resetgame writes 0 (grep for a reader first) */
    int human_id;                        /* +0x0078 createplayer writes -1; manager: the player's body */
    float input_axes[4];                 /* +0x007c getinputs_human/car/heli write floats */
    float yaw;                           /* +0x008c manager (ANALISE-NPCS.md): player yaw */
    float input_pitch;                   /* +0x0090 getinputs_* write it; neighbor of yaw (likely) */
    float input_extra[2];                /* +0x0094 serverrecv reads it from the network together with the axes (2 floats after input_pitch) */
    uint32_t input_buttons;              /* +0x009c getinputs_* write bits */
    uint32_t input_buttons_prev;         /* +0x00a0 playersimulation copies input_buttons here at the end of each tick */
    float look_yaw;                      /* +0x00a4 serversend: Human.axis copied, packangle 16 */
    float look_pitch;                    /* +0x00a8 serversend: Human.pitch copied, packangle 16 */
    int move_mode;                       /* +0x00ac rename hud_mode: playersimulation copies it to Human.move_mode; resetgame writes 1. Users: src/net/server.c:471 */
    float zoom_target;                   /* +0x00b0 getinputs wheel selects zoom */
    float zoom;                          /* +0x00b4 getinputs smooths zoom and scales mouse motion */
    float body_param;                    /* +0x00b8 createplayer writes 1.0; createhuman copies it to Human.body_param */
    int leave_ticks;                     /* +0x00bc logicsimulation_world: ticks outside the base with button 0x40000 down; at 180 the player leaves the team */
    uint8_t pad_00c0[0x4];
    int crouch_toggle;                   /* +0x00c4 getinputs_human control key toggles crouch */
    int input_mode;                      /* +0x00c8 getinputs selects 0 for no body and 1 for human and 2 for car and 3 for helicopter; serverrecv reads eight bits */
    int unused_cc;                       /* +0x00cc resetgame writes 0 for the test player next to input_mode. No reader in the server */
    int held_item_previous;              /* +0x00d0 getinputs_human detects a door in the selected hand */
    int menu;                            /* +0x00d4 playermenu compares with 1 and 2; logic_player writes 9 */
    int menu_building;                   /* +0x00d8 logic_cardealer_buy uses it as an index (stride 0x9dc); serversend sends 16 bits */
    int menu_previous;                   /* +0x00dc getinputs detects menu transitions */
    int menu_action;                     /* +0x00e0 getinputs queues a menu action and clears it */
    int num_actions;                     /* +0x00e4 player_addaction_chat/menu: action index (stride 0x54) */
    int action_tail;                     /* +0x00e8 clientrecv */
    PlayerAction actions[64];            /* +0x00ec serverrecv type 4 writes the ring; player_addaction_chat/menu */
    int hud_health;                      /* +0x15ec serversend: 8 bits */
    int hud_value6;                      /* +0x15f0 serversend: 6 bits */
    int hud_value8;                      /* +0x15f4 serversend: 8 bits */
    InventorySlot hud_inventory[7];      /* +0x15f8 serversend: count 4 bits and 8 items of 16 bits */
    uint8_t pad_16f4[0x24];
    SavedSlot saved_items[8];            /* +0x1718 player_saveinventory, economysimulation, player_loadinventory; createplayer clears the 8 counts (0x1718 + 8 * 0x64 = is_bot) */
    int is_bot;                          /* +0x1a38 scenario_createchase writes 1; logicsimulation_round filters == 0; manager: bots do not buy */
    int ai_chase;                        /* +0x1a3c scenario_createchase writes 1; ai_playercar: lateral 32 not 16, faster, lane changes, ignores red lights */
    int lane_cooldown;                   /* +0x1a40 ai_playercar: 60 after a lane change, counts down */
    int ai_waypoint;                     /* +0x1a44 ai_playercar/ai_car_nextwaypoint: index into waypoints (stride 0x1c at +0x1a4c) */
    int num_path;                        /* +0x1a48 resetgame/scenario_createtraffic2: counter of the list waypoints at +0x1a4c (stride 0x1c) */
    AiWaypoint waypoints[64];            /* +0x1a4c stride 0x1c; ai_waypoint indexes it; scenario_createtraffic2 writes [num_path] */
    int ai_dest_x;                       /* +0x214c ai_car_nextwaypoint: block x of the target intersection; a new random one when reached */
    int ai_dest_z;                       /* +0x2150 ai_car_nextwaypoint: block z of the target intersection */
    int wait_isec;                       /* +0x2154 ai_playercar: the intersection of a light the car waits at, -1 none */
    int wait_light;                      /* +0x2158 ai_playercar: the light count seen at wait_isec */
    int ai_wait;                         /* +0x215c playerai: the AI does nothing while above 0 and subtracts 1 */
    int stuck_ticks;                     /* +0x2160 ai_playercar: ticks with no speed; at 0xb4 the car backs out, 0 again at 0x140 */
    int ai_wreck_ticks;                  /* +0x2164 playerai: ticks in a vehicle with health < 1; above 0xb3 the AI presses 0x800 (get out) */
    int num_threats;                     /* +0x2168 ai_assessthreats: loop and limit < 0x10 */
    int ai_target;                       /* +0x216c ai_assessthreats: the index of the nearest threat with level > 8; playerai aims at it */
    Threat threats[16];                  /* +0x2170 ai_assessthreats: limit num_threats < 16; 0x2170 + 16 * 0x18 = 0x22f0 */
    int despawn_time;                    /* +0x22f0 scenario_*: the world clock when the bot goes; logicsimulation_world deletes the bot after it */
    vec3 colors[4];                      /* +0x22f4 createplayer initializes 4 vectors; createhuman copies them to human+0x2a5c (likely: clothes colors) */
    uint8_t pad_2324[0x90];
    int look_a;                          /* +0x23b4 createplayer: rand() % 3; equal to account.look_a */
    int look_b;                          /* +0x23b8 createplayer: rand() & 7 */
    int look_c;                          /* +0x23bc createplayer: rand() & 3 */
    int look_d;                          /* +0x23c0 logic_suits_buy row 1 writes 1 and Human.look_d; events.c packs it with look_a..c */
    int look_e;                          /* +0x23c4 logic_suits_buy row 2; as look_d */
    char orig_text[64];                  /* +0x23c8 server_playermessage: the text before the chat filter. packevent sends it to the own player */
}; uint8_t lf_raw[0x2408]; } Player;
SR_STATIC_ASSERT(sizeof(Player) == 0x2408, "Player");
SR_STATIC_ASSERT(offsetof(Player, active) == 0x0, "Player.active");
SR_STATIC_ASSERT(offsetof(Player, name) == 0x4, "Player.name");
SR_STATIC_ASSERT(offsetof(Player, account_id) == 0x24, "Player.account_id");
SR_STATIC_ASSERT(offsetof(Player, is_admin) == 0x2c, "Player.is_admin");
SR_STATIC_ASSERT(offsetof(Player, admin_tries) == 0x30, "Player.admin_tries");
SR_STATIC_ASSERT(offsetof(Player, account) == 0x34, "Player.account");
SR_STATIC_ASSERT(offsetof(Player, chat_block) == 0x38, "Player.chat_block");
SR_STATIC_ASSERT(offsetof(Player, ready) == 0x3c, "Player.ready");
SR_STATIC_ASSERT(offsetof(Player, money) == 0x40, "Player.money");
SR_STATIC_ASSERT(offsetof(Player, godmode) == 0x44, "Player.godmode");
SR_STATIC_ASSERT(offsetof(Player, net_worth) == 0x48, "Player.net_worth");
SR_STATIC_ASSERT(offsetof(Player, num_purchases) == 0x4c, "Player.num_purchases");
SR_STATIC_ASSERT(offsetof(Player, num_cars) == 0x50, "Player.num_cars");
SR_STATIC_ASSERT(offsetof(Player, small_bills) == 0x54, "Player.small_bills");
SR_STATIC_ASSERT(offsetof(Player, checkpoints) == 0x58, "Player.checkpoints");
SR_STATIC_ASSERT(offsetof(Player, checkpoint_mask) == 0x5c, "Player.checkpoint_mask");
SR_STATIC_ASSERT(offsetof(Player, round_points) == 0x60, "Player.round_points");
SR_STATIC_ASSERT(offsetof(Player, team) == 0x64, "Player.team");
SR_STATIC_ASSERT(offsetof(Player, countdown) == 0x68, "Player.countdown");
SR_STATIC_ASSERT(offsetof(Player, stocks) == 0x6c, "Player.stocks");
SR_STATIC_ASSERT(offsetof(Player, top_of_team) == 0x70, "Player.top_of_team");
SR_STATIC_ASSERT(offsetof(Player, unused_74) == 0x74, "Player.unused_74");
SR_STATIC_ASSERT(offsetof(Player, human_id) == 0x78, "Player.human_id");
SR_STATIC_ASSERT(offsetof(Player, input_axes) == 0x7c, "Player.input_axes");
SR_STATIC_ASSERT(offsetof(Player, yaw) == 0x8c, "Player.yaw");
SR_STATIC_ASSERT(offsetof(Player, input_pitch) == 0x90, "Player.input_pitch");
SR_STATIC_ASSERT(offsetof(Player, input_extra) == 0x94, "Player.input_extra");
SR_STATIC_ASSERT(offsetof(Player, input_buttons) == 0x9c, "Player.input_buttons");
SR_STATIC_ASSERT(offsetof(Player, input_buttons_prev) == 0xa0, "Player.input_buttons_prev");
SR_STATIC_ASSERT(offsetof(Player, look_yaw) == 0xa4, "Player.look_yaw");
SR_STATIC_ASSERT(offsetof(Player, look_pitch) == 0xa8, "Player.look_pitch");
SR_STATIC_ASSERT(offsetof(Player, move_mode) == 0xac, "Player.move_mode");
SR_STATIC_ASSERT(offsetof(Player, zoom_target) == 0xb0, "Player.zoom_target");
SR_STATIC_ASSERT(offsetof(Player, zoom) == 0xb4, "Player.zoom");
SR_STATIC_ASSERT(offsetof(Player, body_param) == 0xb8, "Player.body_param");
SR_STATIC_ASSERT(offsetof(Player, leave_ticks) == 0xbc, "Player.leave_ticks");
SR_STATIC_ASSERT(offsetof(Player, crouch_toggle) == 0xc4, "Player.crouch_toggle");
SR_STATIC_ASSERT(offsetof(Player, input_mode) == 0xc8, "Player.input_mode");
SR_STATIC_ASSERT(offsetof(Player, unused_cc) == 0xcc, "Player.unused_cc");
SR_STATIC_ASSERT(offsetof(Player, held_item_previous) == 0xd0, "Player.held_item_previous");
SR_STATIC_ASSERT(offsetof(Player, menu) == 0xd4, "Player.menu");
SR_STATIC_ASSERT(offsetof(Player, menu_building) == 0xd8, "Player.menu_building");
SR_STATIC_ASSERT(offsetof(Player, menu_previous) == 0xdc, "Player.menu_previous");
SR_STATIC_ASSERT(offsetof(Player, menu_action) == 0xe0, "Player.menu_action");
SR_STATIC_ASSERT(offsetof(Player, num_actions) == 0xe4, "Player.num_actions");
SR_STATIC_ASSERT(offsetof(Player, action_tail) == 0xe8, "Player.action_tail");
SR_STATIC_ASSERT(offsetof(Player, actions) == 0xec, "Player.actions");
SR_STATIC_ASSERT(offsetof(Player, hud_health) == 0x15ec, "Player.hud_health");
SR_STATIC_ASSERT(offsetof(Player, hud_value6) == 0x15f0, "Player.hud_value6");
SR_STATIC_ASSERT(offsetof(Player, hud_value8) == 0x15f4, "Player.hud_value8");
SR_STATIC_ASSERT(offsetof(Player, hud_inventory) == 0x15f8, "Player.hud_inventory");
SR_STATIC_ASSERT(offsetof(Player, saved_items) == 0x1718, "Player.saved_items");
SR_STATIC_ASSERT(offsetof(Player, is_bot) == 0x1a38, "Player.is_bot");
SR_STATIC_ASSERT(offsetof(Player, ai_chase) == 0x1a3c, "Player.ai_chase");
SR_STATIC_ASSERT(offsetof(Player, lane_cooldown) == 0x1a40, "Player.lane_cooldown");
SR_STATIC_ASSERT(offsetof(Player, ai_waypoint) == 0x1a44, "Player.ai_waypoint");
SR_STATIC_ASSERT(offsetof(Player, num_path) == 0x1a48, "Player.num_path");
SR_STATIC_ASSERT(offsetof(Player, waypoints) == 0x1a4c, "Player.waypoints");
SR_STATIC_ASSERT(offsetof(Player, ai_dest_x) == 0x214c, "Player.ai_dest_x");
SR_STATIC_ASSERT(offsetof(Player, ai_dest_z) == 0x2150, "Player.ai_dest_z");
SR_STATIC_ASSERT(offsetof(Player, wait_isec) == 0x2154, "Player.wait_isec");
SR_STATIC_ASSERT(offsetof(Player, wait_light) == 0x2158, "Player.wait_light");
SR_STATIC_ASSERT(offsetof(Player, ai_wait) == 0x215c, "Player.ai_wait");
SR_STATIC_ASSERT(offsetof(Player, stuck_ticks) == 0x2160, "Player.stuck_ticks");
SR_STATIC_ASSERT(offsetof(Player, ai_wreck_ticks) == 0x2164, "Player.ai_wreck_ticks");
SR_STATIC_ASSERT(offsetof(Player, num_threats) == 0x2168, "Player.num_threats");
SR_STATIC_ASSERT(offsetof(Player, ai_target) == 0x216c, "Player.ai_target");
SR_STATIC_ASSERT(offsetof(Player, threats) == 0x2170, "Player.threats");
SR_STATIC_ASSERT(offsetof(Player, despawn_time) == 0x22f0, "Player.despawn_time");
SR_STATIC_ASSERT(offsetof(Player, colors) == 0x22f4, "Player.colors");
SR_STATIC_ASSERT(offsetof(Player, look_a) == 0x23b4, "Player.look_a");
SR_STATIC_ASSERT(offsetof(Player, look_b) == 0x23b8, "Player.look_b");
SR_STATIC_ASSERT(offsetof(Player, look_c) == 0x23bc, "Player.look_c");
SR_STATIC_ASSERT(offsetof(Player, look_d) == 0x23c0, "Player.look_d");
SR_STATIC_ASSERT(offsetof(Player, look_e) == 0x23c4, "Player.look_e");
SR_STATIC_ASSERT(offsetof(Player, orig_text) == 0x23c8, "Player.orig_text");

/* human[]: record of 0x2b64 bytes. */
typedef union Human { struct {
    int active;                          /* +0x0000 createhuman writes 1 */
    int has_physics;                     /* +0x0004 humansimulation writes 1, and 0 while the human sits in a vehicle; bondsimulation2 solves only the humans with it */
    int player_id;                       /* +0x0008 createhuman: parameter 3 (owner) */
    int account;                         /* +0x000c deleteplayer keeps the account index of a player who leaves; humansimulation takes 5% of the money above 10000 when that human dies; -1: none */
    int particle_id;                     /* +0x0010 deleteparticle renames this reference when the last particle moves. */
    int vehicle_id;                      /* +0x0014 createhuman writes -1; packobjectpacket sends it if != -1 */
    int vehicle_seat;                    /* +0x0018 playerai compares with 0 (driver) and 1 */
    int last_vehicle;                    /* +0x001c humansimulation: the vehicle the human sat in; the type 4 bonds against it start soft; -1 when last_vehicle_timer ends */
    int last_vehicle_timer;              /* +0x0020 humansimulation writes 100 in a vehicle and counts it down on foot */
    int despawn_timer;                   /* +0x0024 createhuman writes 0xe10 (3600) (likely) */
    int health;                          /* +0x0028 createhuman writes 100; manager: health */
    uint8_t pad_002c[0x4];
    int exit_timer;                      /* +0x0030 humansimulation counts it up while button 0x800 is down in a vehicle; the human gets out when it passes 30 + speed * 60 */
    int protect_timer;                   /* +0x0034 createhuman: 3 to 6 times 3600 ticks; counts down; a team kill of a human with it above 0 costs a tax (bulletsimulation, humansimulation) */
    int on_ground;                       /* +0x0038 humansimulation writes 0, and 1 when the ground test under the feet finds the ground */
    int move_mode;                       /* +0x003c playersimulation: from the client; humansimulation walks at 0.15, 0.05 (1) or 0.025 (2); human_calculatearmangles: 2 raises the arms */
    uint8_t pad_0040[0x4];
    int stun_timer;                      /* +0x0044 bulletsimulation writes 3 (or 6) times the damage; humansimulation counts it down and makes the muscles weak while it runs */
    vec3 pos;                            /* +0x0048 manager: global position; logic_playeractions uses it in pointinsidebase */
    vec3 vel;                            /* +0x0054 follows pos; humansimulation: the time to get out of a vehicle grows with its length */
    float axis;                          /* +0x0060 getinputs_human: debug label "humanaxis" */
    float pitch;                         /* +0x0064 human_calculatearmangles multiplies it by a constant (likely: vertical angle) */
    uint8_t pad_0068[0x18];
    float vehicle_axis;                  /* +0x0080 humansimulation: view_axis while in a vehicle (0 on foot); axis = the object turn + vehicle_axis */
    float vehicle_pitch;                 /* +0x0084 humansimulation: view_pitch while in a vehicle (0 on foot) */
    uint8_t pad_0088[0x4];
    float stance;                        /* +0x008c humansimulation moves it toward 1.0 (0.625 while button 8, crouch, is down) by 1/64 each tick */
    uint8_t pad_0090[0x8];
    float body_param;                    /* +0x0098 createhuman: Player.body_param, or 1.0 for a human with no player; no other code reads it */
    float input_axes[4];                 /* +0x009c playersimulation: the analog inputs from the client; walking uses [1] sideways and [3] forward; the driver copies all 4 to Object.drive_input */
    float view_axis;                     /* +0x00ac playersimulation: the view angle from the client; on foot humansimulation copies it to axis */
    float view_pitch;                    /* +0x00b0 playersimulation: the view pitch from the client; on foot humansimulation copies it to pitch */
    float arm_axis;                      /* +0x00b4 playersimulation writes Player.input_extra[0] */
    float arm_pitch;                     /* +0x00b8 playersimulation writes Player.input_extra[1] */
    uint32_t input_buttons;              /* +0x00bc humansimulation tests bits &1 &8 &0x10 */
    uint32_t input_buttons_prev;         /* +0x00c0 createhuman writes 0x3c0; bit tests like +0xbc (likely: buttons of the previous frame) */
    uint8_t pad_00c4[0x4];
    Bone bones[15];                      /* +0x00c8 createhuman: loop of 15 with stride 0xe0 */
    uint8_t pad_0de8[0xe0];
    int num_muscles;                     /* +0x0ec8 human_createmuscleball appends to the list at +0xecc */
    HumanMuscle muscles[128];            /* +0x0ecc human_createmuscleball (stride 0x30); the list ends at the joints (+0x26cc) */
    int num_joints;                      /* +0x26cc createjointbond appends to the list at +0x26d0 */
    HumanJoint joints[32];               /* +0x26d0 createjointbond (stride 0xc); createhuman uses floats from +0x2870 */
    uint8_t pad_2850[0x20];
    vec3 spawn_pos;                      /* +0x2870 createhuman: the place of the new human; no other code reads it */
    uint8_t pad_287c[0x40];
    vec3 spawn_pos2;                     /* +0x28bc createhuman: the place of the new human; no other code reads it */
    uint8_t pad_28c8[0x48];
    float recoil[2];                     /* +0x2910 itemweaponsimulation adds (recoil + random) * 0.25 and random.y * 0.25 (the server does not read it) */
    float walk_phase;                    /* +0x2918 humansimulation adds the step length and wraps it at 2 pi; human_calculatelegangles takes its sine */
    InventorySlot inventory[8];          /* +0x291c createhuman: loop of 8 with stride 0x24; manager: count +0 and item +4 */
    HandGrip hand_grips[2];              /* +0x2a3c human_itemsimulation: the hand target on a held door */
    vec3 colors[4];                      /* +0x2a5c createhuman copies from player.colors */
    uint8_t pad_2a8c[0x90];
    int bleeding;                        /* +0x2b1c manager: knife writes 1 (likely: bleeding) */
    float body_strength;                 /* +0x2b20 humansimulation: 1.0, lower below 25 health with a wobble; the muscle stiffness and the balance limit use it */
    int reload_timer;                    /* +0x2b24 human_itemsimulation writes 60 after a magazine moves and counts it down */
    int bubbles;                         /* +0x2b28 frame_drawmessages sets it to 0 each frame and adds 1 for each chat bubble over the human */
    int team;                            /* +0x2b2c createhuman copies from player.team */
    int look_b;                          /* +0x2b30 createhuman copies from player.look_b */
    int look_c;                          /* +0x2b34 createhuman copies from player.look_c */
    int look_a;                          /* +0x2b38 createhuman copies from player.look_a */
    int look_d;                          /* +0x2b3c logic_suits_buy copies Player.look_d (the client reads it) */
    int look_e;                          /* +0x2b40 as look_d */
    int net_tick;                        /* +0x2b44 unpackobjectpacket: the tick of the last state of the human */
    vec3 net_pos;                        /* +0x2b48 unpackobjectpacket: the place at net_tick */
    int net_tick_prev;                   /* +0x2b54 unpackobjectpacket: the tick of the state before */
    vec3 net_pos_prev;                   /* +0x2b58 unpackobjectpacket: the place at net_tick_prev */
}; uint8_t lf_raw[0x2b64]; } Human;
SR_STATIC_ASSERT(sizeof(Human) == 0x2b64, "Human");
SR_STATIC_ASSERT(offsetof(Human, active) == 0x0, "Human.active");
SR_STATIC_ASSERT(offsetof(Human, has_physics) == 0x4, "Human.has_physics");
SR_STATIC_ASSERT(offsetof(Human, player_id) == 0x8, "Human.player_id");
SR_STATIC_ASSERT(offsetof(Human, account) == 0xc, "Human.account");
SR_STATIC_ASSERT(offsetof(Human, particle_id) == 0x10, "Human.particle_id");
SR_STATIC_ASSERT(offsetof(Human, vehicle_id) == 0x14, "Human.vehicle_id");
SR_STATIC_ASSERT(offsetof(Human, vehicle_seat) == 0x18, "Human.vehicle_seat");
SR_STATIC_ASSERT(offsetof(Human, last_vehicle) == 0x1c, "Human.last_vehicle");
SR_STATIC_ASSERT(offsetof(Human, last_vehicle_timer) == 0x20, "Human.last_vehicle_timer");
SR_STATIC_ASSERT(offsetof(Human, despawn_timer) == 0x24, "Human.despawn_timer");
SR_STATIC_ASSERT(offsetof(Human, health) == 0x28, "Human.health");
SR_STATIC_ASSERT(offsetof(Human, exit_timer) == 0x30, "Human.exit_timer");
SR_STATIC_ASSERT(offsetof(Human, protect_timer) == 0x34, "Human.protect_timer");
SR_STATIC_ASSERT(offsetof(Human, on_ground) == 0x38, "Human.on_ground");
SR_STATIC_ASSERT(offsetof(Human, move_mode) == 0x3c, "Human.move_mode");
SR_STATIC_ASSERT(offsetof(Human, stun_timer) == 0x44, "Human.stun_timer");
SR_STATIC_ASSERT(offsetof(Human, pos) == 0x48, "Human.pos");
SR_STATIC_ASSERT(offsetof(Human, vel) == 0x54, "Human.vel");
SR_STATIC_ASSERT(offsetof(Human, axis) == 0x60, "Human.axis");
SR_STATIC_ASSERT(offsetof(Human, pitch) == 0x64, "Human.pitch");
SR_STATIC_ASSERT(offsetof(Human, vehicle_axis) == 0x80, "Human.vehicle_axis");
SR_STATIC_ASSERT(offsetof(Human, vehicle_pitch) == 0x84, "Human.vehicle_pitch");
SR_STATIC_ASSERT(offsetof(Human, stance) == 0x8c, "Human.stance");
SR_STATIC_ASSERT(offsetof(Human, body_param) == 0x98, "Human.body_param");
SR_STATIC_ASSERT(offsetof(Human, input_axes) == 0x9c, "Human.input_axes");
SR_STATIC_ASSERT(offsetof(Human, view_axis) == 0xac, "Human.view_axis");
SR_STATIC_ASSERT(offsetof(Human, view_pitch) == 0xb0, "Human.view_pitch");
SR_STATIC_ASSERT(offsetof(Human, arm_axis) == 0xb4, "Human.arm_axis");
SR_STATIC_ASSERT(offsetof(Human, arm_pitch) == 0xb8, "Human.arm_pitch");
SR_STATIC_ASSERT(offsetof(Human, input_buttons) == 0xbc, "Human.input_buttons");
SR_STATIC_ASSERT(offsetof(Human, input_buttons_prev) == 0xc0, "Human.input_buttons_prev");
SR_STATIC_ASSERT(offsetof(Human, bones) == 0xc8, "Human.bones");
SR_STATIC_ASSERT(offsetof(Human, num_muscles) == 0xec8, "Human.num_muscles");
SR_STATIC_ASSERT(offsetof(Human, muscles) == 0xecc, "Human.muscles");
SR_STATIC_ASSERT(offsetof(Human, num_joints) == 0x26cc, "Human.num_joints");
SR_STATIC_ASSERT(offsetof(Human, joints) == 0x26d0, "Human.joints");
SR_STATIC_ASSERT(offsetof(Human, spawn_pos) == 0x2870, "Human.spawn_pos");
SR_STATIC_ASSERT(offsetof(Human, spawn_pos2) == 0x28bc, "Human.spawn_pos2");
SR_STATIC_ASSERT(offsetof(Human, recoil) == 0x2910, "Human.recoil");
SR_STATIC_ASSERT(offsetof(Human, walk_phase) == 0x2918, "Human.walk_phase");
SR_STATIC_ASSERT(offsetof(Human, inventory) == 0x291c, "Human.inventory");
SR_STATIC_ASSERT(offsetof(Human, hand_grips) == 0x2a3c, "Human.hand_grips");
SR_STATIC_ASSERT(offsetof(Human, colors) == 0x2a5c, "Human.colors");
SR_STATIC_ASSERT(offsetof(Human, bleeding) == 0x2b1c, "Human.bleeding");
SR_STATIC_ASSERT(offsetof(Human, body_strength) == 0x2b20, "Human.body_strength");
SR_STATIC_ASSERT(offsetof(Human, reload_timer) == 0x2b24, "Human.reload_timer");
SR_STATIC_ASSERT(offsetof(Human, bubbles) == 0x2b28, "Human.bubbles");
SR_STATIC_ASSERT(offsetof(Human, team) == 0x2b2c, "Human.team");
SR_STATIC_ASSERT(offsetof(Human, look_b) == 0x2b30, "Human.look_b");
SR_STATIC_ASSERT(offsetof(Human, look_c) == 0x2b34, "Human.look_c");
SR_STATIC_ASSERT(offsetof(Human, look_a) == 0x2b38, "Human.look_a");
SR_STATIC_ASSERT(offsetof(Human, look_d) == 0x2b3c, "Human.look_d");
SR_STATIC_ASSERT(offsetof(Human, look_e) == 0x2b40, "Human.look_e");
SR_STATIC_ASSERT(offsetof(Human, net_tick) == 0x2b44, "Human.net_tick");
SR_STATIC_ASSERT(offsetof(Human, net_pos) == 0x2b48, "Human.net_pos");
SR_STATIC_ASSERT(offsetof(Human, net_tick_prev) == 0x2b54, "Human.net_tick_prev");
SR_STATIC_ASSERT(offsetof(Human, net_pos_prev) == 0x2b58, "Human.net_pos_prev");

/* item[]: record of 0x1ac bytes. */
typedef union Item { struct {
    int active;                          /* +0x0000 createitem writes 1 */
    int has_physics;                     /* +0x0004 bondsimulation2 clears the velocity changes only of the active items with it (the same role as human.has_physics) */
    int at_rest;                         /* +0x0008 itemsimulation writes 1 when more than 3 corners touch and vel, its change and angvel are small; it skips the physics of an item with it; human_itemsimulation clears it for held items */
    int type;                            /* +0x000c createitem: parameter 1 (item type) */
    float mass;                          /* +0x0010 createitem: itemtype+4; bondsimulation2 uses it in the mass ratio with Bone.mass */
    int time_to_live;                    /* +0x0014 itemtimetolive subtracts 1 when the value is below 0xffff and deletes the item at 0; createitem writes 0xffff (no limit); item_removebill writes 0 when the last bill goes */
    int parent_human;                    /* +0x0018 createitem writes -1 (likely) */
    int parent_item;                     /* +0x001c createitem writes -1 (likely) */
    int parent_slot;                     /* +0x0020 clientrecv: index * 0x24 + 0x291c (InventorySlot of the body) */
    int num_children;                    /* +0x0024 linkitemtoitem: < 8; deleteitem: loop */
    int children[8];                     /* +0x0028 linkitemtoitem writes the child at children[num_children]; item_removeitemlink moves the last child into the free place. The server manager read +0x38 as a phone state: no game code reads it, and it is children[4] */
    vec3 pos;                            /* +0x0048 createitem: parameter 2 (position) */
    vec3 pos_prev;                       /* +0x0054 createitem: copy of the position */
    vec3 contact_vel;                    /* +0x0060 itemsimulation: copy of vel after the level hit; the corner impulses use it */
    vec3 vel;                            /* +0x006c createitem: parameter 3 (velocity) */
    vec3 dv;                             /* +0x0078 bondsimulation2 clears it at the start of each solver pass; the bonds add the change of vel */
    vec3 rot[3];                         /* +0x0084 createitem: parameter 4 (3x3 matrix) */
    vec3 ang_momentum;                   /* +0x00a8 the angular momentum: bondsimulation2 adds dw to it each pass; item_physicssimulation damps it with scalevector */
    vec3 angvel;                         /* +0x00b4 the angular velocity: bondsimulation2 makes it from ang_momentum along the rows of rot, times inv_inertia; the bonds use angvel x arm */
    vec3 contact_angvel;                 /* +0x00c0 itemsimulation: copy of angvel for the corner impulses */
    vec3 dw;                             /* +0x00cc bondsimulation2 clears it at the start of each solver pass; the bonds add the change of ang_momentum */
    int cooldown;                        /* +0x00d8 itemweaponsimulation: fire_delay after a shot, counts down; itemlogic: 180 after a phone dials */
    int unk_00dc;                        /* +0x00dc 1 functions */
    int ammo;                            /* +0x00e0 createitem: itemtype.ammo; itemlogic subtracts 1; itemweaponsimulation does not fire at 0 */
    int client_param;                    /* +0x00e4 createitem copies itemtype.client_param here (AK-47, M-16, MP5 and Uzi 90, Magnum 18, 9mm 32). The server never reads it */
    int trigger_ticks;                   /* +0x00e8 itemweaponsimulation: ticks the trigger is down; fires when it equals 2 (Magnum 6) */
    uint32_t flags;                      /* +0x00ec itemlogic tests bit 1; human_itemsimulation sets bit 1 */
    uint32_t flags_prev;                 /* +0x00f0 itemlogic copies flags here and clears flags each tick */
    int countdown;                       /* +0x00f4 itemsimulation subtracts 1 while above 0 (the writer is not known) */
    int linked_item;                     /* +0x00f8 itemlogic writes an item index; logic_setteammanager zeroes call_state of the linked item */
    int phone_id;                        /* +0x00fc logic_setteammanager compares with team * 1111 (0x457) */
    int ring_ticks;                      /* +0x0100 itemlogic: ticks a phone rings; the call ends after 0x2ff */
    int info;                            /* +0x0104 createevent_updateiteminfo sends it; itemlogic and eventsimulation write it */
    int phone_number;                    /* +0x0108 manager: dialed number */
    int phone_line;                      /* +0x010c logic_setteammanager and logicsimulation_round: 0 and 1 for the two phones of a team; createevent_updateiteminfo sends it (range_mode) */
    int call_state;                      /* +0x0110 manager: call state */
    int vehicle_id;                      /* +0x0114 player_calcassets: < 0x400; economysimulation: index * 0x8230 (likely: key) */
    vec3 inertia;                        /* +0x0118 createitem: 1 / inv_inertia */
    vec3 inv_inertia;                    /* +0x0124 createitem: copy of itemtype.inv_inertia */
    int bubbles;                         /* +0x0130 frame_drawmessages sets it to 0 each frame and adds 1 for each chat bubble over the item */
    int num_bills;                       /* +0x0134 item_addbill and logic_playeractions add 1 */
    int last_bill;                       /* +0x0138 item_billvalue adds the bills 0 to last_bill (-1: no bill); item_addbill allows 9 bills (last_bill <= 8) */
    uint32_t bills_mask;                 /* +0x013c item_addbill/resetgame change bits */
    uint8_t pad_0140[0x3c];
    vec3 ends[2];                        /* +0x017c createitem (item type 0x19): (-0.5 -1 0) and (-0.5 1 0) (likely: the two ends in the axes of the item) */
    vec3 end_pos[2];                     /* +0x0194 createitem (item type 0x19): the position plus ends[i] along g_xaxis and g_yaxis */
}; uint8_t lf_raw[0x1ac]; } Item;
SR_STATIC_ASSERT(sizeof(Item) == 0x1ac, "Item");
SR_STATIC_ASSERT(offsetof(Item, active) == 0x0, "Item.active");
SR_STATIC_ASSERT(offsetof(Item, has_physics) == 0x4, "Item.has_physics");
SR_STATIC_ASSERT(offsetof(Item, at_rest) == 0x8, "Item.at_rest");
SR_STATIC_ASSERT(offsetof(Item, type) == 0xc, "Item.type");
SR_STATIC_ASSERT(offsetof(Item, mass) == 0x10, "Item.mass");
SR_STATIC_ASSERT(offsetof(Item, time_to_live) == 0x14, "Item.time_to_live");
SR_STATIC_ASSERT(offsetof(Item, parent_human) == 0x18, "Item.parent_human");
SR_STATIC_ASSERT(offsetof(Item, parent_item) == 0x1c, "Item.parent_item");
SR_STATIC_ASSERT(offsetof(Item, parent_slot) == 0x20, "Item.parent_slot");
SR_STATIC_ASSERT(offsetof(Item, num_children) == 0x24, "Item.num_children");
SR_STATIC_ASSERT(offsetof(Item, children) == 0x28, "Item.children");
SR_STATIC_ASSERT(offsetof(Item, pos) == 0x48, "Item.pos");
SR_STATIC_ASSERT(offsetof(Item, pos_prev) == 0x54, "Item.pos_prev");
SR_STATIC_ASSERT(offsetof(Item, contact_vel) == 0x60, "Item.contact_vel");
SR_STATIC_ASSERT(offsetof(Item, vel) == 0x6c, "Item.vel");
SR_STATIC_ASSERT(offsetof(Item, dv) == 0x78, "Item.dv");
SR_STATIC_ASSERT(offsetof(Item, rot) == 0x84, "Item.rot");
SR_STATIC_ASSERT(offsetof(Item, ang_momentum) == 0xa8, "Item.ang_momentum");
SR_STATIC_ASSERT(offsetof(Item, angvel) == 0xb4, "Item.angvel");
SR_STATIC_ASSERT(offsetof(Item, contact_angvel) == 0xc0, "Item.contact_angvel");
SR_STATIC_ASSERT(offsetof(Item, dw) == 0xcc, "Item.dw");
SR_STATIC_ASSERT(offsetof(Item, cooldown) == 0xd8, "Item.cooldown");
SR_STATIC_ASSERT(offsetof(Item, ammo) == 0xe0, "Item.ammo");
SR_STATIC_ASSERT(offsetof(Item, client_param) == 0xe4, "Item.client_param");
SR_STATIC_ASSERT(offsetof(Item, trigger_ticks) == 0xe8, "Item.trigger_ticks");
SR_STATIC_ASSERT(offsetof(Item, flags) == 0xec, "Item.flags");
SR_STATIC_ASSERT(offsetof(Item, flags_prev) == 0xf0, "Item.flags_prev");
SR_STATIC_ASSERT(offsetof(Item, countdown) == 0xf4, "Item.countdown");
SR_STATIC_ASSERT(offsetof(Item, linked_item) == 0xf8, "Item.linked_item");
SR_STATIC_ASSERT(offsetof(Item, phone_id) == 0xfc, "Item.phone_id");
SR_STATIC_ASSERT(offsetof(Item, ring_ticks) == 0x100, "Item.ring_ticks");
SR_STATIC_ASSERT(offsetof(Item, info) == 0x104, "Item.info");
SR_STATIC_ASSERT(offsetof(Item, phone_number) == 0x108, "Item.phone_number");
SR_STATIC_ASSERT(offsetof(Item, phone_line) == 0x10c, "Item.phone_line");
SR_STATIC_ASSERT(offsetof(Item, call_state) == 0x110, "Item.call_state");
SR_STATIC_ASSERT(offsetof(Item, vehicle_id) == 0x114, "Item.vehicle_id");
SR_STATIC_ASSERT(offsetof(Item, inertia) == 0x118, "Item.inertia");
SR_STATIC_ASSERT(offsetof(Item, inv_inertia) == 0x124, "Item.inv_inertia");
SR_STATIC_ASSERT(offsetof(Item, bubbles) == 0x130, "Item.bubbles");
SR_STATIC_ASSERT(offsetof(Item, num_bills) == 0x134, "Item.num_bills");
SR_STATIC_ASSERT(offsetof(Item, last_bill) == 0x138, "Item.last_bill");
SR_STATIC_ASSERT(offsetof(Item, bills_mask) == 0x13c, "Item.bills_mask");
SR_STATIC_ASSERT(offsetof(Item, ends) == 0x17c, "Item.ends");
SR_STATIC_ASSERT(offsetof(Item, end_pos) == 0x194, "Item.end_pos");

/* object[]: record of 0x8230 bytes. */
typedef union Object { struct {
    int active;                          /* +0x0000 manager: free slot with flag 0 */
    int type;                            /* +0x0004 createobject: parameter 1; index into objecttype */
    int state;                           /* +0x0008 1 car (objectsimulation_car) */
    int health;                          /* +0x000c createobject writes 100 (likely) */
    uint8_t pad_0010[0x4];
    int driver;                          /* +0x0014 createobject writes -1 (likely) */
    int color;                           /* +0x0018 createobject: parameter 5 (shop row value, 1 for the admin helicopter); player_saveinventory keeps it with the key; the create event sends it */
    int time_to_live;                    /* +0x001c objecttimetolive subtracts 1 when the value is below 0xffff and deletes the object at 0; itemtimetolive writes 0 when the Key of the vehicle goes (the vehicle goes with its key) */
    int key_away;                        /* +0x0020 itemlogic: 1 when the key of the vehicle is not with a human in it; objectsimulation_car and _heli stop the engine */
    vec3 pos;                            /* +0x0024 createobject: parameter 2 */
    vec3 pos_prev;                       /* +0x0030 createobject: copy of pos */
    vec3 rot[3];                         /* +0x003c createobject: matrix from parameter 4; objectsimulation normalizes it and does crossproduct */
    vec3 vel;                            /* +0x0060 objectsimulation zeroes, adds and scales */
    vec3 vel_prev;                       /* +0x006c objectsimulation copies from vel */
    vec3 rotation_sum;                   /* +0x0078 getobjectrotation sums particle velocities along the three body-axis cross products. */
    vec3 box_min;                        /* +0x0084 lineintersectobject: no hit when both ends are below it; humansimulation tests a human against the box, 2 units larger */
    vec3 box_max;                        /* +0x0090 the other corner of the box (lineintersectobject, sphereintersectobject, humansimulation) */
    uint8_t pad_009c[0xc];
    int num_particles;                   /* +0x00a8 createobject appends to the list at +0xac; particletimetolive loops over it */
    int particles[64];                   /* +0x00ac createobject appends; particletimetolive renames; createobject uses floats from +0x1ac */
    int num_frame_particles;             /* +0x01ac objectsimulation: the first N particles give the frame of the object (rot) */
    float frame_weight_x[64];            /* +0x01b0 objectsimulation: rot[0] = sum of weight * (particle - center) */
    float frame_weight_z[64];            /* +0x02b0 objectsimulation: rot[2] the same way */
    int num_bonds;                       /* +0x03b0 createbond appends the bond to the list at +0x3b4, limit 0x7f */
    int bonds[127];                      /* +0x03b4 createbond appends, limit 0x7f; deletebond removes */
    uint8_t pad_05b0[0x204];
    int num_faces;                       /* +0x07b4 createobject copies objecttype.num_faces; the line and sphere tests loop over the faces */
    ObjectFace faces[272];               /* +0x07b8 createobject copies the faces of the object type; stride 0x40, the list ends at +0x4bb8 */
    uint8_t pad_4bb8[0x4];
    ObjectVertex verts[256];             /* +0x4bbc stride 0x10: the corners of the faces; the list ends at drive_input (+0x5bbc) */
    float drive_input[4];                /* +0x5bbc humansimulation copies Human.input_axes of the driver; objectsimulation_car and _heli read them */
    uint8_t pad_5bcc[0x10];
    uint32_t drive_buttons;              /* +0x5bdc humansimulation: Human.input_buttons of the driver, 4 when nobody drives; objectsimulation_car tests bits 2 and 4 */
    uint8_t pad_5be0[0x4];
    int linked_object;                   /* +0x5be4 objectsimulation: no contact with the linked object; objecttrainsimulation copies track_last to it (the next car of a train) */
    int unused_5be8[7];                  /* +0x5be8 createobject writes -1 to the 7 ints after linked_object. No reader */
    uint8_t pad_5c04[0x248];
    float engine_accel;                  /* +0x5e4c objectenginesimulation2: computed, added to engine_rpm and zeroed */
    float engine_rpm;                    /* +0x5e50 getenginetorque2/objectenginesimulation2 (likely) */
    float throttle;                      /* +0x5e54 objectenginesimulation2: enters as (1 - x) in the acceleration (likely) */
    float engine_power;                  /* +0x5e58 createobject: objecttype+0x7758 * constant; manager (truck_speed) changes the engine force */
    float differential;                  /* +0x5e5c objectenginesimulation2: spin difference of the two driven wheels; 0 for type 1 */
    float engine_inertia;                /* +0x5e60 objectenginesimulation2: the torque is divided by engine_inertia * engine_scale (likely) */
    float engine_max;                    /* +0x5e64 createobject writes 199.99998474121094 (likely the top rpm) */
    float engine_scale;                  /* +0x5e68 objectenginesimulation2: see engine_inertia (likely) */
    int gear;                            /* +0x5e6c objectsimulation_car writes 1 and 3; ai_playercar compares > 1 (likely) */
    int gear_prev;                       /* +0x5e70 objectsimulation_car: the gear of the last tick; a change plays the gear sound */
    uint8_t pad_5e74[0x4];
    float gear_ratio;                    /* +0x5e78 objectenginesimulation2: if != 0 it couples engine and wheels; objectsimulation_car writes it per gear (likely) */
    float gear_ratio_inv;                /* +0x5e7c objectsimulation_car: 1 / gear_ratio, 0 in neutral */
    float clutch;                        /* +0x5e80 objectsimulation_car: 1, 0 in neutral or with button 2 */
    float brake;                         /* +0x5e84 objectsimulation_car: -input[3] when below 0; 2 with button 4 (hand brake); 1 when the buttons are -1 */
    uint8_t pad_5e88[0x8];
    int num_driven;                      /* +0x5e90 objectenginesimulation2: the number of driven wheels */
    int driven_wheels[16];               /* +0x5e94 objectenginesimulation2: wheel indices (wheel body indices for type 1) */
    uint8_t pad_5ed4[0xc];
    int rpm_net;                         /* +0x5ee0 packobjectpacket: 13 bits; objectsimulation adds or subtracts 10 and resets it to 2000 (likely the engine sound) */
    int gear_auto;                       /* +0x5ee4 objectsimulation_car: 1 with automatic gears (input[2] < -0.5 and input[0] >= 1.5) */
    int num_wheels;                      /* +0x5ee8 createobject writes it; objectsimulation uses it as a loop limit (likely: copy of objecttype.num_wheels) */
    Wheel wheels[32];                    /* +0x5eec stride 0x98: objectwheelcollision reads wheels[i] (particles, radius, steer, pos); the list ends at num_wheel_bodies (+0x71ec) */
    int num_wheel_bodies;                /* +0x71ec createobject copies objecttype.num_wheels; a second list after Object.wheels */
    WheelBody wheel_bodies[16];          /* +0x71f0 stride 0xe8; bondsimulation2, objectwheelsimulation2 and objectsimulation loop over num_wheels; num_seats follows at +0x81a8 */
    uint8_t pad_8070[0x4];
    RotorPoint rotor[6];                 /* +0x8074 object_rotorsimulation: 2 blade tips, 2 more points, hub (4), tail (5) */
    uint8_t pad_814c[0x48];
    int track_target;                    /* +0x8194 objectsimulation type 12: the station track piece (0x1c or 0x4a) */
    int stop_ticks;                      /* +0x8198 objectsimulation type 12: ticks at the station; the train leaves at 0x4b0 */
    int track_last;                      /* +0x819c objecttrainsimulation: the track piece under the train */
    float axle_width;                    /* +0x81a0 objectsimulation_car: outer wheel angle (Ackermann): cot(o) = cot(i) + axle_width / wheelbase */
    float wheelbase;                     /* +0x81a4 objectsimulation_car: see axle_width */
    int num_seats;                       /* +0x81a8 createobject copies from objecttype.num_seats; humansimulation reads it */
    vec3 seats[7];                       /* +0x81ac createobject copies objecttype seats; humansimulation places a sitting human there (x along rot[0], y along rot[1], z along rot[2]) */
    uint8_t pad_8200[0xc];
    float crash_noise;                   /* +0x820c objectsimulation: adds the impact speed; plays the crash sound above 2 */
    int net_tick;                        /* +0x8210 unpackobjectpacket: the tick of the last state of the object */
    vec3 net_pos;                        /* +0x8214 unpackobjectpacket: the place at net_tick */
    int net_tick_prev;                   /* +0x8220 unpackobjectpacket: the tick of the state before */
    vec3 net_pos_prev;                   /* +0x8224 unpackobjectpacket: the place at net_tick_prev */
}; uint8_t lf_raw[0x8230]; } Object;
SR_STATIC_ASSERT(sizeof(Object) == 0x8230, "Object");
SR_STATIC_ASSERT(offsetof(Object, active) == 0x0, "Object.active");
SR_STATIC_ASSERT(offsetof(Object, type) == 0x4, "Object.type");
SR_STATIC_ASSERT(offsetof(Object, state) == 0x8, "Object.state");
SR_STATIC_ASSERT(offsetof(Object, health) == 0xc, "Object.health");
SR_STATIC_ASSERT(offsetof(Object, driver) == 0x14, "Object.driver");
SR_STATIC_ASSERT(offsetof(Object, color) == 0x18, "Object.color");
SR_STATIC_ASSERT(offsetof(Object, time_to_live) == 0x1c, "Object.time_to_live");
SR_STATIC_ASSERT(offsetof(Object, key_away) == 0x20, "Object.key_away");
SR_STATIC_ASSERT(offsetof(Object, pos) == 0x24, "Object.pos");
SR_STATIC_ASSERT(offsetof(Object, pos_prev) == 0x30, "Object.pos_prev");
SR_STATIC_ASSERT(offsetof(Object, rot) == 0x3c, "Object.rot");
SR_STATIC_ASSERT(offsetof(Object, vel) == 0x60, "Object.vel");
SR_STATIC_ASSERT(offsetof(Object, vel_prev) == 0x6c, "Object.vel_prev");
SR_STATIC_ASSERT(offsetof(Object, rotation_sum) == 0x78, "Object.rotation_sum");
SR_STATIC_ASSERT(offsetof(Object, box_min) == 0x84, "Object.box_min");
SR_STATIC_ASSERT(offsetof(Object, box_max) == 0x90, "Object.box_max");
SR_STATIC_ASSERT(offsetof(Object, num_particles) == 0xa8, "Object.num_particles");
SR_STATIC_ASSERT(offsetof(Object, particles) == 0xac, "Object.particles");
SR_STATIC_ASSERT(offsetof(Object, num_frame_particles) == 0x1ac, "Object.num_frame_particles");
SR_STATIC_ASSERT(offsetof(Object, frame_weight_x) == 0x1b0, "Object.frame_weight_x");
SR_STATIC_ASSERT(offsetof(Object, frame_weight_z) == 0x2b0, "Object.frame_weight_z");
SR_STATIC_ASSERT(offsetof(Object, num_bonds) == 0x3b0, "Object.num_bonds");
SR_STATIC_ASSERT(offsetof(Object, bonds) == 0x3b4, "Object.bonds");
SR_STATIC_ASSERT(offsetof(Object, num_faces) == 0x7b4, "Object.num_faces");
SR_STATIC_ASSERT(offsetof(Object, faces) == 0x7b8, "Object.faces");
SR_STATIC_ASSERT(offsetof(Object, verts) == 0x4bbc, "Object.verts");
SR_STATIC_ASSERT(offsetof(Object, drive_input) == 0x5bbc, "Object.drive_input");
SR_STATIC_ASSERT(offsetof(Object, drive_buttons) == 0x5bdc, "Object.drive_buttons");
SR_STATIC_ASSERT(offsetof(Object, linked_object) == 0x5be4, "Object.linked_object");
SR_STATIC_ASSERT(offsetof(Object, unused_5be8) == 0x5be8, "Object.unused_5be8");
SR_STATIC_ASSERT(offsetof(Object, engine_accel) == 0x5e4c, "Object.engine_accel");
SR_STATIC_ASSERT(offsetof(Object, engine_rpm) == 0x5e50, "Object.engine_rpm");
SR_STATIC_ASSERT(offsetof(Object, throttle) == 0x5e54, "Object.throttle");
SR_STATIC_ASSERT(offsetof(Object, engine_power) == 0x5e58, "Object.engine_power");
SR_STATIC_ASSERT(offsetof(Object, differential) == 0x5e5c, "Object.differential");
SR_STATIC_ASSERT(offsetof(Object, engine_inertia) == 0x5e60, "Object.engine_inertia");
SR_STATIC_ASSERT(offsetof(Object, engine_max) == 0x5e64, "Object.engine_max");
SR_STATIC_ASSERT(offsetof(Object, engine_scale) == 0x5e68, "Object.engine_scale");
SR_STATIC_ASSERT(offsetof(Object, gear) == 0x5e6c, "Object.gear");
SR_STATIC_ASSERT(offsetof(Object, gear_prev) == 0x5e70, "Object.gear_prev");
SR_STATIC_ASSERT(offsetof(Object, gear_ratio) == 0x5e78, "Object.gear_ratio");
SR_STATIC_ASSERT(offsetof(Object, gear_ratio_inv) == 0x5e7c, "Object.gear_ratio_inv");
SR_STATIC_ASSERT(offsetof(Object, clutch) == 0x5e80, "Object.clutch");
SR_STATIC_ASSERT(offsetof(Object, brake) == 0x5e84, "Object.brake");
SR_STATIC_ASSERT(offsetof(Object, num_driven) == 0x5e90, "Object.num_driven");
SR_STATIC_ASSERT(offsetof(Object, driven_wheels) == 0x5e94, "Object.driven_wheels");
SR_STATIC_ASSERT(offsetof(Object, rpm_net) == 0x5ee0, "Object.rpm_net");
SR_STATIC_ASSERT(offsetof(Object, gear_auto) == 0x5ee4, "Object.gear_auto");
SR_STATIC_ASSERT(offsetof(Object, num_wheels) == 0x5ee8, "Object.num_wheels");
SR_STATIC_ASSERT(offsetof(Object, wheels) == 0x5eec, "Object.wheels");
SR_STATIC_ASSERT(offsetof(Object, num_wheel_bodies) == 0x71ec, "Object.num_wheel_bodies");
SR_STATIC_ASSERT(offsetof(Object, wheel_bodies) == 0x71f0, "Object.wheel_bodies");
SR_STATIC_ASSERT(offsetof(Object, rotor) == 0x8074, "Object.rotor");
SR_STATIC_ASSERT(offsetof(Object, track_target) == 0x8194, "Object.track_target");
SR_STATIC_ASSERT(offsetof(Object, stop_ticks) == 0x8198, "Object.stop_ticks");
SR_STATIC_ASSERT(offsetof(Object, track_last) == 0x819c, "Object.track_last");
SR_STATIC_ASSERT(offsetof(Object, axle_width) == 0x81a0, "Object.axle_width");
SR_STATIC_ASSERT(offsetof(Object, wheelbase) == 0x81a4, "Object.wheelbase");
SR_STATIC_ASSERT(offsetof(Object, num_seats) == 0x81a8, "Object.num_seats");
SR_STATIC_ASSERT(offsetof(Object, seats) == 0x81ac, "Object.seats");
SR_STATIC_ASSERT(offsetof(Object, crash_noise) == 0x820c, "Object.crash_noise");
SR_STATIC_ASSERT(offsetof(Object, net_tick) == 0x8210, "Object.net_tick");
SR_STATIC_ASSERT(offsetof(Object, net_pos) == 0x8214, "Object.net_pos");
SR_STATIC_ASSERT(offsetof(Object, net_tick_prev) == 0x8220, "Object.net_tick_prev");
SR_STATIC_ASSERT(offsetof(Object, net_pos_prev) == 0x8224, "Object.net_pos_prev");

/* connection[]: record of 0xf170 bytes. */
typedef union Connection { struct {
    uint32_t ip;                         /* +0x0000 manager (ANALISE-NPCS.md) */
    int port;                            /* +0x0004 manager (ANALISE-NPCS.md) */
    int game_id;                         /* +0x0008 serverrecv type 4: echo of game.round_number from the client; -1 at join */
    int is_admin;                        /* +0x000c server_playermessage /admin and /kick; packevent: == 0 releases type 2 events */
    int player_id;                       /* +0x0010 manager (ANALISE-NPCS.md) */
    int credit;                          /* +0x0014 servercycle lowers it by rate / 60, serversend adds the bytes sent: < 1 sends */
    int rate;                            /* +0x0018 servercycle: option.bandwidth / numofconnections */
    int idle_ticks;                      /* +0x001c serverrecv: +1 each tick, 0 on a packet, the connection drops at 0x4b0 */
    uint8_t pad_0020[0x24];
    int event_ack;                       /* +0x0044 serverrecv reads 16 bits from the client; serversend sends events from event_ack to numofevents (max. 31 per packet, circular buffer of 0x10000) */
    uint8_t pad_0048[0x4];
    uint32_t sequence;                   /* +0x004c packobjectpacket2: compares bits &3 and &0x1f (likely) */
    float voice_key;                     /* +0x0050 addvoice compares it with 65536: the slot before voice[0] */
    VoiceSlot voice[8];                  /* +0x0054 calculateplayervoice, addvoice, serversend type 8 */
    int spectate;                        /* +0x0154 serverrecv type 4: 8 bits, 0xff is -1 */
    NetPriority obj_priority[1024];      /* +0x0158 packobjectpacket: score of each object */
    NetPriority human_priority[1024];    /* +0x7158 packobjectpacket: score of each human */
    uint8_t pad_e158[0x1000];
    vec3 camera_pos;                     /* +0xf158 packobjectpacket: copyvector for distance */
    vec3 listener_pos;                   /* +0xf164 packevent: vectordistance for sound range */
}; uint8_t lf_raw[0xf170]; } Connection;
SR_STATIC_ASSERT(sizeof(Connection) == 0xf170, "Connection");
SR_STATIC_ASSERT(offsetof(Connection, ip) == 0x0, "Connection.ip");
SR_STATIC_ASSERT(offsetof(Connection, port) == 0x4, "Connection.port");
SR_STATIC_ASSERT(offsetof(Connection, game_id) == 0x8, "Connection.game_id");
SR_STATIC_ASSERT(offsetof(Connection, is_admin) == 0xc, "Connection.is_admin");
SR_STATIC_ASSERT(offsetof(Connection, player_id) == 0x10, "Connection.player_id");
SR_STATIC_ASSERT(offsetof(Connection, credit) == 0x14, "Connection.credit");
SR_STATIC_ASSERT(offsetof(Connection, rate) == 0x18, "Connection.rate");
SR_STATIC_ASSERT(offsetof(Connection, idle_ticks) == 0x1c, "Connection.idle_ticks");
SR_STATIC_ASSERT(offsetof(Connection, event_ack) == 0x44, "Connection.event_ack");
SR_STATIC_ASSERT(offsetof(Connection, sequence) == 0x4c, "Connection.sequence");
SR_STATIC_ASSERT(offsetof(Connection, voice_key) == 0x50, "Connection.voice_key");
SR_STATIC_ASSERT(offsetof(Connection, voice) == 0x54, "Connection.voice");
SR_STATIC_ASSERT(offsetof(Connection, spectate) == 0x154, "Connection.spectate");
SR_STATIC_ASSERT(offsetof(Connection, obj_priority) == 0x158, "Connection.obj_priority");
SR_STATIC_ASSERT(offsetof(Connection, human_priority) == 0x7158, "Connection.human_priority");
SR_STATIC_ASSERT(offsetof(Connection, camera_pos) == 0xf158, "Connection.camera_pos");
SR_STATIC_ASSERT(offsetof(Connection, listener_pos) == 0xf164, "Connection.listener_pos");

/* itemtype[]: record of 0x198 bytes. */
typedef union ItemType { struct {
    int price;                           /* +0x0000 setupitemtypes: the price in the shop (AK-47 500, Magnum 10000, Bandage 100) */
    float mass;                          /* +0x0004 createitem copies it to item.mass */
    int is_gun;                          /* +0x0008 setupitemtypes: 1 for the 6 guns (AK-47, M-16, Magnum, MP5, Uzi, 9mm), 0 for the other items; linkitem: inventory slot 2 takes only a gun, slots 3 and up only the other items */
    int one_handed;                      /* +0x000c setupitemtypes: 1 for the guns held in one hand (Magnum, Uzi, 9mm) */
    int fire_delay;                      /* +0x0010 setupitemtypes: AK-47 8, M-16 7, MP5 5, Uzi 6, Magnum and 9mm 30 (likely: the ticks between two shots) */
    int bullet_type;                     /* +0x0014 setupitemtypes: AK-47 0, M-16 1, MP5, Uzi and 9mm 2, Magnum 3: one of the 4 bullet types of setupbullettypes; createevent_bullet sends it */
    int client_param;                    /* +0x0018 setupitemtypes: 90 rifles and SMGs, 18 Magnum, 32 9mm; createitem copies it to item+0xe4 */
    int ammo;                            /* +0x001c setupitemtypes: the rounds of a magazine (AK-47, M-16 and MP5 30, Uzi 20, 9mm 12, .45 Bullets 6) or the uses of a Bandage (2); createitem copies it to item.ammo */
    float bullet_speed;                  /* +0x0020 setupitemtypes: AK-47 10.67, M-16 14.67, MP5 6.67 (likely: the speed of the bullet in units per tick, x 60 = 640, 880 and 400) */
    float spread;                        /* +0x0024 setupitemtypes: 0.033333335 for all guns; itemweaponsimulation: the range of getrandomvector3d */
    char name[32];                       /* +0x0028 setupitemtypes: the name of the item type (AK-47, Bandage, Open Briefcase...) */
    vec3 muzzle;                         /* +0x0048 setupitemtypes: (0 0 z) with z -0.625 rifles, -0.375 Uzi, -0.4375 Magnum, -0.3125 9mm (likely: the server does not read it) */
    vec3 grip;                           /* +0x0054 setupitemtypes: the point of the item that the right hand holds (human_calculatearmangles) */
    uint8_t pad_0060[0xc];
    float recoil;                        /* +0x006c setupitemtypes: bullet mass * bullet_speed * 0.25 (Magnum and 9mm 0.5); itemweaponsimulation adds a random 2D kick of it to Human.recoil */
    float shape[4];                      /* +0x0070 setupitemtypes only (likely client model sizes) */
    vec3 size;                           /* +0x0080 setupitemtypes: products of 0x80/0x84/0x88 (likely: dimensions for mass) */
    vec3 inv_inertia;                    /* +0x008c setupitemtypes: 1 / ((b * b + c * c) / 3) from size: the inverse of the moment of inertia of a box, for a mass of 1 */
    int fits_in[64];                     /* +0x0098 linkitemtoitem: a child item goes into a parent only when fits_in[parent type] != 0 (one int for each of the 64 item types) */
}; uint8_t lf_raw[0x198]; } ItemType;
SR_STATIC_ASSERT(sizeof(ItemType) == 0x198, "ItemType");
SR_STATIC_ASSERT(offsetof(ItemType, price) == 0x0, "ItemType.price");
SR_STATIC_ASSERT(offsetof(ItemType, mass) == 0x4, "ItemType.mass");
SR_STATIC_ASSERT(offsetof(ItemType, is_gun) == 0x8, "ItemType.is_gun");
SR_STATIC_ASSERT(offsetof(ItemType, one_handed) == 0xc, "ItemType.one_handed");
SR_STATIC_ASSERT(offsetof(ItemType, fire_delay) == 0x10, "ItemType.fire_delay");
SR_STATIC_ASSERT(offsetof(ItemType, bullet_type) == 0x14, "ItemType.bullet_type");
SR_STATIC_ASSERT(offsetof(ItemType, client_param) == 0x18, "ItemType.client_param");
SR_STATIC_ASSERT(offsetof(ItemType, ammo) == 0x1c, "ItemType.ammo");
SR_STATIC_ASSERT(offsetof(ItemType, bullet_speed) == 0x20, "ItemType.bullet_speed");
SR_STATIC_ASSERT(offsetof(ItemType, spread) == 0x24, "ItemType.spread");
SR_STATIC_ASSERT(offsetof(ItemType, name) == 0x28, "ItemType.name");
SR_STATIC_ASSERT(offsetof(ItemType, muzzle) == 0x48, "ItemType.muzzle");
SR_STATIC_ASSERT(offsetof(ItemType, grip) == 0x54, "ItemType.grip");
SR_STATIC_ASSERT(offsetof(ItemType, recoil) == 0x6c, "ItemType.recoil");
SR_STATIC_ASSERT(offsetof(ItemType, shape) == 0x70, "ItemType.shape");
SR_STATIC_ASSERT(offsetof(ItemType, size) == 0x80, "ItemType.size");
SR_STATIC_ASSERT(offsetof(ItemType, inv_inertia) == 0x8c, "ItemType.inv_inertia");
SR_STATIC_ASSERT(offsetof(ItemType, fits_in) == 0x98, "ItemType.fits_in");

/* objecttype[]: record of 0x828c bytes. */
typedef union ObjectType { struct {
    int state;                           /* +0x0000 setups: 1 car, 0 trailer and train, 2 helicopter, 3 bogie; createobject copies it to Object.state */
    uint8_t pad_0004[0x8];
    char name[32];                       /* +0x000c setups: Town Car, Helicopter, Train (strcpy) */
    int price;                           /* +0x002c setups: Town Car 1000, Turbo 20000, Helicopter 1000000; economy_carmarket and player_calcassets read it */
    float mass;                          /* +0x0030 setups: 1000 car, 32000 train; createobject multiplies the particle mass by it */
    float radius;                        /* +0x0034 setupobjecttypeweight: 1.125 times the largest distance of a particle from the center of the frame points */
    int num_particles;                   /* +0x0038 objecttype_addparticle increments (stride 0x14) */
    TypeParticle particles[64];          /* +0x003c objecttype_addparticle appends (stride 0x14) */
    int num_frame_particles;             /* +0x053c setups: the first n particles give the frame; setupobjecttypeweight; createobject copies it to Object.num_frame_particles */
    float frame_weight_x[64];            /* +0x0540 setupobjecttypeweight: calculatepointscale toward the center plus radius / 4 along the x axis */
    float frame_weight_z[64];            /* +0x0640 setupobjecttypeweight: calculatepointscale toward the center plus radius / 4 along the z axis */
    int num_bonds;                       /* +0x0740 objecttype_addbond increments (stride 0xc) */
    TypeBond bonds[256];                 /* +0x0744 objecttype_addbond appends (stride 0xc) */
    int num_faces;                       /* +0x1344 objecttype_addface increments (stride 0x40) */
    TypeFace faces[256];                 /* +0x1348 objecttype_addface appends (stride 0x40) */
    int num_quads;                       /* +0x5348 setupobjectypes_train sets it to num_particles, then appends quads; objectsimulation reads it as the number of vertices */
    TypeQuad quads[256];                 /* +0x534c objectsimulation: a point made of 4 particles and 4 weights; the points go after the particles in one index space */
    int num_lines;                       /* +0x734c createtypemodel copies this many lines to the model in work */
    MeshLine lines[129];                 /* +0x7350 createtypemodel: the lines of the model, two vertex indexes each */
    float engine_power;                  /* +0x7758 createobject copies it (× constant) to object.engine_power */
    int num_wheels;                      /* +0x775c objecttype_addwheel increments (stride 0x44) */
    TypeWheel wheels[32];                /* +0x7760 objecttype_addwheel appends (stride 0x44) */
    float axle_width;                    /* +0x7fe0 setups: 1.0 or 1.125; createobject copies it to Object.axle_width */
    float wheelbase;                     /* +0x7fe4 setups: Town Car 3.1171875; createobject copies it to Object.wheelbase */
    uint8_t pad_7fe8[0x94];
    int num_seats;                       /* +0x807c setupobjecttypes_*: list of vec3 at +0x8080; createobject copies it to object+0x81ac (likely: seats) */
    vec3 seats[7];                       /* +0x8080 setups: seat places (up to 6 used); createobject copies num_seats of them */
    uint8_t pad_80d4[0x1b4];
    int door_face;                       /* +0x8288 setupobjectypes_train: index of the first face with armor 256 (the door face of the locomotive); objectsimulation (type 12) reads it: its health is 8 while the locomotive moves and 0 when it stops */
}; uint8_t lf_raw[0x828c]; } ObjectType;
SR_STATIC_ASSERT(sizeof(ObjectType) == 0x828c, "ObjectType");
SR_STATIC_ASSERT(offsetof(ObjectType, state) == 0x0, "ObjectType.state");
SR_STATIC_ASSERT(offsetof(ObjectType, name) == 0xc, "ObjectType.name");
SR_STATIC_ASSERT(offsetof(ObjectType, price) == 0x2c, "ObjectType.price");
SR_STATIC_ASSERT(offsetof(ObjectType, mass) == 0x30, "ObjectType.mass");
SR_STATIC_ASSERT(offsetof(ObjectType, radius) == 0x34, "ObjectType.radius");
SR_STATIC_ASSERT(offsetof(ObjectType, num_particles) == 0x38, "ObjectType.num_particles");
SR_STATIC_ASSERT(offsetof(ObjectType, particles) == 0x3c, "ObjectType.particles");
SR_STATIC_ASSERT(offsetof(ObjectType, num_frame_particles) == 0x53c, "ObjectType.num_frame_particles");
SR_STATIC_ASSERT(offsetof(ObjectType, frame_weight_x) == 0x540, "ObjectType.frame_weight_x");
SR_STATIC_ASSERT(offsetof(ObjectType, frame_weight_z) == 0x640, "ObjectType.frame_weight_z");
SR_STATIC_ASSERT(offsetof(ObjectType, num_bonds) == 0x740, "ObjectType.num_bonds");
SR_STATIC_ASSERT(offsetof(ObjectType, bonds) == 0x744, "ObjectType.bonds");
SR_STATIC_ASSERT(offsetof(ObjectType, num_faces) == 0x1344, "ObjectType.num_faces");
SR_STATIC_ASSERT(offsetof(ObjectType, faces) == 0x1348, "ObjectType.faces");
SR_STATIC_ASSERT(offsetof(ObjectType, num_quads) == 0x5348, "ObjectType.num_quads");
SR_STATIC_ASSERT(offsetof(ObjectType, quads) == 0x534c, "ObjectType.quads");
SR_STATIC_ASSERT(offsetof(ObjectType, num_lines) == 0x734c, "ObjectType.num_lines");
SR_STATIC_ASSERT(offsetof(ObjectType, lines) == 0x7350, "ObjectType.lines");
SR_STATIC_ASSERT(offsetof(ObjectType, engine_power) == 0x7758, "ObjectType.engine_power");
SR_STATIC_ASSERT(offsetof(ObjectType, num_wheels) == 0x775c, "ObjectType.num_wheels");
SR_STATIC_ASSERT(offsetof(ObjectType, wheels) == 0x7760, "ObjectType.wheels");
SR_STATIC_ASSERT(offsetof(ObjectType, axle_width) == 0x7fe0, "ObjectType.axle_width");
SR_STATIC_ASSERT(offsetof(ObjectType, wheelbase) == 0x7fe4, "ObjectType.wheelbase");
SR_STATIC_ASSERT(offsetof(ObjectType, num_seats) == 0x807c, "ObjectType.num_seats");
SR_STATIC_ASSERT(offsetof(ObjectType, seats) == 0x8080, "ObjectType.seats");
SR_STATIC_ASSERT(offsetof(ObjectType, door_face) == 0x8288, "ObjectType.door_face");

/* bond[]: record of 0xec bytes. */
typedef union Bond { struct {
    int type;                            /* +0x0000 bondsimulation2 switches on it: 0 particle pair, 5 wheel, 8 joint, 9 and 10 (createjointbond writes 8) */
    int subtype;                         /* +0x0004 createbond: parameter 1, from the objecttype bond list (+0x744); mode is 0 when it is 1 */
    int time_to_live;                    /* +0x0008 createbond writes 0x10000 (no limit); bondtimetolive counts it down */
    int mode;                            /* +0x000c createbond: 3, or 0 if type 1; humansimulation toggles 0/3 */
    int num_particles;                   /* +0x0010 createbond writes 2; deletebond loops over the particle indices from +0x14 */
    int particle_a;                      /* +0x0014 createbond: parameter 2 (index into particle[]) */
    int particle_b;                      /* +0x0018 createbond: parameter 3 */
    int particle_c;                      /* +0x001c types 3 and 4: the second particle of the hit triangle (g_intersect.tri_particles[1]) */
    int particle_d;                      /* +0x0020 types 3 and 4: the third particle of the hit triangle (g_intersect.tri_particles[2]) */
    uint8_t pad_0024[0x4];
    vec3 arm;                            /* +0x0028 type 7: the hit point minus the bone position (humansimulation); the push turns the bone around it */
    vec3 local_a;                        /* +0x0034 bondsimulation2: point on the bone (weights of the 3 rows of the Bone rotation) */
    vec3 local_b;                        /* +0x0040 bondsimulation2 type 10: point on the item (weights of the rows of item.rot) */
    float weights[3];                    /* +0x004c types 3 and 4: the barycentric weights of the hit triangle (g_intersect.tri_weights); type 10 keeps the mass shares of the item and the bone in weights[0] and [1] */
    uint8_t pad_0058[0x8];
    float rest_length;                   /* +0x0060 bondsimulation2: (dist - rest) * k (likely) */
    uint8_t pad_0064[0x8];
    float stiffness;                     /* +0x006c bondsimulation2: force = (distance - rest_length) * stiffness */
    float damping;                       /* +0x0070 bondsimulation2 copies it to bondopt.damping; bond_partpart: the gain on the velocity along dir */
    vec3 normal;                         /* +0x0074 contact bonds (types 1 to 4, 7): the normal of the hit surface (g_intersect.normal) */
    float friction;                      /* +0x0080 contact bonds: objectsimulation writes 0.6 against the level and 0.4 against an object; calculatefriction uses it */
    float unread_84;                     /* +0x0084 human_calculatearmangles writes 4/15 for the item bonds (types 10 and 11); no code reads it */
    uint8_t pad_0088[0x4];
    int num_objects;                     /* +0x008c createbond appends parameter 4 to the list at +0x90; deletebond loops over it */
    int owner;                           /* +0x0090 types 8, 9 and 10: human index; type 5: object index; type 0: first object of the list (count +0x8c) */
    int bone_a;                          /* +0x0094 bondsimulation2: bone index (stride 0xe0) */
    int target;                          /* +0x0098 bondsimulation2: types 10, 11 and 14 = item index; type 13 = the second human; type 8 = second bone */
    int bone_b;                          /* +0x009c type 13: the bone of the second human (target) that bone_a touches */
    uint8_t pad_00a0[0x10];
    vec3 roll_dir;                       /* +0x00b0 type 5: the direction in which the wheel rolls on the ground (objectwheelcollision: the wheel axle crossed twice with the normal) */
    vec3 surface_vel;                    /* +0x00bc contact bonds: the velocity of the hit surface; objectsimulation writes 0 for the level */
    uint8_t pad_00c8[0x24];
}; uint8_t lf_raw[0xec]; } Bond;
SR_STATIC_ASSERT(sizeof(Bond) == 0xec, "Bond");
SR_STATIC_ASSERT(offsetof(Bond, type) == 0x0, "Bond.type");
SR_STATIC_ASSERT(offsetof(Bond, subtype) == 0x4, "Bond.subtype");
SR_STATIC_ASSERT(offsetof(Bond, time_to_live) == 0x8, "Bond.time_to_live");
SR_STATIC_ASSERT(offsetof(Bond, mode) == 0xc, "Bond.mode");
SR_STATIC_ASSERT(offsetof(Bond, num_particles) == 0x10, "Bond.num_particles");
SR_STATIC_ASSERT(offsetof(Bond, particle_a) == 0x14, "Bond.particle_a");
SR_STATIC_ASSERT(offsetof(Bond, particle_b) == 0x18, "Bond.particle_b");
SR_STATIC_ASSERT(offsetof(Bond, particle_c) == 0x1c, "Bond.particle_c");
SR_STATIC_ASSERT(offsetof(Bond, particle_d) == 0x20, "Bond.particle_d");
SR_STATIC_ASSERT(offsetof(Bond, arm) == 0x28, "Bond.arm");
SR_STATIC_ASSERT(offsetof(Bond, local_a) == 0x34, "Bond.local_a");
SR_STATIC_ASSERT(offsetof(Bond, local_b) == 0x40, "Bond.local_b");
SR_STATIC_ASSERT(offsetof(Bond, weights) == 0x4c, "Bond.weights");
SR_STATIC_ASSERT(offsetof(Bond, rest_length) == 0x60, "Bond.rest_length");
SR_STATIC_ASSERT(offsetof(Bond, stiffness) == 0x6c, "Bond.stiffness");
SR_STATIC_ASSERT(offsetof(Bond, damping) == 0x70, "Bond.damping");
SR_STATIC_ASSERT(offsetof(Bond, normal) == 0x74, "Bond.normal");
SR_STATIC_ASSERT(offsetof(Bond, friction) == 0x80, "Bond.friction");
SR_STATIC_ASSERT(offsetof(Bond, unread_84) == 0x84, "Bond.unread_84");
SR_STATIC_ASSERT(offsetof(Bond, num_objects) == 0x8c, "Bond.num_objects");
SR_STATIC_ASSERT(offsetof(Bond, owner) == 0x90, "Bond.owner");
SR_STATIC_ASSERT(offsetof(Bond, bone_a) == 0x94, "Bond.bone_a");
SR_STATIC_ASSERT(offsetof(Bond, target) == 0x98, "Bond.target");
SR_STATIC_ASSERT(offsetof(Bond, bone_b) == 0x9c, "Bond.bone_b");
SR_STATIC_ASSERT(offsetof(Bond, roll_dir) == 0xb0, "Bond.roll_dir");
SR_STATIC_ASSERT(offsetof(Bond, surface_vel) == 0xbc, "Bond.surface_vel");

/* event[]: record of 0x80 bytes. */
typedef union Event { struct {
    int type;                            /* +0x0000 packevent: pbitwrite 6 bits; createevent_sound writes 9 */
    int tick;                            /* +0x0004 packevent: 28 bits; compared with game+0x34 (age < 600) */
    vec3 pos;                            /* +0x0008 packevent: cs_pwrite 3 floats; createevent_sound: position */
    vec3 vec;                            /* +0x0014 packevent: cs_pwrite 3 floats */
    int param;                           /* +0x0020 createevent_sound: sound id; packevent: 4 bits in some types */
    int attach_type;                     /* +0x0024 packevent: 1 = human (uses human+0x288), 2 = item (uses item.pos) */
    int attach_id;                       /* +0x0028 packevent: human/item index; 10 bits, signed */
    int range_mode;                      /* +0x002c packevent: 0 reduces, 2 doubles the range by distance */
    float sound_a;                       /* +0x0030 createevent_sound: parameter 3 */
    float sound_b;                       /* +0x0034 createevent_sound: parameter 4 */
    uint8_t pad_0038[0x8];
    char message[64];                    /* +0x0040 createevent_message: memcpy of the text (max. 63 characters) */
}; uint8_t lf_raw[0x80]; } Event;
SR_STATIC_ASSERT(sizeof(Event) == 0x80, "Event");
SR_STATIC_ASSERT(offsetof(Event, type) == 0x0, "Event.type");
SR_STATIC_ASSERT(offsetof(Event, tick) == 0x4, "Event.tick");
SR_STATIC_ASSERT(offsetof(Event, pos) == 0x8, "Event.pos");
SR_STATIC_ASSERT(offsetof(Event, vec) == 0x14, "Event.vec");
SR_STATIC_ASSERT(offsetof(Event, param) == 0x20, "Event.param");
SR_STATIC_ASSERT(offsetof(Event, attach_type) == 0x24, "Event.attach_type");
SR_STATIC_ASSERT(offsetof(Event, attach_id) == 0x28, "Event.attach_id");
SR_STATIC_ASSERT(offsetof(Event, range_mode) == 0x2c, "Event.range_mode");
SR_STATIC_ASSERT(offsetof(Event, sound_a) == 0x30, "Event.sound_a");
SR_STATIC_ASSERT(offsetof(Event, sound_b) == 0x34, "Event.sound_b");
SR_STATIC_ASSERT(offsetof(Event, message) == 0x40, "Event.message");

/* bullet[]: record of 0x5c bytes. */
typedef union Bullet { struct {
    int type;                            /* +0x0000 createbullet: parameter 1 */
    int ttl;                             /* +0x0004 createbullet writes 600 */
    int owner;                           /* +0x0008 createbullet: parameter 4 */
    float mass;                          /* +0x000c createbullet copies the mass of the bullet type (setupbullettypes, in kg) */
    float gravity;                       /* +0x0010 createbullet writes 0.0027222 (9.8 / 3600: the fall in one tick at 60 ticks per second) */
    vec3 pos;                            /* +0x0014 createbullet: parameter 2 */
    vec3 pos_prev;                       /* +0x0020 createbullet: copy of the position */
    vec3 vel;                            /* +0x002c createbullet: parameter 3 */
    vec3 side;                           /* +0x0038 createbullet: back x (x axis or y axis), normalized */
    vec3 up;                             /* +0x0044 createbullet: side x back, normalized */
    vec3 back;                           /* +0x0050 createbullet: -velocity, normalized */
}; uint8_t lf_raw[0x5c]; } Bullet;
SR_STATIC_ASSERT(sizeof(Bullet) == 0x5c, "Bullet");
SR_STATIC_ASSERT(offsetof(Bullet, type) == 0x0, "Bullet.type");
SR_STATIC_ASSERT(offsetof(Bullet, ttl) == 0x4, "Bullet.ttl");
SR_STATIC_ASSERT(offsetof(Bullet, owner) == 0x8, "Bullet.owner");
SR_STATIC_ASSERT(offsetof(Bullet, mass) == 0xc, "Bullet.mass");
SR_STATIC_ASSERT(offsetof(Bullet, gravity) == 0x10, "Bullet.gravity");
SR_STATIC_ASSERT(offsetof(Bullet, pos) == 0x14, "Bullet.pos");
SR_STATIC_ASSERT(offsetof(Bullet, pos_prev) == 0x20, "Bullet.pos_prev");
SR_STATIC_ASSERT(offsetof(Bullet, vel) == 0x2c, "Bullet.vel");
SR_STATIC_ASSERT(offsetof(Bullet, side) == 0x38, "Bullet.side");
SR_STATIC_ASSERT(offsetof(Bullet, up) == 0x44, "Bullet.up");
SR_STATIC_ASSERT(offsetof(Bullet, back) == 0x50, "Bullet.back");

/* body[]: record of 0x40 bytes. */
typedef union Body { struct {
    int parent;                          /* +0x0000 humansimulation: the bone that bone k hangs from; pos is the offset in the frame of the parent */
    vec3 pos;                            /* +0x0004 setupbody: the place of the bone in the frame of its parent; createhuman adds the places up the tree */
    vec3 joint;                          /* +0x0010 human_buildmuscles: the joint of the bone with its parent, in the frame of the parent; human_calcarmtorque: the shoulder */
    float radius;                        /* +0x001c setupbody writes 0.0625; it rounds the corners of the box of the bone */
    vec3 half_size;                      /* +0x0020 setupbody: the half size of the box of the bone along each axis */
    float mass;                          /* +0x002c setupbody; createhuman copies it to Bone.mass */
    vec3 inv_inertia;                    /* +0x0030 setupbody: 1 / the inertia of the box per unit of mass; createhuman copies it to Bone.inv_inertia */
    float unread_3c;                     /* +0x003c setupbody writes 0.375 for bone 3; no code reads it */
}; uint8_t lf_raw[0x40]; } Body;
SR_STATIC_ASSERT(sizeof(Body) == 0x40, "Body");
SR_STATIC_ASSERT(offsetof(Body, parent) == 0x0, "Body.parent");
SR_STATIC_ASSERT(offsetof(Body, pos) == 0x4, "Body.pos");
SR_STATIC_ASSERT(offsetof(Body, joint) == 0x10, "Body.joint");
SR_STATIC_ASSERT(offsetof(Body, radius) == 0x1c, "Body.radius");
SR_STATIC_ASSERT(offsetof(Body, half_size) == 0x20, "Body.half_size");
SR_STATIC_ASSERT(offsetof(Body, mass) == 0x2c, "Body.mass");
SR_STATIC_ASSERT(offsetof(Body, inv_inertia) == 0x30, "Body.inv_inertia");
SR_STATIC_ASSERT(offsetof(Body, unread_3c) == 0x3c, "Body.unread_3c");

/* game[]: record of 0x25d64 bytes. */
typedef union Game { struct {
    int running;                         /* +0x0000 the client gameloop writes 1 at the start and 0 at the end */
    int link_state;                      /* +0x0004 clientrecv writes 3 when the server sends nothing for 0x4b0 ticks */
    int gametype;                        /* +0x0008 config.txt gametype= (0 to 4); logicsimulation compares it with 3 and 4 */
    int round_mode;                      /* +0x000c serversend: 4 bits in the new game packet */
    int option_menu;                     /* +0x0010 Client options menu switch */
    int voice_menu;                      /* +0x0014 Client voice menu switch */
    int connections_menu;                /* +0x0018 Client connection menu switch */
    int round_number;                    /* +0x001c resetgame adds 1 (likely); serversend sends it */
    int state;                           /* +0x0020 1 and 2; manager: 2 = match running */
    int timer;                           /* +0x0024 decreases by 1 each tick; 0 changes the state */
    int wait_time;                       /* +0x0028 dedicatedserverloop writes 0xe10 (3600 ticks) */
    int round_time;                      /* +0x002c config.txt roundtime= * 3600 */
    float teamkill_rate;                 /* +0x0030 playerteamkilltax writes 0.05f (no reader in the server) */
    int end_time;                        /* +0x0034 dedicatedserverloop writes 0x4ec (1260 ticks); logicsimulation copies it to timer when the state changes to 3 */
    int ticks;                           /* +0x0038 adds 1 each tick; createevent_message copies it to Event.tick */
    uint32_t last_tick_ms;               /* +0x003c Client gameloop: the SDL time of the last tick. The debug key P flips its low bit */
    int paused;                          /* +0x0040 Client: 1 while the simulation is paused. The debug key O sets it */
    int step_once;                       /* +0x0044 Client: 1 runs one tick while paused. The debug key I flips it */
    int slow_tick;                       /* +0x0048 Client: 1 makes a tick last longer */
    float start_angle_a;                 /* +0x004c serversend: packangle 16 in the new game packet */
    float start_angle_b;                 /* +0x0050 serversend: packangle 16 in the new game packet */
    int relative_mouse;                  /* +0x0054 Client: 1 while the mouse moves the view */
    vec3 team0_base_min;                 /* +0x0058 pointinsidebase: the box of the base of team 0; team records are 0x117c bytes */
    vec3 team0_base_max;                 /* +0x0064 pointinsidebase */
    vec3 team0_safe_min;                 /* +0x0070 pointinsidebasesafe: the box of the safe zone of team 0 */
    vec3 team0_safe_max;                 /* +0x007c pointinsidebasesafe */
    float team0_angle;                   /* +0x0088 the facing of the base of team 0: setteammanager and logicsimulation_round turn the phones and the spawned humans by angle - pi/2 */
    int team0_unused_8c;                 /* +0x008c resetgame writes 0 */
    int team0_members;                   /* +0x0090 serversend: 6 bits in the state packet; the team records are 0x117c bytes */
    int team0_scenario_state;            /* +0x0094 createevent_updatescenario packs this team state at bits 8 then 10 and 12 for later teams. */
    int team0_cash;                      /* +0x0098 economysimulation: salary bonus cash / 2 and price growth cash / 100 - 0.5; resetgame writes 0 */
    int team0_manager;                   /* +0x009c logic_setteammanager writes the manager player; deleteplayer and humansimulation clear it when that player goes; team records are 0x117c bytes */
    uint8_t pad_00a0[0x10];
    DoorBlock team0_doors[2];            /* +0x00b0 eventsimulation: the doors of the team record 0; the next record is 0x117c later */
    Mission team0_missions[16];          /* +0x00d0 createmission_*, scenario_*, logic_teammissioncomplete; createevent_updatemission packs it */
    int team0_num_car_spots;             /* +0x04d0 logic_createcar and logicsimulation_round: the number of car places of the base */
    TeamCarSpot team0_car_spots[16];     /* +0x04d4 logic_createcar: the first spot with used 0 (stride 0x34). Check that 16 does not overlap a named field */
    uint8_t pad_0814[0x9d8];
    float unk_11ec;                      /* +0x11ec 1 functions */
    float unk_11f0;                      /* +0x11f0 1 functions */
    float unk_11f4;                      /* +0x11f4 1 functions */
    float unk_11f8;                      /* +0x11f8 1 functions */
    float unk_11fc;                      /* +0x11fc 1 functions */
    float unk_1200;                      /* +0x1200 1 functions */
    uint8_t pad_1204[0x4];
    int unk_1208;                        /* +0x1208 1 functions */
    int team1_members;                   /* +0x120c serversend: 6 bits in the state packet */
    uint8_t pad_1210[0x4];
    int unk_1214;                        /* +0x1214 2 functions */
    int team1_manager;                   /* +0x1218 as team0_manager, team record 1 */
    uint8_t pad_121c[0x30];
    int unk_124c;                        /* +0x124c 5 functions */
    int unk_1250;                        /* +0x1250 2 functions */
    int unk_1254;                        /* +0x1254 1 functions */
    int unk_1258;                        /* +0x1258 4 functions */
    uint8_t pad_125c[0x20];
    int unk_127c;                        /* +0x127c 2 functions */
    int unk_1280;                        /* +0x1280 1 functions */
    float unk_1284;                      /* +0x1284 1 functions */
    float unk_1288;                      /* +0x1288 1 functions */
    int unk_128c;                        /* +0x128c 3 functions */
    int unk_1290;                        /* +0x1290 1 functions */
    uint8_t pad_1294[0x4];
    int unk_1298;                        /* +0x1298 2 functions */
    uint8_t pad_129c[0x30];
    int unk_12cc;                        /* +0x12cc 1 functions */
    uint8_t pad_12d0[0x8];
    int unk_12d8;                        /* +0x12d8 1 functions */
    uint8_t pad_12dc[0x30];
    int unk_130c;                        /* +0x130c 1 functions */
    uint8_t pad_1310[0x33c];
    int unk_164c;                        /* +0x164c 2 functions */
    int unk_1650;                        /* +0x1650 1 functions */
    float unk_1654;                      /* +0x1654 1 functions */
    float unk_1658;                      /* +0x1658 1 functions */
    float unk_165c;                      /* +0x165c 1 functions */
    int unk_1660;                        /* +0x1660 1 functions */
    uint8_t pad_1664[0x14];
    float unk_1678;                      /* +0x1678 1 functions */
    float unk_167c;                      /* +0x167c 1 functions */
    float unk_1680;                      /* +0x1680 1 functions */
    int unk_1684;                        /* +0x1684 1 functions */
    uint8_t pad_1688[0xd00];
    int team2_members;                   /* +0x2388 serversend: 6 bits in the state packet */
    uint8_t pad_238c[0x8];
    int team2_manager;                   /* +0x2394 as team0_manager, team record 2 */
    uint8_t pad_2398[0x430];
    int unk_27c8;                        /* +0x27c8 1 functions */
    uint8_t pad_27cc[0xd30];
    float unk_34fc;                      /* +0x34fc 1 functions */
    uint8_t pad_3500[0x4];
    int unk_3504;                        /* +0x3504 2 functions */
    uint8_t pad_3508[0x8];
    int team3_manager;                   /* +0x3510 as team0_manager, team record 3 */
    uint8_t pad_3514[0x430];
    int unk_3944;                        /* +0x3944 1 functions */
    uint8_t pad_3948[0xd30];
    float unk_4678;                      /* +0x4678 1 functions */
    uint8_t pad_467c[0x4];
    int unk_4680;                        /* +0x4680 2 functions */
    uint8_t pad_4684[0x8];
    int team4_manager;                   /* +0x468c as team0_manager, team record 4 */
    uint8_t pad_4690[0x430];
    int unk_4ac0;                        /* +0x4ac0 1 functions */
    uint8_t pad_4ac4[0xd38];
    int unk_57fc;                        /* +0x57fc 1 functions */
    uint8_t pad_5800[0x43c];
    int unk_5c3c;                        /* +0x5c3c 1 functions */
    uint8_t pad_5c40[0xd38];
    int unk_6978;                        /* +0x6978 1 functions */
    uint8_t pad_697c[0x43c];
    int unk_6db8;                        /* +0x6db8 1 functions */
    uint8_t pad_6dbc[0xd38];
    int unk_7af4;                        /* +0x7af4 1 functions */
    uint8_t pad_7af8[0x8];
    int unk_7b00;                        /* +0x7b00 1 functions */
    uint8_t pad_7b04[0x430];
    int unk_7f34;                        /* +0x7f34 1 functions */
    uint8_t pad_7f38[0x1b0a0];
    int unused_22fd8;                    /* +0x22fd8 resetgame clears this field. No reader in the server */
    uint8_t pad_22fdc[0x4];
    ScenarioEventData scenario_events[127]; /* +0x22fe0 Client: the event words of the scenarios. The last record of the client layout lies over spectator_human */
    uint8_t pad_25790[0x48];
    int spectator_human;                 /* +0x257d8 Client spectator target or minus one */
    int death_camera_ticks;              /* +0x257dc resetgame writes -1. The client gameloop writes 180 while the viewed human lives and counts it down after the death. The free camera waits for 0. No reader in the server */
    int map_shown;                       /* +0x257e0 Client: 1 while the map is shown. resetgame clears it */
    uint8_t pad_257e4[0x4];
    int last_health;                     /* +0x257e8 Client: the health of the last frame. resetgame clears it */
    float damage_flash;                  /* +0x257ec Client: the red flash after a hit. resetgame clears it */
    int num_checkpoints;                 /* +0x257f0 logicsimulation_driving loop limit */
    vec3 checkpoints[32];                /* +0x257f4 logicsimulation_driving: a checkpoint is reached within 4 units (32: the bit mask) */
    int round_ticks;                     /* +0x25974 Client: the ticks of the round. resetgame clears it */
    int round_goal;                      /* +0x25978 Client: the goal of the round. resetgame clears it */
    uint8_t pad_2597c[0x3d0];
    uint32_t client_account_key;         /* +0x25d4c hostmenu copies the key of the account store here; joinmenu copies the key of the chosen server (the client place is +0x25d48) */
    float death_fade;                    /* +0x25d50 Client: the fade after the death of the viewed human */
    float mic_text_timer;                /* +0x25d54 Client: how long the microphone text shows */
    int hide_hud;                        /* +0x25d58 Client: 1 hides the HUD */
    int hide_messages;                   /* +0x25d5c Client: 1 hides the chat messages */
    int num_newspapers;                  /* +0x25d60 itemtimetolive subtracts 1 when a Newspaper (item type 26) goes (likely: the count of newspapers) */
}; uint8_t lf_raw[0x25d64]; } Game;
SR_STATIC_ASSERT(sizeof(Game) == 0x25d64, "Game");
SR_STATIC_ASSERT(offsetof(Game, running) == 0x0, "Game.running");
SR_STATIC_ASSERT(offsetof(Game, link_state) == 0x4, "Game.link_state");
SR_STATIC_ASSERT(offsetof(Game, gametype) == 0x8, "Game.gametype");
SR_STATIC_ASSERT(offsetof(Game, round_mode) == 0xc, "Game.round_mode");
SR_STATIC_ASSERT(offsetof(Game, option_menu) == 0x10, "Game.option_menu");
SR_STATIC_ASSERT(offsetof(Game, voice_menu) == 0x14, "Game.voice_menu");
SR_STATIC_ASSERT(offsetof(Game, connections_menu) == 0x18, "Game.connections_menu");
SR_STATIC_ASSERT(offsetof(Game, round_number) == 0x1c, "Game.round_number");
SR_STATIC_ASSERT(offsetof(Game, state) == 0x20, "Game.state");
SR_STATIC_ASSERT(offsetof(Game, timer) == 0x24, "Game.timer");
SR_STATIC_ASSERT(offsetof(Game, wait_time) == 0x28, "Game.wait_time");
SR_STATIC_ASSERT(offsetof(Game, round_time) == 0x2c, "Game.round_time");
SR_STATIC_ASSERT(offsetof(Game, teamkill_rate) == 0x30, "Game.teamkill_rate");
SR_STATIC_ASSERT(offsetof(Game, end_time) == 0x34, "Game.end_time");
SR_STATIC_ASSERT(offsetof(Game, ticks) == 0x38, "Game.ticks");
SR_STATIC_ASSERT(offsetof(Game, last_tick_ms) == 0x3c, "Game.last_tick_ms");
SR_STATIC_ASSERT(offsetof(Game, paused) == 0x40, "Game.paused");
SR_STATIC_ASSERT(offsetof(Game, step_once) == 0x44, "Game.step_once");
SR_STATIC_ASSERT(offsetof(Game, slow_tick) == 0x48, "Game.slow_tick");
SR_STATIC_ASSERT(offsetof(Game, start_angle_a) == 0x4c, "Game.start_angle_a");
SR_STATIC_ASSERT(offsetof(Game, start_angle_b) == 0x50, "Game.start_angle_b");
SR_STATIC_ASSERT(offsetof(Game, relative_mouse) == 0x54, "Game.relative_mouse");
SR_STATIC_ASSERT(offsetof(Game, team0_base_min) == 0x58, "Game.team0_base_min");
SR_STATIC_ASSERT(offsetof(Game, team0_base_max) == 0x64, "Game.team0_base_max");
SR_STATIC_ASSERT(offsetof(Game, team0_safe_min) == 0x70, "Game.team0_safe_min");
SR_STATIC_ASSERT(offsetof(Game, team0_safe_max) == 0x7c, "Game.team0_safe_max");
SR_STATIC_ASSERT(offsetof(Game, team0_angle) == 0x88, "Game.team0_angle");
SR_STATIC_ASSERT(offsetof(Game, team0_unused_8c) == 0x8c, "Game.team0_unused_8c");
SR_STATIC_ASSERT(offsetof(Game, team0_members) == 0x90, "Game.team0_members");
SR_STATIC_ASSERT(offsetof(Game, team0_scenario_state) == 0x94, "Game.team0_scenario_state");
SR_STATIC_ASSERT(offsetof(Game, team0_cash) == 0x98, "Game.team0_cash");
SR_STATIC_ASSERT(offsetof(Game, team0_manager) == 0x9c, "Game.team0_manager");
SR_STATIC_ASSERT(offsetof(Game, team0_doors) == 0xb0, "Game.team0_doors");
SR_STATIC_ASSERT(offsetof(Game, team0_missions) == 0xd0, "Game.team0_missions");
SR_STATIC_ASSERT(offsetof(Game, team0_num_car_spots) == 0x4d0, "Game.team0_num_car_spots");
SR_STATIC_ASSERT(offsetof(Game, team0_car_spots) == 0x4d4, "Game.team0_car_spots");
SR_STATIC_ASSERT(offsetof(Game, team1_members) == 0x120c, "Game.team1_members");
SR_STATIC_ASSERT(offsetof(Game, team1_manager) == 0x1218, "Game.team1_manager");
SR_STATIC_ASSERT(offsetof(Game, team2_members) == 0x2388, "Game.team2_members");
SR_STATIC_ASSERT(offsetof(Game, team2_manager) == 0x2394, "Game.team2_manager");
SR_STATIC_ASSERT(offsetof(Game, team3_manager) == 0x3510, "Game.team3_manager");
SR_STATIC_ASSERT(offsetof(Game, team4_manager) == 0x468c, "Game.team4_manager");
SR_STATIC_ASSERT(offsetof(Game, unused_22fd8) == 0x22fd8, "Game.unused_22fd8");
SR_STATIC_ASSERT(offsetof(Game, scenario_events) == 0x22fe0, "Game.scenario_events");
SR_STATIC_ASSERT(offsetof(Game, spectator_human) == 0x257d8, "Game.spectator_human");
SR_STATIC_ASSERT(offsetof(Game, death_camera_ticks) == 0x257dc, "Game.death_camera_ticks");
SR_STATIC_ASSERT(offsetof(Game, map_shown) == 0x257e0, "Game.map_shown");
SR_STATIC_ASSERT(offsetof(Game, last_health) == 0x257e8, "Game.last_health");
SR_STATIC_ASSERT(offsetof(Game, damage_flash) == 0x257ec, "Game.damage_flash");
SR_STATIC_ASSERT(offsetof(Game, num_checkpoints) == 0x257f0, "Game.num_checkpoints");
SR_STATIC_ASSERT(offsetof(Game, checkpoints) == 0x257f4, "Game.checkpoints");
SR_STATIC_ASSERT(offsetof(Game, round_ticks) == 0x25974, "Game.round_ticks");
SR_STATIC_ASSERT(offsetof(Game, round_goal) == 0x25978, "Game.round_goal");
SR_STATIC_ASSERT(offsetof(Game, client_account_key) == 0x25d4c, "Game.client_account_key");
SR_STATIC_ASSERT(offsetof(Game, death_fade) == 0x25d50, "Game.death_fade");
SR_STATIC_ASSERT(offsetof(Game, mic_text_timer) == 0x25d54, "Game.mic_text_timer");
SR_STATIC_ASSERT(offsetof(Game, hide_hud) == 0x25d58, "Game.hide_hud");
SR_STATIC_ASSERT(offsetof(Game, hide_messages) == 0x25d5c, "Game.hide_messages");
SR_STATIC_ASSERT(offsetof(Game, num_newspapers) == 0x25d60, "Game.num_newspapers");

/* particle[]: record of 0xf0 bytes. */
typedef union Particle { struct {
    int type;                            /* +0x0000 createparticle: parameter 1 */
    int time_to_live;                    /* +0x0004 createparticle writes 0x10000 (no limit); particletimetolive counts it down */
    float mass;                          /* +0x0008 createparticle: parameter 4; bondsimulation2 uses 1 / (mass_a + mass_b) */
    float gravity;                       /* +0x000c createparticle writes 0.0027222; particlesimulation subtracts it from vel.y */
    float unused_10;                     /* +0x0010 createparticle writes 1.0. No function reads it */
    vec3 pos;                            /* +0x0014 createparticle: parameter 2 */
    vec3 pos_prev;                       /* +0x0020 particlesimulation copies pos here before it adds vel */
    vec3 vel;                            /* +0x002c createparticle: parameter 3; particlesimulation adds it to pos */
    vec3 vel_prev;                       /* +0x0038 particlesimulation copies vel here */
    vec3 vel_last;                       /* +0x0044 objectsimulation: the vel of the last tick; the change is the impact speed */
    int num_bonds;                       /* +0x0050 createbond appends to the list at +0x54, limit 31 */
    int bonds[31];                       /* +0x0054 createbond; deletebond and particletimetolive remove from it */
    uint8_t pad_00d0[0x4];
    int num_objects;                     /* +0x00d4 createparticle appends parameter 5 to the list at +0xd8 */
    int objects[6];                      /* +0x00d8 particletimetolive renames the particle in each object of this list */
}; uint8_t lf_raw[0xf0]; } Particle;
SR_STATIC_ASSERT(sizeof(Particle) == 0xf0, "Particle");
SR_STATIC_ASSERT(offsetof(Particle, type) == 0x0, "Particle.type");
SR_STATIC_ASSERT(offsetof(Particle, time_to_live) == 0x4, "Particle.time_to_live");
SR_STATIC_ASSERT(offsetof(Particle, mass) == 0x8, "Particle.mass");
SR_STATIC_ASSERT(offsetof(Particle, gravity) == 0xc, "Particle.gravity");
SR_STATIC_ASSERT(offsetof(Particle, unused_10) == 0x10, "Particle.unused_10");
SR_STATIC_ASSERT(offsetof(Particle, pos) == 0x14, "Particle.pos");
SR_STATIC_ASSERT(offsetof(Particle, pos_prev) == 0x20, "Particle.pos_prev");
SR_STATIC_ASSERT(offsetof(Particle, vel) == 0x2c, "Particle.vel");
SR_STATIC_ASSERT(offsetof(Particle, vel_prev) == 0x38, "Particle.vel_prev");
SR_STATIC_ASSERT(offsetof(Particle, vel_last) == 0x44, "Particle.vel_last");
SR_STATIC_ASSERT(offsetof(Particle, num_bonds) == 0x50, "Particle.num_bonds");
SR_STATIC_ASSERT(offsetof(Particle, bonds) == 0x54, "Particle.bonds");
SR_STATIC_ASSERT(offsetof(Particle, num_objects) == 0xd4, "Particle.num_objects");
SR_STATIC_ASSERT(offsetof(Particle, objects) == 0xd8, "Particle.objects");

/* timer[]: record of 0x58 bytes. */
typedef union Timer { struct {
    char name[64];                       /* +0x0000 bondsimulation2 copies the timer name here, for example "bondsim" */
    int start_lo;                        /* +0x0040 the code that starts a timer writes the low half of rdtsc */
    int start_hi;                        /* +0x0044 the high half of rdtsc at the start */
    int total_lo;                        /* +0x0048 stoptimer adds the cycles since the start; bondsimulation2 clears it */
    int total_hi;                        /* +0x004c the high half of the total */
    int ms;                              /* +0x0050 stoptimer: the total in milliseconds */
    int unk_0054;                        /* +0x0054 1 functions */
}; uint8_t lf_raw[0x58]; } Timer;
SR_STATIC_ASSERT(sizeof(Timer) == 0x58, "Timer");
SR_STATIC_ASSERT(offsetof(Timer, name) == 0x0, "Timer.name");
SR_STATIC_ASSERT(offsetof(Timer, start_lo) == 0x40, "Timer.start_lo");
SR_STATIC_ASSERT(offsetof(Timer, start_hi) == 0x44, "Timer.start_hi");
SR_STATIC_ASSERT(offsetof(Timer, total_lo) == 0x48, "Timer.total_lo");
SR_STATIC_ASSERT(offsetof(Timer, total_hi) == 0x4c, "Timer.total_hi");
SR_STATIC_ASSERT(offsetof(Timer, ms) == 0x50, "Timer.ms");

/* area_block[]: record of 0x84 bytes. */
typedef union AreaBlock { struct {
    char name[64];                       /* +0x0000 area_createinteriorblocks stores the block name */
    int num_verts;                       /* +0x0040 area_setupsblock copies tempmesh.num_verts */
    int verts;                           /* +0x0044 a pointer to the corners (vec3) of the mesh of the block type, in blocks */
    int normals;                         /* +0x0048 area_setupsblock allocates a pointer to vec3 normals */
    int tangents;                        /* +0x004c area_setupsblock allocates a pointer to vec3 tangents */
    int uvs;                             /* +0x0050 area_setupsblock allocates a pointer to float UV pairs */
    int num_faces;                       /* +0x0054 the faces of the mesh */
    int faces;                           /* +0x0058 a pointer to 4 indexes into verts for each face */
    int face_slots;                      /* +0x005c a pointer to the texture slot of each face */
    int num_tris;                        /* +0x0060 circleintersectspecblock: the loose triangles of the mesh */
    int tris;                            /* +0x0064 a pointer to 3 indexes into verts for each loose triangle */
    int tri_slots;                       /* +0x0068 a pointer to the texture slot of each loose triangle */
    int size_x;                          /* +0x006c area_createblock creates links over this x size */
    int size_y;                          /* +0x0070 area_createblock creates links over this y size */
    int size_z;                          /* +0x0074 area_createblock creates links over this z size */
    int num_hideable;                    /* +0x0078 bits 16 to 25 of a block word hide the faces below this count */
    int open_sides;                      /* +0x007c area_block_createbuildinginterior sets the floor and wall bits */
    int is_door;                         /* +0x0080 area_createinteriorblocks sets 1 for garage and base doors */
}; uint8_t lf_raw[0x84]; } AreaBlock;
SR_STATIC_ASSERT(sizeof(AreaBlock) == 0x84, "AreaBlock");
SR_STATIC_ASSERT(offsetof(AreaBlock, name) == 0x0, "AreaBlock.name");
SR_STATIC_ASSERT(offsetof(AreaBlock, num_verts) == 0x40, "AreaBlock.num_verts");
SR_STATIC_ASSERT(offsetof(AreaBlock, verts) == 0x44, "AreaBlock.verts");
SR_STATIC_ASSERT(offsetof(AreaBlock, normals) == 0x48, "AreaBlock.normals");
SR_STATIC_ASSERT(offsetof(AreaBlock, tangents) == 0x4c, "AreaBlock.tangents");
SR_STATIC_ASSERT(offsetof(AreaBlock, uvs) == 0x50, "AreaBlock.uvs");
SR_STATIC_ASSERT(offsetof(AreaBlock, num_faces) == 0x54, "AreaBlock.num_faces");
SR_STATIC_ASSERT(offsetof(AreaBlock, faces) == 0x58, "AreaBlock.faces");
SR_STATIC_ASSERT(offsetof(AreaBlock, face_slots) == 0x5c, "AreaBlock.face_slots");
SR_STATIC_ASSERT(offsetof(AreaBlock, num_tris) == 0x60, "AreaBlock.num_tris");
SR_STATIC_ASSERT(offsetof(AreaBlock, tris) == 0x64, "AreaBlock.tris");
SR_STATIC_ASSERT(offsetof(AreaBlock, tri_slots) == 0x68, "AreaBlock.tri_slots");
SR_STATIC_ASSERT(offsetof(AreaBlock, size_x) == 0x6c, "AreaBlock.size_x");
SR_STATIC_ASSERT(offsetof(AreaBlock, size_y) == 0x70, "AreaBlock.size_y");
SR_STATIC_ASSERT(offsetof(AreaBlock, size_z) == 0x74, "AreaBlock.size_z");
SR_STATIC_ASSERT(offsetof(AreaBlock, num_hideable) == 0x78, "AreaBlock.num_hideable");
SR_STATIC_ASSERT(offsetof(AreaBlock, open_sides) == 0x7c, "AreaBlock.open_sides");
SR_STATIC_ASSERT(offsetof(AreaBlock, is_door) == 0x80, "AreaBlock.is_door");

/* area[]: record of 0x100d6c bytes. */
typedef union Area { struct {
    int active;                          /* +0x0000 the collision tests of the level skip an area with 0 */
    vec3 origin;                         /* +0x0004 createarea: parameter 2; the collision tests move a point into the frame of the area from it */
    vec3 axes[3];                        /* +0x0010 createarea writes the identity; the collision tests project a point on them */
    int size_x;                          /* +0x0034 createarea: the size in chunks of 64 blocks */
    int size_y;                          /* +0x0038 createarea: the size in chunks of 64 blocks */
    int size_z;                          /* +0x003c createarea: the size in chunks of 64 blocks */
    float block_size;                    /* +0x0040 createarea: the side of a block */
    float inv_block_size;                /* +0x0044 createarea: 1 / block_size */
    int chunk_index;                     /* +0x0048 createarea: a pointer to size_x * size_y * size_z ints, the chunk of each place or -1; index (size_z * y + z) * size_x + x */
    vec3 box_min;                        /* +0x004c createarea: origin; the sphere tests skip the area outside the box */
    vec3 box_max;                        /* +0x0058 createarea: origin + 64 * block_size * the size */
    int unused_0064;                     /* +0x0064 createarea writes 0. No reader in the server or Mac client */
    uint8_t pad_0068[0x500];
    AreaChunk chunks[512];               /* +0x0568 area_getnextchunk takes a chunk with used 0 */
    int num_sectors;                     /* +0x100d68 area_createsector increments it. createarea keeps its value */
}; uint8_t lf_raw[0x100d6c]; } Area;
SR_STATIC_ASSERT(sizeof(Area) == 0x100d6c, "Area");
SR_STATIC_ASSERT(offsetof(Area, active) == 0x0, "Area.active");
SR_STATIC_ASSERT(offsetof(Area, origin) == 0x4, "Area.origin");
SR_STATIC_ASSERT(offsetof(Area, axes) == 0x10, "Area.axes");
SR_STATIC_ASSERT(offsetof(Area, size_x) == 0x34, "Area.size_x");
SR_STATIC_ASSERT(offsetof(Area, size_y) == 0x38, "Area.size_y");
SR_STATIC_ASSERT(offsetof(Area, size_z) == 0x3c, "Area.size_z");
SR_STATIC_ASSERT(offsetof(Area, block_size) == 0x40, "Area.block_size");
SR_STATIC_ASSERT(offsetof(Area, inv_block_size) == 0x44, "Area.inv_block_size");
SR_STATIC_ASSERT(offsetof(Area, chunk_index) == 0x48, "Area.chunk_index");
SR_STATIC_ASSERT(offsetof(Area, box_min) == 0x4c, "Area.box_min");
SR_STATIC_ASSERT(offsetof(Area, box_max) == 0x58, "Area.box_max");
SR_STATIC_ASSERT(offsetof(Area, unused_0064) == 0x64, "Area.unused_0064");
SR_STATIC_ASSERT(offsetof(Area, chunks) == 0x568, "Area.chunks");
SR_STATIC_ASSERT(offsetof(Area, num_sectors) == 0x100d68, "Area.num_sectors");

/* option[]: record of 0x150 bytes. */
typedef union Option { struct {
    int port;                            /* +0x0000 disablesocket: read as 16 bits */
    int bandwidth;                       /* +0x0004 servercycle: servermaxbytespersecond= */
    char name[64];                       /* +0x0008 loadsaveoptions: key name=, default Agent and a random number */
    char servername[64];                 /* +0x0048 loadsaveoptions: key servername=; dedicatedserverloop copies it to the server name */
    char password[50];                   /* +0x0088 server_playermessage /admin: serverpassword= */
    uint8_t pad_00ba[0xe];
    int net_on;                          /* +0x00c8 servercycle; main_loop writes 1 */
    int master_on;                       /* +0x00cc servercycle; main_loop writes 1 */
    int unused_d0;                       /* +0x00d0 loadsaveoptions writes 2; no reader */
    int unused_d4;                       /* +0x00d4 loadsaveoptions writes 2; no reader */
    int soundvolume;                     /* +0x00d8 loadsaveoptions: key soundvolume=, default 0x50 */
    int musicvolume;                     /* +0x00dc loadsaveoptions: key musicvolume=, default 0x50 */
    uint8_t pad_00e0[0x28];
    int frame_overlay;                   /* +0x0108 the client mainmenu writes 0 at the start. While it is not 0, gameloop draws the frame color texture (the shadow map with L and the debug flag) over the screen */
    int invertmouse;                     /* +0x010c loadsaveoptions: key invertmouse= */
    uint8_t pad_0110[0x4];
    int maxnumofplayers;                 /* +0x0114 loadsaveoptions: key maxnumofplayers=, default 16; dedicatedserverloop clamps it to 2 to 128 */
    int gametype;                        /* +0x0118 loadsaveoptions: key gametype=, default 3 */
    int roundtime;                       /* +0x011c loadsaveoptions: key roundtime=, default 7; dedicatedserverloop clamps it to 1 to 30 */
    int setcpuaffinity;                  /* +0x0120 loadsaveoptions: key setcpuaffinity=; no reader */
    int occlusion;                       /* +0x0124 loadsaveoptions: key occlusion=, default 1 */
    int voicemin;                        /* +0x0128 loadsaveoptions: key voicemin=, default 0x800 */
    int voicechat;                       /* +0x012c calculateplayervoice */
    int voiceholdtotalk;                 /* +0x0130 loadsaveoptions: key voiceholdtotalk=, default 1 */
    int voicekey;                        /* +0x0134 loadsaveoptions: key voicekey= */
    int voicemb;                         /* +0x0138 loadsaveoptions: key voicemb= */
    int help;                            /* +0x013c loadsaveoptions: key help=, default 1 */
    int swap_interval;                   /* +0x0140 the client main passes it to SDL_GL_SetSwapInterval. No code writes it: it stays 0 */
    int voiceboost;                      /* +0x0144 loadsaveoptions: key voiceboost=, default 100 */
    float voiceboost_scale;              /* +0x0148 loadsaveoptions: voiceboost divided by 100, kept between 0.125 and 4.0 */
    uint8_t pad_014c[0x4];
}; uint8_t lf_raw[0x150]; } Option;
SR_STATIC_ASSERT(sizeof(Option) == 0x150, "Option");
SR_STATIC_ASSERT(offsetof(Option, port) == 0x0, "Option.port");
SR_STATIC_ASSERT(offsetof(Option, bandwidth) == 0x4, "Option.bandwidth");
SR_STATIC_ASSERT(offsetof(Option, name) == 0x8, "Option.name");
SR_STATIC_ASSERT(offsetof(Option, servername) == 0x48, "Option.servername");
SR_STATIC_ASSERT(offsetof(Option, password) == 0x88, "Option.password");
SR_STATIC_ASSERT(offsetof(Option, net_on) == 0xc8, "Option.net_on");
SR_STATIC_ASSERT(offsetof(Option, master_on) == 0xcc, "Option.master_on");
SR_STATIC_ASSERT(offsetof(Option, unused_d0) == 0xd0, "Option.unused_d0");
SR_STATIC_ASSERT(offsetof(Option, unused_d4) == 0xd4, "Option.unused_d4");
SR_STATIC_ASSERT(offsetof(Option, soundvolume) == 0xd8, "Option.soundvolume");
SR_STATIC_ASSERT(offsetof(Option, musicvolume) == 0xdc, "Option.musicvolume");
SR_STATIC_ASSERT(offsetof(Option, frame_overlay) == 0x108, "Option.frame_overlay");
SR_STATIC_ASSERT(offsetof(Option, invertmouse) == 0x10c, "Option.invertmouse");
SR_STATIC_ASSERT(offsetof(Option, maxnumofplayers) == 0x114, "Option.maxnumofplayers");
SR_STATIC_ASSERT(offsetof(Option, gametype) == 0x118, "Option.gametype");
SR_STATIC_ASSERT(offsetof(Option, roundtime) == 0x11c, "Option.roundtime");
SR_STATIC_ASSERT(offsetof(Option, setcpuaffinity) == 0x120, "Option.setcpuaffinity");
SR_STATIC_ASSERT(offsetof(Option, occlusion) == 0x124, "Option.occlusion");
SR_STATIC_ASSERT(offsetof(Option, voicemin) == 0x128, "Option.voicemin");
SR_STATIC_ASSERT(offsetof(Option, voicechat) == 0x12c, "Option.voicechat");
SR_STATIC_ASSERT(offsetof(Option, voiceholdtotalk) == 0x130, "Option.voiceholdtotalk");
SR_STATIC_ASSERT(offsetof(Option, voicekey) == 0x134, "Option.voicekey");
SR_STATIC_ASSERT(offsetof(Option, voicemb) == 0x138, "Option.voicemb");
SR_STATIC_ASSERT(offsetof(Option, help) == 0x13c, "Option.help");
SR_STATIC_ASSERT(offsetof(Option, swap_interval) == 0x140, "Option.swap_interval");
SR_STATIC_ASSERT(offsetof(Option, voiceboost) == 0x144, "Option.voiceboost");
SR_STATIC_ASSERT(offsetof(Option, voiceboost_scale) == 0x148, "Option.voiceboost_scale");

/* server[]: record of 0x84 bytes. */
typedef union Server { struct {
    int active;                          /* +0x0000 sr_server */
    uint8_t pad_0004[0x4];
    int unused_08;                       /* +0x0008 dedicatedserverloop writes 1; no reader in the 024d or the Linux 0.24c */
    int last_packet_size;                /* +0x000c serversend and clientrecv */
    int max_packet_size;                 /* +0x0010 clientrecv */
    char name[64];                       /* +0x0014 serverrecv type 0 reply sends the first 32 bytes; dedicatedserverloop copies Option.servername here */
    uint32_t address;                    /* +0x0054 Client: the address that the client joins */
    uint16_t port;                       /* +0x0058 Client: the port that the client joins */
    uint8_t pad_005a[0x2];
    int max_players;                     /* +0x005c serverrecv */
    uint8_t pad_0060[0x4];
    int num_players;                     /* +0x0064 serverrecv: count of the human players */
    uint8_t pad_0068[0x10];
    int packets_in;                      /* +0x0078 serverrecv: +1 for each packet */
    int ban_candidate;                   /* +0x007c server_playermessage /ban1 and /bany */
    int reset_request;                   /* +0x0080 server_playermessage /resetgame */
}; uint8_t lf_raw[0x84]; } Server;
SR_STATIC_ASSERT(sizeof(Server) == 0x84, "Server");
SR_STATIC_ASSERT(offsetof(Server, active) == 0x0, "Server.active");
SR_STATIC_ASSERT(offsetof(Server, unused_08) == 0x8, "Server.unused_08");
SR_STATIC_ASSERT(offsetof(Server, last_packet_size) == 0xc, "Server.last_packet_size");
SR_STATIC_ASSERT(offsetof(Server, max_packet_size) == 0x10, "Server.max_packet_size");
SR_STATIC_ASSERT(offsetof(Server, name) == 0x14, "Server.name");
SR_STATIC_ASSERT(offsetof(Server, address) == 0x54, "Server.address");
SR_STATIC_ASSERT(offsetof(Server, port) == 0x58, "Server.port");
SR_STATIC_ASSERT(offsetof(Server, max_players) == 0x5c, "Server.max_players");
SR_STATIC_ASSERT(offsetof(Server, num_players) == 0x64, "Server.num_players");
SR_STATIC_ASSERT(offsetof(Server, packets_in) == 0x78, "Server.packets_in");
SR_STATIC_ASSERT(offsetof(Server, ban_candidate) == 0x7c, "Server.ban_candidate");
SR_STATIC_ASSERT(offsetof(Server, reset_request) == 0x80, "Server.reset_request");

/* stats[]: record of 0x8 bytes. */
typedef union Stats { struct {
    int numofbullets;                    /* +0x0000 createbullet adds 1; server_writelogfile writes it to stats.txt as numofbullets= */
    int numofmissions;                   /* +0x0004 server_writelogfile writes it to stats.txt as numofmissions= */
}; uint8_t lf_raw[0x8]; } Stats;
SR_STATIC_ASSERT(sizeof(Stats) == 0x8, "Stats");
SR_STATIC_ASSERT(offsetof(Stats, numofbullets) == 0x0, "Stats.numofbullets");
SR_STATIC_ASSERT(offsetof(Stats, numofmissions) == 0x4, "Stats.numofmissions");

/* config[]: record of 0x24 bytes. */
typedef union Config { struct {
    int screenwidth;                     /* +0x0000 loadsaveoptions: key screenwidth=, default 1024 */
    int screenheight;                    /* +0x0004 loadsaveoptions: key screenheight=, default 640 */
    int colordepth;                      /* +0x0008 loadsaveoptions: key colordepth=, default 32 */
    int depthbits;                       /* +0x000c loadsaveoptions: key depthbits=, default 24 */
    int stencilbits;                     /* +0x0010 loadsaveoptions: key stencilbits=, default 8 */
    int fullscreen;                      /* +0x0014 loadsaveoptions: key fullscreen=, default 0 */
    int sound;                           /* +0x0018 loadsaveoptions: key sound=, default 1 */
    int unused_1c;                       /* +0x001c loadsaveoptions writes 1; no key and no reader */
    int joystick;                        /* +0x0020 loadsaveoptions: key joystick=, default 1 */
}; uint8_t lf_raw[0x24]; } Config;
SR_STATIC_ASSERT(sizeof(Config) == 0x24, "Config");
SR_STATIC_ASSERT(offsetof(Config, screenwidth) == 0x0, "Config.screenwidth");
SR_STATIC_ASSERT(offsetof(Config, screenheight) == 0x4, "Config.screenheight");
SR_STATIC_ASSERT(offsetof(Config, colordepth) == 0x8, "Config.colordepth");
SR_STATIC_ASSERT(offsetof(Config, depthbits) == 0xc, "Config.depthbits");
SR_STATIC_ASSERT(offsetof(Config, stencilbits) == 0x10, "Config.stencilbits");
SR_STATIC_ASSERT(offsetof(Config, fullscreen) == 0x14, "Config.fullscreen");
SR_STATIC_ASSERT(offsetof(Config, sound) == 0x18, "Config.sound");
SR_STATIC_ASSERT(offsetof(Config, unused_1c) == 0x1c, "Config.unused_1c");
SR_STATIC_ASSERT(offsetof(Config, joystick) == 0x20, "Config.joystick");

/* sysinfo[]: record of 0x418 bytes. */
typedef union SysInfo { struct {
    char start_dir[512];                 /* +0x0000 getpaths: _getcwd into it (docs/phase4-inventory.md 4.1) */
    char config_dir[512];                /* +0x0200 getpaths: second _getcwd; the harness reads the server folder here (0x916d4e0) */
    uint8_t pad_0400[0x8];
    uint32_t frequency[2];               /* +0x0408 getcpufrequency: QueryPerformanceFrequency LowPart (+0x408) and HighPart (+0x40c), 1000000000 by default */
    double ms_per_tick;                  /* +0x0410 getcpufrequency: 1000.0 / frequency; main_loop.c qpc_to_ms */
}; uint8_t lf_raw[0x418]; } SysInfo;
SR_STATIC_ASSERT(sizeof(SysInfo) == 0x418, "SysInfo");
SR_STATIC_ASSERT(offsetof(SysInfo, start_dir) == 0x0, "SysInfo.start_dir");
SR_STATIC_ASSERT(offsetof(SysInfo, config_dir) == 0x200, "SysInfo.config_dir");
SR_STATIC_ASSERT(offsetof(SysInfo, frequency) == 0x408, "SysInfo.frequency");
SR_STATIC_ASSERT(offsetof(SysInfo, ms_per_tick) == 0x410, "SysInfo.ms_per_tick");

/* soundlist[]: record of 0x13c bytes. */
typedef union SoundList { struct {
    int num_sounds;                      /* +0x0000 setupgame: count 47 after sound identifiers 0 through 46 */
    int shot_magnum;                     /* +0x0004 setupclient loads 44magnum.wav */
    int shot_smg;                        /* +0x0008 setupclient loads submachinegun01.wav */
    int shot_rifle;                      /* +0x000c setupclient loads rifle01.wav */
    int unk_0010;                        /* +0x0010 1 functions */
    int unk_0014;                        /* +0x0014 1 functions */
    int unk_0018;                        /* +0x0018 1 functions */
    int unk_001c;                        /* +0x001c 1 functions */
    int unk_0020;                        /* +0x0020 1 functions */
    int engine;                          /* +0x0024 Audio source and voice frame access */
    int unk_0028;                        /* +0x0028 1 functions */
    uint8_t pad_002c[0x8];
    int tire;                            /* +0x0034 Audio source and voice frame access */
    int ricochet[8];                     /* +0x0038 setupclient loads ricochet_02d.wav for 1 to 8 */
    uint8_t pad_0058[0x20];
    int crash_small;                     /* +0x0078 setupclient loads carcrash01.wav. crash at 0x7c is carcrash02.wav */
    int crash;                           /* +0x007c objectsimulation: an object impact */
    uint8_t pad_0080[0x8];
    int hit_body;                        /* +0x0088 setupclient loads bullethitbody01.wav. humanhit at 0x8c is bullethitbody02.wav */
    int humanhit;                        /* +0x008c setupgame writes 0x16; humansimulation plays it when an object hits a human hard */
    uint8_t pad_0090[0x8];
    int hit_metal[2];                    /* +0x0098 setupclient loads bullethitmetal01.wav and 02 */
    uint8_t pad_00a0[0x8];
    int menu_test[4];                    /* +0x00a8 the client mainmenu plays one of them with debugit when the key 0x1e plus its index goes down */
    int glass_break;                     /* +0x00b8 setupclient loads glassbreak01.wav */
    int unk_00bc;                        /* +0x00bc 1 functions */
    uint8_t pad_00c0[0x8];
    int phone_ring;                      /* +0x00c8 itemlogic plays it every 128 ticks while a phone rings */
    int digit[10];                       /* +0x00cc logic_playeractions plays one sound for each phone digit 0 through 9 */
    uint8_t pad_00f4[0x18];
    int magazine;                        /* +0x010c human_itemsimulation plays it when a magazine goes in or out of a gun */
    uint8_t pad_0110[0x1c];
    int shell_hit;                       /* +0x012c setupclient loads shell_hit_cement.wav */
    int gear;                            /* +0x0130 objectsimulation_car: a gear change */
    int engine_large;                    /* +0x0134 Audio source and voice frame access */
    int engine_train;                    /* +0x0138 Audio source and voice frame access */
}; uint8_t lf_raw[0x13c]; } SoundList;
SR_STATIC_ASSERT(sizeof(SoundList) == 0x13c, "SoundList");
SR_STATIC_ASSERT(offsetof(SoundList, num_sounds) == 0x0, "SoundList.num_sounds");
SR_STATIC_ASSERT(offsetof(SoundList, shot_magnum) == 0x4, "SoundList.shot_magnum");
SR_STATIC_ASSERT(offsetof(SoundList, shot_smg) == 0x8, "SoundList.shot_smg");
SR_STATIC_ASSERT(offsetof(SoundList, shot_rifle) == 0xc, "SoundList.shot_rifle");
SR_STATIC_ASSERT(offsetof(SoundList, engine) == 0x24, "SoundList.engine");
SR_STATIC_ASSERT(offsetof(SoundList, tire) == 0x34, "SoundList.tire");
SR_STATIC_ASSERT(offsetof(SoundList, ricochet) == 0x38, "SoundList.ricochet");
SR_STATIC_ASSERT(offsetof(SoundList, crash_small) == 0x78, "SoundList.crash_small");
SR_STATIC_ASSERT(offsetof(SoundList, crash) == 0x7c, "SoundList.crash");
SR_STATIC_ASSERT(offsetof(SoundList, hit_body) == 0x88, "SoundList.hit_body");
SR_STATIC_ASSERT(offsetof(SoundList, humanhit) == 0x8c, "SoundList.humanhit");
SR_STATIC_ASSERT(offsetof(SoundList, hit_metal) == 0x98, "SoundList.hit_metal");
SR_STATIC_ASSERT(offsetof(SoundList, menu_test) == 0xa8, "SoundList.menu_test");
SR_STATIC_ASSERT(offsetof(SoundList, glass_break) == 0xb8, "SoundList.glass_break");
SR_STATIC_ASSERT(offsetof(SoundList, phone_ring) == 0xc8, "SoundList.phone_ring");
SR_STATIC_ASSERT(offsetof(SoundList, digit) == 0xcc, "SoundList.digit");
SR_STATIC_ASSERT(offsetof(SoundList, magazine) == 0x10c, "SoundList.magazine");
SR_STATIC_ASSERT(offsetof(SoundList, shell_hit) == 0x12c, "SoundList.shell_hit");
SR_STATIC_ASSERT(offsetof(SoundList, gear) == 0x130, "SoundList.gear");
SR_STATIC_ASSERT(offsetof(SoundList, engine_large) == 0x134, "SoundList.engine_large");
SR_STATIC_ASSERT(offsetof(SoundList, engine_train) == 0x138, "SoundList.engine_train");

/* blocklist[]: record of 0x40354 bytes. */
typedef union BlockList { struct {
    int num_blocks;                      /* +0x0000 area_createsblocks assigns these block ids in setup order */
    int turn_first;                      /* +0x0004 area_createsblocks assigns these block ids in setup order */
    int turn_end;                        /* +0x0008 area_createsblocks assigns these block ids in setup order */
    int edge[16];                        /* +0x000c createlevel: index = 1 open side +z-1, 2 x+1, 4 z+1, 8 x-1 (curbs and the 8x8 platform) */
    int slab[4];                         /* +0x004c createlevel: level tile kinds 2..5 (index kind - 2): a block and its 3 turns */
    int trim[4];                         /* +0x005c area_createsblocks assigns these block ids in setup order */
    int misc_6c[2];                      /* +0x006c area_createsblocks assigns these block ids in setup order */
    int elevator_block;                  /* +0x0074 setup 0x3e070: base + 0xb; human_itemsimulation: a block link equal to it (with bit 31) starts an elevator (likely) */
    int misc_78[5];                      /* +0x0078 area_createsblocks assigns these block ids in setup order */
    int misc_8c[10];                     /* +0x008c area_createsblocks assigns these block ids in setup order */
    int corner_up[4];                    /* +0x00b4 area_createsblocks assigns these block ids in setup order */
    int slope4[16];                      /* +0x00c4 area_createsblocks assigns these block ids in setup order */
    int slope6[24];                      /* +0x0104 4 rows of 6. buildcitystreet: row 0 kind 0 rising (index step 0..5), row 1 kind 1 rising, row 2 kind 0 falling (index 5 - step), row 3 kind 1 falling */
    int ramp6[24];                       /* +0x0164 area_createsblocks assigns these block ids in setup order */
    int base_door_first;                 /* +0x01c4 0x2a510 writes 4 ids (+0x1c4..+0x1d0); human_itemsimulation opens the base door for a link in the range (likely) */
    int base_door_mid[2];                /* +0x01c8 area_createsblocks assigns these block ids in setup order */
    int base_door_last;                  /* +0x01d0 as base_door_first */
    int corner_a[4];                     /* +0x01d4 area_createsblocks assigns these block ids in setup order */
    int corner_b[4];                     /* +0x01e4 area_createsblocks assigns these block ids in setup order */
    int railing[4];                      /* +0x01f4 area_createsblocks assigns these block ids in setup order */
    int railing_left[4];                 /* +0x0204 area_createsblocks assigns these block ids in setup order */
    int railing_right[4];                /* +0x0214 area_createsblocks assigns these block ids in setup order */
    int ceiling_edge[4];                 /* +0x0224 area_createsblocks assigns these block ids in setup order */
    int ceiling_edge_right[4];           /* +0x0234 area_createsblocks assigns these block ids in setup order */
    int stairs_balcony[4];               /* +0x0244 area_createsblocks assigns these block ids in setup order */
    int stairs[4];                       /* +0x0254 area_createsblocks assigns these block ids in setup order */
    int stairs_floor[4];                 /* +0x0264 area_createsblocks assigns these block ids in setup order */
    int stairs_ceiling[4];               /* +0x0274 area_createsblocks assigns these block ids in setup order */
    int misc_284[20];                    /* +0x0284 area_createsblocks assigns these block ids in setup order */
    int hill_a[4];                       /* +0x02d4 area_createsblocks assigns these block ids in setup order */
    int hill_b[4];                       /* +0x02e4 area_createsblocks assigns these block ids in setup order */
    int unused_2f4[4];                   /* +0x02f4 area_createsblocks leaves these four words unchanged */
    int flat[4];                         /* +0x0304 area_createsblocks assigns these block ids in setup order */
    int rail_low[4];                     /* +0x0314 area_createsblocks assigns these block ids in setup order */
    int rail_low2[4];                    /* +0x0324 area_createsblocks assigns these block ids in setup order */
    int fence[4];                        /* +0x0334 createlevel: level tile kinds 8..11 (index kind - 8) */
    int fence_end[4];                    /* +0x0344 createlevel: level tile kinds 12..15. The code indexes 8 ints from 0x334 */
    int file_blocks[65536];              /* +0x0354 area_createsblocks assigns these block ids in setup order */
}; uint8_t lf_raw[0x40354]; } BlockList;
SR_STATIC_ASSERT(sizeof(BlockList) == 0x40354, "BlockList");
SR_STATIC_ASSERT(offsetof(BlockList, num_blocks) == 0x0, "BlockList.num_blocks");
SR_STATIC_ASSERT(offsetof(BlockList, turn_first) == 0x4, "BlockList.turn_first");
SR_STATIC_ASSERT(offsetof(BlockList, turn_end) == 0x8, "BlockList.turn_end");
SR_STATIC_ASSERT(offsetof(BlockList, edge) == 0xc, "BlockList.edge");
SR_STATIC_ASSERT(offsetof(BlockList, slab) == 0x4c, "BlockList.slab");
SR_STATIC_ASSERT(offsetof(BlockList, trim) == 0x5c, "BlockList.trim");
SR_STATIC_ASSERT(offsetof(BlockList, misc_6c) == 0x6c, "BlockList.misc_6c");
SR_STATIC_ASSERT(offsetof(BlockList, elevator_block) == 0x74, "BlockList.elevator_block");
SR_STATIC_ASSERT(offsetof(BlockList, misc_78) == 0x78, "BlockList.misc_78");
SR_STATIC_ASSERT(offsetof(BlockList, misc_8c) == 0x8c, "BlockList.misc_8c");
SR_STATIC_ASSERT(offsetof(BlockList, corner_up) == 0xb4, "BlockList.corner_up");
SR_STATIC_ASSERT(offsetof(BlockList, slope4) == 0xc4, "BlockList.slope4");
SR_STATIC_ASSERT(offsetof(BlockList, slope6) == 0x104, "BlockList.slope6");
SR_STATIC_ASSERT(offsetof(BlockList, ramp6) == 0x164, "BlockList.ramp6");
SR_STATIC_ASSERT(offsetof(BlockList, base_door_first) == 0x1c4, "BlockList.base_door_first");
SR_STATIC_ASSERT(offsetof(BlockList, base_door_mid) == 0x1c8, "BlockList.base_door_mid");
SR_STATIC_ASSERT(offsetof(BlockList, base_door_last) == 0x1d0, "BlockList.base_door_last");
SR_STATIC_ASSERT(offsetof(BlockList, corner_a) == 0x1d4, "BlockList.corner_a");
SR_STATIC_ASSERT(offsetof(BlockList, corner_b) == 0x1e4, "BlockList.corner_b");
SR_STATIC_ASSERT(offsetof(BlockList, railing) == 0x1f4, "BlockList.railing");
SR_STATIC_ASSERT(offsetof(BlockList, railing_left) == 0x204, "BlockList.railing_left");
SR_STATIC_ASSERT(offsetof(BlockList, railing_right) == 0x214, "BlockList.railing_right");
SR_STATIC_ASSERT(offsetof(BlockList, ceiling_edge) == 0x224, "BlockList.ceiling_edge");
SR_STATIC_ASSERT(offsetof(BlockList, ceiling_edge_right) == 0x234, "BlockList.ceiling_edge_right");
SR_STATIC_ASSERT(offsetof(BlockList, stairs_balcony) == 0x244, "BlockList.stairs_balcony");
SR_STATIC_ASSERT(offsetof(BlockList, stairs) == 0x254, "BlockList.stairs");
SR_STATIC_ASSERT(offsetof(BlockList, stairs_floor) == 0x264, "BlockList.stairs_floor");
SR_STATIC_ASSERT(offsetof(BlockList, stairs_ceiling) == 0x274, "BlockList.stairs_ceiling");
SR_STATIC_ASSERT(offsetof(BlockList, misc_284) == 0x284, "BlockList.misc_284");
SR_STATIC_ASSERT(offsetof(BlockList, hill_a) == 0x2d4, "BlockList.hill_a");
SR_STATIC_ASSERT(offsetof(BlockList, hill_b) == 0x2e4, "BlockList.hill_b");
SR_STATIC_ASSERT(offsetof(BlockList, unused_2f4) == 0x2f4, "BlockList.unused_2f4");
SR_STATIC_ASSERT(offsetof(BlockList, flat) == 0x304, "BlockList.flat");
SR_STATIC_ASSERT(offsetof(BlockList, rail_low) == 0x314, "BlockList.rail_low");
SR_STATIC_ASSERT(offsetof(BlockList, rail_low2) == 0x324, "BlockList.rail_low2");
SR_STATIC_ASSERT(offsetof(BlockList, fence) == 0x334, "BlockList.fence");
SR_STATIC_ASSERT(offsetof(BlockList, fence_end) == 0x344, "BlockList.fence_end");
SR_STATIC_ASSERT(offsetof(BlockList, file_blocks) == 0x354, "BlockList.file_blocks");

/* city[]: record of 0xa0b99c bytes. */
typedef union City { struct {
    int num_intersections;               /* +0x0000 city_addintersection appends (stride 0x68 at +0x8); ai_car_nextwaypoint picks rand % it */
    int unused_04;                       /* +0x0004 createlevel writes 0. No reader in the server */
    CityIntersection intersections[1024]; /* +0x0008 0x8 + 1024 * 0x68 = 0x1a008 */
    int num_roads;                       /* +0x1a008 addcitystreet: the count and the index of the next record */
    CityRoad roads[512];                 /* +0x1a00c stride 0x4c; 0x1a00c + 512 * 0x4c = 0x2380c */
    int num_blocks;                      /* +0x2380c createlevel writes 0, then appends one record of 0x30 at +0x23810 (the ELF has addcityblock) */
    CityBlock blocks[512];               /* +0x23810 0x23810 + 512 * 0x30 = 0x29810 */
    int unused_29810;                    /* +0x29810 createlevel writes 0 (no other reader found, records 0x29814..0x2f814) */
    uint8_t pad_29814[0x6000];
    int unused_2f814;                    /* +0x2f814 createlevel writes 0 (no other reader found, records 0x2f818..0x2f998) */
    uint8_t pad_2f818[0x180];
    int num_buildings;                   /* +0x2f998 createlevel writes 0; economy_carmarket, resetgame and humansimulation loop over the buildings */
    uint8_t pad_2f99c[0x40];
    int building_type;                   /* +0x2f9dc the type of building 0, records of 0x9dc bytes: 2 car market, 3 mission, 6 healing (humansimulation) */
    uint8_t pad_2f9e0[0xc];
    vec3 building_pos;                   /* +0x2f9ec The world position of building 0 with a record stride of 0x9dc */
    vec3 building_min;                   /* +0x2f9f8 pointinsidebuilding: the box of building 0, records of 0x9dc bytes */
    vec3 building_max;                   /* +0x2fa04 pointinsidebuilding */
    int elevator;                        /* +0x2fa10 city_createelevator keeps the city object id or -1 */
    int elevator_block[3];               /* +0x2fa14 The cell coordinates of the elevator */
    int num_floors;                      /* +0x2fa20 city_createelevator copies the floor count to the city object */
    uint8_t pad_2fa24[0x16c];
    int street_roads[2];                 /* +0x2fb90 building_buildfloorplan reads the roads of the nearest intersection */
    uint8_t pad_2fb98[0x8];
    int num_guard_spots;                 /* +0x2fba0 scenario_createguards (building 0, records of 0x9dc bytes) */
    GuardSpot guard_spots[64];           /* +0x2fba4 scenario_createguards: pos and dir 0..3 (0x2fba4 + 64 * 0x10 = 0x2ffa4) */
    vec3 prize_pos;                      /* +0x2ffa4 scenario_createguards: the place of the prize item */
    uint8_t pad_2ffb0[0x2ec];
    int unk_3029c;                       /* +0x3029c 2 functions */
    int unk_302a0;                       /* +0x302a0 3 functions */
    int shop_count;                      /* +0x302a4 serversend: the rows of the shop of building 0 (menu 10), records of 0x9dc bytes */
    int shop_rows[24];                   /* +0x302a8 serversend: 8 rows of 3 numbers: 8, 24 and 4 bits */
    int unk_30308;                       /* +0x30308 1 functions */
    int unk_3030c;                       /* +0x3030c 1 functions */
    int unk_30310;                       /* +0x30310 1 functions */
    int unk_30314;                       /* +0x30314 1 functions */
    int unk_30318;                       /* +0x30318 1 functions */
    int unk_3031c;                       /* +0x3031c 1 functions */
    uint8_t pad_30320[0x48];
    int car_spawn_next;                  /* +0x30368 logic_cardealer_buy: the next car place, (n + 1) & 7 */
    vec3 car_spawn_pos;                  /* +0x3036c logic_cardealer_buy: car place n is at z - 4 n */
    uint8_t pad_30378[0x40];
    int unk_303b8;                       /* +0x303b8 5 functions */
    uint8_t pad_303bc[0x18];
    float unk_303d4;                     /* +0x303d4 1 functions */
    float unk_303d8;                     /* +0x303d8 1 functions */
    float unk_303dc;                     /* +0x303dc 1 functions */
    uint8_t pad_303e0[0x8a0];
    int unk_30c80;                       /* +0x30c80 2 functions */
    int unk_30c84;                       /* +0x30c84 1 functions */
    int unk_30c88;                       /* +0x30c88 1 functions */
    int unk_30c8c;                       /* +0x30c8c 1 functions */
    int unk_30c90;                       /* +0x30c90 1 functions */
    uint8_t pad_30c94[0x9dad08];
}; uint8_t lf_raw[0xa0b99c]; } City;
SR_STATIC_ASSERT(sizeof(City) == 0xa0b99c, "City");
SR_STATIC_ASSERT(offsetof(City, num_intersections) == 0x0, "City.num_intersections");
SR_STATIC_ASSERT(offsetof(City, unused_04) == 0x4, "City.unused_04");
SR_STATIC_ASSERT(offsetof(City, intersections) == 0x8, "City.intersections");
SR_STATIC_ASSERT(offsetof(City, num_roads) == 0x1a008, "City.num_roads");
SR_STATIC_ASSERT(offsetof(City, roads) == 0x1a00c, "City.roads");
SR_STATIC_ASSERT(offsetof(City, num_blocks) == 0x2380c, "City.num_blocks");
SR_STATIC_ASSERT(offsetof(City, blocks) == 0x23810, "City.blocks");
SR_STATIC_ASSERT(offsetof(City, unused_29810) == 0x29810, "City.unused_29810");
SR_STATIC_ASSERT(offsetof(City, unused_2f814) == 0x2f814, "City.unused_2f814");
SR_STATIC_ASSERT(offsetof(City, num_buildings) == 0x2f998, "City.num_buildings");
SR_STATIC_ASSERT(offsetof(City, building_type) == 0x2f9dc, "City.building_type");
SR_STATIC_ASSERT(offsetof(City, building_pos) == 0x2f9ec, "City.building_pos");
SR_STATIC_ASSERT(offsetof(City, building_min) == 0x2f9f8, "City.building_min");
SR_STATIC_ASSERT(offsetof(City, building_max) == 0x2fa04, "City.building_max");
SR_STATIC_ASSERT(offsetof(City, elevator) == 0x2fa10, "City.elevator");
SR_STATIC_ASSERT(offsetof(City, elevator_block) == 0x2fa14, "City.elevator_block");
SR_STATIC_ASSERT(offsetof(City, num_floors) == 0x2fa20, "City.num_floors");
SR_STATIC_ASSERT(offsetof(City, street_roads) == 0x2fb90, "City.street_roads");
SR_STATIC_ASSERT(offsetof(City, num_guard_spots) == 0x2fba0, "City.num_guard_spots");
SR_STATIC_ASSERT(offsetof(City, guard_spots) == 0x2fba4, "City.guard_spots");
SR_STATIC_ASSERT(offsetof(City, prize_pos) == 0x2ffa4, "City.prize_pos");
SR_STATIC_ASSERT(offsetof(City, shop_count) == 0x302a4, "City.shop_count");
SR_STATIC_ASSERT(offsetof(City, shop_rows) == 0x302a8, "City.shop_rows");
SR_STATIC_ASSERT(offsetof(City, car_spawn_next) == 0x30368, "City.car_spawn_next");
SR_STATIC_ASSERT(offsetof(City, car_spawn_pos) == 0x3036c, "City.car_spawn_pos");

/* materiallist[]: record of 0x580 bytes. */
typedef union MaterialList { struct {
    int num_materials;                   /* +0x0000 setupgame: material identifiers and the file list */
    int presets[160];                    /* +0x0004 setupgame: material identifiers and the file list */
    int preset_end;                      /* +0x0284 setupgame: material identifiers and the file list */
    int tile_material;                   /* +0x0288 setupgame: material identifiers and the file list */
    int street_x_left;                   /* +0x028c setupgame: material identifiers and the file list */
    int street_x_right;                  /* +0x0290 setupgame: material identifiers and the file list */
    int street_z_left;                   /* +0x0294 setupgame: material identifiers and the file list */
    int street_z_right;                  /* +0x0298 setupgame: material identifiers and the file list */
    int carpet;                          /* +0x029c setupgame: material identifiers and the file list */
    int misc_2a0;                        /* +0x02a0 setupgame: material identifiers and the file list */
    int misc_2a4;                        /* +0x02a4 setupgame: material identifiers and the file list */
    uint8_t pad_02a8[0x8];
    int misc_2b0;                        /* +0x02b0 setupgame: material identifiers and the file list */
    int marble;                          /* +0x02b4 setupgame: material identifiers and the file list */
    uint8_t pad_02b8[0x8];
    int ceiling;                         /* +0x02c0 setupgame: material identifiers and the file list */
    int misc_2c4;                        /* +0x02c4 setupgame: material identifiers and the file list */
    uint8_t pad_02c8[0x8];
    int flagged_material;                /* +0x02d0 setupgame: material identifiers and the file list */
    uint8_t pad_02d4[0x1c];
    int sign;                            /* +0x02f0 setupgame: material identifiers and the file list */
    uint8_t pad_02f4[0x8c];
    int file_materials[128];             /* +0x0380 setupgame: material identifiers and the file list */
}; uint8_t lf_raw[0x580]; } MaterialList;
SR_STATIC_ASSERT(sizeof(MaterialList) == 0x580, "MaterialList");
SR_STATIC_ASSERT(offsetof(MaterialList, num_materials) == 0x0, "MaterialList.num_materials");
SR_STATIC_ASSERT(offsetof(MaterialList, presets) == 0x4, "MaterialList.presets");
SR_STATIC_ASSERT(offsetof(MaterialList, preset_end) == 0x284, "MaterialList.preset_end");
SR_STATIC_ASSERT(offsetof(MaterialList, tile_material) == 0x288, "MaterialList.tile_material");
SR_STATIC_ASSERT(offsetof(MaterialList, street_x_left) == 0x28c, "MaterialList.street_x_left");
SR_STATIC_ASSERT(offsetof(MaterialList, street_x_right) == 0x290, "MaterialList.street_x_right");
SR_STATIC_ASSERT(offsetof(MaterialList, street_z_left) == 0x294, "MaterialList.street_z_left");
SR_STATIC_ASSERT(offsetof(MaterialList, street_z_right) == 0x298, "MaterialList.street_z_right");
SR_STATIC_ASSERT(offsetof(MaterialList, carpet) == 0x29c, "MaterialList.carpet");
SR_STATIC_ASSERT(offsetof(MaterialList, misc_2a0) == 0x2a0, "MaterialList.misc_2a0");
SR_STATIC_ASSERT(offsetof(MaterialList, misc_2a4) == 0x2a4, "MaterialList.misc_2a4");
SR_STATIC_ASSERT(offsetof(MaterialList, misc_2b0) == 0x2b0, "MaterialList.misc_2b0");
SR_STATIC_ASSERT(offsetof(MaterialList, marble) == 0x2b4, "MaterialList.marble");
SR_STATIC_ASSERT(offsetof(MaterialList, ceiling) == 0x2c0, "MaterialList.ceiling");
SR_STATIC_ASSERT(offsetof(MaterialList, misc_2c4) == 0x2c4, "MaterialList.misc_2c4");
SR_STATIC_ASSERT(offsetof(MaterialList, flagged_material) == 0x2d0, "MaterialList.flagged_material");
SR_STATIC_ASSERT(offsetof(MaterialList, sign) == 0x2f0, "MaterialList.sign");
SR_STATIC_ASSERT(offsetof(MaterialList, file_materials) == 0x380, "MaterialList.file_materials");

/* intersect[]: record of 0x84 bytes. */
typedef union Intersect { struct {
    float pos[3];                        /* +0x0000 lineintersectall, sphereintersectlevel: copy of the hit point (local_18..local_10); manager black_market.c uses +0 as a position */
    float normal[3];                     /* +0x000c lineintersectall, sphereintersectlevel: copy of the hit normal (local_c..local_4); manager uses +0xc */
    float fraction;                      /* +0x0018 lineintersectall: set to 1.0, keeps the nearest hit (local_1c < fraction) */
    float distance;                      /* +0x001c sphereintersectlevel: set to 65536.0, keeps the nearest hit */
    vec3 surface_vel;                    /* +0x0020 lineintersectobject: the velocity of the hit surface; humansimulation pulls a standing human toward it */
    uint8_t pad_002c[0x4];
    int face;                            /* +0x0030 sphereintersectobject and lineintersectobject: the face of the hit; -1 for a wheel */
    int tri_particles[3];                /* +0x0034 lineintersectobject and sphereintersectobject: the 3 particles of the hit triangle */
    uint8_t pad_0040[0x4];
    float tri_weights[3];                /* +0x0044 lineintersectobject and sphereintersectobject: the barycentric weights of the hit point */
    uint8_t pad_0050[0x4];
    int block_area;                      /* +0x0054 lineintersectarea: the area of the hit block; lineintersectlevel writes -1 for a city object */
    int block[3];                        /* +0x0058 lineintersectarea: x, y and z of the hit block (area_breakblock takes them) */
    int material;                        /* +0x0064 circleintersectlevel copies area_material for the nearest hit; objectwheelcollision reads the friction of the material */
    int area_material;                   /* +0x0068 circleintersectarea writes the material of its hit */
    int block_face;                      /* +0x006c the face of the hit block: 0 to 5 for a cube, the texture slot of the face for a special block (area_getblocktexture) */
    int block_word;                      /* +0x0070 lineintersectarea: the word of the hit block; 0 for a city object */
    int spec_face;                       /* +0x0074 lineintersectspecblock: the face of the mesh of the hit block */
    int index;                           /* +0x0078 lineintersectall: set to -1 before the search */
    int face_u;                          /* +0x007c lineintersectcityobject: the hit point on a face with a grid, in 8 steps along its first edge; -1 when the face has no grid */
    int face_v;                          /* +0x0080 lineintersectcityobject: the hit point on a face with a grid, in 4 steps along its second edge */
}; uint8_t lf_raw[0x84]; } Intersect;
SR_STATIC_ASSERT(sizeof(Intersect) == 0x84, "Intersect");
SR_STATIC_ASSERT(offsetof(Intersect, pos) == 0x0, "Intersect.pos");
SR_STATIC_ASSERT(offsetof(Intersect, normal) == 0xc, "Intersect.normal");
SR_STATIC_ASSERT(offsetof(Intersect, fraction) == 0x18, "Intersect.fraction");
SR_STATIC_ASSERT(offsetof(Intersect, distance) == 0x1c, "Intersect.distance");
SR_STATIC_ASSERT(offsetof(Intersect, surface_vel) == 0x20, "Intersect.surface_vel");
SR_STATIC_ASSERT(offsetof(Intersect, face) == 0x30, "Intersect.face");
SR_STATIC_ASSERT(offsetof(Intersect, tri_particles) == 0x34, "Intersect.tri_particles");
SR_STATIC_ASSERT(offsetof(Intersect, tri_weights) == 0x44, "Intersect.tri_weights");
SR_STATIC_ASSERT(offsetof(Intersect, block_area) == 0x54, "Intersect.block_area");
SR_STATIC_ASSERT(offsetof(Intersect, block) == 0x58, "Intersect.block");
SR_STATIC_ASSERT(offsetof(Intersect, material) == 0x64, "Intersect.material");
SR_STATIC_ASSERT(offsetof(Intersect, area_material) == 0x68, "Intersect.area_material");
SR_STATIC_ASSERT(offsetof(Intersect, block_face) == 0x6c, "Intersect.block_face");
SR_STATIC_ASSERT(offsetof(Intersect, block_word) == 0x70, "Intersect.block_word");
SR_STATIC_ASSERT(offsetof(Intersect, spec_face) == 0x74, "Intersect.spec_face");
SR_STATIC_ASSERT(offsetof(Intersect, index) == 0x78, "Intersect.index");
SR_STATIC_ASSERT(offsetof(Intersect, face_u) == 0x7c, "Intersect.face_u");
SR_STATIC_ASSERT(offsetof(Intersect, face_v) == 0x80, "Intersect.face_v");

/* timerlist[]: record of 0xa0 bytes. */
typedef union TimerList { struct {
    int numoftimers;                     /* +0x0000 setuptimers: the next free timer index, 0x40 at the start and 0x65 at the end */
    int raycast;                         /* +0x0004 timer index; the code names the timer "raycast" */
    int buildframelist;                  /* +0x0008 timer index; the code names the timer "buildframelist" */
    int renderdepth;                     /* +0x000c timer index; the code names the timer "renderdepth" */
    int rendersectors;                   /* +0x0010 timer index; the code names the timer "rendersectors" */
    int rendersectorshadow;              /* +0x0014 timer index; the code names the timer "rendersectorshadow" */
    int buildsectorshadow;               /* +0x0018 timer index; the code names the timer "buildsectorshadow" */
    int rendermodels;                    /* +0x001c timer index; the code names the timer "rendermodels" */
    int renderinterior;                  /* +0x0020 timer index; the code names the timer "renderinterior" */
    int renderinteriorwindows;           /* +0x0024 timer index; the code names the timer "renderinteriorwindows" */
    int renderinteriorshadow;            /* +0x0028 timer index; the code names the timer "renderinteriorshadow" */
    int rendermodelshadow;               /* +0x002c timer index; the code names the timer "rendermodelshadow" */
    int renderlandscape;                 /* +0x0030 timer index; the code names the timer "renderlandscape" */
    int renderatmosphere;                /* +0x0034 timer index; the code names the timer "renderatmosphere" */
    int renderalpha;                     /* +0x0038 timer index; the code names the timer "renderalpha" */
    int physicssim;                      /* +0x003c timer index; the code names the timer "physicssim" */
    int buildinterior;                   /* +0x0040 timer index; the code names the timer "buildinterior" */
    int optimizeinterior;                /* +0x0044 timer index; the code names the timer "optimizeinterior" */
    int setupinterior;                   /* +0x0048 timer index; the code names the timer "setupinterior" */
    int allocinterior;                   /* +0x004c timer index; the code names the timer "allocinterior" */
    int shadowinterior;                  /* +0x0050 timer index; the code names the timer "shadowinterior" */
    int bondsim;                         /* +0x0054 timer index; the code names the timer "bondsim" */
    int bondsetup;                       /* +0x0058 timer index; the code names the timer "bondsetup" */
    int bondsetupcopy;                   /* +0x005c timer index; the code names the timer "bondsetupcopy" */
    int bondsetuphuman;                  /* +0x0060 timer index; the code names the timer "bondsetuphuman" */
    int bondloopcopy;                    /* +0x0064 timer index; the code names the timer "bondloopcopy" */
    int bondhuman;                       /* +0x0068 timer index; the code names the timer "bondhuman" */
    int bondwheelsim;                    /* +0x006c timer index; the code names the timer "bondwheelsim" */
    int bondpartpart;                    /* +0x0070 timer index; the code names the timer "bondpartpart" */
    int bondbodybody;                    /* +0x0074 timer index; the code names the timer "bondbodybody" */
    int bondbodyrotbody;                 /* +0x0078 timer index; the code names the timer "bondbodyrotbody" */
    int bondwheelcollevel;               /* +0x007c timer index; the code names the timer "bondwheelcollevel" */
    int bondbodyitem;                    /* +0x0080 timer index; the code names the timer "bondbodyitem" */
    int bondbodylevel;                   /* +0x0084 timer index; the code names the timer "bondbodylevel" */
    int humansim;                        /* +0x0088 timer index; the code names the timer "humansim" */
    int objectsim;                       /* +0x008c timer index; the code names the timer "objectsim" */
    int packetbuild;                     /* +0x0090 timer index; the code names the timer "packetbuild" */
    int bondtest;                        /* +0x0094 timer index; the code names the timer "bondtest" */
    uint8_t pad_0098[0x8];
}; uint8_t lf_raw[0xa0]; } TimerList;
SR_STATIC_ASSERT(sizeof(TimerList) == 0xa0, "TimerList");
SR_STATIC_ASSERT(offsetof(TimerList, numoftimers) == 0x0, "TimerList.numoftimers");
SR_STATIC_ASSERT(offsetof(TimerList, raycast) == 0x4, "TimerList.raycast");
SR_STATIC_ASSERT(offsetof(TimerList, buildframelist) == 0x8, "TimerList.buildframelist");
SR_STATIC_ASSERT(offsetof(TimerList, renderdepth) == 0xc, "TimerList.renderdepth");
SR_STATIC_ASSERT(offsetof(TimerList, rendersectors) == 0x10, "TimerList.rendersectors");
SR_STATIC_ASSERT(offsetof(TimerList, rendersectorshadow) == 0x14, "TimerList.rendersectorshadow");
SR_STATIC_ASSERT(offsetof(TimerList, buildsectorshadow) == 0x18, "TimerList.buildsectorshadow");
SR_STATIC_ASSERT(offsetof(TimerList, rendermodels) == 0x1c, "TimerList.rendermodels");
SR_STATIC_ASSERT(offsetof(TimerList, renderinterior) == 0x20, "TimerList.renderinterior");
SR_STATIC_ASSERT(offsetof(TimerList, renderinteriorwindows) == 0x24, "TimerList.renderinteriorwindows");
SR_STATIC_ASSERT(offsetof(TimerList, renderinteriorshadow) == 0x28, "TimerList.renderinteriorshadow");
SR_STATIC_ASSERT(offsetof(TimerList, rendermodelshadow) == 0x2c, "TimerList.rendermodelshadow");
SR_STATIC_ASSERT(offsetof(TimerList, renderlandscape) == 0x30, "TimerList.renderlandscape");
SR_STATIC_ASSERT(offsetof(TimerList, renderatmosphere) == 0x34, "TimerList.renderatmosphere");
SR_STATIC_ASSERT(offsetof(TimerList, renderalpha) == 0x38, "TimerList.renderalpha");
SR_STATIC_ASSERT(offsetof(TimerList, physicssim) == 0x3c, "TimerList.physicssim");
SR_STATIC_ASSERT(offsetof(TimerList, buildinterior) == 0x40, "TimerList.buildinterior");
SR_STATIC_ASSERT(offsetof(TimerList, optimizeinterior) == 0x44, "TimerList.optimizeinterior");
SR_STATIC_ASSERT(offsetof(TimerList, setupinterior) == 0x48, "TimerList.setupinterior");
SR_STATIC_ASSERT(offsetof(TimerList, allocinterior) == 0x4c, "TimerList.allocinterior");
SR_STATIC_ASSERT(offsetof(TimerList, shadowinterior) == 0x50, "TimerList.shadowinterior");
SR_STATIC_ASSERT(offsetof(TimerList, bondsim) == 0x54, "TimerList.bondsim");
SR_STATIC_ASSERT(offsetof(TimerList, bondsetup) == 0x58, "TimerList.bondsetup");
SR_STATIC_ASSERT(offsetof(TimerList, bondsetupcopy) == 0x5c, "TimerList.bondsetupcopy");
SR_STATIC_ASSERT(offsetof(TimerList, bondsetuphuman) == 0x60, "TimerList.bondsetuphuman");
SR_STATIC_ASSERT(offsetof(TimerList, bondloopcopy) == 0x64, "TimerList.bondloopcopy");
SR_STATIC_ASSERT(offsetof(TimerList, bondhuman) == 0x68, "TimerList.bondhuman");
SR_STATIC_ASSERT(offsetof(TimerList, bondwheelsim) == 0x6c, "TimerList.bondwheelsim");
SR_STATIC_ASSERT(offsetof(TimerList, bondpartpart) == 0x70, "TimerList.bondpartpart");
SR_STATIC_ASSERT(offsetof(TimerList, bondbodybody) == 0x74, "TimerList.bondbodybody");
SR_STATIC_ASSERT(offsetof(TimerList, bondbodyrotbody) == 0x78, "TimerList.bondbodyrotbody");
SR_STATIC_ASSERT(offsetof(TimerList, bondwheelcollevel) == 0x7c, "TimerList.bondwheelcollevel");
SR_STATIC_ASSERT(offsetof(TimerList, bondbodyitem) == 0x80, "TimerList.bondbodyitem");
SR_STATIC_ASSERT(offsetof(TimerList, bondbodylevel) == 0x84, "TimerList.bondbodylevel");
SR_STATIC_ASSERT(offsetof(TimerList, humansim) == 0x88, "TimerList.humansim");
SR_STATIC_ASSERT(offsetof(TimerList, objectsim) == 0x8c, "TimerList.objectsim");
SR_STATIC_ASSERT(offsetof(TimerList, packetbuild) == 0x90, "TimerList.packetbuild");
SR_STATIC_ASSERT(offsetof(TimerList, bondtest) == 0x94, "TimerList.bondtest");

/* speex[]: record of 0x931000 bytes. */
typedef union Speex { struct {
    float samples[160];                  /* +0x0000 Client: the samples of the voice that the microphone gave */
    uint8_t pad_0280[0xfd80];
    VoiceRing voice_ring[256];           /* +0x10000 serverrecv type 4 writes the voice frames of each player; calculateplayervoice and serversend read them */
}; uint8_t lf_raw[0x931000]; } Speex;
SR_STATIC_ASSERT(sizeof(Speex) == 0x931000, "Speex");
SR_STATIC_ASSERT(offsetof(Speex, samples) == 0x0, "Speex.samples");
SR_STATIC_ASSERT(offsetof(Speex, voice_ring) == 0x10000, "Speex.voice_ring");

/* bsdsocket[]: record of 0x20070 bytes. */
typedef union BsdSocket { struct {
    int current;                         /* +0x0000 serversend, pbitread: index into the enabled and socket arrays */
    int enabled[8];                      /* +0x0004 disablesocket (opens the socket) writes 1 at +4 + i*4; serversend tests it before sendto */
    int handle[8];                       /* +0x0024 disablesocket: socket() result at +0x24 + i*4; serversend passes it to sendto */
    uint8_t addr[16];                    /* +0x0044 serversend: sockaddr_in for sendto (port htons at +0x46, address htonl at +0x48) */
    int addr_len;                        /* +0x0054 serversend: tolen argument of sendto */
    int16_t port;                        /* +0x0058 disablesocket: option.port (16 bits), then the port of the address in network order */
    uint8_t pad_005a[0x2];
    int send_size;                       /* +0x005c serversend: bytes in the send buffer (13 after the header), checked against 0x10000 */
    int send_bit;                        /* +0x0060 serversend, pbitwrite: bit position in the current byte */
    uint8_t send_buf[65536];             /* +0x0064 serversend: packet bytes, magic 7DFP at +0, sendto source */
    int recv_size;                       /* +0x10064 pbitread: bytes received, upper limit of the read position (signed compare) */
    int recv_pos;                        /* +0x10068 pbitread: read position, checked against 0x10000 (signed compare) */
    int recv_bit;                        /* +0x1006c pbitread: bit position in the current byte */
    uint8_t recv_buf[65536];             /* +0x10070 pbitread: received bytes; ends at the struct size 0x20070 */
}; uint8_t lf_raw[0x20070]; } BsdSocket;
SR_STATIC_ASSERT(sizeof(BsdSocket) == 0x20070, "BsdSocket");
SR_STATIC_ASSERT(offsetof(BsdSocket, current) == 0x0, "BsdSocket.current");
SR_STATIC_ASSERT(offsetof(BsdSocket, enabled) == 0x4, "BsdSocket.enabled");
SR_STATIC_ASSERT(offsetof(BsdSocket, handle) == 0x24, "BsdSocket.handle");
SR_STATIC_ASSERT(offsetof(BsdSocket, addr) == 0x44, "BsdSocket.addr");
SR_STATIC_ASSERT(offsetof(BsdSocket, addr_len) == 0x54, "BsdSocket.addr_len");
SR_STATIC_ASSERT(offsetof(BsdSocket, port) == 0x58, "BsdSocket.port");
SR_STATIC_ASSERT(offsetof(BsdSocket, send_size) == 0x5c, "BsdSocket.send_size");
SR_STATIC_ASSERT(offsetof(BsdSocket, send_bit) == 0x60, "BsdSocket.send_bit");
SR_STATIC_ASSERT(offsetof(BsdSocket, send_buf) == 0x64, "BsdSocket.send_buf");
SR_STATIC_ASSERT(offsetof(BsdSocket, recv_size) == 0x10064, "BsdSocket.recv_size");
SR_STATIC_ASSERT(offsetof(BsdSocket, recv_pos) == 0x10068, "BsdSocket.recv_pos");
SR_STATIC_ASSERT(offsetof(BsdSocket, recv_bit) == 0x1006c, "BsdSocket.recv_bit");
SR_STATIC_ASSERT(offsetof(BsdSocket, recv_buf) == 0x10070, "BsdSocket.recv_buf");

/* debug[]: record of 0x523c8 bytes. */
typedef union Debug { struct {
    uint32_t display;                    /* +0x0000 F6 toggles the diagnostic display */
    int display_mode;                    /* +0x0004 F11 cycles six diagnostic display modes */
    uint32_t world_view;                 /* +0x0008 B toggles the world diagnostic view */
    int num_lines;                       /* +0x000c debug_addcross adds 3 for each cross */
    DebugLine lines[4096];               /* +0x0010 debug_addcross: the lines of the crosses */
    int sphere_count;                    /* +0x18010 Client: the debug spheres of this frame */
    DebugSphere spheres[8191];           /* +0x18014 Client: the debug spheres that the frame draws */
    uint8_t pad_4fff8[0x1c];
    uint32_t frame_start;                /* +0x50014 gameloop: the SDL time when the frame started */
    uint32_t tick_start_ms;              /* +0x50018 Client: the SDL time when the tick started */
    int frame_ms_index;                  /* +0x5001c gameloop: the next entry of frame_ms, 0 to 31 */
    int frame_ms[32];                    /* +0x50020 gameloop: the milliseconds that each of the last 32 frames took */
    uint8_t pad_500a0[0x80];
    int frame_ms_max;                    /* +0x50120 gameloop: the longest frame. F3 clears it when the debug flag is on */
    float frame_ms_average;              /* +0x50124 gameloop: the mean of frame_ms */
    uint32_t frame_time_index;           /* +0x50128 Client: the next entry of frame_times, 0 to 31 */
    int frame_times[32];                 /* +0x5012c Client: the milliseconds that each of the last 32 ticks took */
    uint8_t pad_501ac[0x80];
    float frame_time_average;            /* +0x5022c Client: the mean of frame_times */
    int player_count;                    /* +0x50230 Client displaydebuginfo: the players that are not bots */
    int counters[16];                    /* +0x50234 The diagnostic counters that page 2 of displaydebuginfo shows. DEBUG_COUNTER_* in sr_debug_counters.h names the used entries */
    uint8_t pad_50274[0xd0];
    int net_flag;                        /* +0x50344 clientrecv clears it after the object packet */
    int interior_vert_sum;               /* +0x50348 area_interior_buildsectormodel: the vertices of all interior meshes */
    int interior_builds;                 /* +0x5034c area_interior_buildsectormodel: the count of interior meshes */
    int interior_max_verts;              /* +0x50350 area_interior_buildsectormodel: the most vertices of an interior mesh */
    int interior_min_verts;              /* +0x50354 area_interior_buildsectormodel: the fewest vertices of an interior mesh above 0 */
    uint8_t pad_50358[0x908];
    uint32_t human_view;                 /* +0x50c60 F2 toggles the human diagnostic view */
    int toggle_two;                      /* +0x50c64 displaydebuginfo shows the second diagnostic switch */
    int toggle_three;                    /* +0x50c68 displaydebuginfo shows the third diagnostic switch */
    uint8_t pad_50c6c[0x14];
    int num_values;                      /* +0x50c80 debug_addataint and debug_addatafloat add 1 for each new name */
    DebugValue values[128];              /* +0x50c84 debug_addataint and debug_addatafloat: the named values of the debug display */
    char log_text[256];                  /* +0x52284 dedicatedserverloop writes the physics line with sprintf */
    char log_path[64];                   /* +0x52384 debug_resetlogfile writes the file name dedlog.txt */
    void* log_file;                      /* +0x523c4 debug_resetlogfile and dedicatedserverloop: FILE * of the log */
}; uint8_t lf_raw[0x523c8]; } Debug;
SR_STATIC_ASSERT(sizeof(Debug) == 0x523c8, "Debug");
SR_STATIC_ASSERT(offsetof(Debug, display) == 0x0, "Debug.display");
SR_STATIC_ASSERT(offsetof(Debug, display_mode) == 0x4, "Debug.display_mode");
SR_STATIC_ASSERT(offsetof(Debug, world_view) == 0x8, "Debug.world_view");
SR_STATIC_ASSERT(offsetof(Debug, num_lines) == 0xc, "Debug.num_lines");
SR_STATIC_ASSERT(offsetof(Debug, lines) == 0x10, "Debug.lines");
SR_STATIC_ASSERT(offsetof(Debug, sphere_count) == 0x18010, "Debug.sphere_count");
SR_STATIC_ASSERT(offsetof(Debug, spheres) == 0x18014, "Debug.spheres");
SR_STATIC_ASSERT(offsetof(Debug, frame_start) == 0x50014, "Debug.frame_start");
SR_STATIC_ASSERT(offsetof(Debug, tick_start_ms) == 0x50018, "Debug.tick_start_ms");
SR_STATIC_ASSERT(offsetof(Debug, frame_ms_index) == 0x5001c, "Debug.frame_ms_index");
SR_STATIC_ASSERT(offsetof(Debug, frame_ms) == 0x50020, "Debug.frame_ms");
SR_STATIC_ASSERT(offsetof(Debug, frame_ms_max) == 0x50120, "Debug.frame_ms_max");
SR_STATIC_ASSERT(offsetof(Debug, frame_ms_average) == 0x50124, "Debug.frame_ms_average");
SR_STATIC_ASSERT(offsetof(Debug, frame_time_index) == 0x50128, "Debug.frame_time_index");
SR_STATIC_ASSERT(offsetof(Debug, frame_times) == 0x5012c, "Debug.frame_times");
SR_STATIC_ASSERT(offsetof(Debug, frame_time_average) == 0x5022c, "Debug.frame_time_average");
SR_STATIC_ASSERT(offsetof(Debug, player_count) == 0x50230, "Debug.player_count");
SR_STATIC_ASSERT(offsetof(Debug, counters) == 0x50234, "Debug.counters");
SR_STATIC_ASSERT(offsetof(Debug, net_flag) == 0x50344, "Debug.net_flag");
SR_STATIC_ASSERT(offsetof(Debug, interior_vert_sum) == 0x50348, "Debug.interior_vert_sum");
SR_STATIC_ASSERT(offsetof(Debug, interior_builds) == 0x5034c, "Debug.interior_builds");
SR_STATIC_ASSERT(offsetof(Debug, interior_max_verts) == 0x50350, "Debug.interior_max_verts");
SR_STATIC_ASSERT(offsetof(Debug, interior_min_verts) == 0x50354, "Debug.interior_min_verts");
SR_STATIC_ASSERT(offsetof(Debug, human_view) == 0x50c60, "Debug.human_view");
SR_STATIC_ASSERT(offsetof(Debug, toggle_two) == 0x50c64, "Debug.toggle_two");
SR_STATIC_ASSERT(offsetof(Debug, toggle_three) == 0x50c68, "Debug.toggle_three");
SR_STATIC_ASSERT(offsetof(Debug, num_values) == 0x50c80, "Debug.num_values");
SR_STATIC_ASSERT(offsetof(Debug, values) == 0x50c84, "Debug.values");
SR_STATIC_ASSERT(offsetof(Debug, log_text) == 0x52284, "Debug.log_text");
SR_STATIC_ASSERT(offsetof(Debug, log_path) == 0x52384, "Debug.log_path");
SR_STATIC_ASSERT(offsetof(Debug, log_file) == 0x523c4, "Debug.log_file");

/* filelist[]: record of 0x80020 bytes. */
typedef union FileList { struct {
    FileListSlot list[8];                /* +0x0000 listfiles: list number * 0x10004 bytes */
}; uint8_t lf_raw[0x80020]; } FileList;
SR_STATIC_ASSERT(sizeof(FileList) == 0x80020, "FileList");
SR_STATIC_ASSERT(offsetof(FileList, list) == 0x0, "FileList.list");

/* parser[]: record of 0x10010c bytes. */
typedef union Parser { struct {
    int pos;                             /* +0x0000 loadtextfile writes 0; getint, getstring, cs_getline and findstring move it */
    int size;                            /* +0x0004 loadtextfile: the number of bytes of the file */
    char text[1048576];                  /* +0x0008 loadtextfile: the file bytes and a 0 at the end */
    char number[256];                    /* +0x100008 getint: the digits for sscanf */
    void* file;                          /* +0x100108 loadtextfile: FILE * of the open file */
}; uint8_t lf_raw[0x10010c]; } Parser;
SR_STATIC_ASSERT(sizeof(Parser) == 0x10010c, "Parser");
SR_STATIC_ASSERT(offsetof(Parser, pos) == 0x0, "Parser.pos");
SR_STATIC_ASSERT(offsetof(Parser, size) == 0x4, "Parser.size");
SR_STATIC_ASSERT(offsetof(Parser, text) == 0x8, "Parser.text");
SR_STATIC_ASSERT(offsetof(Parser, number) == 0x100008, "Parser.number");
SR_STATIC_ASSERT(offsetof(Parser, file) == 0x100108, "Parser.file");

/* cityobjecttype[]: record of 0x241800 bytes. */
typedef union CityObjectType { struct {
    float unk_0000;                      /* +0x0000 3 functions */
    int unk_0004;                        /* +0x0004 1 functions */
    float unk_0008;                      /* +0x0008 1 functions */
    float unk_000c;                      /* +0x000c 1 functions */
    float unk_0010;                      /* +0x0010 1 functions */
    uint8_t pad_0014[0xbf4];
    int unk_0c08;                        /* +0x0c08 4 functions */
    int unk_0c0c;                        /* +0x0c0c 4 functions */
    int unk_0c10;                        /* +0x0c10 4 functions */
    int unk_0c14;                        /* +0x0c14 4 functions */
    int unk_0c18;                        /* +0x0c18 4 functions */
    int unk_0c1c;                        /* +0x0c1c 4 functions */
    int unk_0c20;                        /* +0x0c20 2 functions */
    uint8_t pad_0c24[0x4];
    int unk_0c28;                        /* +0x0c28 3 functions */
    uint8_t pad_0c2c[0x17e0];
    float unk_240c;                      /* +0x240c 2 functions */
    float unk_2410;                      /* +0x2410 2 functions */
    float unk_2414;                      /* +0x2414 2 functions */
    float unk_2418;                      /* +0x2418 1 functions */
    uint8_t pad_241c[0x2408];
    float unk_4824;                      /* +0x4824 1 functions */
    float unk_4828;                      /* +0x4828 1 functions */
    float unk_482c;                      /* +0x482c 1 functions */
    float unk_4830;                      /* +0x4830 1 functions */
    int unk_4834;                        /* +0x4834 1 functions */
    float unk_4838;                      /* +0x4838 1 functions */
    float unk_483c;                      /* +0x483c 1 functions */
    float unk_4840;                      /* +0x4840 1 functions */
    uint8_t pad_4844[0xbf4];
    int unk_5438;                        /* +0x5438 1 functions */
    int unk_543c;                        /* +0x543c 1 functions */
    int unk_5440;                        /* +0x5440 1 functions */
    int unk_5444;                        /* +0x5444 1 functions */
    int unk_5448;                        /* +0x5448 1 functions */
    int unk_544c;                        /* +0x544c 1 functions */
    int unk_5450;                        /* +0x5450 1 functions */
    uint8_t pad_5454[0x3c0c];
    float unk_9060;                      /* +0x9060 1 functions */
    uint8_t pad_9064[0x2408];
    float unk_b46c;                      /* +0xb46c 1 functions */
    float unk_b470;                      /* +0xb470 1 functions */
    float unk_b474;                      /* +0xb474 1 functions */
    float unk_b478;                      /* +0xb478 1 functions */
    uint8_t pad_b47c[0x2408];
    float unk_d884;                      /* +0xd884 1 functions */
    float unk_d888;                      /* +0xd888 1 functions */
    float unk_d88c;                      /* +0xd88c 1 functions */
    uint8_t pad_d890[0x4830];
    float unk_120c0;                     /* +0x120c0 1 functions */
    uint8_t pad_120c4[0x4];
    float unk_120c8;                     /* +0x120c8 1 functions */
    float unk_120cc;                     /* +0x120cc 1 functions */
    float unk_120d0;                     /* +0x120d0 1 functions */
    float unk_120d4;                     /* +0x120d4 1 functions */
    float unk_120d8;                     /* +0x120d8 1 functions */
    float unk_120dc;                     /* +0x120dc 1 functions */
    float unk_120e0;                     /* +0x120e0 1 functions */
    float unk_120e4;                     /* +0x120e4 1 functions */
    float unk_120e8;                     /* +0x120e8 1 functions */
    float unk_120ec;                     /* +0x120ec 1 functions */
    float unk_120f0;                     /* +0x120f0 1 functions */
    float unk_120f4;                     /* +0x120f4 1 functions */
    uint8_t pad_120f8[0x23d4];
    float unk_144cc;                     /* +0x144cc 1 functions */
    float unk_144d0;                     /* +0x144d0 1 functions */
    float unk_144d4;                     /* +0x144d4 1 functions */
    float unk_144d8;                     /* +0x144d8 1 functions */
    uint8_t pad_144dc[0x22d324];
}; uint8_t lf_raw[0x241800]; } CityObjectType;
SR_STATIC_ASSERT(sizeof(CityObjectType) == 0x241800, "CityObjectType");

/* cityobject[]: record of 0x15000 bytes. */
typedef union CityObject { struct {
    int unk_0000;                        /* +0x0000 7 functions */
    int unk_0004;                        /* +0x0004 2 functions */
    float unk_0008;                      /* +0x0008 4 functions */
    float unk_000c;                      /* +0x000c 2 functions */
    float unk_0010;                      /* +0x0010 2 functions */
    float unk_0014;                      /* +0x0014 3 functions */
    float unk_0018;                      /* +0x0018 3 functions */
    float unk_001c;                      /* +0x001c 3 functions */
    float unk_0020;                      /* +0x0020 1 functions */
    float unk_0024;                      /* +0x0024 1 functions */
    float unk_0028;                      /* +0x0028 1 functions */
    float unk_002c;                      /* +0x002c 3 functions */
    float unk_0030;                      /* +0x0030 1 functions */
    float unk_0034;                      /* +0x0034 1 functions */
    float unk_0038;                      /* +0x0038 3 functions */
    float unk_003c;                      /* +0x003c 1 functions */
    float unk_0040;                      /* +0x0040 1 functions */
    int unk_0044;                        /* +0x0044 2 functions */
    int unk_0048;                        /* +0x0048 3 functions */
    int unk_004c;                        /* +0x004c 4 functions */
    float unk_0050;                      /* +0x0050 3 functions */
    int unk_0054;                        /* +0x0054 6 functions */
    int unk_0058;                        /* +0x0058 1 functions */
    float unk_005c;                      /* +0x005c 1 functions */
    float unk_0060;                      /* +0x0060 1 functions */
    float unk_0064;                      /* +0x0064 1 functions */
    uint8_t pad_0068[0xc];
    float unk_0074;                      /* +0x0074 1 functions */
    float unk_0078;                      /* +0x0078 1 functions */
    float unk_007c;                      /* +0x007c 1 functions */
    float unk_0080;                      /* +0x0080 1 functions */
    float unk_0084;                      /* +0x0084 1 functions */
    float unk_0088;                      /* +0x0088 1 functions */
    float unk_008c;                      /* +0x008c 1 functions */
    float unk_0090;                      /* +0x0090 1 functions */
    float unk_0094;                      /* +0x0094 1 functions */
    uint8_t pad_0098[0x14f68];
}; uint8_t lf_raw[0x15000]; } CityObject;
SR_STATIC_ASSERT(sizeof(CityObject) == 0x15000, "CityObject");

/* masterserver[]: record of 0x208 bytes. */
typedef union MasterServer { struct {
    uint32_t ip;                         /* +0x0000 getmasterserverip */
    int16_t port;                        /* +0x0004 getmasterserverip */
    char info[512];                      /* +0x0006 getmasterserverip: 8 strings of 64 bytes */
    uint8_t pad_0206[0x2];
}; uint8_t lf_raw[0x208]; } MasterServer;
SR_STATIC_ASSERT(sizeof(MasterServer) == 0x208, "MasterServer");
SR_STATIC_ASSERT(offsetof(MasterServer, ip) == 0x0, "MasterServer.ip");
SR_STATIC_ASSERT(offsetof(MasterServer, port) == 0x4, "MasterServer.port");
SR_STATIC_ASSERT(offsetof(MasterServer, info) == 0x6, "MasterServer.info");

/* buildblocktype[]: record of 0x1a8 bytes. */
typedef union BuildBlockTypeRec { struct {
    char name[64];                       /* +0x0000 The block type name occupies the first 64 bytes */
    BuildPiece pieces[8];                /* +0x0040 Window builders read each piece at a stride of 0x1c */
    uint8_t pad_0120[0x88];
}; uint8_t lf_raw[0x1a8]; } BuildBlockTypeRec;
SR_STATIC_ASSERT(sizeof(BuildBlockTypeRec) == 0x1a8, "BuildBlockTypeRec");
SR_STATIC_ASSERT(offsetof(BuildBlockTypeRec, name) == 0x0, "BuildBlockTypeRec.name");
SR_STATIC_ASSERT(offsetof(BuildBlockTypeRec, pieces) == 0x40, "BuildBlockTypeRec.pieces");

/* buildingtype[]: record of 0x100d804 bytes. */
typedef union BuildingType { struct {
    int interior_blocks[4194304];        /* +0x0000 area_block_createbuildinginterior caches one block id per code */
    int num_pieces;                      /* +0x1000000 setupbuildingtypes copies 32 pieces */
    BuildPieceCopy pieces[256];          /* +0x1000004 The piece table omits the source index */
    BuildingPart parts[64];              /* +0x1001804 Colors for each building part */
}; uint8_t lf_raw[0x100d804]; } BuildingType;
SR_STATIC_ASSERT(sizeof(BuildingType) == 0x100d804, "BuildingType");
SR_STATIC_ASSERT(offsetof(BuildingType, interior_blocks) == 0x0, "BuildingType.interior_blocks");
SR_STATIC_ASSERT(offsetof(BuildingType, num_pieces) == 0x1000000, "BuildingType.num_pieces");
SR_STATIC_ASSERT(offsetof(BuildingType, pieces) == 0x1000004, "BuildingType.pieces");
SR_STATIC_ASSERT(offsetof(BuildingType, parts) == 0x1001804, "BuildingType.parts");

/* market[]: record of 0x204 bytes. */
typedef union Market { struct {
    Stock stocks[8];                     /* +0x0000 playerbuystock and playerteamkilltax also index teams 5 to 7 */
    uint8_t pad_00a0[0xa0];
    int car_base;                        /* +0x0140 createevent_updatecarmarket */
    int car_rows[48];                    /* +0x0144 createevent_updatecarmarket: 3 ints for each row */
}; uint8_t lf_raw[0x204]; } Market;
SR_STATIC_ASSERT(sizeof(Market) == 0x204, "Market");
SR_STATIC_ASSERT(offsetof(Market, stocks) == 0x0, "Market.stocks");
SR_STATIC_ASSERT(offsetof(Market, car_base) == 0x140, "Market.car_base");
SR_STATIC_ASSERT(offsetof(Market, car_rows) == 0x144, "Market.car_rows");

/* scenario[]: record of 0x134 bytes. */
typedef union Scenario { struct {
    int next_id;                         /* +0x0000 createmission_*: the id of the next scenario, +1 each mission set */
    int item_cycle;                      /* +0x0004 createmission_*: the prize item type is 0x11 + it; it goes 0..5 */
    int num_teams;                       /* +0x0008 createscenario_world: the teams that need a mission */
    int teams[64];                       /* +0x000c createscenario_world: the list, shuffled; 0xc + 64 * 4 = 0x10c */
    int items[3];                        /* +0x010c createmission_* and scenario_createguards/chase: the prize items of the mission set */
    uint8_t pad_0118[0x14];
    int site;                            /* +0x012c scenario_createguards: the building; scenario_createchase: 0xff; createmission_acquisition copies it to Mission.site */
    int avg_members;                     /* +0x0130 createscenario_world: the mean team size of the list, at least 1 */
}; uint8_t lf_raw[0x134]; } Scenario;
SR_STATIC_ASSERT(sizeof(Scenario) == 0x134, "Scenario");
SR_STATIC_ASSERT(offsetof(Scenario, next_id) == 0x0, "Scenario.next_id");
SR_STATIC_ASSERT(offsetof(Scenario, item_cycle) == 0x4, "Scenario.item_cycle");
SR_STATIC_ASSERT(offsetof(Scenario, num_teams) == 0x8, "Scenario.num_teams");
SR_STATIC_ASSERT(offsetof(Scenario, teams) == 0xc, "Scenario.teams");
SR_STATIC_ASSERT(offsetof(Scenario, items) == 0x10c, "Scenario.items");
SR_STATIC_ASSERT(offsetof(Scenario, site) == 0x12c, "Scenario.site");
SR_STATIC_ASSERT(offsetof(Scenario, avg_members) == 0x130, "Scenario.avg_members");

/* radix[]: record of 0x400804 bytes. */
typedef union Radix { struct {
    int count;                           /* +0x0000 packobjectpacket: the number of entries; csradixsort sorts keys and values */
    int order[262144];                   /* +0x0004 csradixsort: the sorted order of the entries, 0..count-1 at the start of the sort */
    int temp[262144];                    /* +0x100004 csradixsort: copy of order at the start of each pass */
    uint32_t keys[262144];               /* +0x200004 packobjectpacket: the score of each entry; csradixsort reads each key as unsigned */
    int values[262144];                  /* +0x300004 packobjectpacket: the id of each entry */
    int bucket_count[256];               /* +0x400004 csradixsort: the number of keys in each bucket of the pass */
    int bucket_offset[256];              /* +0x400404 csradixsort: the first output index of each bucket */
}; uint8_t lf_raw[0x400804]; } Radix;
SR_STATIC_ASSERT(sizeof(Radix) == 0x400804, "Radix");
SR_STATIC_ASSERT(offsetof(Radix, count) == 0x0, "Radix.count");
SR_STATIC_ASSERT(offsetof(Radix, order) == 0x4, "Radix.order");
SR_STATIC_ASSERT(offsetof(Radix, temp) == 0x100004, "Radix.temp");
SR_STATIC_ASSERT(offsetof(Radix, keys) == 0x200004, "Radix.keys");
SR_STATIC_ASSERT(offsetof(Radix, values) == 0x300004, "Radix.values");
SR_STATIC_ASSERT(offsetof(Radix, bucket_count) == 0x400004, "Radix.bucket_count");
SR_STATIC_ASSERT(offsetof(Radix, bucket_offset) == 0x400404, "Radix.bucket_offset");

/* game_world[]: record of 0x1c bytes. */
typedef union GameWorld { struct {
    int clock;                           /* +0x0000 rename seed: logicsimulation_world adds 10 each tick (0x1a5e00 at start, the round ends at 0x3b5380); missions expire against it; serversend sends 30 bits. Users: src/net/server.c, src/net/client.c */
    vec3 spawn;                          /* +0x0004 logic_playeractions menu 1: the new human appears near it; the newspapers appear at spawn - 4 */
    float spawn_size_x;                  /* +0x0010 menu 1: x += (size_x - 2) * (rand & 0xff) / 512 */
    float spawn_size_y;                  /* +0x0014 buildsomeshit writes 4 (+0x4 spawn, +0x10 size_x, +0x18 size_z are group 6) */
    float spawn_size_z;                  /* +0x0018 menu 1: z += size_z / 4 + (size_z - 2) * (rand & 0xff) / 512 */
}; uint8_t lf_raw[0x1c]; } GameWorld;
SR_STATIC_ASSERT(sizeof(GameWorld) == 0x1c, "GameWorld");
SR_STATIC_ASSERT(offsetof(GameWorld, clock) == 0x0, "GameWorld.clock");
SR_STATIC_ASSERT(offsetof(GameWorld, spawn) == 0x4, "GameWorld.spawn");
SR_STATIC_ASSERT(offsetof(GameWorld, spawn_size_x) == 0x10, "GameWorld.spawn_size_x");
SR_STATIC_ASSERT(offsetof(GameWorld, spawn_size_y) == 0x14, "GameWorld.spawn_size_y");
SR_STATIC_ASSERT(offsetof(GameWorld, spawn_size_z) == 0x18, "GameWorld.spawn_size_z");

/* level_editor[]: record of 0x1c6898 bytes. */
typedef union LevelEditor { struct {
    int mode;                            /* +0x0000 leveleditor_loop: 0 streets, 1 sidewalk tiles, 2 buildings (the items and the title of each mode) */
    int tile_kind;                       /* +0x0004 leveleditor_loop: the Sidewalk buttons choose the tile kind, 0 to 8 */
    int chosen_a;                        /* +0x0008 leveledit_setup and leveleditor_loop write -1: no chosen street end */
    int chosen_b;                        /* +0x000c leveledit_setup and leveleditor_loop write -1: no second street end */
    int dragging;                        /* +0x0010 leveleditor_loop draws the drag box of the sidewalk mode while it is not 0 */
    int drag_x0;                         /* +0x0014 leveleditor_loop: the first corner of the drag box */
    int drag_z0;                         /* +0x0018  */
    int drag_x1;                         /* +0x001c leveleditor_loop: the second corner of the drag box */
    int drag_z1;                         /* +0x0020  */
    int chosen_street;                   /* +0x0024 leveledit_setup writes -1. leveleditor_loop shows a name field for the chosen street */
    int street_lanes_a;                  /* +0x0028 leveledit_setup writes 3. leveleditor_addstreet copies it to lanes_a of a new street */
    int street_lanes_b;                  /* +0x002c leveledit_setup writes 3. leveleditor_addstreet copies it to lanes_b of a new street */
    int place_type;                      /* +0x0030 leveledit_setup writes 0. The building buttons choose the building type to place (B on the screen) */
    int place_turns;                     /* +0x0034 leveleditor_loop shows it as R: the turns of the building to place */
    int num_intersections;               /* +0x0038 createlevel: one city_addintersection for each record */
    LevelIntersection intersections[1024]; /* +0x003c 0x3c + 1024 * 0xc = 0x303c (the next count) */
    int num_streets;                     /* +0x303c createlevel: one addcitystreet for each record */
    LevelStreet streets[512];            /* +0x3040 stride 0x34; the count is likely (check leveleditor_load before you fix it) */
    uint8_t pad_9840[0x2004];
    uint8_t tiles[1048576];              /* +0xb844 createlevel: tiles[z * 1024 + x] for x and z 1..510; low 4 bits: material, high 4 bits: kind */
    int num_buildings;                   /* +0x10b844 createlevel: building_load and building_buildfloorplan for each record */
    uint8_t pad_10b848[0x4];
    LevelBuilding buildings[1024];       /* +0x10b84c stride 0x54, the name is at +0 (the x of record 0 is read at 0x10b88c); the count is likely */
    uint8_t pad_12084c[0x93004];
    LevelBuildingType types[1024];       /* +0x1b3850 leveleditor_loop: the name and the size of each building file */
    EditorView view;                     /* +0x1c6850 Client: the viewport and the camera of the level editor */
}; uint8_t lf_raw[0x1c6898]; } LevelEditor;
SR_STATIC_ASSERT(sizeof(LevelEditor) == 0x1c6898, "LevelEditor");
SR_STATIC_ASSERT(offsetof(LevelEditor, mode) == 0x0, "LevelEditor.mode");
SR_STATIC_ASSERT(offsetof(LevelEditor, tile_kind) == 0x4, "LevelEditor.tile_kind");
SR_STATIC_ASSERT(offsetof(LevelEditor, chosen_a) == 0x8, "LevelEditor.chosen_a");
SR_STATIC_ASSERT(offsetof(LevelEditor, chosen_b) == 0xc, "LevelEditor.chosen_b");
SR_STATIC_ASSERT(offsetof(LevelEditor, dragging) == 0x10, "LevelEditor.dragging");
SR_STATIC_ASSERT(offsetof(LevelEditor, drag_x0) == 0x14, "LevelEditor.drag_x0");
SR_STATIC_ASSERT(offsetof(LevelEditor, drag_z0) == 0x18, "LevelEditor.drag_z0");
SR_STATIC_ASSERT(offsetof(LevelEditor, drag_x1) == 0x1c, "LevelEditor.drag_x1");
SR_STATIC_ASSERT(offsetof(LevelEditor, drag_z1) == 0x20, "LevelEditor.drag_z1");
SR_STATIC_ASSERT(offsetof(LevelEditor, chosen_street) == 0x24, "LevelEditor.chosen_street");
SR_STATIC_ASSERT(offsetof(LevelEditor, street_lanes_a) == 0x28, "LevelEditor.street_lanes_a");
SR_STATIC_ASSERT(offsetof(LevelEditor, street_lanes_b) == 0x2c, "LevelEditor.street_lanes_b");
SR_STATIC_ASSERT(offsetof(LevelEditor, place_type) == 0x30, "LevelEditor.place_type");
SR_STATIC_ASSERT(offsetof(LevelEditor, place_turns) == 0x34, "LevelEditor.place_turns");
SR_STATIC_ASSERT(offsetof(LevelEditor, num_intersections) == 0x38, "LevelEditor.num_intersections");
SR_STATIC_ASSERT(offsetof(LevelEditor, intersections) == 0x3c, "LevelEditor.intersections");
SR_STATIC_ASSERT(offsetof(LevelEditor, num_streets) == 0x303c, "LevelEditor.num_streets");
SR_STATIC_ASSERT(offsetof(LevelEditor, streets) == 0x3040, "LevelEditor.streets");
SR_STATIC_ASSERT(offsetof(LevelEditor, tiles) == 0xb844, "LevelEditor.tiles");
SR_STATIC_ASSERT(offsetof(LevelEditor, num_buildings) == 0x10b844, "LevelEditor.num_buildings");
SR_STATIC_ASSERT(offsetof(LevelEditor, buildings) == 0x10b84c, "LevelEditor.buildings");
SR_STATIC_ASSERT(offsetof(LevelEditor, types) == 0x1b3850, "LevelEditor.types");
SR_STATIC_ASSERT(offsetof(LevelEditor, view) == 0x1c6850, "LevelEditor.view");

/* blocktemp[]: record of 0x7606c bytes. */
typedef union BlockTemp { struct {
    int size_x;                          /* +0x0000 loadblock reads this field from the block file */
    int size_y;                          /* +0x0004 loadblock reads this field from the block file */
    int size_z;                          /* +0x0008 loadblock reads this field from the block file */
    int floor;                           /* +0x000c loadblock reads this field from the block file */
    int ceiling;                         /* +0x0010 loadblock reads this field from the block file */
    int wall_z1;                         /* +0x0014 loadblock reads this field from the block file */
    int wall_x0;                         /* +0x0018 loadblock reads this field from the block file */
    int wall_z0;                         /* +0x001c loadblock reads this field from the block file */
    int wall_x1;                         /* +0x0020 loadblock reads this field from the block file */
    int num_surfaces;                    /* +0x0024 loadblock reads this field from the block file */
    BlockSurface surfaces[1024];         /* +0x0028 loadblock reads this field from the block file */
    int num_boxes;                       /* +0x57028 loadblock reads this field from the block file */
    BlockBox boxes[1024];                /* +0x5702c loadblock reads this field from the block file */
    int last_event;                      /* +0x7602c events.c reads it as the last event number. resetgame writes 0 */
    uint8_t pad_76030[0x10];
    int join_debug[3];                   /* +0x76040 joinmenu writes it when debugit is set */
    uint8_t pad_7604c[0x20];
}; uint8_t lf_raw[0x7606c]; } BlockTemp;
SR_STATIC_ASSERT(sizeof(BlockTemp) == 0x7606c, "BlockTemp");
SR_STATIC_ASSERT(offsetof(BlockTemp, size_x) == 0x0, "BlockTemp.size_x");
SR_STATIC_ASSERT(offsetof(BlockTemp, size_y) == 0x4, "BlockTemp.size_y");
SR_STATIC_ASSERT(offsetof(BlockTemp, size_z) == 0x8, "BlockTemp.size_z");
SR_STATIC_ASSERT(offsetof(BlockTemp, floor) == 0xc, "BlockTemp.floor");
SR_STATIC_ASSERT(offsetof(BlockTemp, ceiling) == 0x10, "BlockTemp.ceiling");
SR_STATIC_ASSERT(offsetof(BlockTemp, wall_z1) == 0x14, "BlockTemp.wall_z1");
SR_STATIC_ASSERT(offsetof(BlockTemp, wall_x0) == 0x18, "BlockTemp.wall_x0");
SR_STATIC_ASSERT(offsetof(BlockTemp, wall_z0) == 0x1c, "BlockTemp.wall_z0");
SR_STATIC_ASSERT(offsetof(BlockTemp, wall_x1) == 0x20, "BlockTemp.wall_x1");
SR_STATIC_ASSERT(offsetof(BlockTemp, num_surfaces) == 0x24, "BlockTemp.num_surfaces");
SR_STATIC_ASSERT(offsetof(BlockTemp, surfaces) == 0x28, "BlockTemp.surfaces");
SR_STATIC_ASSERT(offsetof(BlockTemp, num_boxes) == 0x57028, "BlockTemp.num_boxes");
SR_STATIC_ASSERT(offsetof(BlockTemp, boxes) == 0x5702c, "BlockTemp.boxes");
SR_STATIC_ASSERT(offsetof(BlockTemp, last_event) == 0x7602c, "BlockTemp.last_event");
SR_STATIC_ASSERT(offsetof(BlockTemp, join_debug) == 0x76040, "BlockTemp.join_debug");

/* bondopt[]: record of 0x40 bytes. */
typedef union BondOpt { struct {
    int16_t a;                           /* +0x0000 type 0: particle a; body bonds: the human */
    int16_t b;                           /* +0x0002 type 0: particle b; body bonds: bone a */
    int16_t c;                           /* +0x0004 body bonds: bone b */
    int16_t mode;                        /* +0x0006 bondsimulation2 copies bond.mode */
    vec3 dir;                            /* +0x0008 type 0: unit vector from a to b; bond_bodybody: the position error */
    float bias;                          /* +0x0014 type 0: (length - rest_length) * stiffness */
    vec3 arm_a;                          /* +0x0018 bond_bodybody: the point on bone a (w x arm) */
    vec3 arm_b;                          /* +0x0024 bond_bodybody: the point on bone b */
    uint8_t pad_0030[0x4];
    float share_a;                       /* +0x0034 type 0: mass_b / (mass_a + mass_b), the part of the change for a */
    float share_b;                       /* +0x0038 type 0: mass_a / (mass_a + mass_b), the part of the change for b */
    float damping;                       /* +0x003c bondsimulation2 copies bond.damping */
}; uint8_t lf_raw[0x40]; } BondOpt;
SR_STATIC_ASSERT(sizeof(BondOpt) == 0x40, "BondOpt");
SR_STATIC_ASSERT(offsetof(BondOpt, a) == 0x0, "BondOpt.a");
SR_STATIC_ASSERT(offsetof(BondOpt, b) == 0x2, "BondOpt.b");
SR_STATIC_ASSERT(offsetof(BondOpt, c) == 0x4, "BondOpt.c");
SR_STATIC_ASSERT(offsetof(BondOpt, mode) == 0x6, "BondOpt.mode");
SR_STATIC_ASSERT(offsetof(BondOpt, dir) == 0x8, "BondOpt.dir");
SR_STATIC_ASSERT(offsetof(BondOpt, bias) == 0x14, "BondOpt.bias");
SR_STATIC_ASSERT(offsetof(BondOpt, arm_a) == 0x18, "BondOpt.arm_a");
SR_STATIC_ASSERT(offsetof(BondOpt, arm_b) == 0x24, "BondOpt.arm_b");
SR_STATIC_ASSERT(offsetof(BondOpt, share_a) == 0x34, "BondOpt.share_a");
SR_STATIC_ASSERT(offsetof(BondOpt, share_b) == 0x38, "BondOpt.share_b");
SR_STATIC_ASSERT(offsetof(BondOpt, damping) == 0x3c, "BondOpt.damping");

/* bondparticle[]: record of 0x20 bytes. */
typedef union BondParticle { struct {
    vec3 vel;                            /* +0x0000 bondsimulation2 copies particle.vel */
    uint8_t pad_000c[0x4];
    vec3 dv;                             /* +0x0010 bondsimulation2 clears it; bond_partpart adds the change of vel */
    uint8_t pad_001c[0x4];
}; uint8_t lf_raw[0x20]; } BondParticle;
SR_STATIC_ASSERT(sizeof(BondParticle) == 0x20, "BondParticle");
SR_STATIC_ASSERT(offsetof(BondParticle, vel) == 0x0, "BondParticle.vel");
SR_STATIC_ASSERT(offsetof(BondParticle, dv) == 0x10, "BondParticle.dv");

/* bondhuman[]: record of 0x810 bytes. */
typedef union BondHuman { struct {
    int active;                          /* +0x0000 bondsimulation2: 1 for an active human with a body */
    int mask;                            /* +0x0004 bondsimulation2: one bit for each bone with a positive value at Bone+0xc4 */
    uint8_t pad_0008[0x8];
    BondBone bones[16];                  /* +0x0010 bond_bodybody: stride 0x80 */
}; uint8_t lf_raw[0x810]; } BondHuman;
SR_STATIC_ASSERT(sizeof(BondHuman) == 0x810, "BondHuman");
SR_STATIC_ASSERT(offsetof(BondHuman, active) == 0x0, "BondHuman.active");
SR_STATIC_ASSERT(offsetof(BondHuman, mask) == 0x4, "BondHuman.mask");
SR_STATIC_ASSERT(offsetof(BondHuman, bones) == 0x10, "BondHuman.bones");

/* tempmesh[]: record of 0x2d1850 bytes. */
typedef union TempMesh { struct {
    int num_verts;                       /* +0x0000 addbeziersurface adds 1 for each vertex */
    vec3 verts[16384];                   /* +0x0004 0x4 + 16384 * 12 = 0x30004 */
    vec3 normals[16384];                 /* +0x30004 addbeziersurface: unit cross of the two derivatives */
    vec3 tangents[16384];                /* +0x60004 addbeziersurface: the unit u derivative */
    vec3 uvs[16384];                     /* +0x90004 x and y only (stride 12); area_setupsblock (0x1e50) copies 2 floats */
    vec3 colors[16384];                  /* +0xc0004 area_buildsectormodel: the color of each vertex */
    int keys[16384];                     /* +0xf0004 area_buildsectormodel: x, y and z of the vertex in the sector, without the fraction, in bits 0, 10 and 20 */
    uint8_t pad_100004[0x10000];
    int num_quads;                       /* +0x110004 addbeziersurface adds steps_u * steps_v quads */
    MeshQuad quads[16384];               /* +0x110008 0x110008 + 16384 * 16 = 0x150008 */
    int quad_slots[16384];               /* +0x150008 low 16 bits: the texture slot; bits 16 to 19: the UV axis 1..6 (area_setupsblock) */
    vec3 quad_normals[16384];            /* +0x160008 area_buildsectormodel: the normal of each quad */
    int quad_done[16384];                /* +0x190008 tempmesh_optimize2: 1 when the quad starts no more joins (a window material, or no partner in a scan) */
    int num_tris;                        /* +0x1a0008 area_setupsblock (0x1e50) copies num_tris * 12 bytes */
    MeshTri tris[16384];                 /* +0x1a000c 0x1a000c + 16384 * 12 = 0x1d000c */
    int tri_slots[16384];                /* +0x1d000c area_setupsblock (0x1e50) copies them to AreaBlock.tri_slots */
    vec3 tri_normals[16384];             /* +0x1e000c area_buildsectormodel: the normal of each triangle */
    MeshTri neighbors[16384];            /* +0x21000c area_interior_buildsectormodel: the triangle on the other side of each edge or -1 */
    vec3 edge_normals[49152];            /* +0x24000c area_interior_buildsectormodel: the normal of that triangle for each edge or zero */
    int block_verts[16];                 /* +0x2d000c area_submitsectormodel: the mesh vertex of each vertex of the block in work */
    int num_specials;                    /* +0x2d004c area_buildsectormodel: the special blocks of the sector in work */
    int specials[1536];                  /* +0x2d0050 area_buildsectormodel: x, y and z of each special block in the area */
}; uint8_t lf_raw[0x2d1850]; } TempMesh;
SR_STATIC_ASSERT(sizeof(TempMesh) == 0x2d1850, "TempMesh");
SR_STATIC_ASSERT(offsetof(TempMesh, num_verts) == 0x0, "TempMesh.num_verts");
SR_STATIC_ASSERT(offsetof(TempMesh, verts) == 0x4, "TempMesh.verts");
SR_STATIC_ASSERT(offsetof(TempMesh, normals) == 0x30004, "TempMesh.normals");
SR_STATIC_ASSERT(offsetof(TempMesh, tangents) == 0x60004, "TempMesh.tangents");
SR_STATIC_ASSERT(offsetof(TempMesh, uvs) == 0x90004, "TempMesh.uvs");
SR_STATIC_ASSERT(offsetof(TempMesh, colors) == 0xc0004, "TempMesh.colors");
SR_STATIC_ASSERT(offsetof(TempMesh, keys) == 0xf0004, "TempMesh.keys");
SR_STATIC_ASSERT(offsetof(TempMesh, num_quads) == 0x110004, "TempMesh.num_quads");
SR_STATIC_ASSERT(offsetof(TempMesh, quads) == 0x110008, "TempMesh.quads");
SR_STATIC_ASSERT(offsetof(TempMesh, quad_slots) == 0x150008, "TempMesh.quad_slots");
SR_STATIC_ASSERT(offsetof(TempMesh, quad_normals) == 0x160008, "TempMesh.quad_normals");
SR_STATIC_ASSERT(offsetof(TempMesh, quad_done) == 0x190008, "TempMesh.quad_done");
SR_STATIC_ASSERT(offsetof(TempMesh, num_tris) == 0x1a0008, "TempMesh.num_tris");
SR_STATIC_ASSERT(offsetof(TempMesh, tris) == 0x1a000c, "TempMesh.tris");
SR_STATIC_ASSERT(offsetof(TempMesh, tri_slots) == 0x1d000c, "TempMesh.tri_slots");
SR_STATIC_ASSERT(offsetof(TempMesh, tri_normals) == 0x1e000c, "TempMesh.tri_normals");
SR_STATIC_ASSERT(offsetof(TempMesh, neighbors) == 0x21000c, "TempMesh.neighbors");
SR_STATIC_ASSERT(offsetof(TempMesh, edge_normals) == 0x24000c, "TempMesh.edge_normals");
SR_STATIC_ASSERT(offsetof(TempMesh, block_verts) == 0x2d000c, "TempMesh.block_verts");
SR_STATIC_ASSERT(offsetof(TempMesh, num_specials) == 0x2d004c, "TempMesh.num_specials");
SR_STATIC_ASSERT(offsetof(TempMesh, specials) == 0x2d0050, "TempMesh.specials");

/* track[]: record of 0x578000 bytes. */
typedef union Track { struct {
    int unk_0000;                        /* +0x0000 2 functions */
    float unk_0004;                      /* +0x0004 4 functions */
    float unk_0008;                      /* +0x0008 4 functions */
    float unk_000c;                      /* +0x000c 4 functions */
    int unk_0010;                        /* +0x0010 1 functions */
    float unk_0014;                      /* +0x0014 3 functions */
    float unk_0018;                      /* +0x0018 1 functions */
    float unk_001c;                      /* +0x001c 1 functions */
    float unk_0020;                      /* +0x0020 1 functions */
    float unk_0024;                      /* +0x0024 1 functions */
    float unk_0028;                      /* +0x0028 1 functions */
    uint8_t pad_002c[0x48];
    float unk_0074;                      /* +0x0074 1 functions */
    float unk_0078;                      /* +0x0078 1 functions */
    float unk_007c;                      /* +0x007c 1 functions */
    float unk_0080;                      /* +0x0080 1 functions */
    float unk_0084;                      /* +0x0084 1 functions */
    float unk_0088;                      /* +0x0088 1 functions */
    uint8_t pad_008c[0x1c8];
    int unk_0254;                        /* +0x0254 3 functions */
    int unk_0258;                        /* +0x0258 2 functions */
    int unk_025c;                        /* +0x025c 2 functions */
    int unk_0260;                        /* +0x0260 2 functions */
    int unk_0264;                        /* +0x0264 1 functions */
    int unk_0268;                        /* +0x0268 1 functions */
    uint8_t pad_026c[0x94];
    int unk_0300;                        /* +0x0300 1 functions */
    int unk_0304;                        /* +0x0304 1 functions */
    int unk_0308;                        /* +0x0308 1 functions */
    int unk_030c;                        /* +0x030c 1 functions */
    int unk_0310;                        /* +0x0310 1 functions */
    uint8_t pad_0314[0x184];
    float unk_0498;                      /* +0x0498 1 functions */
    float unk_049c;                      /* +0x049c 1 functions */
    float unk_04a0;                      /* +0x04a0 1 functions */
    uint8_t pad_04a4[0x54];
    float unk_04f8;                      /* +0x04f8 1 functions */
    float unk_04fc;                      /* +0x04fc 1 functions */
    float unk_0500;                      /* +0x0500 1 functions */
    uint8_t pad_0504[0x5c];
    float unk_0560;                      /* +0x0560 2 functions */
    float unk_0564;                      /* +0x0564 1 functions */
    float unk_0568;                      /* +0x0568 2 functions */
    float unk_056c;                      /* +0x056c 2 functions */
    float unk_0570;                      /* +0x0570 1 functions */
    float unk_0574;                      /* +0x0574 2 functions */
    uint8_t pad_0578[0x560];
    float unk_0ad8;                      /* +0x0ad8 1 functions */
    uint8_t pad_0adc[0x4];
    float unk_0ae0;                      /* +0x0ae0 1 functions */
    float unk_0ae4;                      /* +0x0ae4 1 functions */
    uint8_t pad_0ae8[0xc];
    float unk_0af4;                      /* +0x0af4 1 functions */
    float unk_0af8;                      /* +0x0af8 1 functions */
    float unk_0afc;                      /* +0x0afc 1 functions */
    uint8_t pad_0b00[0x558];
    int unk_1058;                        /* +0x1058 1 functions */
    uint8_t pad_105c[0x18458];
    float unk_194b4;                     /* +0x194b4 2 functions */
    float unk_194b8;                     /* +0x194b8 2 functions */
    float unk_194bc;                     /* +0x194bc 2 functions */
    uint8_t pad_194c0[0x55eb40];
}; uint8_t lf_raw[0x578000]; } Track;
SR_STATIC_ASSERT(sizeof(Track) == 0x578000, "Track");

/* building[]: record of 0x36168f8 bytes. */
typedef union Building { struct {
    char name[64];                       /* +0x0000 building_load reads the name after the version */
    int size_x;                          /* +0x0040 building_load reads the column count */
    int size_z;                          /* +0x0044 building_load reads the row count */
    int floors;                          /* +0x0048 building_load reads the floor count */
    BuildingCell cells[262144];          /* +0x004c The file plan uses a grid of 64 floors by 64 rows by 64 columns */
    BuildingArea areas[16];              /* +0x120004c building_load reads six integers per area */
    int build_size_x;                    /* +0x12001cc building_setupbuild copies size_x for level construction */
    int build_size_z;                    /* +0x12001d0 building_setupbuild copies size_z for level construction */
    int build_floors;                    /* +0x12001d4 building_setupbuild copies floors for level construction */
    BuildingCell build_cells[262144];    /* +0x12001d8 building_setupbuild resolves blocks and materials */
    BuildingArea build_areas[16];        /* +0x24001d8 building_setupbuild copies the areas */
    uint8_t pad_2400358[0xc];
    BuildingCell rot_cells[262144];      /* +0x2400364 building_rotatefloorplan keeps a copy before the turn */
    BuildingArea rot_areas[16];          /* +0x3600364 building_rotatefloorplan keeps the areas before the turn */
    int num_materials;                   /* +0x36004e4 The number of material names in the file */
    char materials[16384];               /* +0x36004e8 256 material names of 64 bytes each */
    int num_blocks;                      /* +0x36044e8 The number of block names in the file */
    char blocks[16384];                  /* +0x36044ec 256 block names of 64 bytes each */
    uint8_t pad_36084ec[0xd00c];
    int material_textures[256];          /* +0x36154f8 the building editor pickers and buildingeditor_renderblock: the texture list index of each material name */
    int block_types[1024];               /* +0x36158f8 buildingedit_blockmenu fills it: the block type of each block name (the last game type with the same name); buildingeditor_drawblock adds the turn of a group block */
}; uint8_t lf_raw[0x36168f8]; } Building;
SR_STATIC_ASSERT(sizeof(Building) == 0x36168f8, "Building");
SR_STATIC_ASSERT(offsetof(Building, name) == 0x0, "Building.name");
SR_STATIC_ASSERT(offsetof(Building, size_x) == 0x40, "Building.size_x");
SR_STATIC_ASSERT(offsetof(Building, size_z) == 0x44, "Building.size_z");
SR_STATIC_ASSERT(offsetof(Building, floors) == 0x48, "Building.floors");
SR_STATIC_ASSERT(offsetof(Building, cells) == 0x4c, "Building.cells");
SR_STATIC_ASSERT(offsetof(Building, areas) == 0x120004c, "Building.areas");
SR_STATIC_ASSERT(offsetof(Building, build_size_x) == 0x12001cc, "Building.build_size_x");
SR_STATIC_ASSERT(offsetof(Building, build_size_z) == 0x12001d0, "Building.build_size_z");
SR_STATIC_ASSERT(offsetof(Building, build_floors) == 0x12001d4, "Building.build_floors");
SR_STATIC_ASSERT(offsetof(Building, build_cells) == 0x12001d8, "Building.build_cells");
SR_STATIC_ASSERT(offsetof(Building, build_areas) == 0x24001d8, "Building.build_areas");
SR_STATIC_ASSERT(offsetof(Building, rot_cells) == 0x2400364, "Building.rot_cells");
SR_STATIC_ASSERT(offsetof(Building, rot_areas) == 0x3600364, "Building.rot_areas");
SR_STATIC_ASSERT(offsetof(Building, num_materials) == 0x36004e4, "Building.num_materials");
SR_STATIC_ASSERT(offsetof(Building, materials) == 0x36004e8, "Building.materials");
SR_STATIC_ASSERT(offsetof(Building, num_blocks) == 0x36044e8, "Building.num_blocks");
SR_STATIC_ASSERT(offsetof(Building, blocks) == 0x36044ec, "Building.blocks");
SR_STATIC_ASSERT(offsetof(Building, material_textures) == 0x36154f8, "Building.material_textures");
SR_STATIC_ASSERT(offsetof(Building, block_types) == 0x36158f8, "Building.block_types");

/* area_sector[]: record of 0xc0d0000 bytes. */
typedef union AreaSector { struct {
    int sim_ticks;                       /* +0x0000 Client: counts each simulation tick. resetgame writes 0 */
    int client_game_id;                  /* +0x0004 clientrecv type 6: the round number of the new game */
    float input_heli_mouse[2];           /* +0x0008 Client: the smoothed mouse motion that steers a helicopter */
    uint8_t pad_0010[0x14];
    int client_connected;                /* +0x0024 clientrecv writes 1 after a state packet */
    int client_timeout;                  /* +0x0028 clientrecv: ticks without a packet; above 0x4af the client leaves the game */
    int client_event_total;              /* +0x002c clientrecv: 16 bits in the state packet */
    int num_particles;                   /* +0x0030 createparticle: limit 0x3fff; particlesimulation loops over it */
    uint8_t pad_0034[0xc];
    int unk_0040;                        /* +0x0040 3 functions */
    int unk_0044;                        /* +0x0044 7 functions */
    uint8_t pad_0048[0x7fc];
    int16_t unk_0844;                    /* +0x0844 2 functions */
    int16_t unk_0846;                    /* +0x0846 1 functions */
    int16_t unk_0848;                    /* +0x0848 1 functions */
    int16_t unk_084a;                    /* +0x084a 1 functions */
    int16_t unk_084c;                    /* +0x084c 1 functions */
    int16_t unk_084e;                    /* +0x084e 1 functions */
    int16_t unk_0850;                    /* +0x0850 1 functions */
    int16_t unk_0852;                    /* +0x0852 1 functions */
    uint8_t pad_0854[0x1ff0];
    int unk_2844;                        /* +0x2844 2 functions */
    uint8_t pad_2848[0x7fc];
    int unk_3044;                        /* +0x3044 8 functions */
    uint8_t pad_3048[0x7fc];
    uint8_t unk_3844;                    /* +0x3844 2 functions */
    char unk_3845;                       /* +0x3845 1 functions */
    char unk_3846;                       /* +0x3846 1 functions */
    char unk_3847;                       /* +0x3847 1 functions */
    char unk_3848;                       /* +0x3848 1 functions */
    char unk_3849;                       /* +0x3849 1 functions */
    char unk_384a;                       /* +0x384a 1 functions */
    char unk_384b;                       /* +0x384b 1 functions */
    uint8_t pad_384c[0xff8];
    int unk_4844;                        /* +0x4844 3 functions */
    uint8_t pad_4848[0x7fc];
    int unk_5044;                        /* +0x5044 4 functions */
    int unk_5048;                        /* +0x5048 1 functions */
    int unk_504c;                        /* +0x504c 1 functions */
    int unk_5050;                        /* +0x5050 1 functions */
    int unk_5054;                        /* +0x5054 2 functions */
    int unk_5058;                        /* +0x5058 1 functions */
    int unk_505c;                        /* +0x505c 1 functions */
    int unk_5060;                        /* +0x5060 1 functions */
    int unk_5064;                        /* +0x5064 1 functions */
    uint8_t pad_5068[0x20];
    int unk_5088;                        /* +0x5088 1 functions */
    uint8_t pad_508c[0x800];
    int unk_588c;                        /* +0x588c 1 functions */
    uint8_t pad_5890[0x818];
    int unk_60a8;                        /* +0x60a8 2 functions */
    uint8_t pad_60ac[0x5010];
    int unk_b0bc;                        /* +0xb0bc 1 functions */
    uint8_t pad_b0c0[0x6dae794];
    int unk_6db9854;                     /* +0x6db9854 1 functions */
    uint8_t pad_6db9858[0x53167a8];
}; uint8_t lf_raw[0xc0d0000]; } AreaSector;
SR_STATIC_ASSERT(sizeof(AreaSector) == 0xc0d0000, "AreaSector");
SR_STATIC_ASSERT(offsetof(AreaSector, sim_ticks) == 0x0, "AreaSector.sim_ticks");
SR_STATIC_ASSERT(offsetof(AreaSector, client_game_id) == 0x4, "AreaSector.client_game_id");
SR_STATIC_ASSERT(offsetof(AreaSector, input_heli_mouse) == 0x8, "AreaSector.input_heli_mouse");
SR_STATIC_ASSERT(offsetof(AreaSector, client_connected) == 0x24, "AreaSector.client_connected");
SR_STATIC_ASSERT(offsetof(AreaSector, client_timeout) == 0x28, "AreaSector.client_timeout");
SR_STATIC_ASSERT(offsetof(AreaSector, client_event_total) == 0x2c, "AreaSector.client_event_total");
SR_STATIC_ASSERT(offsetof(AreaSector, num_particles) == 0x30, "AreaSector.num_particles");

/* objectpacket[]: record of 0xce14 bytes. */
typedef union ObjectPacket { struct {
    int num_humans;                      /* +0x0000 packobjectpacket */
    NetEntry humans[128];                /* +0x0004 packobjectpacket */
    int num_objects;                     /* +0x0404 packobjectpacket */
    NetEntry objects[128];               /* +0x0408 packobjectpacket */
    int num_items;                       /* +0x0808 packobjectpacket */
    int items[256];                      /* +0x080c packobjectpacket */
    int num_cityobjects;                 /* +0x0c0c packobjectpacket */
    int cityobjects[128];                /* +0x0c10 packobjectpacket */
    int num_candidates;                  /* +0x0e10 packobjectpacket2 */
    NetCandidate candidates[4096];       /* +0x0e14 packobjectpacket2 */
}; uint8_t lf_raw[0xce14]; } ObjectPacket;
SR_STATIC_ASSERT(sizeof(ObjectPacket) == 0xce14, "ObjectPacket");
SR_STATIC_ASSERT(offsetof(ObjectPacket, num_humans) == 0x0, "ObjectPacket.num_humans");
SR_STATIC_ASSERT(offsetof(ObjectPacket, humans) == 0x4, "ObjectPacket.humans");
SR_STATIC_ASSERT(offsetof(ObjectPacket, num_objects) == 0x404, "ObjectPacket.num_objects");
SR_STATIC_ASSERT(offsetof(ObjectPacket, objects) == 0x408, "ObjectPacket.objects");
SR_STATIC_ASSERT(offsetof(ObjectPacket, num_items) == 0x808, "ObjectPacket.num_items");
SR_STATIC_ASSERT(offsetof(ObjectPacket, items) == 0x80c, "ObjectPacket.items");
SR_STATIC_ASSERT(offsetof(ObjectPacket, num_cityobjects) == 0xc0c, "ObjectPacket.num_cityobjects");
SR_STATIC_ASSERT(offsetof(ObjectPacket, cityobjects) == 0xc10, "ObjectPacket.cityobjects");
SR_STATIC_ASSERT(offsetof(ObjectPacket, num_candidates) == 0xe10, "ObjectPacket.num_candidates");
SR_STATIC_ASSERT(offsetof(ObjectPacket, candidates) == 0xe14, "ObjectPacket.candidates");

/* app_ticket[]: record of 0x24 bytes. */
typedef union AppTicket { struct {
    void* vtable;                        /* +0x0000 The callback base stores its virtual function table here. */
    uint8_t flags;                       /* +0x0004 The callback base clears this byte. */
    uint8_t pad_0005[0x3];
    int callback_type;                   /* +0x0008 The encrypted ticket response uses callback type 154. */
    uint8_t pad_000c[0x4];
    uint32_t call_low;                   /* +0x0010 The low word of the pending asynchronous call. */
    uint32_t call_high;                  /* +0x0014 The high word of the pending asynchronous call. */
    void* receiver;                      /* +0x0018 The callback method receives this object in ECX. */
    void* method;                        /* +0x001c The callback method takes a response and an I/O failure flag. */
    void* ticket_callback;               /* +0x0020 The encrypted ticket response method calls this function with the ticket bytes and their length. */
}; uint8_t lf_raw[0x24]; } AppTicket;
SR_STATIC_ASSERT(sizeof(AppTicket) == 0x24, "AppTicket");
SR_STATIC_ASSERT(offsetof(AppTicket, vtable) == 0x0, "AppTicket.vtable");
SR_STATIC_ASSERT(offsetof(AppTicket, flags) == 0x4, "AppTicket.flags");
SR_STATIC_ASSERT(offsetof(AppTicket, callback_type) == 0x8, "AppTicket.callback_type");
SR_STATIC_ASSERT(offsetof(AppTicket, call_low) == 0x10, "AppTicket.call_low");
SR_STATIC_ASSERT(offsetof(AppTicket, call_high) == 0x14, "AppTicket.call_high");
SR_STATIC_ASSERT(offsetof(AppTicket, receiver) == 0x18, "AppTicket.receiver");
SR_STATIC_ASSERT(offsetof(AppTicket, method) == 0x1c, "AppTicket.method");
SR_STATIC_ASSERT(offsetof(AppTicket, ticket_callback) == 0x20, "AppTicket.ticket_callback");

/* material_client[]: record of 0x58 bytes. */
typedef union MaterialRecClient { struct {
    uint32_t prefix;                     /* +0x0000 Four-byte prefix before the surface parameters. */
    float parameters[4];                 /* +0x0004 Four surface parameters before the flags. */
    int flags;                           /* +0x0014 Surface flags before the material name. */
    char name[64];                       /* +0x0018 Material name. Records have a stride of 0x58. */
}; uint8_t lf_raw[0x58]; } MaterialRecClient;
SR_STATIC_ASSERT(sizeof(MaterialRecClient) == 0x58, "MaterialRecClient");
SR_STATIC_ASSERT(offsetof(MaterialRecClient, prefix) == 0x0, "MaterialRecClient.prefix");
SR_STATIC_ASSERT(offsetof(MaterialRecClient, parameters) == 0x4, "MaterialRecClient.parameters");
SR_STATIC_ASSERT(offsetof(MaterialRecClient, flags) == 0x14, "MaterialRecClient.flags");
SR_STATIC_ASSERT(offsetof(MaterialRecClient, name) == 0x18, "MaterialRecClient.name");

/* bondvector_client[]: record of 0x10 bytes. */
typedef union BondVectorClient { struct {
    vec3 value;                          /* +0x0000 A solver vector occupies three floats in a sixteen-byte slot. */
    uint8_t pad_000c[0x4];
}; uint8_t lf_raw[0x10]; } BondVectorClient;
SR_STATIC_ASSERT(sizeof(BondVectorClient) == 0x10, "BondVectorClient");
SR_STATIC_ASSERT(offsetof(BondVectorClient, value) == 0x0, "BondVectorClient.value");

/* bondhuman_client[]: record of 0x500 bytes. */
typedef union BondHumanClient { struct {
    BondVectorClient vel[16];            /* +0x0000 Sixteen bone slots. Human records have a stride of 0x500. */
    BondVectorClient dv[16];             /* +0x0100 Sixteen bone slots. Human records have a stride of 0x500. */
    BondVectorClient ang_momentum[16];   /* +0x0200 Sixteen bone slots. Human records have a stride of 0x500. */
    BondVectorClient w[16];              /* +0x0300 Sixteen bone slots. Human records have a stride of 0x500. */
    BondVectorClient dw[16];             /* +0x0400 Sixteen bone slots. Human records have a stride of 0x500. */
}; uint8_t lf_raw[0x500]; } BondHumanClient;
SR_STATIC_ASSERT(sizeof(BondHumanClient) == 0x500, "BondHumanClient");
SR_STATIC_ASSERT(offsetof(BondHumanClient, vel) == 0x0, "BondHumanClient.vel");
SR_STATIC_ASSERT(offsetof(BondHumanClient, dv) == 0x100, "BondHumanClient.dv");
SR_STATIC_ASSERT(offsetof(BondHumanClient, ang_momentum) == 0x200, "BondHumanClient.ang_momentum");
SR_STATIC_ASSERT(offsetof(BondHumanClient, w) == 0x300, "BondHumanClient.w");
SR_STATIC_ASSERT(offsetof(BondHumanClient, dw) == 0x400, "BondHumanClient.dw");

/* modeltemp[]: record of 0x270014 bytes. */
typedef union ModelTemp { struct {
    int num_verts;                       /* +0x0000 modeltemp_addvertex and addboxtomodel add 1 for each vertex */
    int vertex_floats;                   /* +0x0004 setupmodel writes 8: the floats of one render vertex */
    vec3 verts[8192];                    /* +0x0008 0x8 + 8192 * 12 = 0x18008 */
    TexCoord vert_texcoords[8192];       /* +0x18008 copymodel copies num_verts * 8 bytes */
    vec3 vert_normals[8192];             /* +0x28008 setupmodel: the normal of a corner of a smooth triangle */
    vec3 vert_tangents[8192];            /* +0x40008 the model loader: the unit cross of the normal and an axis */
    ModelVertex render_verts[9216];      /* +0x58008 setupmodel: 3 for each triangle. The array has room for 3072 triangles */
    int num_tris;                        /* +0xa0008 addboxtomodel adds 12 */
    MeshTri tris[8192];                  /* +0xa000c setupmodel: indexes into verts */
    MeshTri tri_backup[8192];            /* +0xb800c model_viewer keeps the triangles here while setupmodel builds the menu head model, and then puts them back */
    uint8_t pad_d000c[0x38000];
    vec3 patch_coords[24576];            /* +0x10800c createheadmodel2: the place of the three corners of each triangle in its Bezier patch, as weights of the patch corners */
    vec3 tri_normals[8192];              /* +0x15000c setupmodel: generatetrinormal of the three corners */
    vec3 corner_normals[24576];          /* +0x16800c the model loader: one normal for each corner of a triangle */
    TriTexCoords tri_texcoords[8192];    /* +0x1b000c model_settritexcoord writes the three corners */
    MeshTri tri_neighbors[8192];         /* +0x1e000c setupmodel: the triangle across each edge. -1 none */
    int tri_shading[8192];               /* +0x1f800c setupmodel: -2 the triangle normal. -1 the normal of each vertex. 0 to 2 the vertex normal of that corner */
    int num_quads;                       /* +0x20000c model_extrudequad adds 4 */
    MeshQuad quads[8192];                /* +0x200010 model_extrudequad: indexes into verts */
    QuadTexCoords quad_texcoords[8192];  /* +0x220010 model_setquadtexcoord writes the four corners */
    int num_lines;                       /* +0x260010 copymodel copies num_lines * 8 bytes */
    MeshLine lines[8192];                /* +0x260014 0x260014 + 8192 * 8 = 0x270014 */
}; uint8_t lf_raw[0x270014]; } ModelTemp;
SR_STATIC_ASSERT(sizeof(ModelTemp) == 0x270014, "ModelTemp");
SR_STATIC_ASSERT(offsetof(ModelTemp, num_verts) == 0x0, "ModelTemp.num_verts");
SR_STATIC_ASSERT(offsetof(ModelTemp, vertex_floats) == 0x4, "ModelTemp.vertex_floats");
SR_STATIC_ASSERT(offsetof(ModelTemp, verts) == 0x8, "ModelTemp.verts");
SR_STATIC_ASSERT(offsetof(ModelTemp, vert_texcoords) == 0x18008, "ModelTemp.vert_texcoords");
SR_STATIC_ASSERT(offsetof(ModelTemp, vert_normals) == 0x28008, "ModelTemp.vert_normals");
SR_STATIC_ASSERT(offsetof(ModelTemp, vert_tangents) == 0x40008, "ModelTemp.vert_tangents");
SR_STATIC_ASSERT(offsetof(ModelTemp, render_verts) == 0x58008, "ModelTemp.render_verts");
SR_STATIC_ASSERT(offsetof(ModelTemp, num_tris) == 0xa0008, "ModelTemp.num_tris");
SR_STATIC_ASSERT(offsetof(ModelTemp, tris) == 0xa000c, "ModelTemp.tris");
SR_STATIC_ASSERT(offsetof(ModelTemp, tri_backup) == 0xb800c, "ModelTemp.tri_backup");
SR_STATIC_ASSERT(offsetof(ModelTemp, patch_coords) == 0x10800c, "ModelTemp.patch_coords");
SR_STATIC_ASSERT(offsetof(ModelTemp, tri_normals) == 0x15000c, "ModelTemp.tri_normals");
SR_STATIC_ASSERT(offsetof(ModelTemp, corner_normals) == 0x16800c, "ModelTemp.corner_normals");
SR_STATIC_ASSERT(offsetof(ModelTemp, tri_texcoords) == 0x1b000c, "ModelTemp.tri_texcoords");
SR_STATIC_ASSERT(offsetof(ModelTemp, tri_neighbors) == 0x1e000c, "ModelTemp.tri_neighbors");
SR_STATIC_ASSERT(offsetof(ModelTemp, tri_shading) == 0x1f800c, "ModelTemp.tri_shading");
SR_STATIC_ASSERT(offsetof(ModelTemp, num_quads) == 0x20000c, "ModelTemp.num_quads");
SR_STATIC_ASSERT(offsetof(ModelTemp, quads) == 0x200010, "ModelTemp.quads");
SR_STATIC_ASSERT(offsetof(ModelTemp, quad_texcoords) == 0x220010, "ModelTemp.quad_texcoords");
SR_STATIC_ASSERT(offsetof(ModelTemp, num_lines) == 0x260010, "ModelTemp.num_lines");
SR_STATIC_ASSERT(offsetof(ModelTemp, lines) == 0x260014, "ModelTemp.lines");

/* model[]: record of 0xe04 bytes. */
typedef union Model { struct {
    int num_verts;                       /* +0x0000 copymodel copies ModelTemp.num_verts */
    int vertex_floats;                   /* +0x0004 copymodel copies ModelTemp.vertex_floats */
    vec3* verts;                         /* +0x0008 copymodel: malloc of num_verts * 12 */
    TexCoord* vert_texcoords;            /* +0x000c copymodel: malloc of num_verts * 8 */
    vec3* vert_normals;                  /* +0x0010 copymodel: malloc of num_verts * 12 */
    vec3* vert_tangents;                 /* +0x0014 copymodel: malloc of num_verts * 12 */
    ModelVertex* render_verts;           /* +0x0018 copymodel: malloc of num_tris * 3 * vertex_floats * 4 */
    int num_tris;                        /* +0x001c copymodel copies ModelTemp.num_tris */
    MeshTri* tris;                       /* +0x0020 copymodel: malloc of num_tris * 12 */
    vec3* tri_normals;                   /* +0x0024 copymodel: malloc of num_tris * 12 */
    MeshTri* tri_neighbors;              /* +0x0028 copymodel: malloc of num_tris * 12 */
    int num_lines;                       /* +0x002c copymodel copies ModelTemp.num_lines */
    MeshLine* lines;                     /* +0x0030 copymodel: malloc of num_lines * 8 */
    vec3 center;                         /* +0x0034 createtypemodel: the mean of the particles of the object type. The vertices are relative to it */
    uint8_t pad_0040[0xc0];
    int num_windows;                     /* +0x0100 createwindowsprites searches this many window records */
    ModelWindow windows[64];             /* +0x0104 createwindowsprites projects four corners and matches the face number */
}; uint8_t lf_raw[0xe04]; } Model;
SR_STATIC_ASSERT(sizeof(Model) == 0xe04, "Model");
SR_STATIC_ASSERT(offsetof(Model, num_verts) == 0x0, "Model.num_verts");
SR_STATIC_ASSERT(offsetof(Model, vertex_floats) == 0x4, "Model.vertex_floats");
SR_STATIC_ASSERT(offsetof(Model, verts) == 0x8, "Model.verts");
SR_STATIC_ASSERT(offsetof(Model, vert_texcoords) == 0xc, "Model.vert_texcoords");
SR_STATIC_ASSERT(offsetof(Model, vert_normals) == 0x10, "Model.vert_normals");
SR_STATIC_ASSERT(offsetof(Model, vert_tangents) == 0x14, "Model.vert_tangents");
SR_STATIC_ASSERT(offsetof(Model, render_verts) == 0x18, "Model.render_verts");
SR_STATIC_ASSERT(offsetof(Model, num_tris) == 0x1c, "Model.num_tris");
SR_STATIC_ASSERT(offsetof(Model, tris) == 0x20, "Model.tris");
SR_STATIC_ASSERT(offsetof(Model, tri_normals) == 0x24, "Model.tri_normals");
SR_STATIC_ASSERT(offsetof(Model, tri_neighbors) == 0x28, "Model.tri_neighbors");
SR_STATIC_ASSERT(offsetof(Model, num_lines) == 0x2c, "Model.num_lines");
SR_STATIC_ASSERT(offsetof(Model, lines) == 0x30, "Model.lines");
SR_STATIC_ASSERT(offsetof(Model, center) == 0x34, "Model.center");
SR_STATIC_ASSERT(offsetof(Model, num_windows) == 0x100, "Model.num_windows");
SR_STATIC_ASSERT(offsetof(Model, windows) == 0x104, "Model.windows");

/* texture[]: record of 0x70 bytes. */
typedef union Texture { struct {
    int width;                           /* +0x0000 the texture generators write the size of level 0 */
    int height;                          /* +0x0004 the texture generators write the size of level 0 */
    int num_levels;                      /* +0x0008 generatemipmap writes the number of levels. setuptexture uploads that many */
    int format;                          /* +0x000c setuptexture: the format of the pixels (GL_RGBA or GL_RGB) */
    int internal_format;                 /* +0x0010 setuptexture: the format that OpenGL keeps */
    int wrap_s;                          /* +0x0014 setuptexture: GL_TEXTURE_WRAP_S */
    int wrap_t;                          /* +0x0018 setuptexture: GL_TEXTURE_WRAP_T */
    int mag_filter;                      /* +0x001c setuptexture: GL_TEXTURE_MAG_FILTER */
    int min_filter;                      /* +0x0020 setuptexture: GL_TEXTURE_MIN_FILTER */
    uint8_t pad_0024[0x4];
    int spare;                           /* +0x0028 the texture generators write 0. No function reads it */
    uint32_t gl_name;                    /* +0x002c setuptexture binds it */
    uint32_t* levels[16];                /* +0x0030 generatemipmap: the pixels of each level. Level 0 is the full size */
}; uint8_t lf_raw[0x70]; } Texture;
SR_STATIC_ASSERT(sizeof(Texture) == 0x70, "Texture");
SR_STATIC_ASSERT(offsetof(Texture, width) == 0x0, "Texture.width");
SR_STATIC_ASSERT(offsetof(Texture, height) == 0x4, "Texture.height");
SR_STATIC_ASSERT(offsetof(Texture, num_levels) == 0x8, "Texture.num_levels");
SR_STATIC_ASSERT(offsetof(Texture, format) == 0xc, "Texture.format");
SR_STATIC_ASSERT(offsetof(Texture, internal_format) == 0x10, "Texture.internal_format");
SR_STATIC_ASSERT(offsetof(Texture, wrap_s) == 0x14, "Texture.wrap_s");
SR_STATIC_ASSERT(offsetof(Texture, wrap_t) == 0x18, "Texture.wrap_t");
SR_STATIC_ASSERT(offsetof(Texture, mag_filter) == 0x1c, "Texture.mag_filter");
SR_STATIC_ASSERT(offsetof(Texture, min_filter) == 0x20, "Texture.min_filter");
SR_STATIC_ASSERT(offsetof(Texture, spare) == 0x28, "Texture.spare");
SR_STATIC_ASSERT(offsetof(Texture, gl_name) == 0x2c, "Texture.gl_name");
SR_STATIC_ASSERT(offsetof(Texture, levels) == 0x30, "Texture.levels");

/* image[]: record of 0x4000008 bytes. */
typedef union Image { struct {
    int width;                           /* +0x0000 the texture generators write the size before they fill the pixels */
    int height;                          /* +0x0004 the texture generators write the size before they fill the pixels */
    uint32_t pixels[16777216];           /* +0x0008 one word for each pixel. Room for 4096 x 4096 */
}; uint8_t lf_raw[0x4000008]; } Image;
SR_STATIC_ASSERT(sizeof(Image) == 0x4000008, "Image");
SR_STATIC_ASSERT(offsetof(Image, width) == 0x0, "Image.width");
SR_STATIC_ASSERT(offsetof(Image, height) == 0x4, "Image.height");
SR_STATIC_ASSERT(offsetof(Image, pixels) == 0x8, "Image.pixels");

/* landrender[]: record of 0x47000 bytes. */
typedef union LandRender { struct {
    LandSector sectors[1024];            /* +0x0000 landscape_buildmesh: 32 x 32 sectors */
    LandIndexList lists[1024];           /* +0x5000 landscape_buildsectorlods: 16 levels x 16 edge levels x 4 sides */
    int num_temp_tris;                   /* +0x7000 landscape_buildsectorlods counts the triangles of the list in work */
    MeshTri temp_tris[21845];            /* +0x7004 landscape_buildsectorlods: the list in work */
}; uint8_t lf_raw[0x47000]; } LandRender;
SR_STATIC_ASSERT(sizeof(LandRender) == 0x47000, "LandRender");
SR_STATIC_ASSERT(offsetof(LandRender, sectors) == 0x0, "LandRender.sectors");
SR_STATIC_ASSERT(offsetof(LandRender, lists) == 0x5000, "LandRender.lists");
SR_STATIC_ASSERT(offsetof(LandRender, num_temp_tris) == 0x7000, "LandRender.num_temp_tris");
SR_STATIC_ASSERT(offsetof(LandRender, temp_tris) == 0x7004, "LandRender.temp_tris");

/* texturelist[]: record of 0x1144 bytes. */
typedef union TextureList { struct {
    int count;                           /* +0x0000 setupgame: the next free texture identifier. 848 after the identifiers are assigned */
    int material[256];                   /* +0x0004 generatetexture_carpet and generatetexture_billboard: the texture of each material */
    int frame_color;                     /* +0x0404 renderframe attaches this texture for the color pass */
    int shadow_map;                      /* +0x0408 rendermodel binds it on texture unit 2 for the lit models */
    int sky;                             /* +0x040c renderframeatmosphere binds it as the texture of the sky quad */
    int frame_aux;                       /* +0x0410 renderframedepth attaches this texture before the blur passes */
    int frame_spare;                     /* +0x0414 setupframetextures sizes it with the other frame textures. No other code reads it */
    int plain_green;                     /* +0x0418 generatetexture: a texture of one dark green color */
    int disc;                            /* +0x041c generatetexture: a white disc with a clear ground */
    int rough_disc;                      /* +0x0420 generatetexture: a white disc with an edge that the noise moves */
    int human[4];                        /* +0x0424 generatetexture: suit and tie and skin and hair and eye of a human. The first three use the team colors */
    uint8_t pad_0434[0x400];
    int human_textures[512];             /* +0x0834 generatehumantexture: the texture of each human */
    int paint[8];                        /* +0x1034 generatetexture: a color on the left half and dark grey on the right half */
    int street[32];                      /* +0x1054 generatetexture: entry 4 is a blue sign with a grey panel. Entries 5 to 7 are the red and yellow and green traffic lamps */
    int grey_disc;                       /* +0x10d4 generatetexture: a grey disc on a dark ground with a small dark mark */
    int panel[6];                        /* +0x10d8 generatetexture: six colors with a grey frame at the top */
    int half_grey;                       /* +0x10f0 generatetexture: a grey left half and a dark right half */
    int half_brown;                      /* +0x10f4 generatetexture: a dark left half and a brown right half */
    int plain_orange;                    /* +0x10f8 generatetexture: a texture of one orange color */
    int map;                             /* +0x10fc rendermap draws the city from above into this texture */
    int mic;                             /* +0x1100 setupclient loads mic.png */
    int github;                          /* +0x1104 setupclient draws the GitHub mark into it */
    int logo;                            /* +0x1108 setupclient draws a 32 by 16 pixel logo into it */
    int test_m16;                        /* +0x110c model_viewer loads test_m16.png into it */
    int random_vectors;                  /* +0x1110 the start code passes it to generatetexture_randomvec */
    int cash[8];                         /* +0x1114 setupclient loads cash_dollar.png and the five, ten, twenty, fifty, hundred and thousand bills into the first seven */
    int landscape_normal;                /* +0x1134 landscape_generatenormaltexture fills this texture */
    int landscape_detail;                /* +0x1138 landscape_generatedetail fills this texture */
    int desert;                          /* +0x113c setupclient loads desert01.png */
    int newspaper;                       /* +0x1140 generatetexture_newspaper fills this texture */
}; uint8_t lf_raw[0x1144]; } TextureList;
SR_STATIC_ASSERT(sizeof(TextureList) == 0x1144, "TextureList");
SR_STATIC_ASSERT(offsetof(TextureList, count) == 0x0, "TextureList.count");
SR_STATIC_ASSERT(offsetof(TextureList, material) == 0x4, "TextureList.material");
SR_STATIC_ASSERT(offsetof(TextureList, frame_color) == 0x404, "TextureList.frame_color");
SR_STATIC_ASSERT(offsetof(TextureList, shadow_map) == 0x408, "TextureList.shadow_map");
SR_STATIC_ASSERT(offsetof(TextureList, sky) == 0x40c, "TextureList.sky");
SR_STATIC_ASSERT(offsetof(TextureList, frame_aux) == 0x410, "TextureList.frame_aux");
SR_STATIC_ASSERT(offsetof(TextureList, frame_spare) == 0x414, "TextureList.frame_spare");
SR_STATIC_ASSERT(offsetof(TextureList, plain_green) == 0x418, "TextureList.plain_green");
SR_STATIC_ASSERT(offsetof(TextureList, disc) == 0x41c, "TextureList.disc");
SR_STATIC_ASSERT(offsetof(TextureList, rough_disc) == 0x420, "TextureList.rough_disc");
SR_STATIC_ASSERT(offsetof(TextureList, human) == 0x424, "TextureList.human");
SR_STATIC_ASSERT(offsetof(TextureList, human_textures) == 0x834, "TextureList.human_textures");
SR_STATIC_ASSERT(offsetof(TextureList, paint) == 0x1034, "TextureList.paint");
SR_STATIC_ASSERT(offsetof(TextureList, street) == 0x1054, "TextureList.street");
SR_STATIC_ASSERT(offsetof(TextureList, grey_disc) == 0x10d4, "TextureList.grey_disc");
SR_STATIC_ASSERT(offsetof(TextureList, panel) == 0x10d8, "TextureList.panel");
SR_STATIC_ASSERT(offsetof(TextureList, half_grey) == 0x10f0, "TextureList.half_grey");
SR_STATIC_ASSERT(offsetof(TextureList, half_brown) == 0x10f4, "TextureList.half_brown");
SR_STATIC_ASSERT(offsetof(TextureList, plain_orange) == 0x10f8, "TextureList.plain_orange");
SR_STATIC_ASSERT(offsetof(TextureList, map) == 0x10fc, "TextureList.map");
SR_STATIC_ASSERT(offsetof(TextureList, mic) == 0x1100, "TextureList.mic");
SR_STATIC_ASSERT(offsetof(TextureList, github) == 0x1104, "TextureList.github");
SR_STATIC_ASSERT(offsetof(TextureList, logo) == 0x1108, "TextureList.logo");
SR_STATIC_ASSERT(offsetof(TextureList, test_m16) == 0x110c, "TextureList.test_m16");
SR_STATIC_ASSERT(offsetof(TextureList, random_vectors) == 0x1110, "TextureList.random_vectors");
SR_STATIC_ASSERT(offsetof(TextureList, cash) == 0x1114, "TextureList.cash");
SR_STATIC_ASSERT(offsetof(TextureList, landscape_normal) == 0x1134, "TextureList.landscape_normal");
SR_STATIC_ASSERT(offsetof(TextureList, landscape_detail) == 0x1138, "TextureList.landscape_detail");
SR_STATIC_ASSERT(offsetof(TextureList, desert) == 0x113c, "TextureList.desert");
SR_STATIC_ASSERT(offsetof(TextureList, newspaper) == 0x1140, "TextureList.newspaper");

/* modellist[]: record of 0x7a4 bytes. */
typedef union ModelList { struct {
    int count;                           /* +0x0000 setupgame: the next free model identifier. 485 after the identifiers are assigned */
    int vehicle[32];                     /* +0x0004 setupclient: createtypemodel builds the models of the first 16 object types */
    int item[32];                        /* +0x0084 the model of each item type. The renderer indexes it with the item type */
    int wheel[32];                       /* +0x0104 the model of each wheel type. The renderer indexes it with the wheel type of an object */
    int human[256];                      /* +0x0184 one model for each human. frame_addmodel and the renderer index it with the human */
    int bullet[32];                      /* +0x0584 setupclient: createbulletmodel builds the models of the 4 bullet types (flat_back 0) */
    int bullet_flat[32];                 /* +0x0604 setupclient: the 4 bullet models with flat_back 1. Entry 0 is the model of the shells that the effect renderer draws */
    int city_object[32];                 /* +0x0684 setupclient: createmodel_cityobject builds the first 10 */
    int head;                            /* +0x0704 setupclient: createheadmodel */
    int foot;                            /* +0x0708 setupclient: createfootmodel */
    int hair;                            /* +0x070c setupclient: createhairmodel */
    int sprite[32];                      /* +0x0710 setupclient: createspritemodel builds entry 1. The effect renderer reads entry 1 */
    int sunglasses;                      /* +0x0790 setupclient: createsunglassmodel */
    uint8_t pad_0794[0xc];
    int rotor;                           /* +0x07a0 setupclient: createrotormodel */
}; uint8_t lf_raw[0x7a4]; } ModelList;
SR_STATIC_ASSERT(sizeof(ModelList) == 0x7a4, "ModelList");
SR_STATIC_ASSERT(offsetof(ModelList, count) == 0x0, "ModelList.count");
SR_STATIC_ASSERT(offsetof(ModelList, vehicle) == 0x4, "ModelList.vehicle");
SR_STATIC_ASSERT(offsetof(ModelList, item) == 0x84, "ModelList.item");
SR_STATIC_ASSERT(offsetof(ModelList, wheel) == 0x104, "ModelList.wheel");
SR_STATIC_ASSERT(offsetof(ModelList, human) == 0x184, "ModelList.human");
SR_STATIC_ASSERT(offsetof(ModelList, bullet) == 0x584, "ModelList.bullet");
SR_STATIC_ASSERT(offsetof(ModelList, bullet_flat) == 0x604, "ModelList.bullet_flat");
SR_STATIC_ASSERT(offsetof(ModelList, city_object) == 0x684, "ModelList.city_object");
SR_STATIC_ASSERT(offsetof(ModelList, head) == 0x704, "ModelList.head");
SR_STATIC_ASSERT(offsetof(ModelList, foot) == 0x708, "ModelList.foot");
SR_STATIC_ASSERT(offsetof(ModelList, hair) == 0x70c, "ModelList.hair");
SR_STATIC_ASSERT(offsetof(ModelList, sprite) == 0x710, "ModelList.sprite");
SR_STATIC_ASSERT(offsetof(ModelList, sunglasses) == 0x790, "ModelList.sunglasses");
SR_STATIC_ASSERT(offsetof(ModelList, rotor) == 0x7a0, "ModelList.rotor");

/* game (client)[]: record of 0x25d60 bytes. */
typedef union GameClient { struct {
    int running;                         /* +0x0000 the client gameloop writes 1 at the start and 0 at the end */
    int link_state;                      /* +0x0004 clientrecv writes 3 when the server sends nothing for 0x4b0 ticks */
    int gametype;                        /* +0x0008 config.txt gametype= (0 to 4); logicsimulation compares it with 3 and 4 */
    int round_mode;                      /* +0x000c serversend: 4 bits in the new game packet */
    int option_menu;                     /* +0x0010 Client options menu switch */
    int voice_menu;                      /* +0x0014 Client voice menu switch */
    int connections_menu;                /* +0x0018 Client connection menu switch */
    int round_number;                    /* +0x001c resetgame adds 1 (likely); serversend sends it */
    int state;                           /* +0x0020 1 and 2; manager: 2 = match running */
    int timer;                           /* +0x0024 decreases by 1 each tick; 0 changes the state */
    int wait_time;                       /* +0x0028 dedicatedserverloop writes 0xe10 (3600 ticks) */
    int round_time;                      /* +0x002c config.txt roundtime= * 3600 */
    float teamkill_rate;                 /* +0x0030 playerteamkilltax writes 0.05f (no reader in the server) */
    int ticks;                           /* +0x0034 adds 1 each tick; createevent_message copies it to Event.tick */
    uint32_t last_tick_ms;               /* +0x0038 Client gameloop: the SDL time of the last tick. The debug key P flips its low bit */
    int paused;                          /* +0x003c Client: 1 while the simulation is paused. The debug key O sets it */
    int step_once;                       /* +0x0040 Client: 1 runs one tick while paused. The debug key I flips it */
    int slow_tick;                       /* +0x0044 Client: 1 makes a tick last longer */
    float start_angle_a;                 /* +0x0048 serversend: packangle 16 in the new game packet */
    float start_angle_b;                 /* +0x004c serversend: packangle 16 in the new game packet */
    int relative_mouse;                  /* +0x0050 Client: 1 while the mouse moves the view */
    vec3 team0_base_min;                 /* +0x0054 pointinsidebase: the box of the base of team 0; team records are 0x117c bytes */
    vec3 team0_base_max;                 /* +0x0060 pointinsidebase */
    vec3 team0_safe_min;                 /* +0x006c pointinsidebasesafe: the box of the safe zone of team 0 */
    vec3 team0_safe_max;                 /* +0x0078 pointinsidebasesafe */
    float team0_angle;                   /* +0x0084 the facing of the base of team 0: setteammanager and logicsimulation_round turn the phones and the spawned humans by angle - pi/2 */
    int team0_unused_8c;                 /* +0x0088 resetgame writes 0 */
    int team0_members;                   /* +0x008c serversend: 6 bits in the state packet; the team records are 0x117c bytes */
    int team0_scenario_state;            /* +0x0090 createevent_updatescenario packs this team state at bits 8 then 10 and 12 for later teams. */
    int team0_cash;                      /* +0x0094 economysimulation: salary bonus cash / 2 and price growth cash / 100 - 0.5; resetgame writes 0 */
    int team0_manager;                   /* +0x0098 logic_setteammanager writes the manager player; deleteplayer and humansimulation clear it when that player goes; team records are 0x117c bytes */
    uint8_t pad_009c[0x10];
    DoorBlock team0_doors[2];            /* +0x00ac eventsimulation: the doors of the team record 0; the next record is 0x117c later */
    Mission team0_missions[16];          /* +0x00cc createmission_*, scenario_*, logic_teammissioncomplete; createevent_updatemission packs it */
    int team0_num_car_spots;             /* +0x04cc logic_createcar and logicsimulation_round: the number of car places of the base */
    TeamCarSpot team0_car_spots[16];     /* +0x04d0 logic_createcar: the first spot with used 0 (stride 0x34). Check that 16 does not overlap a named field */
    uint8_t pad_0810[0x9d8];
    float unk_11e8;                      /* +0x11e8 1 functions */
    float unk_11ec;                      /* +0x11ec 1 functions */
    float unk_11f0;                      /* +0x11f0 1 functions */
    float unk_11f4;                      /* +0x11f4 1 functions */
    float unk_11f8;                      /* +0x11f8 1 functions */
    float unk_11fc;                      /* +0x11fc 1 functions */
    uint8_t pad_1200[0x4];
    int unk_1204;                        /* +0x1204 1 functions */
    int team1_members;                   /* +0x1208 serversend: 6 bits in the state packet */
    uint8_t pad_120c[0x4];
    int unk_1210;                        /* +0x1210 2 functions */
    int team1_manager;                   /* +0x1214 as team0_manager, team record 1 */
    uint8_t pad_1218[0x30];
    int unk_1248;                        /* +0x1248 5 functions */
    int unk_124c;                        /* +0x124c 2 functions */
    int unk_1250;                        /* +0x1250 1 functions */
    int unk_1254;                        /* +0x1254 4 functions */
    uint8_t pad_1258[0x20];
    int unk_1278;                        /* +0x1278 2 functions */
    int unk_127c;                        /* +0x127c 1 functions */
    float unk_1280;                      /* +0x1280 1 functions */
    float unk_1284;                      /* +0x1284 1 functions */
    int unk_1288;                        /* +0x1288 3 functions */
    int unk_128c;                        /* +0x128c 1 functions */
    uint8_t pad_1290[0x4];
    int unk_1294;                        /* +0x1294 2 functions */
    uint8_t pad_1298[0x30];
    int unk_12c8;                        /* +0x12c8 1 functions */
    uint8_t pad_12cc[0x8];
    int unk_12d4;                        /* +0x12d4 1 functions */
    uint8_t pad_12d8[0x30];
    int unk_1308;                        /* +0x1308 1 functions */
    uint8_t pad_130c[0x33c];
    int unk_1648;                        /* +0x1648 2 functions */
    int unk_164c;                        /* +0x164c 1 functions */
    float unk_1650;                      /* +0x1650 1 functions */
    float unk_1654;                      /* +0x1654 1 functions */
    float unk_1658;                      /* +0x1658 1 functions */
    int unk_165c;                        /* +0x165c 1 functions */
    uint8_t pad_1660[0x14];
    float unk_1674;                      /* +0x1674 1 functions */
    float unk_1678;                      /* +0x1678 1 functions */
    float unk_167c;                      /* +0x167c 1 functions */
    int unk_1680;                        /* +0x1680 1 functions */
    uint8_t pad_1684[0xd00];
    int team2_members;                   /* +0x2384 serversend: 6 bits in the state packet */
    uint8_t pad_2388[0x8];
    int team2_manager;                   /* +0x2390 as team0_manager, team record 2 */
    uint8_t pad_2394[0x430];
    int unk_27c4;                        /* +0x27c4 1 functions */
    uint8_t pad_27c8[0xd30];
    float unk_34f8;                      /* +0x34f8 1 functions */
    uint8_t pad_34fc[0x4];
    int unk_3500;                        /* +0x3500 2 functions */
    uint8_t pad_3504[0x8];
    int team3_manager;                   /* +0x350c as team0_manager, team record 3 */
    uint8_t pad_3510[0x430];
    int unk_3940;                        /* +0x3940 1 functions */
    uint8_t pad_3944[0xd30];
    float unk_4674;                      /* +0x4674 1 functions */
    uint8_t pad_4678[0x4];
    int unk_467c;                        /* +0x467c 2 functions */
    uint8_t pad_4680[0x8];
    int team4_manager;                   /* +0x4688 as team0_manager, team record 4 */
    uint8_t pad_468c[0x430];
    int unk_4abc;                        /* +0x4abc 1 functions */
    uint8_t pad_4ac0[0xd38];
    int unk_57f8;                        /* +0x57f8 1 functions */
    uint8_t pad_57fc[0x43c];
    int unk_5c38;                        /* +0x5c38 1 functions */
    uint8_t pad_5c3c[0xd38];
    int unk_6974;                        /* +0x6974 1 functions */
    uint8_t pad_6978[0x43c];
    int unk_6db4;                        /* +0x6db4 1 functions */
    uint8_t pad_6db8[0xd38];
    int unk_7af0;                        /* +0x7af0 1 functions */
    uint8_t pad_7af4[0x8];
    int unk_7afc;                        /* +0x7afc 1 functions */
    uint8_t pad_7b00[0x430];
    int unk_7f30;                        /* +0x7f30 1 functions */
    uint8_t pad_7f34[0x1b0a0];
    int unused_22fd8;                    /* +0x22fd4 resetgame clears this field. No reader in the server */
    uint8_t pad_22fd8[0x4];
    ScenarioEventData scenario_events[127]; /* +0x22fdc Client: the event words of the scenarios. The last record of the client layout lies over spectator_human */
    uint8_t pad_2578c[0x4c];
    int spectator_human;                 /* +0x257d8 Client spectator target or minus one */
    int death_camera_ticks;              /* +0x257dc resetgame writes -1. The client gameloop writes 180 while the viewed human lives and counts it down after the death. The free camera waits for 0. No reader in the server */
    int map_shown;                       /* +0x257e0 Client: 1 while the map is shown. resetgame clears it */
    int last_health;                     /* +0x257e4 Client: the health of the last frame. resetgame clears it */
    float damage_flash;                  /* +0x257e8 Client: the red flash after a hit. resetgame clears it */
    int num_checkpoints;                 /* +0x257ec logicsimulation_driving loop limit */
    vec3 checkpoints[32];                /* +0x257f0 logicsimulation_driving: a checkpoint is reached within 4 units (32: the bit mask) */
    int round_ticks;                     /* +0x25970 Client: the ticks of the round. resetgame clears it */
    int round_goal;                      /* +0x25974 Client: the goal of the round. resetgame clears it */
    uint8_t pad_25978[0x3d0];
    uint32_t client_account_key;         /* +0x25d48 hostmenu copies the key of the account store here; joinmenu copies the key of the chosen server (the client place is +0x25d48) */
    float death_fade;                    /* +0x25d4c Client: the fade after the death of the viewed human */
    float mic_text_timer;                /* +0x25d50 Client: how long the microphone text shows */
    int hide_hud;                        /* +0x25d54 Client: 1 hides the HUD */
    int hide_messages;                   /* +0x25d58 Client: 1 hides the chat messages */
    int num_newspapers;                  /* +0x25d5c itemtimetolive subtracts 1 when a Newspaper (item type 26) goes (likely: the count of newspapers) */
}; uint8_t lf_raw[0x25d60]; } GameClient;
SR_STATIC_ASSERT(sizeof(GameClient) == 0x25d60, "GameClient");
SR_STATIC_ASSERT(offsetof(GameClient, running) == 0x0, "GameClient.running");
SR_STATIC_ASSERT(offsetof(GameClient, link_state) == 0x4, "GameClient.link_state");
SR_STATIC_ASSERT(offsetof(GameClient, gametype) == 0x8, "GameClient.gametype");
SR_STATIC_ASSERT(offsetof(GameClient, round_mode) == 0xc, "GameClient.round_mode");
SR_STATIC_ASSERT(offsetof(GameClient, option_menu) == 0x10, "GameClient.option_menu");
SR_STATIC_ASSERT(offsetof(GameClient, voice_menu) == 0x14, "GameClient.voice_menu");
SR_STATIC_ASSERT(offsetof(GameClient, connections_menu) == 0x18, "GameClient.connections_menu");
SR_STATIC_ASSERT(offsetof(GameClient, round_number) == 0x1c, "GameClient.round_number");
SR_STATIC_ASSERT(offsetof(GameClient, state) == 0x20, "GameClient.state");
SR_STATIC_ASSERT(offsetof(GameClient, timer) == 0x24, "GameClient.timer");
SR_STATIC_ASSERT(offsetof(GameClient, wait_time) == 0x28, "GameClient.wait_time");
SR_STATIC_ASSERT(offsetof(GameClient, round_time) == 0x2c, "GameClient.round_time");
SR_STATIC_ASSERT(offsetof(GameClient, teamkill_rate) == 0x30, "GameClient.teamkill_rate");
SR_STATIC_ASSERT(offsetof(GameClient, ticks) == 0x34, "GameClient.ticks");
SR_STATIC_ASSERT(offsetof(GameClient, last_tick_ms) == 0x38, "GameClient.last_tick_ms");
SR_STATIC_ASSERT(offsetof(GameClient, paused) == 0x3c, "GameClient.paused");
SR_STATIC_ASSERT(offsetof(GameClient, step_once) == 0x40, "GameClient.step_once");
SR_STATIC_ASSERT(offsetof(GameClient, slow_tick) == 0x44, "GameClient.slow_tick");
SR_STATIC_ASSERT(offsetof(GameClient, start_angle_a) == 0x48, "GameClient.start_angle_a");
SR_STATIC_ASSERT(offsetof(GameClient, start_angle_b) == 0x4c, "GameClient.start_angle_b");
SR_STATIC_ASSERT(offsetof(GameClient, relative_mouse) == 0x50, "GameClient.relative_mouse");
SR_STATIC_ASSERT(offsetof(GameClient, team0_base_min) == 0x54, "GameClient.team0_base_min");
SR_STATIC_ASSERT(offsetof(GameClient, team0_base_max) == 0x60, "GameClient.team0_base_max");
SR_STATIC_ASSERT(offsetof(GameClient, team0_safe_min) == 0x6c, "GameClient.team0_safe_min");
SR_STATIC_ASSERT(offsetof(GameClient, team0_safe_max) == 0x78, "GameClient.team0_safe_max");
SR_STATIC_ASSERT(offsetof(GameClient, team0_angle) == 0x84, "GameClient.team0_angle");
SR_STATIC_ASSERT(offsetof(GameClient, team0_unused_8c) == 0x88, "GameClient.team0_unused_8c");
SR_STATIC_ASSERT(offsetof(GameClient, team0_members) == 0x8c, "GameClient.team0_members");
SR_STATIC_ASSERT(offsetof(GameClient, team0_scenario_state) == 0x90, "GameClient.team0_scenario_state");
SR_STATIC_ASSERT(offsetof(GameClient, team0_cash) == 0x94, "GameClient.team0_cash");
SR_STATIC_ASSERT(offsetof(GameClient, team0_manager) == 0x98, "GameClient.team0_manager");
SR_STATIC_ASSERT(offsetof(GameClient, team0_doors) == 0xac, "GameClient.team0_doors");
SR_STATIC_ASSERT(offsetof(GameClient, team0_missions) == 0xcc, "GameClient.team0_missions");
SR_STATIC_ASSERT(offsetof(GameClient, team0_num_car_spots) == 0x4cc, "GameClient.team0_num_car_spots");
SR_STATIC_ASSERT(offsetof(GameClient, team0_car_spots) == 0x4d0, "GameClient.team0_car_spots");
SR_STATIC_ASSERT(offsetof(GameClient, team1_members) == 0x1208, "GameClient.team1_members");
SR_STATIC_ASSERT(offsetof(GameClient, team1_manager) == 0x1214, "GameClient.team1_manager");
SR_STATIC_ASSERT(offsetof(GameClient, team2_members) == 0x2384, "GameClient.team2_members");
SR_STATIC_ASSERT(offsetof(GameClient, team2_manager) == 0x2390, "GameClient.team2_manager");
SR_STATIC_ASSERT(offsetof(GameClient, team3_manager) == 0x350c, "GameClient.team3_manager");
SR_STATIC_ASSERT(offsetof(GameClient, team4_manager) == 0x4688, "GameClient.team4_manager");
SR_STATIC_ASSERT(offsetof(GameClient, unused_22fd8) == 0x22fd4, "GameClient.unused_22fd8");
SR_STATIC_ASSERT(offsetof(GameClient, scenario_events) == 0x22fdc, "GameClient.scenario_events");
SR_STATIC_ASSERT(offsetof(GameClient, spectator_human) == 0x257d8, "GameClient.spectator_human");
SR_STATIC_ASSERT(offsetof(GameClient, death_camera_ticks) == 0x257dc, "GameClient.death_camera_ticks");
SR_STATIC_ASSERT(offsetof(GameClient, map_shown) == 0x257e0, "GameClient.map_shown");
SR_STATIC_ASSERT(offsetof(GameClient, last_health) == 0x257e4, "GameClient.last_health");
SR_STATIC_ASSERT(offsetof(GameClient, damage_flash) == 0x257e8, "GameClient.damage_flash");
SR_STATIC_ASSERT(offsetof(GameClient, num_checkpoints) == 0x257ec, "GameClient.num_checkpoints");
SR_STATIC_ASSERT(offsetof(GameClient, checkpoints) == 0x257f0, "GameClient.checkpoints");
SR_STATIC_ASSERT(offsetof(GameClient, round_ticks) == 0x25970, "GameClient.round_ticks");
SR_STATIC_ASSERT(offsetof(GameClient, round_goal) == 0x25974, "GameClient.round_goal");
SR_STATIC_ASSERT(offsetof(GameClient, client_account_key) == 0x25d48, "GameClient.client_account_key");
SR_STATIC_ASSERT(offsetof(GameClient, death_fade) == 0x25d4c, "GameClient.death_fade");
SR_STATIC_ASSERT(offsetof(GameClient, mic_text_timer) == 0x25d50, "GameClient.mic_text_timer");
SR_STATIC_ASSERT(offsetof(GameClient, hide_hud) == 0x25d54, "GameClient.hide_hud");
SR_STATIC_ASSERT(offsetof(GameClient, hide_messages) == 0x25d58, "GameClient.hide_messages");
SR_STATIC_ASSERT(offsetof(GameClient, num_newspapers) == 0x25d5c, "GameClient.num_newspapers");

/* option (client)[]: record of 0x150 bytes. */
typedef union OptionClient { struct {
    int port;                            /* +0x0000 disablesocket: read as 16 bits */
    int bandwidth;                       /* +0x0004 servercycle: servermaxbytespersecond= */
    char name[64];                       /* +0x0008 loadsaveoptions: key name=, default Agent and a random number */
    char servername[64];                 /* +0x0048 loadsaveoptions: key servername=; dedicatedserverloop copies it to the server name */
    char password[50];                   /* +0x0088 server_playermessage /admin: serverpassword= */
    uint8_t pad_00ba[0xe];
    int net_on;                          /* +0x00c8 servercycle; main_loop writes 1 */
    int master_on;                       /* +0x00cc servercycle; main_loop writes 1 */
    int unused_d0;                       /* +0x00d0 loadsaveoptions writes 2; no reader */
    int unused_d4;                       /* +0x00d4 loadsaveoptions writes 2; no reader */
    int soundvolume;                     /* +0x00d8 loadsaveoptions: key soundvolume=, default 0x50 */
    int musicvolume;                     /* +0x00dc loadsaveoptions: key musicvolume=, default 0x50 */
    uint8_t pad_00e0[0x28];
    int frame_overlay;                   /* +0x0108 the client mainmenu writes 0 at the start. While it is not 0, gameloop draws the frame color texture (the shadow map with L and the debug flag) over the screen */
    int invertmouse;                     /* +0x010c loadsaveoptions: key invertmouse= */
    uint8_t pad_0110[0x4];
    int maxnumofplayers;                 /* +0x0114 loadsaveoptions: key maxnumofplayers=, default 16; dedicatedserverloop clamps it to 2 to 128 */
    int roundtime;                       /* +0x0118 loadsaveoptions: key roundtime=, default 7; dedicatedserverloop clamps it to 1 to 30 */
    int setcpuaffinity;                  /* +0x011c loadsaveoptions: key setcpuaffinity=; no reader */
    int occlusion;                       /* +0x0120 loadsaveoptions: key occlusion=, default 1 */
    int voicemin;                        /* +0x0124 loadsaveoptions: key voicemin=, default 0x800 */
    int voicechat;                       /* +0x0128 calculateplayervoice */
    int voiceholdtotalk;                 /* +0x012c loadsaveoptions: key voiceholdtotalk=, default 1 */
    int voicekey;                        /* +0x0130 loadsaveoptions: key voicekey= */
    int voicemb;                         /* +0x0134 loadsaveoptions: key voicemb= */
    int help;                            /* +0x0138 loadsaveoptions: key help=, default 1 */
    int swap_interval;                   /* +0x013c the client main passes it to SDL_GL_SetSwapInterval. No code writes it: it stays 0 */
    int voiceboost;                      /* +0x0140 loadsaveoptions: key voiceboost=, default 100 */
    float voiceboost_scale;              /* +0x0144 loadsaveoptions: voiceboost divided by 100, kept between 0.125 and 4.0 */
    uint8_t pad_0148[0x8];
}; uint8_t lf_raw[0x150]; } OptionClient;
SR_STATIC_ASSERT(sizeof(OptionClient) == 0x150, "OptionClient");
SR_STATIC_ASSERT(offsetof(OptionClient, port) == 0x0, "OptionClient.port");
SR_STATIC_ASSERT(offsetof(OptionClient, bandwidth) == 0x4, "OptionClient.bandwidth");
SR_STATIC_ASSERT(offsetof(OptionClient, name) == 0x8, "OptionClient.name");
SR_STATIC_ASSERT(offsetof(OptionClient, servername) == 0x48, "OptionClient.servername");
SR_STATIC_ASSERT(offsetof(OptionClient, password) == 0x88, "OptionClient.password");
SR_STATIC_ASSERT(offsetof(OptionClient, net_on) == 0xc8, "OptionClient.net_on");
SR_STATIC_ASSERT(offsetof(OptionClient, master_on) == 0xcc, "OptionClient.master_on");
SR_STATIC_ASSERT(offsetof(OptionClient, unused_d0) == 0xd0, "OptionClient.unused_d0");
SR_STATIC_ASSERT(offsetof(OptionClient, unused_d4) == 0xd4, "OptionClient.unused_d4");
SR_STATIC_ASSERT(offsetof(OptionClient, soundvolume) == 0xd8, "OptionClient.soundvolume");
SR_STATIC_ASSERT(offsetof(OptionClient, musicvolume) == 0xdc, "OptionClient.musicvolume");
SR_STATIC_ASSERT(offsetof(OptionClient, frame_overlay) == 0x108, "OptionClient.frame_overlay");
SR_STATIC_ASSERT(offsetof(OptionClient, invertmouse) == 0x10c, "OptionClient.invertmouse");
SR_STATIC_ASSERT(offsetof(OptionClient, maxnumofplayers) == 0x114, "OptionClient.maxnumofplayers");
SR_STATIC_ASSERT(offsetof(OptionClient, roundtime) == 0x118, "OptionClient.roundtime");
SR_STATIC_ASSERT(offsetof(OptionClient, setcpuaffinity) == 0x11c, "OptionClient.setcpuaffinity");
SR_STATIC_ASSERT(offsetof(OptionClient, occlusion) == 0x120, "OptionClient.occlusion");
SR_STATIC_ASSERT(offsetof(OptionClient, voicemin) == 0x124, "OptionClient.voicemin");
SR_STATIC_ASSERT(offsetof(OptionClient, voicechat) == 0x128, "OptionClient.voicechat");
SR_STATIC_ASSERT(offsetof(OptionClient, voiceholdtotalk) == 0x12c, "OptionClient.voiceholdtotalk");
SR_STATIC_ASSERT(offsetof(OptionClient, voicekey) == 0x130, "OptionClient.voicekey");
SR_STATIC_ASSERT(offsetof(OptionClient, voicemb) == 0x134, "OptionClient.voicemb");
SR_STATIC_ASSERT(offsetof(OptionClient, help) == 0x138, "OptionClient.help");
SR_STATIC_ASSERT(offsetof(OptionClient, swap_interval) == 0x13c, "OptionClient.swap_interval");
SR_STATIC_ASSERT(offsetof(OptionClient, voiceboost) == 0x140, "OptionClient.voiceboost");
SR_STATIC_ASSERT(offsetof(OptionClient, voiceboost_scale) == 0x144, "OptionClient.voiceboost_scale");

/* timerlist_client[]: record of 0x54 bytes. */
typedef union TimerListClient { struct {
    int numoftimers;                     /* +0x0000 The next free render timer index. */
    int raycast;                         /* +0x0004 timer index; the code names the timer "raycast" */
    int buildframelist;                  /* +0x0008 timer index; the code names the timer "buildframelist" */
    int renderdepth;                     /* +0x000c timer index; the code names the timer "renderdepth" */
    int rendersectors;                   /* +0x0010 timer index; the code names the timer "rendersectors" */
    int rendersectorshadow;              /* +0x0014 timer index; the code names the timer "rendersectorshadow" */
    int buildsectorshadow;               /* +0x0018 timer index; the code names the timer "buildsectorshadow" */
    int rendermodels;                    /* +0x001c timer index; the code names the timer "rendermodels" */
    int renderinterior;                  /* +0x0020 timer index; the code names the timer "renderinterior" */
    int renderinteriorwindows;           /* +0x0024 timer index; the code names the timer "renderinteriorwindows" */
    int renderinteriorshadow;            /* +0x0028 timer index; the code names the timer "renderinteriorshadow" */
    int rendermodelshadow;               /* +0x002c timer index; the code names the timer "rendermodelshadow" */
    int renderlandscape;                 /* +0x0030 timer index; the code names the timer "renderlandscape" */
    int renderatmosphere;                /* +0x0034 timer index; the code names the timer "renderatmosphere" */
    int renderalpha;                     /* +0x0038 timer index; the code names the timer "renderalpha" */
    int physicssim;                      /* +0x003c timer index; the code names the timer "physicssim" */
    int buildinterior;                   /* +0x0040 timer index; the code names the timer "buildinterior" */
    int optimizeinterior;                /* +0x0044 timer index; the code names the timer "optimizeinterior" */
    int setupinterior;                   /* +0x0048 timer index; the code names the timer "setupinterior" */
    int allocinterior;                   /* +0x004c timer index; the code names the timer "allocinterior" */
    int shadowinterior;                  /* +0x0050 timer index; the code names the timer "shadowinterior" */
}; uint8_t lf_raw[0x54]; } TimerListClient;
SR_STATIC_ASSERT(sizeof(TimerListClient) == 0x54, "TimerListClient");
SR_STATIC_ASSERT(offsetof(TimerListClient, numoftimers) == 0x0, "TimerListClient.numoftimers");
SR_STATIC_ASSERT(offsetof(TimerListClient, raycast) == 0x4, "TimerListClient.raycast");
SR_STATIC_ASSERT(offsetof(TimerListClient, buildframelist) == 0x8, "TimerListClient.buildframelist");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderdepth) == 0xc, "TimerListClient.renderdepth");
SR_STATIC_ASSERT(offsetof(TimerListClient, rendersectors) == 0x10, "TimerListClient.rendersectors");
SR_STATIC_ASSERT(offsetof(TimerListClient, rendersectorshadow) == 0x14, "TimerListClient.rendersectorshadow");
SR_STATIC_ASSERT(offsetof(TimerListClient, buildsectorshadow) == 0x18, "TimerListClient.buildsectorshadow");
SR_STATIC_ASSERT(offsetof(TimerListClient, rendermodels) == 0x1c, "TimerListClient.rendermodels");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderinterior) == 0x20, "TimerListClient.renderinterior");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderinteriorwindows) == 0x24, "TimerListClient.renderinteriorwindows");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderinteriorshadow) == 0x28, "TimerListClient.renderinteriorshadow");
SR_STATIC_ASSERT(offsetof(TimerListClient, rendermodelshadow) == 0x2c, "TimerListClient.rendermodelshadow");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderlandscape) == 0x30, "TimerListClient.renderlandscape");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderatmosphere) == 0x34, "TimerListClient.renderatmosphere");
SR_STATIC_ASSERT(offsetof(TimerListClient, renderalpha) == 0x38, "TimerListClient.renderalpha");
SR_STATIC_ASSERT(offsetof(TimerListClient, physicssim) == 0x3c, "TimerListClient.physicssim");
SR_STATIC_ASSERT(offsetof(TimerListClient, buildinterior) == 0x40, "TimerListClient.buildinterior");
SR_STATIC_ASSERT(offsetof(TimerListClient, optimizeinterior) == 0x44, "TimerListClient.optimizeinterior");
SR_STATIC_ASSERT(offsetof(TimerListClient, setupinterior) == 0x48, "TimerListClient.setupinterior");
SR_STATIC_ASSERT(offsetof(TimerListClient, allocinterior) == 0x4c, "TimerListClient.allocinterior");
SR_STATIC_ASSERT(offsetof(TimerListClient, shadowinterior) == 0x50, "TimerListClient.shadowinterior");

typedef union VoiceChannelClient { struct {
    int active;         /* +0x00 */
    int unk_04;
    int human;          /* +0x08 the body of the speaker, -1 for a radio */
    int item;           /* +0x0c the radio item, -1 for a direct voice */
    uint8_t pad_10[0x10];
    int16_t samples[64][160];           /* +0x0020 the decoded frames of the ring */
    int head;           /* +0x5020 the next frame index */
    int unk_5024;
    int size[64];       /* +0x5028 */
    int mode[64];       /* +0x5128 */
    uint8_t data[64][256]; /* +0x5228 */
    uint8_t pad_9228[0x24];
    int16_t level[64][5];               /* +0x924c every 32nd sample of each frame */
    uint8_t pad_94cc[0x1fd80];
}; uint8_t lf_raw[0x2924c]; } VoiceChannelClient;
SR_STATIC_ASSERT(sizeof(VoiceChannelClient) == 0x2924c, "VoiceChannelClient");

typedef struct SrMaterialStoreClient { MaterialRecClient records[1024]; } SrMaterialStoreClient;

SR_STATIC_ASSERT(sizeof(SrMaterialStoreClient) == 0x16000, "SrMaterialStoreClient");

#pragma pack(pop)

#endif /* SR_TYPES_H */
