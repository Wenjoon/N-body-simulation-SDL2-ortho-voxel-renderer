#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <SDL_ttf.h>

//barebones linalg library. Will adapt as more functions are needed. Will store vectors in R3 as opposed to R4
//while camera projection with a single R4 matrix is cool and all, I just like thinking about it as a series of operations in R3

typedef struct Vector2{
    float x;
    float y;
} vec2;
typedef struct Vector3{
    float x;
    float y;
    float z;
} vec3;
//row matrix
typedef struct Matrix33{
    vec3 x;
    vec3 y; 
    vec3 z;
} mat33;
vec3 scal3(float a, vec3 B) {
    return (vec3) {
        B.x * a,
        B.y * a, 
        B.z * a
    };
}
float dot3(vec3 A, vec3 B) {
    return A.x * B.x + A.y * B.y + A.z * B.z;
}
vec3 cross(vec3 A, vec3 B) {
    return (vec3) {
        A.y * B.z - A.z * B.y,
        A.z * B.x - A.x * B.z,
        A.x * B.y - A.y * B.x
    };
}
float mag3(vec3 A) {
    return sqrt(pow(A.x, 2) + pow(A.y, 2) + pow(A.z, 2));
}
//projection of A onto B
vec3 proj3(vec3 A, vec3 B) {
    return scal3(dot3(A, B) / powf(mag3(B), 2), B);
}
vec3 add3(vec3 A, vec3 B) {
    return (vec3) {A.x + B.x, A.y + B.y, A.z + B.z};
}
vec3 sub3(vec3 A, vec3 B) {
    return (vec3) {A.x - B.x, A.y - B.y, A.z - B.z};
}
vec3 vecnorm(vec3 A) {
    return scal3(1 / mag3(A), A);
}
bool vecsame(vec3 A, vec3 B) {
    if (A.x == B.x && A.y == B.y && A.z == B.z) {
        return true;
    }
    return false;
}
vec3 basechange(vec3 A, vec3 base[3]) {
    return (vec3) {
        dot3(A, base[0]),
        dot3(A, base[1]),
        dot3(A, base[2])
    };
}
vec3 mvmult(mat33 M, vec3 A) {
    return (vec3) {
        dot3(M.x, A),
        dot3(M.y, A),
        dot3(M.z, A)
    };
}
//rotations
vec3 xRot(vec3 A, float angle) {
    float rads = 3.1415927 * angle / 180;
    mat33 rotationMatrix = {
        (vec3) {1, 0, 0},
        (vec3) {0, cosf(rads), -sinf(rads)},
        (vec3) {0, sinf(rads), cos(rads)}
    };
    return mvmult(rotationMatrix, A);
}
vec3 yRot(vec3 A, float angle) {
    float rads = 3.1415927 * angle / 180;
    mat33 rotationMatrix = {
        (vec3) {cosf(rads), 0, sinf(rads)},
        (vec3) {0, 1, 0},
        (vec3) {-sinf(rads), 0, cosf(rads)}
    };
    return mvmult(rotationMatrix, A);
}
vec3 zRot(vec3 A, float angle) {
    float rads = 3.1415927 * angle / 180;
    mat33 rotationMatrix = {
        (vec3) {cos(rads), -sin(rads), 0},
        (vec3) {sin(rads), cos(rads), 0},
        (vec3) {0, 0, 1}
    };
    return mvmult(rotationMatrix, A);
}
vec3 rotateAround(vec3 v, vec3 axis, float angle) {
    float rads = 3.1415927 * angle / 180;
    float c = cosf(rads), s = sinf(rads);

    vec3 result = scal3(c, v);
    result = add3(result, scal3(s, cross(axis, v)));
    result = add3(result, scal3(dot3(axis, v) * (1 - c), axis));
    return result;
}

#define PtrList(type, name) \
    typedef struct name##List { \
        type** pts; \
        int used; \
        int size; \
    } name; \
    void name##Init(name* L) { \
        L->size = 1; \
        L->used = 0; \
        L->pts = malloc(sizeof(type*)); \
    } \
    void name##Add(name* L, type* a) { \
        if (L->used == L->size) { \
            L->size *= 2; \
            L->pts = realloc(L->pts, sizeof(type*) * L->size); \
        } \
        L->pts[L->used] = a; \
        L->used += 1; \
    } \
    void name##Remove(name* L, int index) { \
        L->used -= 1;\
        memmove(&L->pts[index], &L->pts[index + 1], (L->used - (index + 1)) * sizeof(type));\
        if (L->used == L->size / 2) {\
            L->size = L->size / 2;\
            L->pts = realloc(L->pts, sizeof(type) * L->size);\
        }\
    }\
    void name##Delete(name* L) {\
        free(L->pts);\
    }\

#define List(type, name) \
    typedef struct name##List { \
        type* pts; \
        int used; \
        int size; \
    } name; \
    void name##Init(name* L) { \
        L->size = 1; \
        L->used = 0; \
        L->pts = malloc(sizeof(type)); \
    } \
    void name##Add(name* L, type a) { \
        if (L->used == L->size) { \
            L->size *= 2; \
            L->pts = realloc(L->pts, sizeof(type) * L->size); \
        } \
        L->pts[L->used] = a; \
        L->used += 1; \
    } \
    void name##Remove(name* L, int index) {\
        L->used -= 1;\
        memmove(&L->pts[index], &L->pts[index + 1], (L->used - (index + 1)) * sizeof(type));\
        if (L->used == L->size / 2) {\
            L->size = L->size / 2;\
            L->pts = realloc(L->pts, sizeof(type) * L->size);\
        }\
    }\
    void name##Delete(name* L) {\
        free(L->pts);\
    }\

//start actualy code for graphics

List(vec3, Points)

//voxel system
typedef struct Body {
    Points voxels;
    vec3 center;
    float furthestPoint;
} body;
//only call before any points added
void bodyInit(body* B) {
    PointsInit(&B->voxels);
    B->furthestPoint = 0;
}
//assumes points are defined
void bodyAutoCenter(body* b) {
    vec3 avg = {0, 0, 0};
    for (int x = 0; x < b->voxels.used; x++) {
        avg = add3(avg, b->voxels.pts[x]);
    }
    if (b->voxels.used > 0) {\
        b->center = scal3(1.0f / b->voxels.used, avg);
    }
}
//relativization to center point (like r = R + r* from 5a lol)
//for a general case
vec3 voxelRelToCenter(body* B, int index) {
    return sub3(B->voxels.pts[index], B->center);
}
//assumes center and points are defined
void bodyFurthestPoint(body* b) {
    float FP = 0;
    for (int x = 0; x < b->voxels.used; x++) {
        FP = fmaxf(FP, mag3(sub3(b->voxels.pts[x], b->center)));
    }
    b->furthestPoint = FP;
}
//call before modifying body through rotation + translation
bool hasVoxel(body* b, vec3 p) {
    for (int j = 0; j < b->voxels.used; j++)
        if (vecsame(b->voxels.pts[j], p)) {
            return true;
        }
    return false;
}

void bodyHollow(body* b) {
    vec3 dirs[6] = {{1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
    Points shell;
    PointsInit(&shell);
    for (int i = 0; i < b->voxels.used; i++) {
        vec3 p = b->voxels.pts[i];
        for (int d = 0; d < 6; d++) {
            if (!hasVoxel(b, add3(p, dirs[d]))) {
                PointsAdd(&shell, p);
                break;
            }
        }
    }
    PointsDelete(&b->voxels);
    b->voxels = shell;
}

PtrList(body, VScene)

typedef struct cube {
    body Body;
} cube;

void cubeInit(cube* C, vec3 center, float length, VScene* scn) {
    bodyInit(&C->Body);
    float half = length / 2.0f;
    int n = (int)(length / 0.5f); 

    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= n; j++) {
            for (int k = 0; k <= n; k++) {
                if (i > 0 && i < n && j > 0 && j < n && k > 0 && k < n)
                    continue;
                vec3 offset = {i * 0.5f - half, j * 0.5f - half, k * 0.5f - half};
                PointsAdd(&C->Body.voxels, add3(center, offset));
            }
        }
    }  
    bodyAutoCenter(&C->Body);
    bodyFurthestPoint(&C->Body);
    VSceneAdd(scn, &C->Body);
}

typedef struct sphere {
    body Body;
} sphere;

void sphereInit(sphere* S, vec3 center, float radius, VScene* scn) {
    bodyInit(&S->Body);
    int r = (int)ceilf(radius);

    for (int x = -r; x <= r; x++)
        for (int y = -r; y <= r; y++)
            for (int z = -r; z <= r; z++) {
                vec3 offset = {x, y, z};
                float d = mag3(offset);
                if (d > radius || d <= radius - 1.0f) {
                    continue;
                }
                PointsAdd(&S->Body.voxels, add3(center, offset));
            }

    bodyAutoCenter(&S->Body);
    bodyFurthestPoint(&S->Body);
    VSceneAdd(scn, &S->Body);
}

void bodyrotate(body* B, vec3 axis, int angle) {
    vec3 axi = vecnorm(axis);
    for (int i = 0; i < B->voxels.used; i++) {
        B->voxels.pts[i] = add3(rotateAround(sub3(B->voxels.pts[i], B->center), axi, angle), B->center);
    }
}

void bodytranslate(body* B, vec3 t) {
    B->center = add3(B->center, t);
    for (int i = 0; i < B->voxels.used; i++) {
        B->voxels.pts[i] = add3(B->voxels.pts[i], t);
    }
}

typedef struct Camera {
    vec3 basis[3]; //will make an autobasis function later, prob just gonna take 2nd vector as having zero z component as a given.
    vec3 center;
    int shot[2]; //make these even numbers please!
    float renderDistance;
    VScene* scn;
    int pixelSize;
} cam;

const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;
const int PIXEL_SIZE = 1;

#define VIEW_SCALE ((float)SCREEN_WIDTH / PIXEL_SIZE / SCREEN_HEIGHT)

void camSetResolution(cam* C, int pixelSize) {
    C->pixelSize = pixelSize;
    C->shot[0] = (SCREEN_WIDTH + pixelSize - 1) / pixelSize;    // rounds up
    C->shot[1] = (SCREEN_HEIGHT + pixelSize - 1) / pixelSize;
}

vec3 intbasechange(vec3 A, cam Cam) {
    vec3 placeholder = basechange(A, Cam.basis);
    return (vec3) {(int) placeholder.x, (int) placeholder.y, (int) placeholder.z};
}

bool bodyinshot(body* B, cam Cam) {
    vec3 c = basechange(sub3(B->center, Cam.center), Cam.basis);
    float r = B->furthestPoint;
    int halfW = Cam.shot[0] / 2, halfH = Cam.shot[1] / 2;

    if (c.x >= -r && 
        //c.x <= Cam.renderDistance + r &&
        c.x <= Cam.renderDistance * 2 + r &&
        fabsf(c.y) <= halfW + 1 + r &&
        fabsf(c.z) <= halfH + 1 + r
        ) {
        return true;
    }
    return false;
}

void orthocamshot(cam Cam, SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    int* screen = calloc(Cam.shot[0] * Cam.shot[1], sizeof(int));
    if (screen == NULL) return; 

    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        screen[i] = 0;
    }

    for (int bod = 0; bod < Cam.scn->used; bod ++) {
        body* B = Cam.scn->pts[bod];
        vec3 c = basechange(sub3(B->center, Cam.center), Cam.basis);
        float r = B->furthestPoint;
        int halfW = Cam.shot[0] / 2, halfH = Cam.shot[1] / 2;

        //if (c.x >= -r && c.x <= Cam.renderDistance + r &&
        if (c.x >= -r &&
            fabsf(c.y) <= halfW + 1 + r &&
            fabsf(c.z) <= halfH + 1 + r) {
            for (int i = 0; i < B->voxels.used; i++) {
                vec3 ph = intbasechange(sub3(B->voxels.pts[i], Cam.center), Cam);
                //if (ph.x < 0 || ph.x > Cam.renderDistance) continue;
                if (ph.x < 0 || ph.x > Cam.renderDistance * 2) continue;

                int x = halfW + (int)ph.y;
                int y = halfH - (int)ph.z;
                int color = fmax((int)((1 - ph.x / Cam.renderDistance) * 255), 40);

                if (x >= 0 && x < Cam.shot[0] && y >= 0 && y < Cam.shot[1] &&
                    screen[y * Cam.shot[0] + x] < color) {
                    screen[y * Cam.shot[0] + x] = color;
                }
            }
        }
    }
    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        if (screen[i] > 0) {
            SDL_Rect square = {
                (i % Cam.shot[0]) * Cam.pixelSize,
                (i / Cam.shot[0]) * Cam.pixelSize,
                Cam.pixelSize, Cam.pixelSize
            };
            SDL_SetRenderDrawColor(renderer, screen[i], screen[i], screen[i], 255);
            SDL_RenderFillRect(renderer, &square);
        }
    }
    free(screen);
}

//NEW SECTION: N-body simulation, defaulting to kg & meters
float G = 1; //galaxy scale
const float BASE_STEP = 0.5;

typedef struct pointmass {
    body* Body;  
    vec3 pos, v, a; 
    float m; 
} ptmass;

List(ptmass, nbody)

typedef struct nbodysim {
    nbody* bodies;
    VScene* scn;
    float tscale;
    float visualUpscale;
    float mass;
} nsim;

float randf(float L, float H) {
    return L + (H - L) * rand() / (float)RAND_MAX;
}

void starInit(vec3 pos, vec3 v, float m, float radius, nsim* Nsim) {
    sphere* S = malloc(sizeof(sphere));
    sphereInit(S, pos, radius, Nsim->scn);
    ptmass P = { &S->Body, pos, v, {0, 0, 0}, m};
    nbodyAdd(Nsim->bodies, P);
}

float kroupaMass(void) {
    float seed = randf(0, 1);
    float m = 0;
    if (seed < 0.766) {
        m = powf(powf(0.08, -0.3) + randf(0, 1) * (powf(0.5, -0.3) - powf(0.08, -0.3)), -1 / 0.3);
    }
    else {
        m = powf(powf(0.5, -1.3) + randf(0, 1) * (powf(8, -1.3) - powf(0.5, -1.3)), -1 / 1.3);
    }
    return m;
} 

void galaxyInit(int count, nsim* Nsim, float radius, float mass, vec3 center) {
    G = VIEW_SCALE * VIEW_SCALE * VIEW_SCALE;   // same orbit times at any size
    Nsim->mass += mass;

    float coreMass = 0.925 * mass;
    float starmassadjust = 0.075 * mass / count;
    starInit(center, (vec3){0, 0, 0}, coreMass, 6 * VIEW_SCALE, Nsim);
    vec3 momentum = {0, 0, 0};
    float radiusAdjust = 0.8f;

    for (int i = 0; i < count; i++) {
        float u = randf(0, 1);
        float r = (20 + radius * u) * VIEW_SCALE;
        float angle = randf(0, 2 * 3.1415927f);
        float m = starmassadjust * kroupaMass() / 0.456; //0.456 is the average mass of the kroupaMass function, so dividing to make avg mass 1

        float speed = sqrtf(G * (coreMass + 0.1 * mass * u) / r);
        vec3 pos = {r * cosf(angle) + center.x, r * sinf(angle) + center.y, randf(-15 * (1 - u), 15 * (1 - u)) * VIEW_SCALE + center.z};
        vec3 v = {speed * sinf(angle), -speed * cosf(angle), 0};

        momentum = add3(momentum, scal3(m, v));

        if (m <= starmassadjust / 0.456) {
            starInit(pos, v, m, radiusAdjust * powf(m, 0.8), Nsim);
        }
        else {
            starInit(pos, v, m, radiusAdjust * powf(m, 0.57), Nsim);
        }
    }
    // cancel the overall drift
    ptmass* core = &Nsim->bodies->pts[0];
}

vec3 gforce(vec3 pos, ptmass P) {
    vec3 d = sub3(P.pos, pos);
    float soft = 2 * VIEW_SCALE;
    float r2 = dot3(d, d) + soft * soft;
    return scal3(G * P.m / (r2 * sqrtf(r2)), d);
}

void posUpdate(nsim* Nsim) {
    ptmass* p = Nsim->bodies->pts;
    int simbodies = Nsim->bodies->used;

    int steps = (int)ceilf(Nsim->tscale / BASE_STEP);
    float dt = Nsim->tscale / steps;

    for (int s = 0; s < steps; s++) {
        for (int i = 0; i < simbodies; i++) {
            p[i].a = (vec3){0, 0, 0};
            for (int q = 0; q < simbodies; q++) {
                if (q != i) p[i].a = add3(p[i].a, gforce(p[i].pos, p[q]));
            }
        }
        for (int i = 0; i < simbodies; i++) {
            p[i].v = add3(p[i].v, scal3(dt, p[i].a));
            p[i].pos = add3(p[i].pos, scal3(dt, p[i].v));
        }
    }

    for (int i = 0; i < simbodies; i++) {
        bodytranslate(p[i].Body, sub3(p[i].pos, p[i].Body->center));
    }
}

void galaxyRegen(int count, nsim* Nsim) {
    Nsim->mass = 0;
    for (int i = 0; i < Nsim->bodies->used; i++) {
        PointsDelete(&Nsim->bodies->pts[i].Body->voxels);
        free(Nsim->bodies->pts[i].Body);
    }
    Nsim->bodies->used = 0;   // empty both lists, keeping their memory
    Nsim->scn->used = 0;

    galaxyInit(count, Nsim, 50, 10000, (vec3) {0, 0, 0});
}

typedef struct {
    int r; 
    int g; 
    int b;
} color;

color starcolor(float mass) {
    if (mass < 0.45) return (color) {255, 194, 128}; // Meaningfully - Professor Michael Bottom
    if (0.45 <= mass && mass < 0.8) return (color) {255, 222, 188}; //Kissed
    if (0.8 <= mass && mass < 1.04) return (color) {255, 240, 232}; //Get
    if (1.04 <= mass && mass < 1.4) return (color) {255, 249, 255}; //Feminism
    if (1.4 <= mass && mass < 2.1) return (color) {223, 229, 255}; //Accepting
    if (2.1 <= mass && mass < 16) return (color) {176, 197, 255}; // Boys
    if (16 <= mass) return (color) {159, 185, 255}; // Only
}

void starorthocamshot(cam Cam, nsim Sim, SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    float* screen = calloc(Cam.shot[0] * Cam.shot[1], sizeof(float));
    float* starmasses = calloc(Cam.shot[0] * Cam.shot[1], sizeof(float));

    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        screen[i] = 0;
    }

    for (int bod = 0; bod < Sim.bodies->used; bod ++) {
        body* B = Sim.bodies->pts[bod].Body;
        vec3 c = basechange(sub3(B->center, Cam.center), Cam.basis);
        float r = B->furthestPoint;
        int halfW = Cam.shot[0] / 2, halfH = Cam.shot[1] / 2;
        //if (c.x >= -r && c.x <= Cam.renderDistance + r &&
        if (c.x >= -r &&
            fabsf(c.y) <= halfW + 1 + r &&
            fabsf(c.z) <= halfH + 1 + r) {
            for (int i = 0; i < B->voxels.used; i++) {
                vec3 ph = intbasechange(sub3(B->voxels.pts[i], Cam.center), Cam);
                //if (ph.x < 0 || ph.x > Cam.renderDistance) continue;
                if (ph.x < 0 || ph.x > Cam.renderDistance * 2) continue;

                int x = halfW + (int)ph.y;
                int y = halfH - (int)ph.z;
                float brightness = fmax((1 - ph.x / Cam.renderDistance), 20.0f / 255);

                if (x >= 0 && x < Cam.shot[0] && y >= 0 && y < Cam.shot[1] &&
                    screen[y * Cam.shot[0] + x] < brightness) {
                    screen[y * Cam.shot[0] + x] = brightness;
                    starmasses[y * Cam.shot[0] + x] = Sim.bodies->pts[bod].m;                }
            }
        }
    }
    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        if (screen[i] > 0) {
            color starC = starcolor(starmasses[i] / (0.075f * Sim.mass / Sim.bodies->used) * 0.456f);
            float b = screen[i];
            SDL_Rect square = {
                (i % Cam.shot[0]) * Cam.pixelSize,
                (i / Cam.shot[0]) * Cam.pixelSize,
                Cam.pixelSize, Cam.pixelSize
            };
            SDL_SetRenderDrawColor(renderer, (int) (starC.r * b), (int) (starC.g * b), (int) (starC.b * b), 255);
            SDL_SetRenderDrawColor(renderer, starC.r, starC.g, starC.b, 255);
            SDL_RenderFillRect(renderer, &square);
        }
    }
    free(screen);
    free(starmasses);
}
//window rendering
int main(int argc, char* args[]) {

    srand((unsigned int)time(NULL));

    SDL_Window* window = NULL;
    SDL_Renderer* renderer = NULL;
    //you need SDL_Init to use any SDL commands! remember this plsssss
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        //SDL_GetError() returns -1 if there is an error
        printf("didn't work bro, here's why:%s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    else {
        window = SDL_CreateWindow("SDL Test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);

        if(window == NULL) {
            printf("window not work, here why %s\n", SDL_GetError());
            SDL_Quit();
            return 1;
        }
        else {
            //renderer checks for graphics card and stuff idk, this runs on GPU so better!
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
            if(renderer == NULL) {
                printf("renderer null bro here why: %s\n", SDL_GetError());
                SDL_DestroyWindow(window);
                SDL_Quit();
                return 1;
            }
            //SCENE STUFF HERE!
            VScene testscene;
            VSceneInit(&testscene);

            nbody bodies;
            nbodyInit(&bodies);

            nsim sim = {&bodies, &testscene, 0.125 * BASE_STEP, 1, 0};
            int stars1 = 1000;
            int stars2 = 2000;
        
            vec3 position1 = {150, 100, 50};
            galaxyInit(stars1, &sim, 75, 3000, position1);
            for (int i = 0; i < stars1; i++) {
                ptmass* P = &sim.bodies->pts[i];
                P->pos = add3(xRot(sub3(P->pos, position1), -45), position1);
                P->v = add3(xRot(P->v, -45), (vec3) {0, -2.5, 0});
            }
            vec3 position2 = {-50, -50, -150};
            galaxyInit(stars2, &sim, 100, 7000, position2);
            for (int i = stars1; i < stars1 + stars2; i++) {
                ptmass* P = &sim.bodies->pts[i];
                P->pos = add3(xRot(sub3(P->pos, position2), 30), position2);
                P->v = add3(xRot(P->v, 30), (vec3) {0, 0.5, 0});
            }

            cam testcam = {
                { {0.5f, 0, -0.866f}, {0, -1, 0}, {0.866f, 0, 0.5f} },
                {-200 * VIEW_SCALE, 0, 346.4f * VIEW_SCALE},
                {0, 0},  
                800 * VIEW_SCALE,
                &testscene
            };
            camSetResolution(&testcam, PIXEL_SIZE);
            
            cam startcam = testcam;
            
            if (TTF_Init() < 0) {
                printf("ttf: %s\n", TTF_GetError());
            }

            TTF_Font* font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 20);
            SDL_Texture* help = NULL;
            SDL_Rect helpRect = {10, 0, 0, 0};
            bool showHelp = true;

            if (font != NULL) {
                SDL_Surface* s = TTF_RenderUTF8_Blended(font,
                    "WASD move | Space/LShift up/down | Arrows look | +/- zoom | "
                    "1 slower  2 faster  3 reset | R new galaxy | H help | Esc quit",
                    (SDL_Color){200, 200, 200, 255});
                if (s != NULL) {
                    help = SDL_CreateTextureFromSurface(renderer, s);
                    helpRect.w = s->w;
                    helpRect.h = s->h;
                    helpRect.y = SCREEN_HEIGHT - s->h - 10;
                    SDL_FreeSurface(s);
                }
            } else {
                printf("font: %s\n", TTF_GetError());
            }

            bool running = true;
            SDL_Event e;

            Uint64 last = SDL_GetPerformanceCounter();
            float MOVE_SPEED = 60 * VIEW_SCALE;
            float TURN_SPEED = 120;
            //window loop
            while(running) {
                Uint64 now = SDL_GetPerformanceCounter();
                float dt = (float)(now - last) / SDL_GetPerformanceFrequency();
                last = now;
                if (dt > 0.1f) {
                    dt = 0.1f;
                }

                float move = MOVE_SPEED * dt;
                float rot  = TURN_SPEED * dt;

                while(SDL_PollEvent(&e)) {
                    
                    //close window sequence
                    if(e.type == SDL_QUIT || e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                        running = false;
                    }
                    if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                        SDL_Keycode k = e.key.keysym.sym;
                        if ((k == SDLK_EQUALS || k == SDLK_PLUS || k == SDLK_KP_PLUS) && testcam.pixelSize <= 16)
                            camSetResolution(&testcam, testcam.pixelSize * 2);   // zoom in
                        if ((k == SDLK_MINUS || k == SDLK_KP_MINUS) && testcam.pixelSize > 1)
                            camSetResolution(&testcam, testcam.pixelSize / 2);   // zoom out
                    }
                    if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                        SDL_Keycode k = e.key.keysym.sym;
                        if (k == SDLK_1) sim.tscale *= 0.5f;
                        if (k == SDLK_2) sim.tscale = fminf(sim.tscale * 2, BASE_STEP * 16);
                        if (k == SDLK_3) sim.tscale = 0.25 * BASE_STEP; 
                        if (k == SDLK_h) showHelp = !showHelp;
                        if (k == SDLK_r) {
                            galaxyRegen(3000, &sim);
                            //testcam = startcam;
                        }
                    }
                }
                //Motion controls
                if (true) {
                    //uint8 is an unsigned 8 bit integer! sdl thing for later notes
                    const Uint8* keys = SDL_GetKeyboardState(NULL);
                    //allows for multiple key presses.
                    if (keys[SDL_SCANCODE_W]) testcam.center = add3(testcam.center, scal3(move, testcam.basis[0]));
                    if (keys[SDL_SCANCODE_S]) testcam.center = sub3(testcam.center, scal3(move, testcam.basis[0]));
                    if (keys[SDL_SCANCODE_D]) testcam.center = add3(testcam.center, scal3(move, testcam.basis[1]));
                    if (keys[SDL_SCANCODE_A]) testcam.center = sub3(testcam.center, scal3(move, testcam.basis[1]));
                    if (keys[SDL_SCANCODE_SPACE])  testcam.center = add3(testcam.center, scal3(move, testcam.basis[2]));
                    if (keys[SDL_SCANCODE_LSHIFT]) testcam.center = sub3(testcam.center, scal3(move, testcam.basis[2]));

                    float turn = 0;
                    float pitch = 0;

                    if (keys[SDL_SCANCODE_LEFT])  turn -= rot;
                    if (keys[SDL_SCANCODE_RIGHT]) turn += rot;
                    if (keys[SDL_SCANCODE_UP])    pitch -= rot;
                    if (keys[SDL_SCANCODE_DOWN])  pitch += rot;

                    float h = testcam.renderDistance / 2;
                    vec3 oldForward = testcam.basis[0];

                    for (int i = 0; i < 3; i++)
                        testcam.basis[i] = zRot(testcam.basis[i], turn);

                    vec3 forward = rotateAround(testcam.basis[0], testcam.basis[1], pitch);
                    vec3 up      = rotateAround(testcam.basis[2], testcam.basis[1], pitch);
                    if (fabsf(forward.z) < 0.99f) {
                        testcam.basis[0] = forward;
                        testcam.basis[2] = up;
                    }
                    // keep the point h units ahead fixed
                    testcam.center = add3(testcam.center, scal3(h, sub3(oldForward, testcam.basis[0])));
                }
                
                //motion stuff here
                posUpdate(&sim);
                starorthocamshot(testcam, sim, renderer);
                if (showHelp && help != NULL) SDL_RenderCopy(renderer, help, NULL, &helpRect);
                SDL_RenderPresent(renderer);
            }

            for (int i = 0; i < testscene.used; i++) {
                PointsDelete(&testscene.pts[i]->voxels);
            }
            for (int i = 0; i < bodies.used; i++) free(bodies.pts[i].Body);
            nbodyDelete(&bodies);
            VSceneDelete(&testscene);
            if (help) SDL_DestroyTexture(help);
            if (font) TTF_CloseFont(font);
            TTF_Quit();
        }
    }
    SDL_DestroyRenderer(renderer);
    //releases memory
    SDL_DestroyWindow(window);
    //ends program
    SDL_Quit();
    return 0;
}