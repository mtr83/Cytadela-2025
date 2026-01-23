/*
  File name: CCytadelaGame.h
  Copyright: (C) 2005 - 2008 Tomasz Kazmierczak

  Creation date: 18.07.2005 15:37
  Last modification date: 15.12.2008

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

#ifndef _CCYTADELAGAME_H_
#define _CCYTADELAGAME_H_

#include "CCytadelaConfig.h"
#include "CInfoText.h"
#include "CytadelaDefinitions.h"
#include "GameControl.h"
#include "Localization.h"
#include "cmf/GameObjectsManager.h"
#include <map>
#include <stdint.h>

#define USERTEXT_LEN 8
#define USERTEXT_LENMINUS1 7

typedef enum {
  ACT_FIRE = 0,
  ACT_FORWARD,
  ACT_BACKWARD,
  ACT_TURN_LEFT,
  ACT_TURN_RIGHT,
  ACT_STRAFE_LEFT,
  ACT_STRAFE_RIGHT,
  ACT_NUM_ACTIONS
} Actions;

// Cytadela 2025: Pause menu result for save/load functionality
typedef enum {
  PAUSE_RESUME = 0,
  PAUSE_SAVE_GAME,
  PAUSE_LOAD_GAME,
  PAUSE_QUIT_GAME
} PauseMenuResult;

enum GameStateWeaponsNums {
  GSWPN_HANDGUN = 0x0001,
  GSWPN_SHOTGUN = 0x0002,
  GSWPN_MASHINEGUN = 0x0004,
  GSWPN_FLAMER = 0x0008,
  GSWPN_BLASTER = 0x0010,
  GSWPN_ROCKETLAUNCHER = 0x0020,
};

typedef enum {
  SIT_MEDIPACK = 0,
  SIT_POTION,
  SIT_BEER,
  SIT_BOMB,
} SimpleItemType;

typedef std::map<UsableItemType, UsableItem *> UsableItemsMap;
typedef std::map<SimpleItemType, Item *> SimpleItemsMap;

struct GameState {
  uint32_t totalTime;
  uint16_t energy;
  uint16_t ammo[NumberOfWeaponTypes];
  uint16_t weapons;
  uint16_t killed;
  uint8_t bomb;
  uint8_t currentWeapon; // Cytadela 2025: Currently selected weapon
                         // (UsableItemType)
  bool difficult;
  bool exitGame;
  bool visionNoise;
};

// Cytadela 2025: Saved position for mid-game load
struct SavedPosition {
  float x = 0.0f;
  float z = 0.0f;
  float rotation = 0.0f;
  bool isValid = false;
};

// Cytadela 2025: Saved enemy states for mid-game load
struct SavedEnemyData {
  uint32_t uid;
  int16_t hp;
  float posX, posZ;
  bool isDead;
};

struct SavedEnemyStates {
  uint16_t count = 0;
  SavedEnemyData enemies[64]; // Match MAX_SAVED_ENEMIES
  bool isValid = false;
};

// Cytadela 2025: Saved level modifications for mid-game load
struct SavedModifications {
  uint16_t mapCount = 0;
  uint16_t slotCount = 0;
  uint16_t doorCount = 0;
  ModifiedMapEntry maps[MAX_LEVEL_MODIFICATIONS];
  ModifiedSlot slots[MAX_LEVEL_MODIFICATIONS];
  ModifiedDoor doors[MAX_LEVEL_MODIFICATIONS];
  bool isValid = false;
};

class CCytadelaGame {
private:
  // objects
  CSDLClass *mSDL;
  COGLClass *mOGL;
  GameControl *mGameCtrl;
  Localization *mLocInterface;
  CCytadelaConfig *mConfig;

  // Cytadela 2025: GameObjectsManager as class member for state persistence
  GameObjectsManager mGameObjects;
  bool mGameObjectsLoaded;

  // coords
  float mRotY;
  float mSin;
  float mCos;
  float mX;
  float mZ;
  uint8_t mPosition[2];

  // times
  uint32_t mDiff;
  uint32_t mLastTime;
  uint32_t mTotalTime;
  uint32_t mPauseStartTime;

  // booleans
  bool mPause;
  bool mMap;
  bool mFireOnce;
  bool mDifficult;

  // text related
  CInfoText *mTexts;
  char mPlayerText[USERTEXT_LEN];
  const char *mLastErrorDesc;

  // counters
  uint16_t mEnergy;
  uint8_t mBomb;

  // walk related
  float mWalkSpeed;
  float mStandardWalkSpeed;
  uint32_t mPotion;

  bool mFinishedLevel;

  int32_t mBeer;

  int32_t mLowEnergySoundNumber;

  UsableItemsMap mUsableItems;
  SimpleItemsMap mSimpleItems;
  UsableItem *mSelectedItem;

  bool mPausedToMenu; // Cytadela 2025: True when paused to main menu (preserve
                      // state)
  PauseMenuResult
      mPauseMenuResult; // Cytadela 2025: Result of last pause menu action
  SavedPosition mSavedPosition; // Cytadela 2025: Override position for load
  SavedEnemyStates mSavedEnemyStates; // Cytadela 2025: Enemy states for load
  SavedModifications
      mSavedModifications; // Cytadela 2025: Level modifications for load

  bool mActionMap[ACT_NUM_ACTIONS];

  bool processInput();
  PauseMenuResult
  showPauseMenu(); // Cytadela 2025: In-game pause menu with Resume option
  void processRotationAngle();
  bool isCode(const char *code);
  void doActions(Actions action);
  void handleInput(SDL_Keycode key);
  void takeWeapon(Weapon *weapon);
  void takeCard(Card *card);
  void takeAmmo(Ammo *ammo);
  void takeItem(int32_t mtlNum);
  void fire();

  bool decEnergy(uint16_t energy);
  void drawBloodOnScreen();

  void initUserInterface();
  void drawAmmoCounter();
  void drawEnergyCounter();
  void drawCardsCounters();

  void fadeIn();
  void fadeOut();

  bool loadImages();
  bool loadItemSounds();
  bool loadGameCtrlSounds();

public:
  bool initGame(COGLClass *ogl, GameState *state, CInfoText *texts);
  void freeGame();
  const char *getLastErrorDesc();
  bool runGame(const char *level, GameState *state);

  // Cytadela 2025: Game state persistence for pause-to-menu
  bool isPausedToMenu() const { return mPausedToMenu; }
  PauseMenuResult getPauseMenuResult() const { return mPauseMenuResult; }
  bool resumeGame(GameState *state); // Resume without reinitializing

  // Cytadela 2025: Position getters/setters for save/load
  float getPlayerX() const { return mX; }
  float getPlayerZ() const { return mZ; }
  float getPlayerRotation() const { return mRotY; }
  void setSavedPosition(float x, float z, float rotation);
  void clearSavedPosition();

  // Cytadela 2025: Current weapon getters/setters for save/load
  uint8_t getCurrentWeapon() const;
  void setCurrentWeapon(uint8_t weaponType);

  // Cytadela 2025: Enemy state saving for mid-game saves
  void saveEnemyStates(struct SaveStruct &save);
  void restoreEnemyStates(const struct SaveStruct &save);
  void setSavedEnemyStates(const struct SaveStruct &save); // Store for runGame

  // Cytadela 2025: Level modification saving for mid-game saves
  void saveLevelModifications(struct SaveStruct &save);
  void
  setSavedModifications(const struct SaveStruct &save); // Store for runGame
};

#endif
