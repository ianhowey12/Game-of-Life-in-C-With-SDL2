#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL.h>


#define DEFAULT_FPS 120
int FPS = DEFAULT_FPS;

int appRunning = 0;
SDL_Window* window = NULL; SDL_Renderer* renderer = NULL; SDL_Texture* texture = NULL;

int numThreads = 10;

// rendering data storage
char* p; int pitch;

int threadIndices[100];
int* pthreadIndices[100];


// time and frame-based items
long long timeStorage;
long long nowSeconds = 0;
long long nowNanoseconds = 0;
double nowTime = 0.0;
long long lastFrameSeconds = 0;
long long lastFrameNanoseconds = 0;
double lastFrameTime = 0.0;
double frameTargetTime;
double deltaTime;
int frame = 0;

#define DEFAULT_ITERATIONS_PER_SECOND 50
int iterationsPerSecond = DEFAULT_ITERATIONS_PER_SECOND;


char mouseLeftDown = 0;
char mouseLeftUp = 0;
char mouseLeftOn = 0;
char mouseRightDown = 0;
char mouseRightUp = 0;
char mouseRightOn = 0;

char wDown = 0;
char aDown = 0;
char sDown = 0;
char dDown = 0;

char wUp = 0;
char aUp = 0;
char sUp = 0;
char dUp = 0;

char wOn = 0;
char aOn = 0;
char sOn = 0;
char dOn = 0;

char upDown = 0;
char leftDown = 0;
char downDown = 0;
char rightDown = 0;

char upUp = 0;
char leftUp = 0;
char downUp = 0;
char rightUp = 0;

char upOn = 0;
char leftOn = 0;
char downOn = 0;
char rightOn = 0;

#define WIDTH 1000
#define HEIGHT 600
#define HALF_WIDTH WIDTH / 2
#define HALF_HEIGHT HEIGHT / 2
#define DEFAULT_ZOOM 16
double zoom = DEFAULT_ZOOM; // number of pixels on screen per tile on grid
double cornerx = -1.0 * WIDTH / DEFAULT_ZOOM; // tileX value of pixel 0 on screen
double cornery = -1.0 * HEIGHT / DEFAULT_ZOOM; // tileY value of pixel 0 on screen

int mouseX; int mouseY; int lastMouseX; int lastMouseY; double mouseSpeedX; double mouseSpeedY;

unsigned char tileR[3] = { 0, 255, 100 };
unsigned char tileG[3] = { 0, 255, 0 };
unsigned char tileB[3] = { 0, 255, 0 };

char simulationRunning = 0;


// 65536-bucket list of idle "on" tile positions
int** X;
int** Y;
int* bucketSize;
int numTiles = 0;


// 65536-bucket list of counting "on" tile positions and their counts
int** cX;
int** cY;
int** cC;
int* cBucketSize;

long long startSeconds = 0;
long long startNanoseconds = 0;
long long endSeconds = 0;
long long endNanoseconds = 0;

struct timespec ts;


static void startTimer(void) {
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) {
        fputs("timespec_get failed!", stderr);
        exit(1);
    }
    startSeconds = (long long)ts.tv_sec;
    startNanoseconds = (long long)ts.tv_nsec;
}

static void stopTimer(void) {
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) {
        fputs("timespec_get failed!", stderr);
        exit(1);
    }
    endSeconds = (long long)ts.tv_sec;
    endNanoseconds = (long long)ts.tv_nsec;
    double diff = (double)endSeconds * 1000000000.0 + (double)endNanoseconds;
    diff -= (double)startSeconds * 1000000000.0 + (double)startNanoseconds;
    printf("Timer result: %lf\n", diff);
}

int initWindow(void) {
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        fprintf(stderr, "Error initializing SDL.\n");
        return 0;
    }
    window = SDL_CreateWindow(NULL, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_BORDERLESS);
    if (!window) { fprintf(stderr, "Error creating SDL window.\n"); return 0; }
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) { fprintf(stderr, "Error creating SDL renderer.\n"); return 0; }
    return 1;
}

void processInput() {
    SDL_Event event;

    mouseLeftDown = 0; mouseLeftUp = 0; mouseRightDown = 0; mouseRightUp = 0;
    lastMouseX = mouseX; lastMouseY = mouseY; mouseSpeedX = 0; mouseSpeedY = 0;
    upDown = 0; upUp = 0;
    leftDown = 0; leftUp = 0;
    downDown = 0; downUp = 0;
    rightDown = 0; rightUp = 0;
    wDown = 0; wUp = 0;
    aDown = 0; aUp = 0;
    sDown = 0; sUp = 0;
    dDown = 0; dUp = 0;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {

        case SDL_QUIT:
            appRunning = 0; break;

        case SDL_KEYDOWN:
            switch (event.key.keysym.sym) {
            case SDLK_w:
                if (!wOn) { wDown = 1; } wOn = 1; wUp = 0;
                break;
            case SDLK_a:
                if (!aOn) { aDown = 1; } aOn = 1; aUp = 0;
                break;
            case SDLK_s:
                if (!sOn) { sDown = 1; } sOn = 1; sUp = 0;
                break;
            case SDLK_d:
                if (!dOn) { dDown = 1; } dOn = 1; dUp = 0;
                break;
            case SDLK_UP:
                if (!upOn) { upDown = 1; } upOn = 1; upUp = 0;
                break;
            case SDLK_LEFT:
                if (!leftOn) { leftDown = 1; } leftOn = 1; leftUp = 0;
                break;
            case SDLK_DOWN:
                if (!downOn) { downDown = 1; } downOn = 1; downUp = 0;
                break;
            case SDLK_RIGHT:
                if (!rightOn) { rightDown = 1; } rightOn = 1; rightUp = 0;
                break;
            } break;

        case SDL_KEYUP:
            switch (event.key.keysym.sym) {
            case SDLK_w:
                if (wOn) { wUp = 1; } wOn = 0; wDown = 0;
                break;
            case SDLK_a:
                if (aOn) { aUp = 1; } aOn = 0; aDown = 0;
                break;
            case SDLK_s:
                if (sOn) { sUp = 1; } sOn = 0; sDown = 0;
                break;
            case SDLK_d:
                if (dOn) { dUp = 1; } dOn = 0; dDown = 0;
                break;
            case SDLK_UP:
                if (upOn) { upUp = 1; } upOn = 0; upDown = 0;
                break;
            case SDLK_LEFT:
                if (leftOn) { leftUp = 1; } leftOn = 0; leftDown = 0;
                break;
            case SDLK_DOWN:
                if (downOn) { downUp = 1; } downOn = 0; downDown = 0;
                break;
            case SDLK_RIGHT:
                if (rightOn) { rightUp = 1; } rightOn = 0; rightDown = 0;
                break;
            } break;

        case SDL_MOUSEMOTION:
            mouseX = event.motion.x;
            mouseY = event.motion.y;
            mouseSpeedX = event.motion.xrel;
            mouseSpeedY = event.motion.yrel; break;

        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_RIGHT) { if (!mouseRightOn) { mouseRightDown = 1; } mouseRightOn = 1; mouseRightUp = 0; }
            if (event.button.button == SDL_BUTTON_LEFT) { if (!mouseLeftOn) { mouseLeftDown = 1; } mouseLeftOn = 1; mouseLeftUp = 0; }

            break;

        case SDL_MOUSEBUTTONUP:
            if (event.button.button == SDL_BUTTON_RIGHT) { if (mouseRightOn) { mouseRightUp = 1; } mouseRightOn = 0; mouseRightDown = 0; }
            if (event.button.button == SDL_BUTTON_LEFT) { if (mouseLeftOn) { mouseLeftUp = 1; } mouseLeftOn = 0; mouseLeftDown = 0; }

            break;
        }
    }
}

void clearBuffer() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void delay() {
    if (nowTime - lastFrameTime < frameTargetTime) { SDL_Delay((int)((frameTargetTime - (nowTime - lastFrameTime)) / 1000000.0)); }

    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) {
        fputs("timespec_get failed!", stderr);
        exit(1);
    }

    double time = (double)((long long)ts.tv_sec) * 1000000000.0 + (double)((long long)ts.tv_nsec);
    deltaTime = (double)(time - lastFrameTime) / 1000000000.0; // multiply this value by /second values to convert to /frame values
}

void renderScreen() {
    SDL_RenderPresent(renderer);
}

void destroyWindow() {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

int hash(unsigned int x, unsigned int y) {
    return ((x >> 16) + (x % 65536) + (y >> 16) + (y % 65536)) % 65536;
}

// increment the tile within the bucket list at (x, y)
void incTile(int x, int y) {
    int bucket = hash(x, y);
    int* cXb = cX[bucket];
    int* cYb = cY[bucket];
    int* cCb = cC[bucket];
    int s = cBucketSize[bucket];

    char found = 0;
    int i = 0;
    for (; i < s; i++) {
        if (cXb[i] == x && cYb[i] == y) {
            found = 1; break;
        }
    }

    if (found) {
        // increment the count of the found "on" tile
        cCb[i]++;
    }
    else {
        // create a new "on" tile with count 1
        cBucketSize[bucket]++;
        int l = cBucketSize[bucket];
        if (l == 1) {
            int* ncXb = malloc(4);
            int* ncYb = malloc(4);
            int* ncCb = malloc(4);
            if (ncXb && ncYb && ncCb) {
                cX[bucket] = ncXb; cY[bucket] = ncYb; cC[bucket] = ncCb;
            }
            cX[bucket][0] = x;
            cY[bucket][0] = y;
            cC[bucket][0] = 1;
            numTiles++;
        }
        else {
            size_t size = sizeof(int) * l;
            int* ncXb = realloc(cXb, size);
            int* ncYb = realloc(cYb, size);
            int* ncCb = realloc(cCb, size);
            if (ncXb && ncYb && ncCb) {
                cX[bucket] = ncXb; cY[bucket] = ncYb; cC[bucket] = ncCb;
            }
            l--;
            cX[bucket][l] = x;
            cY[bucket][l] = y;
            cC[bucket][l] = 1;
            numTiles++;
        }
    }
}

// birth and death tiles using counts
void simulate(void) {

    // create new position arrays
    int** nX = calloc(65536, sizeof(int*));
    int** nY = calloc(65536, sizeof(int*));
    int* nBucketSize = calloc(65536, sizeof(int));
    numTiles = 0;

    for (int bucket = 0; bucket < 65536; bucket++) {

        int s = cBucketSize[bucket];
        int t = bucketSize[bucket];

        int* cXb = cX[bucket];
        int* cYb = cY[bucket];
        int* cCb = cC[bucket];
        int* Xb = X[bucket];
        int* Yb = Y[bucket];
        int* nXb = nX[bucket];
        int* nYb = nY[bucket];

        nXb = calloc(1, 4);
        nYb = calloc(1, 4);

        for (int i = 0; i < s; i++) {
            // determine if tile is in array (live cell)
            char found = 0;
            int j = 0;
            int x = cXb[i]; int y = cYb[i]; int c = cCb[i];
            for (; j < t; j++) {
                if (Xb[j] == x && Yb[j] == y) {
                    found = 1; break;
                }
            }

            if ((found && (c == 2 || c == 3)) || (!found && c == 3)) {
                // survival or birth: create a new "on" tile
                nBucketSize[bucket]++;
                int l = nBucketSize[bucket];
                if (l == 1) {
                    int* nnXb = malloc(4);
                    int* nnYb = malloc(4);
                    if (nnXb && nnYb) {
                        nX[bucket] = nnXb; nY[bucket] = nnYb;
                    }
                    nX[bucket][0] = x;
                    nY[bucket][0] = y;
                    numTiles++;
                }
                else {
                    size_t size = sizeof(int) * l;
                    int* nnXb = realloc(nX[bucket], size);
                    int* nnYb = realloc(nY[bucket], size);
                    if (nnXb && nnYb) {
                        nX[bucket] = nnXb; nY[bucket] = nnYb;
                    }
                    l--;
                    nX[bucket][l] = x;
                    nY[bucket][l] = y;
                    numTiles++;
                }
            }
        }
    }

    free(X);
    free(Y);
    free(bucketSize);
    X = nX;
    Y = nY;
    bucketSize = nBucketSize;
}

// calculate next "on" tile positions
void iterate(void) {

    // clear all the counts
    for (int bucket = 0; bucket < 65536; bucket++) {
        //free(cX[bucket]);
        //free(cY[bucket]);
        //free(cC[bucket]);
        cX[bucket] = NULL;
        cY[bucket] = NULL;
        cC[bucket] = NULL;
        cBucketSize[bucket] = 0;
    }

    for (int bucket = 0; bucket < 65536; bucket++) {
        int s = bucketSize[bucket];
        for (int i = 0; i < s; i++) {
            int x = X[bucket][i];
            int y = Y[bucket][i];

            // increment all 8 surrounding tile counts
            incTile(x + 1, y);
            incTile(x - 1, y);
            incTile(x, y - 1);
            incTile(x, y + 1);
            incTile(x - 1, y - 1);
            incTile(x - 1, y + 1);
            incTile(x + 1, y - 1);
            incTile(x + 1, y + 1);
        }
    }

    // birth and death tiles using counts
    simulate();
}

char getIdleTileValue(int x, int y) {
    int bucket = hash(x, y);
    int* Xb = X[bucket];
    int* Yb = Y[bucket];
    int s = bucketSize[bucket];

    char found = 0;
    int i = 0;
    for (; i < s; i++) {
        if (Xb[i] == x && Yb[i] == y) {
            return 1;
        }
    }
    return 0;
}

void toggleTile(int x, int y) {
    int bucket = hash(x, y);
    int s = bucketSize[bucket];

    char found = 0;
    int i = 0;
    for (; i < s; i++) {
        if (X[bucket][i] == x && Y[bucket][i] == y) {
            found = 1; break;
        }
    }

    if (found) {
        // delete the found "on" tile
        bucketSize[bucket]--;
        int l = bucketSize[bucket];
        for (int j = i; j < l; j++) {
            X[bucket][j] = X[bucket][j + 1];
            Y[bucket][j] = Y[bucket][j + 1];
        }
        size_t size = sizeof(int) * l;
        int* nXb = realloc(X[bucket], size);
        int* nYb = realloc(Y[bucket], size);
        if (nXb && nYb) {
            X[bucket] = nXb; Y[bucket] = nYb;
        }
        numTiles--;
    }
    else {
        // create a new "on" tile
        bucketSize[bucket]++;
        int l = bucketSize[bucket];
        size_t size = sizeof(int) * l;
        if (l == 1) {
            int* nXb = malloc(size);
            int* nYb = malloc(size);
            if (nXb && nYb) {
                X[bucket] = nXb; Y[bucket] = nYb;
            }
            X[bucket][0] = x;
            Y[bucket][0] = y;
            numTiles++;
            return;
        }
        int* nXb = realloc(X[bucket], size);
        int* nYb = realloc(Y[bucket], size);
        if (nXb && nYb) {
            X[bucket] = nXb; Y[bucket] = nYb;
        }
        l--;
        X[bucket][l] = x;
        Y[bucket][l] = y;
        numTiles++;
    }
}

void updateVars() {

    double prevzoom = 0.0;
    double nx = 0.0;
    double ny = 0.0;
    double cx = 0.0;
    double cy = 0.0;

    // mouse dragging
    if (mouseRightOn) {
        cornerx -= (double)mouseSpeedX / zoom;
        cornery -= (double)mouseSpeedY / zoom;
    }

    // zooming
    if (aOn && deltaTime < 0.1) {
        if (zoom <= 100.0) {
            prevzoom = zoom;
            zoom *= 1.0 + 1.0005 * deltaTime;
            double tileX = (double)lastMouseX / prevzoom + cornerx;
            double tileY = (double)lastMouseY / prevzoom + cornery;
            cornerx = tileX - (double)lastMouseX / zoom;
            cornery = tileY - (double)lastMouseY / zoom;
        }
    }
    if (sOn) {
        if (zoom >= 1.0 / (double)(1 << 23)) {
            prevzoom = zoom;
            zoom /= 1.0 + 1.0005 * deltaTime;
            double tileX = (double)lastMouseX / prevzoom + cornerx;
            double tileY = (double)lastMouseY / prevzoom + cornery;
            cornerx = tileX - (double)lastMouseX / zoom;
            cornery = tileY - (double)lastMouseY / zoom;
        }
    }


    if (upDown) {
        prevzoom = zoom;
        zoom *= 1.6;
        cornerx = (double)HALF_WIDTH - (((double)HALF_WIDTH - cornerx) / prevzoom) * zoom;
        cornery = (double)HALF_HEIGHT - (((double)HALF_HEIGHT - cornery) / prevzoom) * zoom;
    }
    if (downDown) {
        prevzoom = zoom;
        zoom /= 1.6;
        cornerx = (double)HALF_WIDTH - (((double)HALF_WIDTH - cornerx) / prevzoom) * zoom;
        cornery = (double)HALF_HEIGHT - (((double)HALF_HEIGHT - cornery) / prevzoom) * zoom;
    }

    // toggling tiles
    if (mouseLeftDown) {
        int tileX = floor((double)lastMouseX / zoom + cornerx);
        int tileY = floor((double)lastMouseY / zoom + cornery);
        toggleTile(tileX, tileY);
    }

    // toggle play/pause simulation
    if (dDown) {
        simulationRunning = !simulationRunning;
    }
}

void renderBuffer(void) {

    if (simulationRunning) {
        if (lastFrameNanoseconds * iterationsPerSecond / 1000000000 < nowNanoseconds * iterationsPerSecond / 1000000000 || lastFrameSeconds < nowSeconds) {
            iterate();
        }
    }

    int pi;
    
    // for each pixel
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            double tileX = floor((double)x / zoom + cornerx);
            double tileY = floor((double)y / zoom + cornery);
            pi = (y * WIDTH + x) * 4;

            // color pixel according to tile's value
            if (tileX <= -2147483649.0 || tileX >= 2147483648.0 || tileY <= -2147483649.0 || tileY >= 2147483648.0) {
                p[pi + 2] = tileR[2]; p[pi + 1] = tileG[2]; p[pi] = tileB[2];
            }
            else {
                if (getIdleTileValue(tileX, tileY)) {
                    p[pi + 2] = tileR[1]; p[pi + 1] = tileG[1]; p[pi] = tileB[1];
                }
                else {
                    p[pi + 2] = tileR[0]; p[pi + 1] = tileG[0]; p[pi] = tileB[0];
                }
            }
        }
    }
}


void setup(void) {
    frameTargetTime = 1000000000.0 / (double)DEFAULT_FPS;

    bucketSize = calloc(65536, 4);
    X = calloc(65536, sizeof(int*));
    Y = calloc(65536, sizeof(int*));

    cBucketSize = calloc(65536, 4);
    cX = calloc(65536, sizeof(int*));
    cY = calloc(65536, sizeof(int*));
    cC = calloc(65536, sizeof(int*));
}

int main(void) {

    setup();

    appRunning = initWindow();

    p = (char*)malloc(sizeof(char) * WIDTH * HEIGHT * 4);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);

    for (int i = 0; i < numThreads; i++) { threadIndices[i] = i; pthreadIndices[i] = &threadIndices[i]; }

    while (appRunning) {
        if (timespec_get(&ts, TIME_UTC) != TIME_UTC) {
            fputs("timespec_get failed!", stderr);
            exit(1);
        }
        lastFrameSeconds = nowSeconds;
        lastFrameNanoseconds = nowNanoseconds;
        lastFrameTime = nowTime;
        nowSeconds = (long long)ts.tv_sec;
        nowNanoseconds = (long long)ts.tv_nsec;
        nowTime = (double)nowSeconds * 1000000000.0 + (double)nowNanoseconds;

        frame++;
        renderScreen();
        processInput();
        updateVars();
        clearBuffer();
        SDL_LockTexture(texture, NULL, &p, &pitch);
        renderBuffer();
        SDL_UnlockTexture(texture);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        
        delay();

        //printf("Tiles: %i\n", numTiles);
        //printf("FPS: %f\n", 1.0f / deltaTime);
    }
    destroyWindow();
    return 0;
}
