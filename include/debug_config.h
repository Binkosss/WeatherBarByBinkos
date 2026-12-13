#pragma once

#define DEBUG_BUTTON        0
#define DEBUG_WIFI          1
#define DEBUG_NTP           1
#define DEBUG_WEATHER       1
#define DEBUG_WEATHER_DATA  0
#define DEBUG_GUI           0
#define DEBUG_PERFORMANCE   0
#define DEBUG_SYSTEM        1
#define DEBUG_SETTINGS      1

#ifndef DEBUG_ICONS
#define DEBUG_ICONS         0
#endif
#ifndef DEBUG_HOME
#define DEBUG_HOME          0
#endif
#if DEBUG_HOME && DEBUG_ICONS
#error "Wybierz tylko jeden tryb: DEBUG_HOME lub DEBUG_ICONS"
#endif
#define DEBUG_ERRORS        1
