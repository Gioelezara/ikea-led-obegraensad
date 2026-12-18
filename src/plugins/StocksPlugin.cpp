#ifdef ESP32

#include "plugins/StocksPlugin.h"
#include "plugins/TinyFont.h"
#include "plugins/stocks_ca.h"
#include <WiFi.h>
#include <math.h>

static const char *const SYMBOLS[] = STOCK_SYMBOLS;
static const char *const LABELS[] = STOCK_LABELS;
static constexpr size_t SYMBOL_COUNT = sizeof(SYMBOLS) / sizeof(SYMBOLS[0]);
static_assert(SYMBOL_COUNT == sizeof(LABELS) / sizeof(LABELS[0]),
              "STOCK_SYMBOLS and STOCK_LABELS need the same number of entries");

static constexpr int CHART_TOP = 12;
static constexpr int CHART_HEIGHT = ROWS - CHART_TOP;
static constexpr uint8_t CHART_FILL_BRIGHTNESS = 48;

void StocksPlugin::setup()
{
  if (secureClient == nullptr)
  {
    secureClient = new WiFiClientSecure();
    secureClient->setCACert(YAHOO_ROOT_CA);
  }
  quotes.resize(SYMBOL_COUNT);
  currentPage = 0;
  lastPageSwitch = millis();

  if (lastUpdate > 0 && millis() - lastUpdate < updateInterval)
  {
    drawPage();
    return;
  }

  // loading screen, data is fetched on the first loop
  Screen.clear();
  Screen.setPixel(4, 7, 1);
  Screen.setPixel(5, 7, 1);
  Screen.setPixel(7, 7, 1);
  Screen.setPixel(8, 7, 1);
  Screen.setPixel(10, 7, 1);
  Screen.setPixel(11, 7, 1);
  lastUpdate = 0;
}

void StocksPlugin::loop()
{
  if (lastUpdate == 0 || millis() - lastUpdate >= updateInterval)
  {
    // retry missing quotes soon instead of showing "--" for the full interval
    updateInterval = update() ? STOCK_UPDATE_MS : STOCK_RETRY_MS;
    lastUpdate = millis();
    lastPageSwitch = millis();
    drawPage();
  }
  else if (millis() - lastPageSwitch >= STOCK_PAGE_MS)
  {
    currentPage = (currentPage + 1) % SYMBOL_COUNT;
    lastPageSwitch = millis();
    drawPage();
  }
}

bool StocksPlugin::update()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("[Stocks] WiFi not connected, skipping update");
    return false;
  }

  // one request for all symbols: Yahoo drops connections opened in quick
  // succession, so separate requests per symbol often failed
  String url = "https://query1.finance.yahoo.com/v8/finance/spark?range=1d&interval=15m&symbols=";
  for (size_t i = 0; i < SYMBOL_COUNT; i++)
  {
    url += (i > 0 ? "," : "") + String(SYMBOLS[i]);
  }

  // on failure the last good quotes stay
  for (int attempt = 0; attempt < 2; attempt++)
  {
    if (attempt > 0)
    {
      delay(1000);
    }
    if (fetchQuotes(url))
    {
      bool allValid = true;
      for (const Quote &quote : quotes)
      {
        allValid = allValid && quote.valid;
      }
      return allValid;
    }
  }
  return false;
}

bool StocksPlugin::fetchQuotes(const String &url)
{
  Serial.printf("[Stocks] GET %s\n", url.c_str());

  http.begin(*secureClient, url);
  http.setTimeout(15000);
  http.setReuse(false);
  // Yahoo rejects requests without a browser-like user agent
  http.setUserAgent("Mozilla/5.0");
  // no chunked encoding, so the body can be parsed from the stream
  http.useHTTP10(true);

  int code = http.GET();
  if (code != HTTP_CODE_OK)
  {
    Serial.printf("[Stocks] HTTP %d %s (free heap %u, largest block %u)\n",
                  code,
                  code < 0 ? http.errorToString(code).c_str() : "",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getMaxAllocHeap());
    http.end();
    return false;
  }

  // the response is small (about 0.5 kB per symbol), no filter needed
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getStream());
  http.end();

  if (error)
  {
    Serial.printf("[Stocks] JSON parsing failed: %s\n", error.c_str());
    return false;
  }

  for (size_t i = 0; i < SYMBOL_COUNT; i++)
  {
    Quote quote;
    if (parseQuote(SYMBOLS[i], doc[SYMBOLS[i]], quote))
    {
      quotes[i] = quote;
    }
  }
  return true;
}

bool StocksPlugin::parseQuote(const char *symbol, JsonVariantConst data, Quote &quote)
{
  float previousClose = data["chartPreviousClose"] | 0.0f;

  // the series has gaps (null) where nothing was traded
  std::vector<float> closes;
  for (JsonVariantConst value : data["close"].as<JsonArrayConst>())
  {
    if (value.is<float>())
    {
      closes.push_back(value.as<float>());
    }
  }

  if (previousClose <= 0 || closes.empty())
  {
    Serial.printf("[Stocks] %s: no price in response\n", symbol);
    return false;
  }

  const float price = closes.back();
  quote.valid = true;
  quote.changePercent = (price - previousClose) / previousClose * 100.0f;

  quote.chartCount = 0;
  if (closes.size() >= 2)
  {
    // resample to one point per column
    for (int i = 0; i < CHART_POINTS; i++)
    {
      quote.chart[i] = closes[i * (closes.size() - 1) / (CHART_POINTS - 1)];
    }
    quote.chartCount = CHART_POINTS;
  }

  Serial.printf("[Stocks] %s: %.2f (%+.2f%%), %u points\n",
                symbol,
                price,
                quote.changePercent,
                (unsigned)closes.size());
  return true;
}

void StocksPlugin::drawPage()
{
  Screen.clear();

  const Quote &quote = quotes[currentPage];
  drawTinyText(0, 0, LABELS[currentPage]);

  if (!quote.valid)
  {
    drawTinyText((COLS - tinyTextWidth("--")) / 2, 6, "--");
    return;
  }

  // arrow in the top right corner
  const bool up = quote.changePercent >= 0;
  const int tipY = up ? 0 : 4;
  const int step = up ? 1 : -1;
  Screen.setPixel(14, tipY, 1);
  for (int x = 13; x <= 15; x++)
  {
    Screen.setPixel(x, tipY + step, 1);
  }
  Screen.setPixel(14, tipY + 2 * step, 1);
  Screen.setPixel(14, tipY + 3 * step, 1);
  Screen.setPixel(14, tipY + 4 * step, 1);

  // daily change, one decimal below 10 %
  char text[8];
  float change = quote.changePercent;
  if (fabsf(change) < 9.95f)
  {
    snprintf(text, sizeof(text), "%+.1f", change);
  }
  else
  {
    snprintf(text, sizeof(text), "%+.0f", change);
  }
  drawTinyText((COLS - tinyTextWidth(text)) / 2, 6, text);

  // intraday chart: line at full brightness, area below dimmed
  if (quote.chartCount == CHART_POINTS)
  {
    float minValue = quote.chart[0];
    float maxValue = quote.chart[0];
    for (int i = 1; i < CHART_POINTS; i++)
    {
      minValue = min(minValue, quote.chart[i]);
      maxValue = max(maxValue, quote.chart[i]);
    }
    const float range = maxValue - minValue;

    for (int x = 0; x < CHART_POINTS; x++)
    {
      int level = range > 0 ? lroundf((quote.chart[x] - minValue) / range * (CHART_HEIGHT - 1))
                            : CHART_HEIGHT / 2;
      int y = ROWS - 1 - level;
      Screen.setPixel(x, y, 1);
      for (int below = y + 1; below < ROWS; below++)
      {
        Screen.setPixel(x, below, 1, CHART_FILL_BRIGHTNESS);
      }
    }
  }
}

void StocksPlugin::teardown()
{
  http.end();
}

const char *StocksPlugin::getName() const
{
  return "Stocks";
}

#endif
