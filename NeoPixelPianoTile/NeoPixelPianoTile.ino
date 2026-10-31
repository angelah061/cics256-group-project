#include <Adafruit_NeoPixel.h>
#define NEOP 25
Adafruit_NeoPixel pixel = Adafruit_NeoPixel(1, NEOP, NEO_GRB+NEO_KHZ800);

void setup() {
    pixel.begin();
    pixel.setBrightness(32);
}
void loop() {
    pixel.setPixelColor(0, pixel.Color(255, 0, 255));
    pixel.show();
    delay(1000);
    pixel.setPixelColor(0, pixel.Color(0, 0, 0));
    pixel.show();
    delay(1000);
}