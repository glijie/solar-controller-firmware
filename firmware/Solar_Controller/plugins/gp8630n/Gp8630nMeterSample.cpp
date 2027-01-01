#include "Gp8630nMeterSample.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
namespace {
static bool extractDsmrParenValue(const String& telegram, const char* obis, String& value) {
  value = "";
  const String key = String(obis) + "(";
  const int startKey = telegram.indexOf(key);
  if (startKey < 0) return false;
  const int start = startKey + key.length();
  const int end = telegram.indexOf(')', start);
  if (end <= start) return false;
  value = telegram.substring(start, end);
  value.trim();
  return value.length() > 0;
}

static bool parseDsmrKw(const String& value, double& kw) {
  String numeric = value;
  const int star = numeric.indexOf('*');
  if (star >= 0) numeric = numeric.substring(0, star);
  numeric.trim();
  if (numeric.length() == 0) return false;
  const char* start = numeric.c_str();
  char* endPtr = nullptr;
  const double parsed = strtod(start, &endPtr);
  if (endPtr == start || !isfinite(parsed)) return false;
  kw = parsed;
  return true;
}

}
bool gpReadMeterSample(const char* meterType,SCPlugin::MeterTextReader fetch,long& powerW,String& meterTimestamp) {
  powerW=0;meterTimestamp="";
  if(!meterType||strcmp(meterType,"homewizard")||!fetch)return false;
  String telegram;
  if(!fetch("/api/v1/telegram",telegram)||!telegram.length())return false;
  String importText;
  String exportText;
  if (!extractDsmrParenValue(telegram, "0-0:1.0.0", meterTimestamp)) return false;
  if (!extractDsmrParenValue(telegram, "1-0:1.7.0", importText)) return false;
  if (!extractDsmrParenValue(telegram, "1-0:2.7.0", exportText)) return false;

  double importKw = 0.0;
  double exportKw = 0.0;
  if (!parseDsmrKw(importText, importKw)) return false;
  if (!parseDsmrKw(exportText, exportKw)) return false;

  powerW = (long)lround((importKw - exportKw) * 1000.0);
  return true;
}

