/*
  File: videoplayer.h
  Copyright 2025-2026 Michał Trojan. License: GNU GPL v3.
  Based on original work by Tomasz Kaźmierczak.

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

#ifndef _VIDEOPLAYER_H_
#define _VIDEOPLAYER_H_

#include <SDL.h>

// Cytadela 2025: SDL2 - use SDL_Window instead of SDL_Surface
bool play(const char *filename, SDL_Window *window, bool offOnFinish,
          bool audio);

// Legacy API for compatibility (deprecated)
bool play(const char *filename, SDL_Surface *screen, bool offOnFinish,
          bool audio);

#endif //_VIDEOPLAYER_H_
