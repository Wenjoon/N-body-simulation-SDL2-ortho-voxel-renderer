#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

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

const int SCREEN_WIDTH = 1080;
const int SCREEN_HEIGHT = 720;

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
//assumes points are defined
void bodyAutoCenter(body* b) {
    vec3 avg = {0, 0, 0};
    for (int x = 0; x < b->voxels.used; x++) {
        avg = add3(avg, b->voxels.pts[x]);
    }
    b->center = scal3(1 / (b->voxels.used + 1), avg);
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
//PLEASE CALL THIS AS LITTLE AS POSSIBLE, AND ONLY BEFORE ANY ROTATION + TRANSLATION IS DONE! my code is inefficient as fuck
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

PtrList(body, VScene)

typedef struct Camera {
    vec3 basis[3];
    float focalLength;
    vec3 center;
    float renderDistance;
    VScene* scn;
    float zoom; //standard is 1, multiplied by basis vectors for stuff
} cam;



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