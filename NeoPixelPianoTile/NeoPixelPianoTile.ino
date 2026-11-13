#include <Adafruit_NeoPixel.h>
#define NEOP 25
Adafruit_NeoPixel pixel = Adafruit_NeoPixel(1, NEOP, NEO_GRB+NEO_KHZ800);

const int BAR_SPEED = 125;
const int BASE_LEVEL[] = {}; //Array stores the data that makes up a level. Array index = row, int value = column

int level_index = 0; //Which index in the level array is the bottom most pixel
int score = 0;
int bar_position = 0;
bool update_display = false; //Set to true whenever the anything that would change the display is updated to avoid sending unnecessary information


void setup() {
}

void loop() {
    updateBarPosition();
    //When BAR_SPEED milliseconds have passed the blocks all move down one space
    if (millis() % BAR_SPEED == 0){
        shiftDown();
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
        switch (abs(bar_position - BASE_LEVEL[level_index + 1]))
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
    //TO DO: ADD DISPLAY WHEN WE RECEIVE THE MATRIX
}