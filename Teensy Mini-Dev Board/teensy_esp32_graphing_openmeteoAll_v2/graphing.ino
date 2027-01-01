// =============================================================
// DYNAMIC GRAPH LAYOUT
// =============================================================

struct GraphLayout {

  int screenWidth;
  int screenHeight;

  int graphX;
  int graphRight;

  int graphTop;
  int graphBottom;

  int graphWidth;
  int graphHeight;

  int hourSpacing;

  int iconY;
  int hourLabelY;
  int legendY;

  int buttonY;
  int buttonWidth;
  int buttonHeight;
};

GraphLayout graphLayout;

// =============================================================
// CALCULATE GRAPH LAYOUT
// =============================================================

void calculateGraphLayout(GraphType graphType) {

  GraphLayout &g = graphLayout;

  g.screenWidth  = tft.width();
  g.screenHeight = tft.height();

  bool allGraph = (graphType == GRAPH_ALL);

  // ---------------------------------------------------------
  // Horizontal layout
  // ---------------------------------------------------------

  int leftMargin = allGraph ? 130 : 48;
  int rightMargin = 18;

  g.graphX = leftMargin;
  g.graphRight = g.screenWidth - rightMargin;

  g.graphWidth = g.graphRight - g.graphX;

  g.hourSpacing = g.graphWidth / 23;

  // Recalculate width to align exactly with 24 points
  g.graphWidth = g.hourSpacing * 23;
  g.graphRight = g.graphX + g.graphWidth;

  // ---------------------------------------------------------
  // Vertical layout
  // ---------------------------------------------------------

  g.iconY = 35;

  g.graphTop = 65;

  g.buttonHeight = 45;
  g.buttonY = g.screenHeight - 65;

  g.legendY = g.buttonY - 27;

  g.graphBottom = g.legendY - 25;

  g.graphHeight = g.graphBottom - g.graphTop;

  g.hourLabelY = g.graphBottom + 10;

  // ---------------------------------------------------------
  // Button sizing
  // ---------------------------------------------------------

  g.buttonWidth = g.screenWidth / 4;
}

//-------------------------------------------------------------
// Add a reusable X-coordinate helper
//---------------------------------------------------------------
int graphHourX(int hour) {

  return graphLayout.graphX +
         (hour * graphLayout.graphWidth) / 23;
}

// =============================================================
// GRAPH DATA ACCESS
// =============================================================
float getGraphValue(GraphSeries series, int index) {

  switch (series) {

    case SERIES_RAIN:
      return weather.hourly_rain[index];

    case SERIES_SNOW:
      return weather.hourly_snow[index];

    case SERIES_WIND:
      return weather.hourly_wind[index];

    case SERIES_GUST:
      return weather.hourly_gust[index];

    case SERIES_TEMP:
      return weather.hourly_temps[index];

    case SERIES_POP:
      return weather.hourly_pop[index];

    default:
      return 0;
  }
}

// =============================================================
// AXIS SCALING HELPERS
// =============================================================
float graphRoundUp(float value, float step) {
  if (step <= 0) return value;
  return ceilf(value / step) * step;
}


float graphRoundDown(float value, float step) {
  if (step <= 0) return value;
  return floorf(value / step) * step;
}

// =============================================================
// GRAPH SCALING
// =============================================================
int graphValueToY(
    float value,
    float minValue,
    float maxValue
) {

  GraphLayout &g = graphLayout;

  if (maxValue <= minValue) {
    return g.graphBottom;
  }

  float fraction =
      (value - minValue) / (maxValue - minValue);

  fraction = constrain(fraction, 0.0f, 1.0f);

  return g.graphBottom -
         (int)(fraction * g.graphHeight);
}

// =============================================================
// DRAW GRAPH GRID
// =============================================================
void drawGraphGrid(
    float minValue,
    float maxValue,
    int decimals,
    const char* units
) {

  GraphLayout &g = graphLayout;

  tft.setFont(Arial_10);
  tft.setTextColor(COLOR_GRAY);

  // Units
  tft.setCursor(5, g.graphTop - 18);
  tft.print(units);

  // Horizontal grid lines
  for (int i = 0; i <= 4; i++) {

    int y = g.graphTop +
            i * g.graphHeight / 4;

    float value =
        maxValue -
        i * (maxValue - minValue) / 4.0f;

    uint16_t color =
        (i == 0 || i == 4)
            ? COLOR_GRAY
            : COLOR_DARKGREY;

    tft.drawFastHLine(
        g.graphX,
        y,
        g.graphWidth,
        color
    );

    tft.setCursor(3, y - 5);
    tft.print(value, decimals);
  }

  // Hour markers
  for (int hr = 0; hr < 24; hr += 3) {

    int x = graphHourX(hr);

    tft.drawFastVLine(
        x,
        g.graphBottom,
        8,
        COLOR_GRAY
    );

    tft.setCursor(x - 8, g.hourLabelY);
    tft.printf("%02d", hr);
  }
}

// =============================================================
// DRAW WEATHER ICONS
// =============================================================
void drawGraphWeatherIcons(int dayIndex) {

  GraphLayout &g = graphLayout;

  int startIndex = dayIndex * 24;

  int increment =
      (currentGraphType == GRAPH_ALL) ? 1 : 3;

  for (int hr = 0; hr < 24; hr += increment) {

    int x = graphHourX(hr);
#if 0
    const char* icon =
        getWeatherIconFilename(
            weather.hourly_wmoCodes[startIndex + hr]
        );
								
    drawQuarterScaledImage(icon, x, g.iconY);
#else
		const char* icon = 
				getWeatherIconSmallBMPImage(weather.hourly_wmoCodes[startIndex + hr]);
    draw24x24ScaledImage(icon, x, g.iconY);
#endif
  }
}

// =============================================================
// DRAW ONE DATA SERIES
// =============================================================
void drawGraphSeries(
    int dayIndex,
    GraphSeries series,
    float minValue,
    float maxValue,
    uint16_t color
) {

  int startIndex = dayIndex * 24;

  int previousX = -1;
  int previousY = -1;

  for (int hr = 0; hr < 24; hr++) {

    int index = startIndex + hr;

    float value = getGraphValue(series, index);

    int x = graphHourX(hr);

    int y = graphValueToY(
        value,
        minValue,
        maxValue
    );

    if (previousX >= 0) {

      tft.drawLine(
          previousX,
          previousY,
          x,
          y,
          color
      );
    }

    // Only individual graphs get point markers
    if (currentGraphType != GRAPH_ALL) {
      tft.fillCircle(x, y, 2, color);
    }

    previousX = x;
    previousY = y;
  }
}


// =============================================================
// FIND DATA RANGE
// =============================================================
void getGraphRange(
    int dayIndex,
    GraphSeries series,
    float &minValue,
    float &maxValue
) {

  int startIndex = dayIndex * 24;

  minValue = getGraphValue(series, startIndex);
  maxValue = minValue;

  for (int hr = 1; hr < 24; hr++) {

    float value = getGraphValue(series, startIndex + hr);

    if (value < minValue) minValue = value;
    if (value > maxValue) maxValue = value;
  }
}

// =============================================================
// GRAPH LEGEND
// =============================================================

void drawGraphLegendItem(
    int x,
    int y,
    const char* label,
    uint16_t color
) {

  tft.fillCircle(x, y + 5, 4, color);

  tft.setFont(Arial_10_Bold);
  tft.setTextColor(color);
  tft.setCursor(x + 10, y);

  tft.print(label);
}


// =============================================================
// PRECIPITATION GRAPH
// =============================================================
void plotPrecipitationGraph(int dayIndex) {
  float minRain, maxRain;
  float minSnow, maxSnow;

  getGraphRange(dayIndex, SERIES_RAIN, minRain, maxRain);
  getGraphRange(dayIndex, SERIES_SNOW, minSnow, maxSnow);

  float maxValue = max(maxRain, maxSnow);

  // Choose precipitation axis step
  float step;

  if (maxValue <= 0.10f) {
    step = 0.025f;
  }
  else if (maxValue <= 0.50f) {
    step = 0.05f;
  }
  else {
    step = 0.25f;
  }

  maxValue = graphRoundUp(maxValue, step);

  if (maxValue <= 0) maxValue = step * 4;

  drawGraphGrid(0, maxValue, 2, "in");

  drawGraphSeries(
      dayIndex,
      SERIES_RAIN,
      0,
      maxValue,
      COLOR_CYAN
  );

  drawGraphSeries(
      dayIndex,
      SERIES_SNOW,
      0,
      maxValue,
      COLOR_WHITE
  );

  drawGraphLegendItem(35, 235, "Rain (in)", COLOR_CYAN);
  drawGraphLegendItem(190, 235, "Snow (in)", COLOR_WHITE);
}


// =============================================================
// WIND GRAPH
// =============================================================
void plotWindGraph(int dayIndex) {

  float minWind, maxWind;
  float minGust, maxGust;

  getGraphRange(dayIndex, SERIES_WIND, minWind, maxWind);
  getGraphRange(dayIndex, SERIES_GUST, minGust, maxGust);

  float maxValue = max(maxWind, maxGust);

  float step = 5.0f;

  maxValue = graphRoundUp(maxValue, step);

  if (maxValue <= 0) maxValue = 5.0f;

  drawGraphGrid(0, maxValue, 0, "mph");

  drawGraphSeries(
      dayIndex,
      SERIES_WIND,
      0,
      maxValue,
      COLOR_YELLOW
  );

  drawGraphSeries(
      dayIndex,
      SERIES_GUST,
      0,
      maxValue,
      COLOR_ORANGE
  );

  drawGraphLegendItem(35, 235, "Wind (mph)", COLOR_YELLOW);
  drawGraphLegendItem(190, 235, "Gusts (mph)", COLOR_ORANGE);
}

// =============================================================
// TEMPERATURE GRAPH
// =============================================================
void plotTemperatureGraph(int dayIndex) {

  float minTemp, maxTemp;

  getGraphRange(dayIndex, SERIES_TEMP, minTemp, maxTemp);

  float step = 5.0f;

  minTemp = graphRoundDown(minTemp - 2.0f, step);
  maxTemp = graphRoundUp(maxTemp + 2.0f, step);

  if (maxTemp <= minTemp) {
    maxTemp = minTemp + 5.0f;
  }

  drawGraphGrid(minTemp, maxTemp, 0, "F");

  drawGraphSeries(
      dayIndex,
      SERIES_TEMP,
      minTemp,
      maxTemp,
      COLOR_CYAN
  );

  drawGraphLegendItem(
      35,
      235,
      "Temperature (F)",
      COLOR_CYAN
  );
}


// =============================================================
// ATMOSPHERE GRAPH
// =============================================================
void plotAtmosphereGraph(int dayIndex) {

  drawGraphGrid(0, 100, 0, "%");

  drawGraphSeries(
      dayIndex,
      SERIES_POP,
      0,
      100,
      COLOR_CYAN
  );

  drawGraphLegendItem(
      35,
      235,
      "Precipitation Probability (%)",
      COLOR_CYAN
  );
}

// =============================================================
// DRAW MULTI-AXIS Y LABELS
// Uses dynamic graphLayout geometry
// =============================================================
void drawAllGraphAxis(
    int x,
    float minValue,
    float maxValue,
    int decimals,
    const char* label,
    uint16_t color
) {

  GraphLayout &g = graphLayout;

  tft.setFont(Arial_10);
  tft.setTextColor(color);

  // Axis title
  tft.setCursor(x, g.graphTop - 15);
  tft.print(label);

  // Five tick labels
  for (int i = 0; i <= 4; i++) {

    float value =
        maxValue -
        i * (maxValue - minValue) / 4.0f;

    int y =
        g.graphTop +
        i * g.graphHeight / 4;

    tft.setCursor(x, y - 5);
    tft.print(value, decimals);
  }
}

// =============================================================
// DRAW SERIES ON MULTI-AXIS GRAPH
// =============================================================
void drawAllGraphSeries(
    int dayIndex,
    GraphSeries series,
    float minValue,
    float maxValue,
    uint16_t color
) {

  drawGraphSeries(
      dayIndex,
      series,
      minValue,
      maxValue,
      color
  );
}

// =============================================================
// MULTI-AXIS GRID
// Dynamic sizing using graphLayout
// =============================================================
void drawAllGraphGrid() {
  GraphLayout &g = graphLayout;

  // ---------------------------------------------------------
  // Horizontal grid lines
  // ---------------------------------------------------------
  for (int i = 0; i <= 4; i++) {
    int y = g.graphTop + i * g.graphHeight / 4;
    uint16_t color =
        (i == 0 || i == 4)
            ? COLOR_GRAY
            : COLOR_DARKGREY;
    tft.drawFastHLine(
        g.graphX,
        y,
        g.graphWidth + 1,
        color
    );
  }

  // ---------------------------------------------------------
  // Vertical grid lines every 3 hours
  // ---------------------------------------------------------

  for (int hr = 0; hr < 24; hr += 3) {

    int x = graphHourX(hr);

    tft.drawFastVLine(
        x,
        g.graphTop,
        g.graphHeight + 1,
        COLOR_DARKGREY
    );

    // Hour labels
    tft.setFont(Arial_10);
    tft.setTextColor(COLOR_GRAY);

    tft.setCursor(x - 8, g.hourLabelY);
    tft.printf("%02d", hr);
  }
}

// =============================================================
// ALL GRAPH
// Temperature, Wind, Gusts, Rain, Snow, PoP
// Independent scaling, no numerical Y-axis labels
// =============================================================
// ALL WEATHER GRAPH WITH MULTIPLE Y AXES
// =============================================================
void plotAllGraph(int dayIndex) {

  float minTemp, maxTemp;
  float minWind, maxWind;
  float minGust, maxGust;
  float minRain, maxRain;
  float minSnow, maxSnow;

  // ---------------------------------------------------------
  // Calculate ranges
  // ---------------------------------------------------------

  getGraphRange(dayIndex, SERIES_TEMP, minTemp, maxTemp);
  getGraphRange(dayIndex, SERIES_WIND, minWind, maxWind);
  getGraphRange(dayIndex, SERIES_GUST, minGust, maxGust);
  getGraphRange(dayIndex, SERIES_RAIN, minRain, maxRain);
  getGraphRange(dayIndex, SERIES_SNOW, minSnow, maxSnow);

  // Temperature range
  minTemp = floorf(minTemp / 5.0f) * 5.0f;
  maxTemp = ceilf(maxTemp / 5.0f) * 5.0f;

  if (maxTemp <= minTemp) maxTemp = minTemp + 5.0f;

  // Wind range shared by wind and gusts
  float maxWindAxis = max(maxWind, maxGust);
  maxWindAxis = ceilf(maxWindAxis / 5.0f) * 5.0f;

  if (maxWindAxis <= 0) maxWindAxis = 5.0f;

  // Precipitation range shared by rain and snow
  float maxPrecip = max(maxRain, maxSnow);

  if (maxPrecip <= 0.10f) {
    maxPrecip = 0.10f;
  }
  else {
    maxPrecip = ceilf(maxPrecip / 0.10f) * 0.10f;
  }

  // ---------------------------------------------------------
  // Draw grid
  // ---------------------------------------------------------

  drawAllGraphGrid();

  // ---------------------------------------------------------
  // Draw four Y axes
  // ---------------------------------------------------------

  // Divide the available left margin into four axis columns
int axisWidth = graphLayout.graphX / 4;

drawAllGraphAxis(
    axisWidth * 0 + 3,
    minTemp, maxTemp, 0,
    "F", COLOR_CYAN
);

drawAllGraphAxis(
    axisWidth * 1 + 3,
    0, maxWindAxis, 0,
    "mph", COLOR_YELLOW
);

drawAllGraphAxis(
    axisWidth * 2 + 3,
    0, maxPrecip, 2,
    "in", COLOR_BLUE
);

drawAllGraphAxis(
    axisWidth * 3 + 3,
    0, 100, 0,
    "%", COLOR_GREEN
);

  // ---------------------------------------------------------
  // Plot all six series
  // ---------------------------------------------------------

  drawAllGraphSeries(
      dayIndex, SERIES_TEMP,
      minTemp, maxTemp,
      COLOR_CYAN
  );

  drawAllGraphSeries(
      dayIndex, SERIES_WIND,
      0, maxWindAxis,
      COLOR_YELLOW
  );

  drawAllGraphSeries(
      dayIndex, SERIES_GUST,
      0, maxWindAxis,
      COLOR_ORANGE
  );

  drawAllGraphSeries(
      dayIndex, SERIES_RAIN,
      0, maxPrecip,
      COLOR_BLUE
  );

  drawAllGraphSeries(
      dayIndex, SERIES_SNOW,
      0, maxPrecip,
      COLOR_WHITE
  );

  drawAllGraphSeries(
      dayIndex, SERIES_POP,
      0, 100,
      COLOR_GREEN
  );

  // ---------------------------------------------------------
  // Legend
  // ---------------------------------------------------------

  drawGraphLegendItem(35, 228, "Temp", COLOR_CYAN);
  drawGraphLegendItem(165, 228, "Wind", COLOR_YELLOW);
  drawGraphLegendItem(295, 228, "Gusts", COLOR_ORANGE);

  drawGraphLegendItem(35, 243, "Rain", COLOR_BLUE);
  drawGraphLegendItem(165, 243, "Snow", COLOR_WHITE);
  drawGraphLegendItem(295, 243, "PoP", COLOR_GREEN);
}


// =============================================================
// GRAPH NAVIGATION BUTTONS
// =============================================================
// =============================================================
// DRAW GRAPH NAVIGATION BUTTONS
// Dynamic positioning based on display dimensions
// =============================================================

void drawGraphNavigation() {

  GraphLayout &g = graphLayout;

  const int buttonGap = 15;
  const int buttonW = g.buttonWidth;
  const int buttonH = g.buttonHeight;
  const int buttonY = g.buttonY;

  // Center all three buttons horizontally
  int totalWidth = (3 * buttonW) + (2 * buttonGap);
  int startX = (g.screenWidth - totalWidth) / 2;

  int backX = startX;
  int prevX = backX + buttonW + buttonGap;
  int nextX = prevX + buttonW + buttonGap;

  // ---------------------------------------------------------
  // BACK
  // ---------------------------------------------------------

  tft.drawRoundRect(
      backX, buttonY,
      buttonW, buttonH,
      8, COLOR_WHITE
  );

  // ---------------------------------------------------------
  // PREV
  // ---------------------------------------------------------

  tft.drawRoundRect(
      prevX, buttonY,
      buttonW, buttonH,
      8, COLOR_WHITE
  );

  // ---------------------------------------------------------
  // NEXT
  // ---------------------------------------------------------

  tft.drawRoundRect(
      nextX, buttonY,
      buttonW, buttonH,
      8, COLOR_WHITE
  );

  // ---------------------------------------------------------
  // Button labels
  // ---------------------------------------------------------

  tft.setFont(Arial_12_Bold);
  tft.setTextColor(COLOR_WHITE);

  int textY = buttonY + (buttonH - 15) / 2;

  tft.setCursor(backX + (buttonW - 45) / 2, textY);
  tft.print("BACK");

  tft.setCursor(prevX + (buttonW - 45) / 2, textY);
  tft.print("PREV");

  tft.setCursor(nextX + (buttonW - 45) / 2, textY);
  tft.print("NEXT");
}


// =============================================================
// MAIN GRAPH SCREEN
// =============================================================

void showDayGraphScreen(int dayIndex) {

  if (dayIndex < 0 || dayIndex >= DAY_COUNT) return;

  currentScreen = SCREEN_GRAPH;
  currentSelectedDay = dayIndex;

  calculateGraphLayout(currentGraphType);

  tft.fillScreen(COLOR_BG);

  // Header
  tft.setFont(Arial_12_Bold);
  tft.setTextColor(COLOR_YELLOW);
  tft.setCursor(15, 8);

  tft.printf(
      "%s (%s)",
      weather.days[dayIndex].c_str(),
      weather.dates[dayIndex].c_str()
  );

  tft.setTextColor(COLOR_WHITE);
  tft.setCursor(210, 8);

  switch (currentGraphType) {

    case GRAPH_PRECIPITATION:
      tft.print("Precipitation");
      break;

    case GRAPH_WIND:
      tft.print("Wind");
      break;

    case GRAPH_TEMPERATURE:
      tft.print("Temperature");
      break;

    case GRAPH_ATMOSPHERE:
      tft.print("Atmosphere");
      break;

    case GRAPH_ALL:
      tft.print("All Weather");
      break;

    default:
      break;
  }

  drawGraphWeatherIcons(dayIndex);

  switch (currentGraphType) {

    case GRAPH_PRECIPITATION:
      plotPrecipitationGraph(dayIndex);
      break;

    case GRAPH_WIND:
      plotWindGraph(dayIndex);
      break;

    case GRAPH_TEMPERATURE:
      plotTemperatureGraph(dayIndex);
      break;

    case GRAPH_ATMOSPHERE:
      plotAtmosphereGraph(dayIndex);
      break;

    case GRAPH_ALL:
      plotAllGraph(dayIndex);
      break;

    default:
      break;
  }

  drawGraphNavigation();
}


// =============================================================
// GRAPH SELECTION
// =============================================================

void nextGraph() {

  currentGraphType =
      (GraphType)((currentGraphType + 1) % GRAPH_COUNT);

  showDayGraphScreen(currentSelectedDay);
}


void previousGraph() {

  currentGraphType =
      (GraphType)((currentGraphType + GRAPH_COUNT - 1)
                  % GRAPH_COUNT);

  showDayGraphScreen(currentSelectedDay);
}

// =============================================================
// GRAPH BUTTON HIT TESTING
// =============================================================

bool isGraphNavigationClicked(
    int touchX,
    int touchY,
    int buttonIndex
) {

  GraphLayout &g = graphLayout;

  const int buttonGap = 15;

  int totalWidth =
      3 * g.buttonWidth + 2 * buttonGap;

  int startX =
      (g.screenWidth - totalWidth) / 2;

  int buttonX =
      startX + buttonIndex * (g.buttonWidth + buttonGap);

  return (
      touchX >= buttonX &&
      touchX < buttonX + g.buttonWidth &&
      touchY >= g.buttonY &&
      touchY < g.buttonY + g.buttonHeight
  );
}


// BACK = 0
bool isGraphBackClicked(int x, int y) {
  return isGraphNavigationClicked(x, y, 0);
}

// PREV = 1
bool isPreviousGraphClicked(int x, int y) {
  return isGraphNavigationClicked(x, y, 1);
}

// NEXT = 2
bool isNextGraphClicked(int x, int y) {
  return isGraphNavigationClicked(x, y, 2);
}