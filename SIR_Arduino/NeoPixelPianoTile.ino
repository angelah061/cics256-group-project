#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define NEOP 4
#define MIC 32
#define BUTTON 0
#define SAMPLE_RATE 16000
#define BUF 512 //YIN will need two full cycle so 256 * 2
#define YIN 0.15 //YIN threshold for soundwave
#define NOISE 60 //Higher --> block more background noise and louder 
                //Lower --> let more noise go through and softer singing



Adafruit_NeoPixel pixel = Adafruit_NeoPixel(256, NEOP, NEO_GRB+NEO_KHZ800);

const float MID_C = 261.625565;
float audioBuffer[BUF];
float yinBuf[BUF / 2];

const int BAR_SPEED = 125;
const signed char BASE_LEVEL[] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,10,10,10,-1,-1,-1,-1,-1,-1,5,5,5,-1,-1,-1,-1,-1,-1,13,13,13,13,13,13,13,13,13,-1,-1,-1,-1,11,11,11,11,-1,-1,-1,-1,3,3,3,3,-1,-1,-1,-1,-1,-1,12,12,12,12,12,12,12,12,12,-1,-1,8,8,8,-1,-1,14,14,14,-1,-1,-1,-1,-1,-1,12,12,12,11,11,10,9,9,8,8,8,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,7,7,7,6,5,4,3,3,3,-1,-1,-1,-1,-1,-1,3,3,3,4,5,6,7,8,9,10,-1,-1,-1,14,14,14,-1,-1,-1,-1,-1,-1,10,9,8,7,6,5,-1,-1,-1,-1,-1,-1,8,9,10,11,12,-1,-1,14,13,12,11,10,-1,-1,-1,-1,4,4,4,4,4,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,10,10,10,9,9,9,8,8,8,7,7,7,6,6,6,-1,-1,-1,4,5,6,7,8,-1,-1,-1,-1,-1,-1,-1,-1,2,2,2,3,3,3,4,4,4,5,5,5,6,6,6,-1,-1,-1,9,10,11,12,13,-1,-1,-1,-1,1,1,2,2,3,3,4,4,-1,-1,7,7,8,8,9,9,10,10,-1,-1,-1,-1,13,13,13,13,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,3,3,3,3,-1,8,8,-1,-1,-1,5,5,5,5,-1,10,10,-1,-1,-1,-1,-1,-1,8,8,8,8,-1,3,3,-1,-1,-1,-1,12,12,12,-1,7,7,7,-1,13,13,13,-1,8,8,8,-1,3,3,3,-1,-1,-1,-1,-1,-1,7,-1,10,-1,-1,8,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0,0,0,0,0,0,-1,-1,15,15,15,15,15,15,-1,-1,-1,-1,-1,-1,13,12,11,10,9,-1,-1,-1,3,3,3,-1,-1,-1,-1,-1,8,8,8,8,8,10,12,14,14,14,14,14,-1,-1,-1,-1,-1,-1,11,11,11,11,11,9,7,5,3,1,1,1,1,1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,2,2,3,4,5,6,8,10,11,12,12,12,11,10,9,9,10,11,11,10,9,8,6,4,2,2};
const int LEVEL_SIZE = 490;
const int MAX_SCORE = 780;
const unsigned long DEBOUNCETIME = 1000;

int level_index = 0; //Which index in the level array is the bottom most pixel
int score = 0;
int bar_position = 0;
bool update_display = false; //Set to true whenever the anything that would change the display is updated to avoid sending unnecessary information
bool start = false;
unsigned long lastShiftTime = 0;
unsigned long debounce = 0;

void setup() {
    Serial.begin(115200);
    pixel.begin();
    pixel.setBrightness(32);
    bar_position = 7;
}

bool captureAudio() {
    //SIM = Sampling Interval Micros
    unsigned long SIM = 1000000 / SAMPLE_RATE; //62 microsec
    float mean = 0;
    int minData = 4095;
    int maxData = 0;

    for (int i = 0; i < BUF; i++) {
        unsigned long start = micros();
        int raw = analogRead(MIC);
        
        audioBuffer[i] = raw;
        mean += raw;
        
        if (raw < minData) {minData = raw;}
        if (raw > maxData) {maxData = raw;}

        //pause the loop until exactly 62 microsecond pass
        while (micros() - start < SIM) {} 
    }

    if ((maxData - minData) < NOISE) { //check the change in peak
        return false; //change less than threshold --> too quiet, do nothing
    }

    mean /= BUF; //get the resting voltage
    //when silence voltage doesn't go to 0
    for (int i = 0; i < BUF; i++) {
        //subtract resting voltage from every snapshot 
        //--> silence sit at 0 and peak go + and valley to -
        //YIN require soundwave to center at 0 with + peak and - valley
        //scales it down by half of 4096 range so it is between +/- 1
        audioBuffer[i] = (audioBuffer[i] - mean) / 2048.0f;
    }
    return true;
}

float getPitchYIN() {
    //slide the sound wave forward without running past 512
    int halfBuf = BUF / 2; 
    float sum = 0;
    int tau = 0;
    yinBuf[tau] = 1.0;
    for (tau = 1; tau < halfBuf; tau++) {
        yinBuf[tau] = 0;
        //calculate the total mismatch for this shift tau
        for (int i = 0; i < halfBuf; i++) {
            float delta = audioBuffer[i] - audioBuffer[i + tau];
            yinBuf[tau] += delta * delta;
        }
        sum += yinBuf[tau]; //summing yinBuf[tau]
        yinBuf[tau] *= tau / sum; //normalizing yinBuf[tau]
    }
    int tEstimate = -1;
    //start from 2 because 0 and 1 --> too narrow for a sound wave
    for (tau = 2; tau < halfBuf; tau++) {
        //find the first number below 0.15
        if (yinBuf[tau] < YIN) { //if above sound wave doesn't match
            //keep stepping as long as the next value is smaller 
            //and it's not pass the end of array
            //find the lowest within the first number
            while (tau + 1 < halfBuf && yinBuf[tau + 1] < yinBuf[tau]) tau++;
            tEstimate = tau;
            //make sure it detect the true note instead of something too high/low
            break;
        }
    }
    if (tEstimate == -1) return -1.0;
    float tEstF = tEstimate;
    //make sure it is not in the most right/left end
    if (tEstimate > 0 && tEstimate < halfBuf - 1) {
        float s0 = yinBuf[tEstimate - 1];
        float s1 = yinBuf[tEstimate];
        float s2 = yinBuf[tEstimate + 1];
        //find the decimal mid bottom of the curve formed by the three points
        float denom = (2.0 * (2.0 * s1 - s2 - s0));
        if (denom != 0) tEstF += (s2 - s0) / denom;
    }
    return (float)SAMPLE_RATE / tEstF;
}

void updateBarPosition() {
    //quiet room do nothing 
    if (captureAudio()) {
        float hz = getPitchYIN();
        //check if it is within range, no --> no pitch/noise
        if (hz > 70.0 && hz < 1200.0) {
            int step = round(80 + 16 * (log(hz / MID_C) / log(2.0)));
            int newCenter = constrain(step - 72, 0, 15);

            if (newCenter != bar_position) {
                bar_position = newCenter;
                update_display = true;
            }
        }
    }
}

 void loop() {
    //Read the mic, run YIN, and update the center (bar)
    updateBarPosition();

    //Change the code to match with the 32ms audio capture
    //512 samples * 62 microsecond = 32 millisecond
    if (millis() - lastShiftTime >= BAR_SPEED && (level_index % LEVEL_SIZE != 0 || start == true)){
        start = false;
        lastShiftTime = millis();
        shiftDown();
        update_display = true;
    }

    //Update the display if needed
    if (update_display){
        displayUpdate();
        update_display = false;
    }

    if (level_index % LEVEL_SIZE == 0 && start == false && digitalRead(BUTTON) == LOW && debounce  <= millis()){
        debounce = millis() + DEBOUNCETIME;
        startGame();
    }
 }

void startGame() {
    start = true;
    score = 0;
    level_index = 0;
}


void shiftDown() {
    //Shifts the entire level down one space
    level_index = (level_index + 1) % LEVEL_SIZE;
    update_display = true;
    int col = (int)BASE_LEVEL[(level_index + 1) % LEVEL_SIZE];
    if (col != -1){
        //Gives points if the bar is hitting the note as it goes down, more points the closer to the center you get
        switch (abs(bar_position - col))
        {
        case 0:
            score++;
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
    displayScore();
    displayLevel();
    displayBar();
    pixel.show();
}

void displayScore(){
    for (int i = 0; i < (score * 16) / MAX_SCORE && i < 16; i++){
        pixel.setPixelColor(255 - i, pixel.Color(192, 192, 192));
    }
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
        if (bar_position + i < 16){
            pixel.setPixelColor(bar_position + i, pixel.Color(255, 0, 0));
        }
    }
}
