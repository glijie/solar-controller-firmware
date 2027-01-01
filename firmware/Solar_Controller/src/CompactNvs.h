#pragma once
#include <Preferences.h>
// Exact IEEE-754 float bits, stored as one NVS U32 entry under a separate key.
float compactGetFloat(Preferences& prefs,const char* key,float fallback);
bool compactPutFloat(Preferences& prefs,const char* key,float value);
void compactNvsMigrate();
void printCompactNvsStats();
