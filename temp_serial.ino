/*
* File: temp_serial.ino
* Author: Ian Booth
* Date: 2026/04/06
* Description: Reads temperature from TMP36 and sends it
* over serial when requested by the Raspberry Pi.
*/

#define tempPin A0
#define fiveV 5.0
#define tenbit 1023.0
#define tempOffSet 0.5
#define oneHundred 100.0
#define delayMs 500

float temperature = 0;

void setup() {
    Serial.begin(9600);
}

void loop() {
    // Read TMP36
    int sensorValue = analogRead(tempPin);

    float voltage = sensorValue * (fiveV / tenbit);
    temperature = (voltage - tempOffSet) * oneHundred;

    // Check for command from Pi
    if (Serial.available()) {
        char command = Serial.read();

        if (command == 'T') {
            Serial.println(temperature);
        }
    }

    delay(delayMs); // update every .5sec
}
