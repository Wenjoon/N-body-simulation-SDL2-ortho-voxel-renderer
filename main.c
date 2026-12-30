#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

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


const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 800;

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
} cam;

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

    int cell[2] = {(int) ceil(SCREEN_WIDTH / Cam.shot[0]), (int) ceil(SCREEN_HEIGHT / Cam.shot[1])};
    int screen[Cam.shot[0] * Cam.shot[1]];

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
                int color = fmax((int)((1 - ph.x / Cam.renderDistance) * 255), 25);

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
                SCREEN_WIDTH * (i % Cam.shot[0]) / Cam.shot[0],
                SCREEN_HEIGHT * (i / Cam.shot[0]) / Cam.shot[1],
                cell[0], cell[1]
            };
            SDL_SetRenderDrawColor(renderer, screen[i], screen[i], 0, 255);
            SDL_RenderFillRect(renderer, &square);
        }
    }
}

//NEW SECTION: N-body simulation, defaulting to kg & meters
const float G = 6.67430e-11f;

typedef struct pointmass {
    body* Body;
    vec3 v;
    vec3 a;
    float m;
} ptmass;

List(ptmass, nbody)

typedef struct nbodysim {
    nbody* bodies;
    VScene* scn;
    float rscale;
    float tscale;
    float visualUpscale;
} nsim;

void solarInit(vec3 pos, vec3 v, float m, nsim* Nsim) {
    float radius = fmaxf(2.0f, Nsim->visualUpscale * cbrtf(m / 5.97e24f));
    sphere* S = malloc(sizeof(sphere));
    sphereInit(S, scal3(Nsim->rscale, pos), radius, Nsim->scn);
    ptmass P = { &S->Body, pos, v, {0, 0, 0}, m };
    nbodyAdd(Nsim->bodies, P);
}

float dist(vec3 a, vec3 b) {
    return mag3(sub3(a, b));
}
//force felt at pos from P
vec3 gforce(vec3 pos, ptmass P) {
    return scal3((G * P.m) / powf(dist(pos, P.Body->center), 2), vecnorm(sub3(P.Body->center, pos)))
}

/*
void posUpdate(nsim* Nsim) {
    ptmass* p = Nsim->bodies->pts;
    float r = Nsim->rscale;
    float t = Nsim->tscale;
    for (int i = 0; i < Nsim->bodies->used; i++) {
        vec3 ai = Nsim->bodies->pts[i].a;
        vec3 vi = Nsim->bodies->pts[i].v;
        vec3 posi = Nsim->bodies->pts[i].Body->center;

        vec3* a = &Nsim->bodies->pts[i].a;
        vec3* vi = &Nsim->bodies->pts[i].v;
        vec3* posi = &Nsim->bodies->pts[i].Body->center;

        *a = (vec3) {0, 0, 0};
        *v = (vec3) {0, 0, 0};

        //force sum:
        for (int q = 0; q < Nsim->bodies->used; q++) {
            if (q == i) continue;
            *a = add3(*a, gforce(*posi, Nsim->bodies->pts[q]))
        }
        *a = scal3(1 / Nsim->bodies->pts->m, *a);

        //velocity & position update:
        *v = add3(*v, scal3(t, ai));
        *posi = add3(*posi, scal3(t, vi));
    }
}
*/

void posUpdate(nsim* Nsim) {
    ptmass* p = Nsim->bodies->pts;
    int n = Nsim->bodies->used;

    for (int i = 0; i < n; i++) {
        p[i].a = (vec3){0, 0, 0};
        for (int q = 0; q < n; q++) {
            if (q != i) {
                p[i].a = add3(p[i].a, gforce(p[i].pos, p[q]));
            }
        }
    }
    for (int i = 0; i < n; i++) {
        p[i].v = add3(p[i].v, scal3(Nsim->tscale, p[i].a));
        p[i].pos = add3(p[i].pos, scal3(Nsim->tscale, p[i].v));
        vec3 target = scal3(Nsim->rscale, p[i].pos);
        bodytranslate(p[i].Body, sub3(target, p[i].Body->center));
    }
}

vec3 weightedavgpos(vec3 A, float M1, vec3 B, float M2) {
    return scal3(1 / (M1 + M2), add3(scal3(M1, A), scal3(M2, B)));
}

vec3 wtdAvgPtMassList(nbody* set) {
    vec3 r = {0, 0, 0}
    float m = 0
    for (int i = 0; i < set->used; i++) {
        r = weightedavgpos(set->pts[i].body->center, set->pts[i].m, r, m);
        m = m + set->pts[i].m;
    }
    return r;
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

            int Nbodies = 3;
            float masses[Nbodies];
            float radii[Nbodies];
            vec3 initialR[Nbodies];



            cam testcam = {
                {(vec3) {1, 0, 0}, (vec3) {0, 1, 0}, (vec3) {0, 0, 1}}, 
                (vec3) {-100, 0, 0},
                {200, 200},
                200,
                &testscene
            };
            
            bool running = true;
            SDL_Event e;

            Uint64 last = SDL_GetPerformanceCounter();
            float MOVE_SPEED = 60; 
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

                }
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

                if (keys[SDL_SCANCODE_LEFT])  turn += rot;
                if (keys[SDL_SCANCODE_RIGHT]) turn -= rot;
                if (keys[SDL_SCANCODE_UP])    pitch += rot;
                if (keys[SDL_SCANCODE_DOWN])  pitch -= rot;

                for (int i = 0; i < 3; i++) {
                    testcam.basis[i] = zRot(testcam.basis[i], turn);
                }
                vec3 john = scal3(-1 * testcam.renderDistance / 2, testcam.basis[0]);
                testcam.center = add3(testcam.center, sub3(zRot(john, turn), john));

                vec3 forward = rotateAround(testcam.basis[0], testcam.basis[1], pitch);
                vec3 up = rotateAround(testcam.basis[2], testcam.basis[1], pitch);

                // stop before looking straight up or down
                if (fabsf(forward.z) < 0.99) {
                    testcam.basis[0] = forward;
                    testcam.basis[2] = up;
                    testcam.center = add3(testcam.center, sub3(rotateAround(john, testcam.basis[1], pitch), john));
                }

                //motion stuff here

                

                orthocamshot(testcam, renderer);

                SDL_RenderPresent(renderer);
            }

            for (int i = 0; i < testscene.used; i++) {
                PointsDelete(&testscene.pts[i]->voxels);
            }
        }
    }
    SDL_DestroyRenderer(renderer);
    //releases memory
    SDL_DestroyWindow(window);
    //ends program
    SDL_Quit();
    return 0;
}

/* TEST STUFF DO NOT EDIT!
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

            int joshes = 200;
            int speeds[joshes];
            cube josh[joshes];
            vec3 joshangle[joshes];
            int min = -100;
            int max = 100;
            int speedM = 5;

            for (int i = 0; i < joshes; i++) {
                speeds[i] = (rand() % speedM);
                joshangle[i] = (vec3) {
                        (rand() % (max - min + 1)) + min, 
                        (rand() % (max - min + 1)) + min, 
                        (rand() % (max - min + 1)) + min
                    };
                cubeInit(
                    &josh[i], 
                    (vec3) {
                        2 * ((rand() % (max - min + 1)) + min), 
                        2 * ((rand() % (max - min + 1)) + min), 
                        2 * ((rand() % (max - min + 1)) + min)
                    },
                    (rand() % (25 - 1 + 1)) + 1, 
                    &testscene
                );
                bodyrotate(
                    &josh[i].Body, 
                    joshangle[i],
                    30
                );
            }

            cam testcam = {
                {(vec3) {1, 0, 0}, (vec3) {0, 1, 0}, (vec3) {0, 0, 1}}, 
                (vec3) {-100, 0, 0},
                {200, 200},
                200,
                &testscene
            };
            
            bool running = true;
            SDL_Event e;

            Uint64 last = SDL_GetPerformanceCounter();
            float MOVE_SPEED = 60; 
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

                }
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

                if (keys[SDL_SCANCODE_LEFT])  turn += rot;
                if (keys[SDL_SCANCODE_RIGHT]) turn -= rot;
                if (keys[SDL_SCANCODE_UP])    pitch += rot;
                if (keys[SDL_SCANCODE_DOWN])  pitch -= rot;

                for (int i = 0; i < 3; i++) {
                    testcam.basis[i] = zRot(testcam.basis[i], turn);
                }
                vec3 john = scal3(-1 * testcam.renderDistance / 2, testcam.basis[0]);
                testcam.center = add3(testcam.center, sub3(zRot(john, turn), john));

                vec3 forward = rotateAround(testcam.basis[0], testcam.basis[1], pitch);
                vec3 up = rotateAround(testcam.basis[2], testcam.basis[1], pitch);

                // stop before looking straight up or down
                if (fabsf(forward.z) < 0.99) {
                    testcam.basis[0] = forward;
                    testcam.basis[2] = up;
                    testcam.center = add3(testcam.center, sub3(rotateAround(john, testcam.basis[1], pitch), john));
                }

                //motion stuff here

                for (int i = 0; i < joshes; i++) {
                    if (bodyinshot(&josh[i].Body, testcam)) {
                        bodyrotate(&josh[i].Body, joshangle[joshes - i - 1], speeds[i] + 1);
                    }
                }

                orthocamshot(testcam, renderer);

                SDL_RenderPresent(renderer);
            }

            for (int i = 0; i < testscene.used; i++) {
                PointsDelete(&testscene.pts[i]->voxels);
            }
        }
    }
    SDL_DestroyRenderer(renderer);
    //releases memory
    SDL_DestroyWindow(window);
    //ends program
    SDL_Quit();
    return 0;
}
*/