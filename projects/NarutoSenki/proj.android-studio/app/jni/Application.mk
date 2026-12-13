APP_STL := c++_shared

APP_CPPFLAGS := -std=c++20 -frtti -fsigned-char -fexceptions -Wno-deprecated-declarations -Wno-inconsistent-missing-override -Wno-writable-strings -Wno-multichar
APP_LDFLAGS := -latomic

APP_SHORT_COMMANDS := true

ifeq ($(NDK_DEBUG),1)
  APP_CPPFLAGS += -DNDEBUG -DCOCOS2D_DEBUG=1
else
  APP_CPPFLAGS += -O3 -DNDEBUG -DCOCOS2D_DEBUG=0
endif
