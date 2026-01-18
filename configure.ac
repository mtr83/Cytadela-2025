AC_INIT(cytadela, 1.0)
AM_INIT_AUTOMAKE

AC_PROG_CXX

dnl Cytadela 2025: Check for libSDL2 library
AC_CHECK_PROG(SDLCONFIG,sdl2-config,"yes","no")
if test "$SDLCONFIG" = "yes"; then
    SDL_CFLAGS=`sdl2-config --cflags`
    SDL_LIBS=`sdl2-config --libs`
    SDL_LIBS="$SDL_LIBS -lSDL2_mixer"
    CXXFLAGS="$CXXFLAGS $SDL_CFLAGS"
    AC_SUBST(SDL_LIBS)
else
    AC_MSG_ERROR([SDL2 library is required (install with: brew install sdl2 sdl2_mixer)])
fi

dnl Check for OpenGL, GLU and VLC headers
dnl On macOS, OpenGL headers are in OpenGL/ not GL/
AC_CHECK_HEADERS([OpenGL/gl.h],
    [have_opengl_macos=yes],
    [AC_CHECK_HEADERS([GL/gl.h],,[AC_MSG_ERROR([OpenGL headers not found])])])
    
AC_CHECK_HEADERS([OpenGL/glu.h],
    [have_glu_macos=yes],
    [AC_CHECK_HEADERS([GL/glu.h],,[AC_MSG_ERROR([GLU headers not found])])])

dnl Add VLC include path for macOS
CXXFLAGS="$CXXFLAGS -I/Applications/VLC.app/Contents/MacOS/include"
CPPFLAGS="$CPPFLAGS -I/Applications/VLC.app/Contents/MacOS/include"
AC_CHECK_HEADERS("vlc/vlc.h",,AC_MSG_ERROR([VLC headers not found]))

dnl On macOS, use framework linking for OpenGL and CoreFoundation
LDFLAGS="$LDFLAGS -framework OpenGL -framework CoreFoundation -L/Applications/VLC.app/Contents/MacOS/lib"
AC_CHECK_LIB(vlc,libvlc_new,,AC_MSG_ERROR([VLC library not found]))

AC_OUTPUT([Makefile src/Makefile data/Makefile])
