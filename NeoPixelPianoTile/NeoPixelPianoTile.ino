#include <Adafruit_NeoPixel.h>
#define NEOP 25
Adafruit_NeoPixel pixel = Adafruit_NeoPixel(256, NEOP, NEO_GRB+NEO_KHZ800);

const int BAR_SPEED = 125;
const signed char BASE_LEVEL[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 7, 7, 7, 7, 7, -1, -1, -1, -1, -1, 10, 10, 10, 10, 10, 10, -1, -1, -1, -1, -1, 8, 9, 10}; //Array stores the data that makes up a level. Array index = row, int value = column
const int LEVEL_SIZE = 40;

int level_index = 0; //Which index in the level array is the bottom most pixel
int score = 0;
int bar_position = 0;
bool update_display = false; //Set to true whenever the anything that would change the display is updated to avoid sending unnecessary information

int intervalthing = 0;

void setup() {
    pixel.begin();
    pixel.setBrightness(32);
    pixel.clear();
    bar_position = 7;
}

void loop() {
    updateBarPosition();
    //When BAR_SPEED milliseconds have passed the blocks all move down one space
    if (millis() % BAR_SPEED == 0){
        shiftDown();
        intervalthing++;
    }
    //Update the display if needed
    if (update_display){
        displayUpdate();
    }
}


void updateBarPosition(){
    //TO DO: PROGRAM BAR FUNCTIONALITY BASED OFF OF MICROPHONE INPUT (THIS WILL BE DIFFICULT)
}


void shiftDown() {
    //Shifts the entire level down one space
    level_index++;
    update_display = true;
    if (BASE_LEVEL[level_index + 1] != -1){
        //Gives points if the bar is hitting the note as it goes down, more points the closer to the center you get
        switch (abs(bar_position - ((int) BASE_LEVEL[level_index + 1])))
        {
        case 0:
            score += 2;
        case 1:
            score++;
        case 2:
            score++;
            break;
        }
    }
}

void displayUpdate(){
    update_display = false;
    pixel.clear();
    displayLevel();
    displayBar();
    //displayTest();
    pixel.show();
}

void displayLevel(){
    for (int i = 0; i < 16; i++){
        if (BASE_LEVEL[(level_index + i) % LEVEL_SIZE] != -1){
            if (i % 2 == 0){
                pixel.setPixelColor((16 * i) + ((int) BASE_LEVEL[(level_index + i) % LEVEL_SIZE]), pixel.Color(0, 0, 255));
            }
            else{
                pixel.setPixelColor((16 * i) + 15 - ((int) BASE_LEVEL[(level_index + i) % LEVEL_SIZE]), pixel.Color(0, 0, 255));
            }
        }
    }
}

void displayBar(){
    for (int i = -2; i < 3; i++){
        pixel.setPixelColor(bar_position + i, pixel.Color(255, 0, 0));
    }
}

void displayTest(){
    pixel.setPixelColor(intervalthing % 256, pixel.Color(255, 0, 255));
    pixel.setPixelColor((intervalthing + 1) % 256, pixel.Color(255, 0, 255));
    pixel.setPixelColor((intervalthing + 2) % 256, pixel.Color(255, 0, 255));
    pixel.setPixelColor((intervalthing + 3) % 256, pixel.Color(255, 0, 255));
    pixel.setPixelColor((intervalthing + 4) % 256, pixel.Color(255, 0, 255));
}