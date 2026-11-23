#define LED 2

int center = 8;

void setup() {
    Serial.begin(115200);
    pinMode(LED, OUTPUT);
}

void loop() {
    if (Serial.available() > 0) {
        //read the data from processing
        char incomeNote = Serial.read();
        //calculate the index of the note 0...15 or finding the note in matrix
        if (incomeNote >= '0' && incomeNote <= '9') {
            center = incomeNote - '0';
            digitalWrite(LED, HIGH);
        }
        else if (incomeNote >= 'A' && incomeNote <= 'F') {
            center = incomeNote - 'A' + 10;
            digitalWrite(LED, LOW);
        }
        //limit the middle note to 2...13 so that all 5 block can be show in matrix
        center = constrain(center, 2, 13);
    }
}