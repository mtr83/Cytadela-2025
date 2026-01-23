/*
  File name: CSDLClass.cpp
  Copyright: (C) 2005 - 2013 Tomasz Kazmierczak
  Modified: 2025 - SDL2 Migration

  This file is part of Cytadela

 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program. If not, see <http://www.gnu.org/licenses/>.  *

*/

#include "CSDLClass.h"
#include "videoplayer.h"
#include <memory.h>

CSDLClass *CSDLClass::instance() {
  static CSDLClass inst;
  return &inst;
}

// init/free functions
CSDLClass::CSDLClass()
    : mWindow(nullptr), mGLContext(nullptr), mRenderer(nullptr),
      mRenderTarget(nullptr), mJoystick(nullptr), mMusic(nullptr),
      mAudioAvailable(false), mAudioEnabled(true), mLoadedSoundsCount(0),
      mMenuMouseXPos(0), mMenuMouseYPos(0), mLastMouseInputTime(0),
      mLastJoyInputTime(0), mScreenSizesCount(0), mScreenSizes(nullptr),
      mScreenMode(FullScreen), mCurrentVideoMode(Mode2D),
      mCurrentWidth(CSDL_DEFAULT_SCREEN_W),
      mCurrentHeight(CSDL_DEFAULT_SCREEN_H) {
  memset(mSounds, 0, sizeof(mSounds));
}

bool CSDLClass::init() {
  // SDL2: Initialization flags (SDL_INIT_EVENTTHREAD removed,
  // SDL_INIT_NOPARACHUTE removed)
  uint32_t flags =
      SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_TIMER | SDL_INIT_AUDIO;
  if (SDL_Init(flags) < 0) {
    fprintf(stderr, "!SDL_Init(): %s\n", SDL_GetError());
    return false;
  }

  // SDL2: Get native desktop resolution
  SDL_DisplayMode displayMode;
  static char nativeW[16], nativeH[16];
  static int32_t nativeWidth = 1920, nativeHeight = 1080; // fallback
  if (SDL_GetCurrentDisplayMode(0, &displayMode) == 0) {
    nativeWidth = displayMode.w;
    nativeHeight = displayMode.h;
    fprintf(stdout,
            "Cytadela 2025: Native display resolution detected: %dx%d\n",
            nativeWidth, nativeHeight);
  }
  snprintf(nativeW, sizeof(nativeW), "%d", nativeWidth);
  snprintf(nativeH, sizeof(nativeH), "%d", nativeHeight);

  static ScreenSize sizes[] = {
      // Native resolution first for true fullscreen
      {{nativeW, nativeH}, {0, 0}, true}, // Will be filled in below
      {{CSDL_DEFAULT_SCREEN_W_TXT, CSDL_DEFAULT_SCREEN_H_TXT},
       {CSDL_DEFAULT_SCREEN_W, CSDL_DEFAULT_SCREEN_H},
       true},
      {{"800", "600"}, {800, 600}, true},
      {{"1024", "768"}, {1024, 768}, true},
      {{"1152", "864"}, {1152, 864}, true},
      {{"1280", "720"}, {1280, 720}, true},
      {{"1280", "800"}, {1280, 800}, true},
      {{"1280", "960"}, {1280, 960}, true},
      {{"1280", "1024"}, {1280, 1024}, true},
      {{"1366", "768"}, {1366, 768}, true},
      {{"1600", "1024"}, {1600, 1024}, true},
      {{"1600", "1200"}, {1600, 1200}, true},
      {{"1920", "1080"}, {1920, 1080}, true},
      {{"1920", "1200"}, {1920, 1200}, true},
      {{"2048", "1536"}, {2048, 1536}, true},
      {{"2560", "1440"}, {2560, 1440}, true},
      {{"3440", "1440"}, {3440, 1440}, true},
      {{"3840", "2160"}, {3840, 2160}, true}};
  // Set native resolution in first entry
  sizes[0].resolution[0] = nativeWidth;
  sizes[0].resolution[1] = nativeHeight;

  // SDL2: All display modes are available (no need to check SDL_VideoModeOK)
  mScreenSizesCount = sizeof(sizes) / sizeof(ScreenSize);
  mScreenSizes = sizes;

  SDL_ShowCursor(SDL_DISABLE);

  // if there is a joystick then we enable it's events and open it
  mJoystick = nullptr;
  if (SDL_NumJoysticks() > 0) {
    SDL_JoystickEventState(SDL_ENABLE);
    mJoystick = SDL_JoystickOpen(0);
  }

  // audio initialization using SDL2_mixer
  if (Mix_OpenAudio(44100, AUDIO_S16, 2, 4096) == 0)
    mAudioAvailable = true;
  else
    fprintf(stderr, "!Mix_OpenAudio(44100, AUDIO_S16, 2, 4096): %s\n",
            Mix_GetError());

  mMenuMouseXPos = 0;
  mMenuMouseYPos = 0;
  return true;
}

bool CSDLClass::switchVideoMode(int32_t width, int32_t height, VideoMode vmode,
                                ScreenMode smode) {
  if (smode != NoChange)
    mScreenMode = smode;

  // SDL2: Destroy existing window/context/renderer
  if (mGLContext) {
    SDL_GL_DeleteContext(mGLContext);
    mGLContext = nullptr;
  }
  if (mRenderer) {
    SDL_DestroyRenderer(mRenderer);
    mRenderer = nullptr;
  }
  if (mWindow) {
    SDL_DestroyWindow(mWindow);
    mWindow = nullptr;
  }

  // SDL2: Build window flags
  Uint32 windowFlags = SDL_WINDOW_SHOWN;
  if (mScreenMode == FullScreen) {
    windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
  } else {
    windowFlags |= SDL_WINDOW_RESIZABLE;
  }

  switch (vmode) {
  case Mode2D: {
    // 2D mode: Use SDL_Renderer for menu rendering
    mWindow =
        SDL_CreateWindow("Cytadela 2025", SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED, width, height, windowFlags);
    if (!mWindow) {
      fprintf(stderr, "!SDL_CreateWindow(%d, %d, 2D): %s\n", width, height,
              SDL_GetError());
      return false;
    }
    mRenderer = SDL_CreateRenderer(
        mWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!mRenderer) {
      fprintf(stderr, "!SDL_CreateRenderer(): %s\n", SDL_GetError());
      SDL_DestroyWindow(mWindow);
      mWindow = nullptr;
      return false;
    }
    // SDL2: Set logical size for proper scaling on window resize
    // This maintains the game's designed 640x480 aspect ratio
    SDL_RenderSetLogicalSize(mRenderer, 640, 480);
    mCurrentVideoMode = Mode2D;
    break;
  }
  case Mode3D: {
    // 3D mode: Use OpenGL context
    windowFlags |= SDL_WINDOW_OPENGL;

    // SDL2: Set OpenGL attributes before creating window
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 1);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_BLUE_SIZE, 8);

    mWindow =
        SDL_CreateWindow("Cytadela 2025", SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED, width, height, windowFlags);
    if (!mWindow) {
      fprintf(stderr, "!SDL_CreateWindow(%d, %d, 3D): %s\n", width, height,
              SDL_GetError());
      return false;
    }
    mGLContext = SDL_GL_CreateContext(mWindow);
    if (!mGLContext) {
      fprintf(stderr, "!SDL_GL_CreateContext(): %s\n", SDL_GetError());
      SDL_DestroyWindow(mWindow);
      mWindow = nullptr;
      return false;
    }
    // Enable VSync
    SDL_GL_SetSwapInterval(1);
    mCurrentVideoMode = Mode3D;
    break;
  }
  }

  mCurrentWidth = width;
  mCurrentHeight = height;
  return true;
}

void CSDLClass::free() {
  freeSounds();
  Mix_CloseAudio();
  if (mJoystick != nullptr)
    SDL_JoystickClose(mJoystick);
  // SDL2: No SDL_WM_GrabInput, use SDL_SetRelativeMouseMode
  SDL_SetRelativeMouseMode(SDL_FALSE);
  SDL_ShowCursor(SDL_ENABLE);

  if (mGLContext) {
    SDL_GL_DeleteContext(mGLContext);
    mGLContext = nullptr;
  }
  if (mRenderer) {
    SDL_DestroyRenderer(mRenderer);
    mRenderer = nullptr;
  }
  if (mWindow) {
    SDL_DestroyWindow(mWindow);
    mWindow = nullptr;
  }
  SDL_Quit();
}

// input functions
void CSDLClass::delayInput() {
  uint32_t time = SDL_GetTicks();
  mLastMouseInputTime = time;
  mLastJoyInputTime = time;
}

void CSDLClass::clearEventQueue() {
  SDL_Event event;
  while (SDL_PollEvent(&event))
    ;
}

SDL_Keycode CSDLClass::readInputMenu() {
  uint32_t time = SDL_GetTicks();
  SDL_Event event;
  // check if there are any events
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_KEYDOWN: {
      switch (event.key.keysym.sym) {
      case SDLK_KP_ENTER:
        fprintf(stderr, "[INPUT] Keyboard: KP_ENTER -> RETURN\n");
        return SDLK_RETURN;
      case SDLK_ESCAPE:
      case SDLK_RETURN:
      case SDLK_SPACE:
      case SDLK_UP:
      case SDLK_DOWN:
      case SDLK_LEFT:
      case SDLK_RIGHT:
        fprintf(stderr, "[INPUT] Keyboard: key=%d\n",
                (int)event.key.keysym.sym);
        return event.key.keysym.sym;
      default:
        break;
      }
      break;
    }

    case SDL_MOUSEMOTION: {
      mMenuMouseYPos += event.motion.yrel;
      if (mMenuMouseYPos > 30) {
        mMenuMouseYPos = 0;
        return SDLK_DOWN;
      }
      if (mMenuMouseYPos < -30) {
        mMenuMouseYPos = 0;
        return SDLK_UP;
      }
      mMenuMouseXPos += event.motion.xrel;
      if (mMenuMouseXPos > 30) {
        mMenuMouseXPos = 0;
        return SDLK_RIGHT;
      }
      if (mMenuMouseXPos < -30) {
        mMenuMouseXPos = 0;
        return SDLK_LEFT;
      }
      break;
    }

    case SDL_QUIT:
      // SDL2: Handle window close button
      return SDLK_ESCAPE;

    case SDL_WINDOWEVENT:
      // SDL2: Handle window resize (macOS fullscreen via green button)
      if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
          event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
        mCurrentWidth = event.window.data1;
        mCurrentHeight = event.window.data2;
        fprintf(stderr, "[WINDOW] Resized to %dx%d\n", mCurrentWidth,
                mCurrentHeight);
      }
      break;

    default:
      break;
    }
  }

  // get joystick input
  if (mJoystick != nullptr) {
    int16_t y = SDL_JoystickGetAxis(mJoystick, 1);
    bool joyBtnPressed = (bool)SDL_JoystickGetButton(mJoystick, 0);
    // if there is no input from joy we don't delay its next input
    if (y < 3200 && y > -3200 && !joyBtnPressed) {
      mLastJoyInputTime = time - 250;
      return SDLK_UNKNOWN;
    }

    // delay of movement and 'fire' repetition
    if (time - mLastJoyInputTime < 250)
      return SDLK_UNKNOWN;
    mLastJoyInputTime = time;
    // button
    if (joyBtnPressed) {
      fprintf(stderr, "[INPUT] Joystick button 0 -> RETURN\n");
      return SDLK_RETURN;
    }
    // axes
    if (y > 3200) {
      fprintf(stderr, "[INPUT] Joystick axis Y=%d -> DOWN\n", y);
      return SDLK_DOWN;
    }
    if (y < -3200) {
      fprintf(stderr, "[INPUT] Joystick axis Y=%d -> UP\n", y);
      return SDLK_UP;
    }
  }
  return SDLK_UNKNOWN;
}

void CSDLClass::readInputGame(InputArray *inputArray) {
  SDL_Event event;
  // check if there are any events
  uint32_t readCounter = 0;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_KEYDOWN: {
      if (readCounter == 5)
        break;
      inputArray->key[readCounter] = event.key.keysym.sym;
      inputArray->status[readCounter] = true;
      ++readCounter;
      break;
    }
    case SDL_KEYUP: {
      if (readCounter == 5)
        break;
      inputArray->key[readCounter] = event.key.keysym.sym;
      inputArray->status[readCounter] = false;
      ++readCounter;
      break;
    }
    case SDL_MOUSEMOTION: {
      inputArray->mouseX = event.motion.xrel;
      inputArray->mouseY = event.motion.yrel;
      break;
    }
    case SDL_QUIT:
      // SDL2: Handle window close - treat as escape
      inputArray->key[readCounter] = SDLK_ESCAPE;
      inputArray->status[readCounter] = true;
      ++readCounter;
      break;
    case SDL_WINDOWEVENT:
      // SDL2: Handle window resize (macOS fullscreen via green button)
      if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
          event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
        mCurrentWidth = event.window.data1;
        mCurrentHeight = event.window.data2;
        fprintf(stderr, "[WINDOW] Resized to %dx%d\n", mCurrentWidth,
                mCurrentHeight);
      }
      break;
    default:
      break;
    }
  }
  // SDL2: Use SDL_GetKeyboardState instead of SDL_GetKeyState
  inputArray->keyState = SDL_GetKeyboardState(nullptr);

  // if left mouse button is pressed
  Uint32 mouseButtons = SDL_GetMouseState(nullptr, nullptr);
  inputArray->lmb = (mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
  inputArray->rmb = (mouseButtons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;

  // get joystick input
  if (mJoystick != nullptr) {
    // axes
    int16_t x = SDL_JoystickGetAxis(mJoystick, 0);
    int16_t y = SDL_JoystickGetAxis(mJoystick, 1);
    inputArray->joyUp = (y < -3200);
    inputArray->joyDown = (y > 3200);
    inputArray->joyRight = (x > 3200);
    inputArray->joyLeft = (x < -3200);
    // button
    inputArray->joyButtonPressed = (bool)SDL_JoystickGetButton(mJoystick, 0);
  }
}

// display functions
void CSDLClass::displayImage(uint32_t imgNum, SDL_Rect *srcRect, int16_t x,
                             int16_t y) {
  if (imgNum >= mImgArray.mImagesCount || !mRenderer)
    return;

  // SDL2: Convert surface to texture and render
  SDL_Texture *texture =
      SDL_CreateTextureFromSurface(mRenderer, mImgArray.mImageSurface[imgNum]);
  if (!texture)
    return;

  // SDL2: If srcRect provided, use its dimensions for dest (for sprite sheets)
  // Otherwise use full image dimensions
  SDL_Rect destRect;
  destRect.x = x;
  destRect.y = y;
  if (srcRect) {
    destRect.w = srcRect->w;
    destRect.h = srcRect->h;
  } else {
    destRect.w = static_cast<int>(mImgArray.mImageDims[imgNum].width);
    destRect.h = static_cast<int>(mImgArray.mImageDims[imgNum].height);
  }
  SDL_RenderCopy(mRenderer, texture, srcRect, &destRect);
  SDL_DestroyTexture(texture);
}

void CSDLClass::displayText(uint32_t imgNum, const char *text, int16_t x,
                            int16_t y) {
  if (imgNum >= mImgArray.mImagesCount || !mRenderer)
    return;

  // SDL2: Convert surface to texture
  SDL_Texture *texture =
      SDL_CreateTextureFromSurface(mRenderer, mImgArray.mImageSurface[imgNum]);
  if (!texture)
    return;

  uint16_t width = mImgArray.mImageDims[imgNum].width / 16;
  uint16_t height = mImgArray.mImageDims[imgNum].height / 16;
  SDL_Rect srcRect = {0, 0, width, height};
  SDL_Rect destRect = {x, y, width, height};
  uint32_t textLen = strlen(text);
  int32_t newLinesCount = 0;

  for (uint32_t i = 0; i < textLen; ++i) {
    uint8_t c = text[i];
    // if new line
    if (c == '\n') {
      destRect.x = x;
      newLinesCount++;
      continue;
    }
    // find an appropriate character in the font image
    uint16_t xOffs = c % 16;
    uint16_t yOffs = c / 16;
    srcRect.x = xOffs * width;
    srcRect.y = yOffs * height;
    destRect.y = y + newLinesCount * (height * 3 / 2);
    destRect.w = width;
    destRect.h = height;
    // blit the character image to the screen
    SDL_RenderCopy(mRenderer, texture, &srcRect, &destRect);
    destRect.x += width;
  }
  SDL_DestroyTexture(texture);
}

void CSDLClass::blackScreen() {
  if (mRenderer) {
    SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
    SDL_RenderClear(mRenderer);
  }
}

void CSDLClass::drawFrame() {
  // SDL2: Present renderer for 2D mode
  if (mRenderer) {
    SDL_RenderPresent(mRenderer);
  }
}

void CSDLClass::swapBuffers() {
  // SDL2: Swap OpenGL buffers
  if (mWindow) {
    SDL_GL_SwapWindow(mWindow);
  }
}

int32_t CSDLClass::findFirstAvailableScreenSize(int32_t start) {
  // SDL2: All sizes are available, just cycle through
  int32_t i = start + 1;
  if (i >= mScreenSizesCount)
    i = 0;
  return i;
}

// audio functions
bool CSDLClass::loadMusic(const char *fileName) {
  if (!mAudioAvailable)
    return true;

  if (mMusic != nullptr)
    Mix_FreeMusic(mMusic);

  mMusic = Mix_LoadMUS(fileName);
  if (mMusic == nullptr) {
    fprintf(stderr, "!Mix_LoadMUS(\"%s\"): %s\n", fileName, Mix_GetError());
    return false;
  }
  return true;
}

void CSDLClass::freeMusic() {
  if (!mAudioAvailable)
    return;
  if (mMusic != nullptr) {
    Mix_FreeMusic(mMusic);
    mMusic = nullptr;
  }
}

void CSDLClass::playMusic(int32_t loops) {
  if (mAudioEnabled && mAudioAvailable && Mix_PlayMusic(mMusic, loops) == -1)
    fprintf(stderr, "!Mix_PlayMusic(): %s\n", Mix_GetError());
}

void CSDLClass::stopMusic() { Mix_HaltMusic(); }

int32_t CSDLClass::loadSound(const char *fileName) {
  if (!mAudioAvailable)
    return CSDL_AUDIO_NOT_INITIALIZED;

  if (mLoadedSoundsCount == MAX_SOUNDS_COUNT) {
    fprintf(stderr, "Can't load more sounds than %d!\n", MAX_SOUNDS_COUNT);
    return CSDL_LOAD_SOUND_FAILED;
  }
  mSounds[mLoadedSoundsCount] = Mix_LoadWAV(fileName);
  if (!mSounds[mLoadedSoundsCount]) {
    fprintf(stderr, "!Mix_LoadWAV(\"%s\"): %s\n", fileName, Mix_GetError());
    return CSDL_LOAD_SOUND_FAILED;
  }
  mLoadedSoundsCount++;
  return (mLoadedSoundsCount - 1);
}

void CSDLClass::freeSounds() {
  // stop playback on all channels
  Mix_HaltChannel(-1);
  // and stop the music playback
  Mix_HaltMusic();

  // free sounds
  for (int32_t i = 0; i < mLoadedSoundsCount; ++i) {
    if (mSounds[i]) {
      Mix_FreeChunk(mSounds[i]);
      mSounds[i] = nullptr;
    }
  }
  mLoadedSoundsCount = 0;
}

void CSDLClass::playSoundFadeIn(int32_t sound, int32_t channel, int32_t loops,
                                int32_t fadeInTime) {
  if (sound < 0 || !mAudioAvailable || !mAudioEnabled)
    return;
  Mix_Volume(sound, 128);
  if (Mix_FadeInChannel(channel, mSounds[sound], loops, fadeInTime) == -1)
    fprintf(stderr, "!Mix_FadeInChannel(): %s\n", Mix_GetError());
}

void CSDLClass::playSound(int32_t sound, int32_t channel, int32_t volume,
                          int32_t loops) {
  if (sound < 0 || !mAudioAvailable || !mAudioEnabled)
    return;
  Mix_Volume(channel, volume);
  if (Mix_PlayChannel(channel, mSounds[sound], loops) == -1)
    fprintf(stderr, "!Mix_PlayChannel(): %s\n", Mix_GetError());
}

void CSDLClass::setSoundVolume(int32_t channel, int32_t volume) {
  if (mAudioAvailable)
    Mix_Volume(channel, volume);
}

void CSDLClass::stopSound(int32_t channel, int32_t fadeOutTime) {
  if (mAudioAvailable)
    Mix_FadeOutChannel(channel, fadeOutTime);
}

bool CSDLClass::isAudioEnabled() { return mAudioEnabled; }

void CSDLClass::setAudioEnabled(bool enabled) {
  // if we are disabling the audio, then we have to stop all sounds and the
  // music
  if (!enabled) {
    Mix_HaltChannel(-1);
    Mix_HaltMusic();
  }
  mAudioEnabled = enabled;
}

bool CSDLClass::playVideo(const char *fileName, bool offOnFinish, bool audio) {
  // Cytadela 2025: SDL2 - use window-based video playback
  if (!mWindow) {
    fprintf(stderr, "ERROR: playVideo called but no window available\n");
    return false;
  }
  return play(fileName, mWindow, offOnFinish, audio);
}

void CImagesArray::free() {
  if (mImageDims) {
    delete[] mImageDims;
    mImageDims = nullptr;
  }

  if (mImageSurface) {
    for (uint32_t i = 0; i < mImagesCount; i++) {
      if (mImageSurface[i])
        SDL_FreeSurface(mImageSurface[i]);
    }
    delete[] mImageSurface;
    mImageSurface = nullptr;
  }
  mImagesCount = 0;
}

bool CImagesArray::loadImg(const char *farFileName, const char *imgFileName,
                           uint32_t &imgNum) {
  // create new arrays
  SDL_Surface **tmpSurf = new SDL_Surface *[mImagesCount + 1];
  if (tmpSurf == nullptr) {
    fprintf(stderr, "CImagesArray::loadImg(%s, %s): !pTmpSurf\n", farFileName,
            imgFileName);
    return false;
  }
  ImgDims *tmpDims = new ImgDims[mImagesCount + 1];
  if (tmpDims == nullptr) {
    delete[] tmpSurf;
    fprintf(stderr, "CImagesArray::loadImg(%s, %s): !pTmpDims\n", farFileName,
            imgFileName);
    return false;
  }
  // copy elements (pointers to SDL_Surfaces and image dimms structres)
  // from old arrays to new ones
  for (uint32_t i = 0; i < mImagesCount; i++) {
    tmpSurf[i] = mImageSurface[i];
    tmpDims[i] = mImageDims[i];
  }

  // read image data
  uint8_t *data =
      farReadImgData(farFileName, imgFileName, tmpDims[mImagesCount]);
  if (data == nullptr) {
    delete[] tmpDims;
    delete[] tmpSurf;
    fprintf(stderr, "CImagesArray::loadImg(): !farReadImgData(%s, %s)\n",
            farFileName, imgFileName);
    return false;
  }
  uint32_t w = tmpDims[mImagesCount].width;
  uint32_t h = tmpDims[mImagesCount].height;
  uint32_t bpp = tmpDims[mImagesCount].bitsPerPixel;
  uint32_t size = tmpDims[mImagesCount].size;

  uint32_t aMask = 0;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
  uint32_t bMask = 0xFF0000;
  uint32_t gMask = 0x00FF00;
  uint32_t rMask = 0x0000FF;
  if (bpp == 32) {
    bMask = 0xFF000000;
    gMask = 0x00FF0000;
    rMask = 0x0000FF00;
    aMask = 0x000000FF;
  }
#else
  uint32_t bMask = 0x000000FF;
  uint32_t gMask = 0x0000FF00;
  uint32_t rMask = 0x00FF0000;
  if (bpp == 32)
    aMask = 0xFF000000;
#endif

  // SDL2: Create RGB surface (SDL_HWSURFACE flag removed, not needed in SDL2)
  SDL_Surface *fullSurf =
      SDL_CreateRGBSurface(0, w, h, bpp, rMask, gMask, bMask, aMask);
  if (fullSurf == nullptr) {
    delete[] tmpDims;
    delete[] tmpSurf;
    delete[] data;
    fprintf(stderr, "CImagesArray::loadImg(%s, %s): !pTmpSurf[mImagesCount]\n",
            farFileName, imgFileName);
    return false;
  }
  // copy pixels
  uint32_t linewidth = w * (bpp / 8); // bytes per line
  // swap vertically while copying
  uint8_t *dest = (uint8_t *)(fullSurf->pixels);
  for (uint32_t i = 0; i < h; ++i)
    memcpy(&dest[i * linewidth], &data[size - ((i + 1) * linewidth)],
           linewidth);
  // we don't need the data any more
  delete[] data;

  // Cytadela 2025: HD texture load-time scaling
  bool isHDTexture = (w > 2000 || h > 1600);
  if (isHDTexture) {
    uint32_t scaledW = w / 8;
    uint32_t scaledH = h / 8;

    // Create a scaled-down surface
    SDL_Surface *scaledSurf = SDL_CreateRGBSurface(0, scaledW, scaledH, bpp,
                                                   rMask, gMask, bMask, aMask);
    if (scaledSurf) {
      // SDL2: Use SDL_BlitScaled instead of SDL_SoftStretch
      SDL_Rect srcRect = {0, 0, static_cast<int>(w), static_cast<int>(h)};
      SDL_Rect dstRect = {0, 0, static_cast<int>(scaledW),
                          static_cast<int>(scaledH)};
      SDL_BlitScaled(fullSurf, &srcRect, scaledSurf, &dstRect);

      // Free the full-size surface, use the scaled one
      SDL_FreeSurface(fullSurf);
      tmpSurf[mImagesCount] = scaledSurf;

      // Update dimensions to scaled size
      tmpDims[mImagesCount].width = scaledW;
      tmpDims[mImagesCount].height = scaledH;
      tmpDims[mImagesCount].size = scaledW * scaledH * (bpp / 8);
    } else {
      // Scaling failed, use full-size surface as fallback
      tmpSurf[mImagesCount] = fullSurf;
    }
  } else {
    // Normal texture, use as-is
    tmpSurf[mImagesCount] = fullSurf;
  }

  // delete old arrays and copy pointers to new arrays
  delete[] mImageDims;
  delete[] mImageSurface;
  mImageDims = tmpDims;
  mImageSurface = tmpSurf;
  imgNum = mImagesCount;
  mImagesCount++;
  return true;
}

const ImgDims *CImagesArray::getImageDimensions(uint32_t imageNum) {
  if (imageNum < mImagesCount)
    return &mImageDims[imageNum];
  return nullptr;
}
