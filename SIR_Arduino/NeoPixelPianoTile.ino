#include <Arduino.h>

#define MIC 32
#define SAMPLE_RATE 16000
#define BUF 512 //YIN will need two full cycle so 256 * 2
#define YIN 0.15 //YIN threshold for soundwave
#define NOISE 60 //Higher --> block more background noise and louder 
                //Lower --> let more noise go through and softer singing

const float MID_C = 261.625565;
float audioBuffer[BUF];
float yinBuf[BUF / 2];

int center = 8;

void setup() {
    Serial.begin(115200);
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

void loop() {
    float hz = -1.0;
    //quiet room do nothing 
    if (captureAudio()) {
        hz = getPitchYIN();
        //check if it is within range, no --> no pitch/noise
        if (hz > 70.0 && hz < 1200.0) {
            int step = round(80 + 16 * (log(hz / MID_C) / log(2.0)));
            center = constrain(step - 72, 2, 13);
            
            //testing use make sure the hz and center work correctly
            Serial.print("The hz in if statement: ");
            Serial.print(hz, 1);
            Serial.print(" -> Matrix Center Col (if): ");
            Serial.println(center);
        }
    }

    //testing use make sure the hz and center work correctly
    Serial.print("The hz: ");
    Serial.print(hz, 1);
    Serial.print(" -> Matrix Center Col: ");
    Serial.println(center);
}