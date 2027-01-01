
void drawQuarterScaledImage(const char *filename, int x, int y) {
  const uint16_t *image = (const uint16_t *)filename;
  uint16_t scaled_image[16 * 16];
  uint16_t *p = scaled_image;
  for (int y = 0; y < 64; y += 4) {
    for (int x = 0; x < 64; x += 4) {
      *p++ = image[y * 64 + x];
    }
  }

  tft.writeRect(x, y, 16, 16, scaled_image);
}

void drawPNG(const char *filename, int x, int y) {

    const uint16_t *image = (const uint16_t *)filename;
    tft.writeRect(x, y, 64, 64, image);
 
}

void drawKeyboard(const char *filename, int x, int y) {

    const uint16_t *image = (const uint16_t *)filename;
    tft.writeRect(x, y, 40, 14, image);
 
}


void draw24x24ScaledImage(const char *filename, int x, int y) {
  const uint16_t *image = (const uint16_t *)filename;
#if defined(ARDUINO_GIGA) || defined(ARDUINO_PORTENTA_H7_M7)
  tft.drawRGBBitmap(x, y, image, 24, 24);
#else
  tft.writeRect(x, y, 24, 24, image);
#endif
}
