#pragma once
#include <Arduino.h>
#include "../../plugin_api/PluginRegistry.h"
bool gpReadMeterSample(const char*,SCPlugin::MeterTextReader,long&,String&);
