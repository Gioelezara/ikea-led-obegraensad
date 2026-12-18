#pragma once

#ifdef ESP32
#include "PluginManager.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Cycles through the tickers in STOCK_SYMBOLS (constants.h), one page each:
// label and up/down arrow, daily change in percent, intraday chart.
// Quotes come from the Yahoo Finance chart API, no key needed. ESP32 only.
class StocksPlugin : public Plugin
{
private:
  static constexpr int CHART_POINTS = COLS;

  struct Quote
  {
    bool valid = false;
    float changePercent = 0;
    float chart[CHART_POINTS];
    int chartCount = 0;
  };

  std::vector<Quote> quotes;
  size_t currentPage = 0;
  unsigned long lastPageSwitch = 0;
  unsigned long lastUpdate = 0;
  unsigned long updateInterval = STOCK_UPDATE_MS;
  HTTPClient http;
  WiFiClientSecure *secureClient = nullptr;

  // false if a quote could not be fetched
  bool update();
  bool fetchQuotes(const String &url);
  bool parseQuote(const char *symbol, JsonVariantConst data, Quote &quote);
  void drawPage();

public:
  ~StocksPlugin()
  {
    if (secureClient != nullptr)
    {
      delete secureClient;
      secureClient = nullptr;
    }
  }

  void setup() override;
  void loop() override;
  void teardown() override;
  const char *getName() const override;
};

#endif
