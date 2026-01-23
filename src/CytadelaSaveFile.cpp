/*
  File name: CytadelaSaveFile.cpp
  Copyright: (C) 2005 - 2009 Tomasz Kazmierczak

  Creation date: 16.07.2005 01:50
  Last modification date: 12.06.2009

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

#include "CytadelaSaveFile.h"
#include "cmf/fileio.h"
#include <memory.h>
#include <stdio.h>

const uint16_t SaveFileVersion = 69;

bool CytadelaSaveFile::read(const char *sysDirPath) {
  char saveFilePath[FILENAME_MAX];
  sprintf(saveFilePath, "%s/sav", sysDirPath);
  FILE *saveFile = fopen(saveFilePath, "rb");
  if (saveFile == 0) {
    fprintf(stderr, "CCytadelaSave::readSaveFile(): !fopen(\"%s\")\n",
            saveFilePath);
    return false;
  }
  
  // Read version first
  uint16_t version;
  if (not fioRead(version, saveFile)) {
    fprintf(stderr, "CCytadelaSave::read(): !fioRead(\"%s\")\n", saveFilePath);
    fclose(saveFile);
    return false;
  }
  
  // Cytadela 2025: Allow backward compatible versions (v67+ for position data)
  // Version 67: Added position data
  // Version 68: Added map/slot modifications  
  // Version 69: Added door modifications
  const uint16_t MinSupportedVersion = 67;
  if (version < MinSupportedVersion || version > SaveFileVersion) {
    fprintf(stderr,
            "CCytadelaSave::read(): ERROR: unsupported save file version %d (need %d-%d)!\n",
            version, MinSupportedVersion, SaveFileVersion);
    fclose(saveFile);
    return false;
  }
  fprintf(stderr, "[DEBUG] Loading save file version %d\n", version);


  for (uint32_t i = 0; i < NumberOfSaves; i++) {
    fioRead(this->saveEntries[i].weapons, saveFile);
    for (int j = 0; j < NumberOfWeaponTypes; j++)
      fioRead(this->saveEntries[i].ammo[j], saveFile);
    fioRead(this->saveEntries[i].energy, saveFile);
    fioRead(this->saveEntries[i].cplxCounter, saveFile);
    fioRead(this->saveEntries[i].level, saveFile);
    for (int j = 0; j < NumberOfComplexes; j++)
      fioRead(this->saveEntries[i].cplxStatus[j], saveFile);
    fioRead(this->saveEntries[i].actualComplex, saveFile);
    fioRead(this->saveEntries[i].bomb, saveFile);
    uint8_t byte;
    fioRead(byte, saveFile);
    this->saveEntries[i].difficult = (bool)byte;
    if (not fioRead(byte, saveFile)) {
      fprintf(stderr, "CCytadelaSave::read(): !fioRead(\"%s\")\n",
              saveFilePath);
      fclose(saveFile);
      return false;
    }
    this->saveEntries[i].visionNoise = (bool)byte;
    // Cytadela 2025: Read position data (version 67+)
    if (version >= 67) {
      fioRead(this->saveEntries[i].posX, saveFile);
      fioRead(this->saveEntries[i].posZ, saveFile);
      fioRead(this->saveEntries[i].rotation, saveFile);
      fioRead(byte, saveFile);
      this->saveEntries[i].hasPosition = (bool)byte;
    } else {
      // Old save format - no position data
      this->saveEntries[i].posX = 0.0f;
      this->saveEntries[i].posZ = 0.0f;
      this->saveEntries[i].rotation = 0.0f;
      this->saveEntries[i].hasPosition = false;
    }
    // Cytadela 2025: Read level modifications (version 68+)
    if (version >= 68) {
      fioRead(this->saveEntries[i].modifiedMapCount, saveFile);
      for (uint16_t j = 0; j < this->saveEntries[i].modifiedMapCount &&
                           j < MAX_LEVEL_MODIFICATIONS;
           j++) {
        fioRead(this->saveEntries[i].modifiedMaps[j].offset, saveFile);
        fioRead(this->saveEntries[i].modifiedMaps[j].flags, saveFile);
      }
      fioRead(this->saveEntries[i].modifiedSlotCount, saveFile);
      for (uint16_t j = 0; j < this->saveEntries[i].modifiedSlotCount &&
                           j < MAX_LEVEL_MODIFICATIONS;
           j++) {
        fioRead(this->saveEntries[i].modifiedSlots[j].meshUID, saveFile);
        fioRead(this->saveEntries[i].modifiedSlots[j].material, saveFile);
      }
      // Cytadela 2025: Read door modifications (version 69+)
      if (version >= 69) {
        fioRead(this->saveEntries[i].modifiedDoorCount, saveFile);
        for (uint16_t j = 0; j < this->saveEntries[i].modifiedDoorCount &&
                             j < MAX_LEVEL_MODIFICATIONS;
             j++) {
          fioRead(this->saveEntries[i].modifiedDoors[j].meshUID, saveFile);
          uint8_t isOpenByte;
          fioRead(isOpenByte, saveFile);
          this->saveEntries[i].modifiedDoors[j].isOpen = (bool)isOpenByte;
        }
      } else {
        this->saveEntries[i].modifiedDoorCount = 0;
      }
    } else {
      this->saveEntries[i].modifiedMapCount = 0;
      this->saveEntries[i].modifiedSlotCount = 0;
      this->saveEntries[i].modifiedDoorCount = 0;
    }
  }
  fclose(saveFile);
  return true;
}

bool CytadelaSaveFile::write(const char *sysDirPath) {
  char saveFilePath[FILENAME_MAX];
  sprintf(saveFilePath, "%s/sav", sysDirPath);
  FILE *saveFile = fopen(saveFilePath, "wb");
  if (saveFile == 0) {
    fprintf(stderr, "CCytadelaSave::write(): !fopen(\"%s\")\n", saveFilePath);
    return false;
  }
  if (not fioWrite(SaveFileVersion, saveFile)) {
    fprintf(stderr, "CCytadelaSave::write(): !fioWrite(\"%s\")\n",
            saveFilePath);
    fclose(saveFile);
  }

  for (uint32_t i = 0; i < NumberOfSaves; i++) {
    fioWrite(this->saveEntries[i].weapons, saveFile);
    for (int j = 0; j < NumberOfWeaponTypes; j++)
      fioWrite(this->saveEntries[i].ammo[j], saveFile);
    fioWrite(this->saveEntries[i].energy, saveFile);
    fioWrite(this->saveEntries[i].cplxCounter, saveFile);
    fioWrite(this->saveEntries[i].level, saveFile);
    for (int j = 0; j < NumberOfComplexes; j++)
      fioWrite(this->saveEntries[i].cplxStatus[j], saveFile);
    fioWrite(this->saveEntries[i].actualComplex, saveFile);
    fioWrite(this->saveEntries[i].bomb, saveFile);
    uint8_t byte = this->saveEntries[i].difficult;
    fioWrite(byte, saveFile);
    byte = this->saveEntries[i].visionNoise;
    if (not fioWrite(byte, saveFile)) {
      fprintf(stderr, "CCytadelaSave::write(): !fioWrite(\"%s\")\n",
              saveFilePath);
      fclose(saveFile);
      return false;
    }
    // Cytadela 2025: Write position data
    fioWrite(this->saveEntries[i].posX, saveFile);
    fioWrite(this->saveEntries[i].posZ, saveFile);
    fioWrite(this->saveEntries[i].rotation, saveFile);
    byte = this->saveEntries[i].hasPosition;
    fioWrite(byte, saveFile);
    // Cytadela 2025: Write level modifications
    fioWrite(this->saveEntries[i].modifiedMapCount, saveFile);
    for (uint16_t j = 0; j < this->saveEntries[i].modifiedMapCount &&
                         j < MAX_LEVEL_MODIFICATIONS;
         j++) {
      fioWrite(this->saveEntries[i].modifiedMaps[j].offset, saveFile);
      fioWrite(this->saveEntries[i].modifiedMaps[j].flags, saveFile);
    }
    fioWrite(this->saveEntries[i].modifiedSlotCount, saveFile);
    for (uint16_t j = 0; j < this->saveEntries[i].modifiedSlotCount &&
                         j < MAX_LEVEL_MODIFICATIONS;
         j++) {
      fioWrite(this->saveEntries[i].modifiedSlots[j].meshUID, saveFile);
      fioWrite(this->saveEntries[i].modifiedSlots[j].material, saveFile);
    }
    // Cytadela 2025: Write door modifications
    fioWrite(this->saveEntries[i].modifiedDoorCount, saveFile);
    for (uint16_t j = 0; j < this->saveEntries[i].modifiedDoorCount &&
                         j < MAX_LEVEL_MODIFICATIONS;
         j++) {
      fioWrite(this->saveEntries[i].modifiedDoors[j].meshUID, saveFile);
      uint8_t isOpenByte = this->saveEntries[i].modifiedDoors[j].isOpen ? 1 : 0;
      fioWrite(isOpenByte, saveFile);
    }
  }
  fclose(saveFile);
  return true;
}

void CytadelaSaveFile::reset() {
  memset(this->saveEntries, 0, sizeof(this->saveEntries));
  for (uint32_t i = 0; i < NumberOfSaves; ++i)
    saveEntries[i].level = NO_LEVEL;
}
