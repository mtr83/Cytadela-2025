/*
  File name: CCytadelaMenu.h
  Copyright: (C) 2004 - 2013 Tomasz Kazmierczak

  This file is part of Cytadela
  (an example of how NOT to design in-game menu)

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

#ifndef _CCYTADELAMENU_H_
#define _CCYTADELAMENU_H_

#include "CCytadelaConfig.h"
#include "CSDLClass.h"
#include "Localization.h"

// Forward declaration
class COGLClass;

// menu numbers
typedef enum {
  MENU_MAIN = 0,
  MENU_LOAD,
  MENU_SETTINGS,
  MENU_TRAINING,
  MENU_INFO,
  MENU_VIDEO,
  MENU_GAME_SPEED,
  MENU_AUDIO,

  MENU_COUNT
} MenuLevel;

enum MenuImage {
  MIMG_MAIN = 0,
  MIMG_INFO,
  MIMG_CURSOR,
  MIMG_FONT,
  MIMG_INFOFONT,

  MIMG_IMAGES_COUNT
};

// enter() and runMenu() return values
enum MenuAction {
  MENUACT_EXIT,
  MENUACT_CONTINUE,
  MENUACT_START_GAME,
  MENUACT_RETURN_TO_GAME, // Cytadela 2025: Return to active game session
  MENUACT_LOAD_1,
  MENUACT_LOAD_2,
  MENUACT_LOAD_3,
  MENUACT_LOAD_4,
  MENUACT_LOAD_5,
  MENUACT_START_TR1,
  MENUACT_START_TR2,
  MENUACT_START_TR3,
  MENUACT_START_TR4,
  MENUACT_START_TR5
};

class CCytadelaMenu {
private:
  CSDLClass *mSDL;
  CCytadelaConfig *mConfig;
  Localization *mLocalization;
  MenuLevel mMenu;
  uint32_t mLastTime;
  uint32_t mCursorFrame;
  uint32_t mMenuImage[MIMG_IMAGES_COUNT];
  short mMenuTextsXOffs[MENU_COUNT][6];
  char mMenuTexts[MENU_COUNT][6][20];
  int32_t mSelItem;

  // info menu related
  const char *mDefaultLangInfoText;
  const char *mOtherLangInfoText;
  const char *mInfoText;
  int32_t mInfoTextHeight;
  float mInfoTextPosition;
  bool mScrollInfoText;

  // Cytadela 2025: OpenGL rendering support for pause menu
  COGLClass *mOGL; // OpenGL class when rendering in 3D mode
  uint32_t mGLTextures[MIMG_IMAGES_COUNT]; // OpenGL texture IDs for menu images
  uint32_t mGLTexWidth[MIMG_IMAGES_COUNT]; // Texture widths
  uint32_t mGLTexHeight[MIMG_IMAGES_COUNT]; // Texture heights
  bool mUseOpenGL;                          // True when rendering via OpenGL

  void cursorUp();
  void cursorDown();
  MenuAction enter();
  void updateMenuScreen();
  void animateCursor();
  void initInfo();
  void displayInfo();
  void changeScreenSize();
  void toggleFullScreen();
  void changeFOV(); // Cytadela 2025
  void changeGameSpeed();
  void changeMouseSpeed();
  void changeAudioStatus();

  // Cytadela 2025: OpenGL texture helpers
  bool loadMenuTexturesGL();
  void freeMenuTexturesGL();
  void drawImageGL(uint32_t imgIdx, int16_t x, int16_t y);
  void drawImageRectGL(uint32_t imgIdx, int16_t srcX, int16_t srcY,
                       int16_t srcW, int16_t srcH, int16_t x, int16_t y);
  void drawTextGL(uint32_t fontIdx, const char *text, int16_t x, int16_t y);

public:
  CCytadelaMenu();
  bool initMenu(const char **saveNames, COGLClass *ogl = nullptr);
  void freeMenu();

  MenuAction runMenu();

  // Cytadela 2025: Track if a game is in progress for Resume option
  void setGameInProgress(bool inProgress) { mGameInProgress = inProgress; }
  bool isGameInProgress() const { return mGameInProgress; }

  // Cytadela 2025: Enable/disable OpenGL rendering mode
  void setOpenGLMode(COGLClass *ogl);

private:
  bool mGameInProgress; // Cytadela 2025: True when a game session is active
};

#endif
