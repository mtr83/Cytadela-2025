/* libSDL2 and libVLC sample code
 * Based on original code by Sam Hocevar <sam@zoy.org>
 *
 Copyright 2025-2026 Michał Trojan. License: GNU GPL v3.
 Based on original work by Tomasz Kaźmierczak and Tomasz Wisniewski.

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

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>
#include <SDL_mutex.h>

#include <vlc/vlc.h>

#define VIDEOWIDTH 640
#define VIDEOHEIGHT 400

// SDL2 video context
struct VideoContext {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  SDL_mutex *mutex;
  uint8_t *pixels;
  int pitch;
};

static void *lockVideo(void *data, void **p_pixels) {
  struct VideoContext *ctx = (struct VideoContext *)data;
  SDL_LockMutex(ctx->mutex);
  *p_pixels = ctx->pixels;
  return NULL;
}

static void unlockVideo(void *data, void *id, void *const *p_pixels) {
  struct VideoContext *ctx = (struct VideoContext *)data;
  SDL_UnlockMutex(ctx->mutex);
  (void)id;
  (void)p_pixels;
}

static void displayVideo(void *data, void *id) {
  (void)data;
  (void)id;
}

// Helper function to cleanup resources
static void cleanupVideoContext(struct VideoContext *ctx) {
  if (ctx->mutex)
    SDL_DestroyMutex(ctx->mutex);
  if (ctx->pixels)
    free(ctx->pixels);
  if (ctx->texture)
    SDL_DestroyTexture(ctx->texture);
  if (ctx->renderer)
    SDL_DestroyRenderer(ctx->renderer);
}

// SDL2 implementation using window and renderer
bool play(const char *filename, SDL_Window *window, bool offOnFinish,
          bool audio) {
  if (!window) {
    fprintf(stderr, "ERROR: Video playback requires a valid SDL_Window\n");
    return false;
  }

  libvlc_instance_t *libvlc = NULL;
  libvlc_media_t *m = NULL;
  libvlc_media_player_t *mp = NULL;
  char const *vlc_argv[] = {"--ignore-config", audio ? "" : "--noaudio",
                            "--no-xlib", "--no-video-title-show"};
  int vlc_argc = sizeof(vlc_argv) / sizeof(*vlc_argv);

  struct VideoContext ctx;
  memset(&ctx, 0, sizeof(ctx));
  ctx.window = window;

  // Create renderer for this window
  ctx.renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!ctx.renderer) {
    fprintf(stderr, "ERROR: SDL_CreateRenderer failed: %s\n", SDL_GetError());
    return false;
  }

  // Create texture for video frames
  ctx.texture =
      SDL_CreateTexture(ctx.renderer, SDL_PIXELFORMAT_BGRA32,
                        SDL_TEXTUREACCESS_STREAMING, VIDEOWIDTH, VIDEOHEIGHT);
  if (!ctx.texture) {
    fprintf(stderr, "ERROR: SDL_CreateTexture failed: %s\n", SDL_GetError());
    cleanupVideoContext(&ctx);
    return false;
  }

  // Allocate pixel buffer for VLC output
  ctx.pitch = VIDEOWIDTH * 4; // BGRA32
  ctx.pixels = (uint8_t *)malloc(VIDEOHEIGHT * ctx.pitch);
  if (!ctx.pixels) {
    cleanupVideoContext(&ctx);
    return false;
  }
  memset(ctx.pixels, 0, VIDEOHEIGHT * ctx.pitch);

  ctx.mutex = SDL_CreateMutex();

  // Initialize libVLC
  libvlc = libvlc_new(vlc_argc, vlc_argv);
  if (libvlc == NULL) {
    fprintf(stderr, "ERROR: libvlc_new() failed - VLC not available\n");
    cleanupVideoContext(&ctx);
    return false;
  }

  m = libvlc_media_new_path(libvlc, filename);
  if (m == NULL) {
    fprintf(stderr, "ERROR: libvlc_media_new_path() failed for: %s\n",
            filename);
    libvlc_release(libvlc);
    cleanupVideoContext(&ctx);
    return false;
  }

  mp = libvlc_media_player_new_from_media(m);
  libvlc_media_release(m);

  if (mp == NULL) {
    fprintf(stderr, "ERROR: libvlc_media_player_new_from_media() failed\n");
    libvlc_release(libvlc);
    cleanupVideoContext(&ctx);
    return false;
  }

  // Set up VLC to render to our pixel buffer
  libvlc_video_set_callbacks(mp, lockVideo, unlockVideo, displayVideo, &ctx);
  libvlc_video_set_format(mp, "BGRA", VIDEOWIDTH, VIDEOHEIGHT, ctx.pitch);
  libvlc_media_player_play(mp);

  // Get window size for centering video
  int windowW = 0, windowH = 0;
  SDL_GetWindowSize(window, &windowW, &windowH);
  SDL_Rect destRect;
  destRect.x = (windowW - VIDEOWIDTH) / 2;
  destRect.y = (windowH - VIDEOHEIGHT) / 2;
  destRect.w = VIDEOWIDTH;
  destRect.h = VIDEOHEIGHT;

  // Main playback loop
  SDL_Event event;
  bool running = true;

  while (running) {
    // Handle events
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_QUIT:
        running = false;
        break;
      case SDL_KEYDOWN:
        switch (event.key.keysym.sym) {
        case SDLK_ESCAPE:
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
          running = false;
          break;
        case SDLK_SPACE:
          libvlc_media_player_pause(mp);
          break;
        default:
          break;
        }
        break;
      }
    }

    // Update texture from pixel buffer
    SDL_LockMutex(ctx.mutex);
    SDL_UpdateTexture(ctx.texture, NULL, ctx.pixels, ctx.pitch);
    SDL_UnlockMutex(ctx.mutex);

    // Render
    SDL_SetRenderDrawColor(ctx.renderer, 0, 0, 0, 255);
    SDL_RenderClear(ctx.renderer);
    SDL_RenderCopy(ctx.renderer, ctx.texture, NULL, &destRect);
    SDL_RenderPresent(ctx.renderer);

    SDL_Delay(10);

    // Check if playback ended
    libvlc_state_t state = libvlc_media_player_get_state(mp);
    if (state == libvlc_Ended && offOnFinish)
      break;
  }

  // Cleanup VLC
  libvlc_media_player_stop(mp);
  libvlc_media_player_release(mp);
  libvlc_release(libvlc);

  // Cleanup SDL resources
  cleanupVideoContext(&ctx);

  return true;
}

// Legacy SDL_Surface API - stub for compatibility
bool play(const char *filename, SDL_Surface *screen, bool offOnFinish,
          bool audio) {
  fprintf(
      stderr,
      "Video playback: Legacy SDL_Surface API deprecated, use SDL_Window\n");
  (void)filename;
  (void)screen;
  (void)offOnFinish;
  (void)audio;
  return false;
}
