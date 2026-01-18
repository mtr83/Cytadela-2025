/*
  File name: CSDLClass.h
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

#ifndef _CSDLCLASS_H_
#define _CSDLCLASS_H_

// Cytadela 2025: SDL2 Migration
#include "farread.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>

#define CSDL_DEFAULT_SCREEN_W 640
#define CSDL_DEFAULT_SCREEN_H 480
#define CSDL_DEFAULT_SCREEN_W_TXT "640"
#define CSDL_DEFAULT_SCREEN_H_TXT "480"

#define CSDL_LOAD_SOUND_FAILED -1
#define CSDL_AUDIO_NOT_INITIALIZED -2

class ScreenSize {
public:
  const char *resolutionString[2];
  int32_t resolution[2];
  bool available;
};

class CSDLClass;

class CImagesArray {
  friend class CSDLClass;

private:
  SDL_Surface **mImageSurface;
  ImgDims *mImageDims;
  uint32_t mImagesCount;

public:
  CImagesArray() : mImageSurface(0), mImageDims(0), mImagesCount(0) {};
  ~CImagesArray() { free(); }

  void free();
  bool loadImg(const char *farFileName, const char *imgFileName,
               uint32_t &imgNum);

  const ImgDims *getImageDimensions(uint32_t imageNum);
};

// Cytadela 2025: SDL2 - Use SDL_Keycode instead of SDLKey
typedef class {
public:
  SDL_Keycode key[5]; // SDL2: SDL_Keycode replaces SDLKey
  bool status[5];     // which just occured (we could use keyState for this,
                      // but then we would have to check the previous key map
                      // status - it is much simpler to just check for events
                      // which have just occured) - good to handle options
                      // switching
  const Uint8
      *keyState; // SDL2: SDL_GetKeyboardState returns const Uint8*
                 // pressed/unpressed keys state - good for player movement
  int16_t mouseX;
  int16_t mouseY;
  bool lmb;
  bool rmb;
  bool joyButtonPressed;
  bool joyUp;
  bool joyDown;
  bool joyLeft;
  bool joyRight;
} InputArray;

// don't need more sounds, and fixed size array is easier to handle than
// dynamical one
#define MAX_SOUNDS_COUNT 25

class CSDLClass {
public:
  enum VideoMode { Mode2D, Mode3D };
  enum ScreenMode { FullScreen, Windowed, NoChange };

private:
  // Cytadela 2025: SDL2 - Window/Context based instead of surface
  SDL_Window *mWindow;        // SDL2 window handle
  SDL_GLContext mGLContext;   // OpenGL context for 3D mode
  SDL_Renderer *mRenderer;    // SDL2 renderer for 2D mode (menus)
  SDL_Texture *mRenderTarget; // For 2D rendering

  SDL_Joystick *mJoystick;
  Mix_Music *mMusic;
  Mix_Chunk *mSounds[MAX_SOUNDS_COUNT];
  bool mAudioAvailable;
  bool mAudioEnabled;
  int32_t mLoadedSoundsCount;
  int16_t mMenuMouseXPos;
  int16_t mMenuMouseYPos;
  uint32_t mLastMouseInputTime;
  uint32_t mLastJoyInputTime;

  int32_t mScreenSizesCount;
  ScreenSize *mScreenSizes;
  ScreenMode mScreenMode;
  VideoMode mCurrentVideoMode; // Track current mode
  int32_t mCurrentWidth;       // Track current dimensions
  int32_t mCurrentHeight;

  CSDLClass();
  ~CSDLClass() { free(); }

public:
  CImagesArray mImgArray;

  static CSDLClass *instance();

  // init/free
  bool init();
  void free();
  bool switchVideoMode(int32_t width, int32_t height, VideoMode vmode,
                       ScreenMode smode = NoChange);

  // input
  void delayInput();
  void clearEventQueue();
  SDL_Keycode readInputMenu(); // SDL2: Return SDL_Keycode
  void readInputGame(InputArray *inputArray);

  // time
  uint32_t getTicks() { return SDL_GetTicks(); }

  void delay(uint32_t miliseconds) { SDL_Delay(miliseconds); }

  // display
  void displayImage(uint32_t imgNum, SDL_Rect *srcRect, int16_t x, int16_t y);
  void displayText(uint32_t imgNum, const char *text, int16_t x, int16_t y);
  void blackScreen();
  void drawFrame();   // SDL2: Implementation changed
  void swapBuffers(); // SDL2: Implementation changed
  int32_t getScreenSizesCount() { return mScreenSizesCount; }
  const ScreenSize *getScreenSizes() { return mScreenSizes; }
  int32_t findFirstAvailableScreenSize(int32_t start);

  // Cytadela 2025: Getters for current dimensions
  int32_t getCurrentWidth() const { return mCurrentWidth; }
  int32_t getCurrentHeight() const { return mCurrentHeight; }
  SDL_Window *getWindow() { return mWindow; }

  // audio
  bool loadMusic(const char *fileName);
  void freeMusic();
  void playMusic(int32_t loops);
  void stopMusic();
  int32_t loadSound(const char *fileName);
  void freeSounds();
  void playSoundFadeIn(int32_t sound, int32_t channel, int32_t loops,
                       int32_t fadeInTime);
  void playSound(int32_t sound, int32_t channel, int32_t volume = 126,
                 int32_t loops = 0);
  void setSoundVolume(int32_t channel, int32_t volume);
  void stopSound(int32_t channel, int32_t fadeOutTime);
  bool isAudioEnabled();
  void setAudioEnabled(bool enabled);

  // video
  bool playVideo(const char *fileName, bool offOnFinish, bool audio);
};

#endif
