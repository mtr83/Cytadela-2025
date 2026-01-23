/*
  File name: CytadelaSaveFile.h
  Copyright: (C) 2005 - 2009 Tomasz Kazmierczak

  Creation date: 16.07.2005 01:50
  Last modification date: 10.06.2009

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

#ifndef _CYTADELASAVEFILE_H_
#define _CYTADELASAVEFILE_H_

#include "CytadelaDefinitions.h"
#include <assert.h>
#include <stdint.h>

// Cytadela 2025: Maximum enemies per level for save state
#define MAX_SAVED_ENEMIES 64

// Cytadela 2025: Maximum level modifications to track
#define MAX_LEVEL_MODIFICATIONS 256

// Cytadela 2025: Enemy state for save/load
struct EnemySaveState {
  uint32_t uid;     // Mesh3DgUID - unique identifier for enemy
  int16_t hp;       // Current health (negative = dead)
  float posX, posZ; // Position (for corpse placement)
  bool isDead;      // Dead state flag
};

// Cytadela 2025: Track modified map entries (picked up items, destroyed
// sprites)
struct ModifiedMapEntry {
  uint16_t offset; // Position offset in mLevelMap (x*8 + z*512 + 4)
  uint16_t flags;  // New flags value at this offset
};

// Cytadela 2025: Track used slots (buttons/switches)
struct ModifiedSlot {
  uint32_t meshUID;   // Mesh UID of the slot mesh
  uint8_t material;   // New material number (e.g., 52 = used)
  uint8_t padding[3]; // Alignment padding
};

// Cytadela 2025: Track opened/closed doors
struct ModifiedDoor {
  uint32_t meshUID; // Mesh UID of the door mesh
  bool isOpen;      // true = door is open
  uint8_t padding[3];
};

struct SaveStruct {
  uint16_t weapons;
  uint16_t ammo[NumberOfWeaponTypes];
  uint16_t energy;
  uint16_t cplxCounter;
  uint8_t level;
  uint8_t cplxStatus[NumberOfComplexes];
  uint8_t actualComplex;
  uint8_t bomb;
  uint8_t currentWeapon; // Cytadela 2025: Currently selected weapon
  bool difficult;
  bool visionNoise;
  // Cytadela 2025: Position data for mid-game saves
  float posX;       // Player X coordinate
  float posZ;       // Player Z coordinate
  float rotation;   // Player rotation angle (mRotY)
  bool hasPosition; // true if position data is valid
  // Cytadela 2025: Enemy state data
  uint16_t enemyCount;                       // Number of enemies saved
  EnemySaveState enemies[MAX_SAVED_ENEMIES]; // Enemy states
  // Cytadela 2025: Level modifications (picked items, used switches)
  uint16_t modifiedMapCount; // Number of map modifications
  ModifiedMapEntry
      modifiedMaps[MAX_LEVEL_MODIFICATIONS]; // Map entry modifications
  uint16_t modifiedSlotCount;                // Number of slot modifications
  ModifiedSlot modifiedSlots[MAX_LEVEL_MODIFICATIONS]; // Slot modifications
  // Cytadela 2025: Door modifications (opened/closed by buttons)
  uint16_t modifiedDoorCount; // Number of door modifications
  ModifiedDoor modifiedDoors[MAX_LEVEL_MODIFICATIONS]; // Door open states
};

class CytadelaSaveFile {
  SaveStruct saveEntries[NumberOfSaves];

public:
  bool read(const char *sysDirPath);
  bool write(const char *sysDirPath);
  void reset();

  SaveStruct getSave(uint32_t entry) {
    assert(entry < NumberOfSaves);
    return saveEntries[entry];
  }

  void setSave(uint32_t entry, SaveStruct &save) {
    assert(entry < NumberOfSaves);
    saveEntries[entry] = save;
  }
};

#endif
