#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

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

const int SCREEN_WIDTH = 1600;
const int SCREEN_HEIGHT = 800;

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

List(vec3, Points)

//objects contain a list of points, then a list of faces which are pointers to 3 points. Hopefully this works? ahhh
/*
typedef struct face {
    vec3* a;
    vec3* b;
    vec3* c;
} face;

vec3 faceVec(face f) {
    return cross(add3(*f.b, scal3(-1, *f.a)), add3(*f.c, scal3(-1, *f.a)));
}

List(face, Faces)

typedef struct Object {
    vec3 center;
    float radius;
    Points points;
    Faces faces;
} obj;

PtrList(obj, Scene)

obj cubeInit(obj* object, vec3 center, float sideLen) {
    object->center = center;
    object->radius = sqrtf(2) * sideLen / 2;
    for (int x = -1; x <= 1; x += 2) {
        for (int y = -1; y <= 1; y += 2) {
            for (int z = -1; z <= 1; z += 2) {
                PointsAdd(&object->points, (vec3) {center.x + x * sideLen / 2, center.y + y * sideLen / 2, center.z + z * sideLen / 2});
    }}}
    
typedef struct Camera {
    vec3 direction;
    vec3 center;
    float distance;
    Scene* scn;
    float zoom;
} cam;
}
*/

//voxel system
typedef struct Body {
    Points voxels;
    vec3 center;
    float furthestPoint;
} body;
//only call before any points added
void bodyInit(body* B) {
    PointsInit(B->voxels);
    B.furthestPoint = 0;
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

/* OLD VERSION
void bodyHollow(body* b) {
    int used = 0;
    int indices[b->voxels.used];
    for (int i = 0; i < b->voxels.used; i++) {
        vec3 ph = b->voxels.pts[i];
        for (int x = -1; x <= 1; x += 2) {
            vec3 check = {ph.x + x, ph.y, ph.z};
            for (int j = 0; j < b->voxels.used; j++) {
                if (vecsame(b->voxels.pts[j], check)) {
                    goto nextIndex;
                }
            }
        }
        for (int y = -1; y <= 1; y += 2) {
            vec3 check = {ph.x, ph.y + y, ph.z};
            for (int j = 0; j < b->voxels.used; j++) {
                if (vecsame(b->voxels.pts[j], check)) {
                    goto nextIndex;
                }
            }
        }
        for (int z = -1; z <= 1; z += 2) {
            vec3 check = {ph.x, ph.y, ph.z + z};
            for (int j = 0; j < b->voxels.used; j++) {
                if (vecsame(b->voxels.pts[j], check)) {
                    goto nextIndex;
                }
            }
        }
        indices[i] = i;
        used += 1;
        nextIndex: ;
    }
    for (int i = 0; i < used; i++) {
        PointsRemove(&b->voxels, indices[i] - i);
    }
}
*/

PtrList(body, VScene)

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

void orthocamshot(cam Cam, SDL_Renderer* renderer) {
    int cell[2] = {(int) ceil(SCREEN_WIDTH / Cam.shot[0]), (int) ceil(SCREEN_HEIGHT / Cam.shot[1])};
    int screen[Cam.shot[0] * Cam.shot[1]];
    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        screen[i] = 0;
    }
    for (int bod = 0; bod < Cam.scn->used; bod ++) {
        body* B = Cam.scn->pts[bod];
        vec3 relativeB = basechange(B->center, Cam.basis);
        if (0 - B->furthestPoint <= B->center.x && B->center.x <= Cam.renderDistance + B->furthestPoint &&
            (Cam.shot[0] + 1) / (-2) - B->furthestPoint <= B->center.y && B->center.y <= (Cam.shot[0] + 1) / 2 + B->furthestPoint &&
            (Cam.shot[1] + 1) / (-2) - B->furthestPoint <= B->center.z && B->center.z <= (Cam.shot[1] + 1) / 2 + B->furthestPoint) {
            for (int i = 0; i < B->voxels.used; i++) {
                vec3 ph = intbasechange(B->voxels.pts[i], Cam);
                int x = ph.y - Cam.shot[0] / 2;
                int y = ph.z - Cam.shot[1] / 2;
                int color = (int) ((1 - (ph.x / Cam.renderDistance)) * 255);
                if (0 <= y < Cam.shot[1] && 0 <= x < Cam.shot[0] && screen[y * Cam.shot[x] + x] < color) {
                    screen[y * Cam.shot[x] + x] = color;
                }
            }
        }
    }
    for (int i = 0; i < Cam.shot[0] * Cam.shot[1]; i++) {
        SDL_Rect square = {(int) (SCREEN_WIDTH * (i % Cam.shot[0]) / Cam.shot[0]), (int) (SCREEN_HEIGHT * (i - (i % Cam.shot[0])) / Cam.shot[1]), cell[0], cell[1]};
        SDL_SetRenderDrawColor(renderer, screen[i], screen[i], screen[i], 255);
        SDL_RenderFillRect(renderer, &square);
    }
}

//OLD: idea for ray casting: rectangular prism moves forwards (1 unit thick) and checks for intersections only with objects which could have voxels in the space scanned
/*
void camdraw(body* B, cam Cam) {
    for (int i = 0; i < B->voxels.used; i++) {
        vec3 temp = basechange(temp, Cam.basis);
        if (1 <= temp.x <= Cam.renderDistance) {
            int color = (int) (255 * (temp.x / Cam.renderDistance));
            SDL_SetRenderDrawColor(renderer, color, color, color, 255);
            SDL_RenderFillRect()
        }
    }
}

void camshot(cam Cam) {
    for (int bod = 0; bod < Cam.scn->used; bod ++) {
        body* B = Cam.scn->pts[bod];
        vec3 relativeB = basechange(B->center, Cam.basis);
        if ()
    }
}
*/

VScene testscene;

int main(int argc, char* args[]) {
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
            
            bool running = true;
            SDL_Event e;

            int size = 50;
            int speed = 10;
            SDL_Rect square = {SCREEN_WIDTH / 2 - size/2, SCREEN_HEIGHT/2 - size/2, size, size};

            //window loop
            while(running) {
                while(SDL_PollEvent(&e)) {
                    //close window sequence
                    if(e.type == SDL_QUIT || e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                        running = false;
                    }

                }
                //uint8 is an unsigned 8 bit integer! sdl thing
                const Uint8* keys = SDL_GetKeyboardState(NULL);
                //allows for multiple key presses.
                if (keys[SDL_SCANCODE_LEFT])  square.x -= speed;
                if (keys[SDL_SCANCODE_RIGHT]) square.x += speed;
                if (keys[SDL_SCANCODE_UP])    square.y -= speed;
                if (keys[SDL_SCANCODE_DOWN])  square.y += speed;

                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderClear(renderer);

                SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
                SDL_RenderFillRect(renderer, &square);

                SDL_RenderPresent(renderer);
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