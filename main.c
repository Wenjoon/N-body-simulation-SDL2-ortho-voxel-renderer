#include <SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

const int SCREEN_WIDTH = 1080;
const int SCREEN_HEIGHT = 720;

int main(int argc, char* args[]) {
    SDL_Window* window = NULL;
    SDL_Surface* screenSurface = NULL;
    //you need SDL_Init to use any SDL commands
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
            //makes pointer to window surface so it can be modified
            screenSurface = SDL_GetWindowSurface(window);
            SDL_FillRect(screenSurface, NULL, SDL_MapRGB(screenSurface->format, 0xFF, 0xFF, 0xFF));
            SDL_UpdateWindowSurface(window);
            bool running = true;
            SDL_Event e;
            //keeps window open without using SDL_Delay
            while(running) {
                while(SDL_PollEvent(&e)) {
                    if(e.type == SDL_QUIT || e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                        running = false;
                    }
                }
                SDL_Delay(20);
            }
        }
    }
    //releases memory
    SDL_DestroyWindow(window);
    //ends program
    SDL_Quit();
    return 0;
}