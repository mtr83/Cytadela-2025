/*
  File name: CCytadelaConfig.h
  Copyright: (C) 2006 - 2013 Tomasz Kazmierczak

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

#ifndef _CCYTADELACONFIG_H_
#define _CCYTADELACONFIG_H_

#include <stdint.h>
#include <stdio.h>
#include <string.h> // Cytadela 2025: for getTexturePath()

class CCytadelaConfig {
private:
  // settings
  int32_t mScreenSize[2];
  float mGameSpeed;
  float mMouseSpeed;
  float mFOV; // Cytadela 2025: Field of View setting
  char mLocalization[FILENAME_MAX];
  bool mDifficult;
  bool mFullScreen;
  // other variables
  // game speed related
  int32_t mGameSpeedSetting;
  int32_t mNumOfGameSpeedSettings;
  float *mGameSpeedSettings;
  // mouse speed related
  int32_t mMouseSpeedSetting;
  int32_t mNumOfMouseSpeedSettings;
  float *mMouseSpeedSettings;
  // FOV related (Cytadela 2025)
  int32_t mFOVSetting;
  int32_t mNumOfFOVSettings;
  float *mFOVSettings;
  // audio
  bool mAudioStatus;
  // Cytadela 2025: Texture quality (0 = normal, 1 = HD/upscaled)
  int32_t mTextureQuality;
  // path to sys/ directory
  char mConfigFilePath[FILENAME_MAX];
  // init flag
  bool mInitialized;

  CCytadelaConfig() : mInitialized(false) {}
  ~CCytadelaConfig();

public:
  static CCytadelaConfig *instance();
  void init(char *sysDirPath);

  // get settings
  const int32_t *getScreenSize() { return mScreenSize; }
  const char *getLocalization() { return mLocalization; }
  bool isDifficult() { return mDifficult; }
  float getGameSpeed() { return mGameSpeed; }
  float getMouseSpeed() { return mMouseSpeed; }
  float getFOV() { return mFOV; } // Cytadela 2025
  bool getAudioStatus() { return mAudioStatus; }
  bool isFullScreen() { return mFullScreen; }
  int32_t getTextureQuality() {
    return mTextureQuality;
  } // Cytadela 2025: 0=normal, 1=HD
  bool isHDTextures() { return mTextureQuality == 1; } // Cytadela 2025

  // Cytadela 2025: Resolve texture path to HD version if enabled
  // Input: "tex/Gfx.far" -> Output: "tex_hd/Gfx_hd.far" (if HD enabled)
  const char *getTexturePath(const char *normalPath, char *buffer,
                             size_t bufferSize) {
    if (!isHDTextures() || !normalPath) {
      fprintf(stderr,
              "DEBUG getTexturePath: HD disabled or null, returning: %s\n",
              normalPath ? normalPath : "NULL");
      return normalPath; // Return original path if HD disabled
    }
    // Check if path starts with "tex/"
    if (strncmp(normalPath, "tex/", 4) == 0) {
      // Extract archive name without .far extension
      const char *filename = normalPath + 4; // Skip "tex/"
      size_t len = strlen(filename);
      if (len > 4 && strcmp(filename + len - 4, ".far") == 0) {
        // Build HD path: tex_hd/X_hd.far
        char basename[256];
        strncpy(basename, filename, len - 4);
        basename[len - 4] = '\0';
        snprintf(buffer, bufferSize, "tex_hd/%s_hd.far", basename);
        fprintf(stderr, "DEBUG getTexturePath: HD path resolved: %s -> %s\n",
                normalPath, buffer);
        return buffer;
      }
    }
    fprintf(stderr,
            "DEBUG getTexturePath: Pattern didn't match, returning: %s\n",
            normalPath);
    return normalPath; // Return original if pattern doesn't match
  }

  // Cytadela 2025: Check if HD textures are available
  // Returns true if tex_hd/Menu_hd.far exists
  bool checkHDTexturesAvailable() {
    FILE *f = fopen("tex_hd/Menu_hd.far", "rb");
    if (f) {
      fclose(f);
      return true;
    }
    return false;
  }

  // Cytadela 2025: Initialize HD textures based on availability
  void initHDTextures() {
    if (mTextureQuality == 1 && !checkHDTexturesAvailable()) {
      fprintf(stderr,
              "HD textures enabled but not found, falling back to normal\n");
      mTextureQuality = 0;
    }
  }

  // set settings
  void setScreenSize(int32_t width, int32_t height);
  void setLocalization(char *localization);
  void setDifficult(bool status) { mDifficult = status; }
  void setFOV(float fov) { mFOV = fov; } // Cytadela 2025
  bool changeAudioStatus() {
    mAudioStatus = not mAudioStatus;
    return mAudioStatus;
  }
  bool toggleFullScreen() {
    mFullScreen = not mFullScreen;
    return mFullScreen;
  }
  void setTextureQuality(int32_t quality) {
    mTextureQuality = quality;
  } // Cytadela 2025
  void toggleTextureQuality() {
    mTextureQuality = (mTextureQuality == 0) ? 1 : 0;
  } // Cytadela 2025

  // other functions
  void setNextGameSpeed();
  void setPrevGameSpeed();
  void setNextMouseSpeed();
  void setPrevMouseSpeed();
  void setNextFOV();                                        // Cytadela 2025
  void setPrevFOV();                                        // Cytadela 2025
  float calculateDefaultFOV(int32_t width, int32_t height); // Cytadela 2025
};

#endif // _CCYTADELACONFIG_H_
