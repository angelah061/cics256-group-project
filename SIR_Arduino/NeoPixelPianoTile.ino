const int ledPin = 2;
int soundLv = 0; //store the incoming volume from laptop
const int t = 50; //Adjust sensitivity (0 to 100)

void setup() {
    Serial.begin(115200);
    Serial.setTimeout(10);
    pinMode(ledPin, OUTPUT);
}

void loop() {
    if (Serial.available() > 0) {
        soundLv = Serial.parseInt();
        if (soundLv > t) {
            digitalWrite(ledPin, HIGH);
        }
        else {
            digitalWrite(ledPin, LOW);
        }
    }
}