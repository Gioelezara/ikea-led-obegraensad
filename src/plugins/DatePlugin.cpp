#include "plugins/DatePlugin.h"
#include "plugins/TinyFont.h"
#include "timing.h"

static const char *const WEEKDAYS[7] = {"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"};

void DatePlugin::setup()
{
  // loading screen
  Screen.clear();
  Screen.setPixel(4, 7, 1);
  Screen.setPixel(5, 7, 1);
  Screen.setPixel(7, 7, 1);
  Screen.setPixel(8, 7, 1);
  Screen.setPixel(10, 7, 1);
  Screen.setPixel(11, 7, 1);

  previousDay = -1;
}

void DatePlugin::loop()
{
  if (!getSyncedLocalTime(timeinfo) || timeinfo.tm_mday == previousDay)
  {
    return;
  }
  previousDay = timeinfo.tm_mday;

  Screen.clear();

  const char *weekday = WEEKDAYS[timeinfo.tm_wday];
  drawTinyText((COLS - tinyTextWidth(weekday)) / 2, 2, weekday);

  // two digit day and month, 2 px apart, fill the 16 px exactly
  char day[3];
  char month[3];
  snprintf(day, sizeof(day), "%02d", timeinfo.tm_mday);
  snprintf(month, sizeof(month), "%02d", timeinfo.tm_mon + 1);
  drawTinyText(0, 9, day);
  drawTinyText(9, 9, month);
}

const char *DatePlugin::getName() const
{
  return "Date";
}
