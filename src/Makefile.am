bin_PROGRAMS      = cytadela
noinst_HEADERS    = cmf/CMFile.h cmf/File3Dg.h cmf/GameObjectsManager.h cmf/I3Dg.h cmf/Enemy.h \
                    cmf/fileio.h CytadelaDefinitions.h CCytadelaConfig.h CCytadelaGame.h \
                    CCytadelaMain.h CCytadelaMenu.h CytadelaSaveFile.h CInfoText.h \
                    COGLClass.h CSDLClass.h farread.h GameControl.h \
                    Localization.h UsableItem.h videoplayer.h
cytadela_SOURCES  = cmf/CMFile.cpp cmf/File3Dg.cpp cmf/GameObjectsManager.cpp cmf/I3Dg.cpp \
                    cmf/Enemy.cpp cmf/fileio.cpp CCytadelaConfig.cpp CCytadelaGame.cpp \
                    CCytadelaMain.cpp CCytadelaMenu.cpp CytadelaSaveFile.cpp CInfoText.cpp \
                    COGLClass.cpp CSDLClass.cpp farread.cpp GameControl.cpp \
                    Localization.cpp UsableItem.cpp videoplayer.cpp main.cpp
cytadela_LDADD = $(SDL_LIBS) -lvlc
DEFS              = -DDATADIR=\"$(datadir)/cytadela\"
