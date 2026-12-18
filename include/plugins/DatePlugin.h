#pragma once

#include "PluginManager.h"

// Italian weekday on top, day and month below, e.g. "VEN" / "18 12"
class DatePlugin : public Plugin
{
private:
  struct tm timeinfo;
  int previousDay;

public:
  void setup() override;
  void loop() override;
  const char *getName() const override;
};
