#include <SoftwareSerial.h>

#define A9G_RX D1  // ESP8266 RX (Connect to A9G TX)
#define A9G_TX D2  // ESP8266 TX (Connect to A9G RX)

#define BUTTON1 D6  // Button 1 (Send location every 20 sec for 2 min)
#define BUTTON2 D5  // Button 2 (Call and send SMS)

SoftwareSerial A9GSerial(A9G_RX, A9G_TX);

// IMPORTANT: replace with your own authorized SOS number before flashing.
// Do NOT commit your real phone number to a public repo.
String SOS_NUM = "+91XXXXXXXXXX";

void setup() {
    Serial.begin(115200);
    A9GSerial.begin(115200);

    pinMode(BUTTON1, INPUT_PULLUP);
    pinMode(BUTTON2, INPUT_PULLUP);

    Serial.println("Initializing A9G...");
    while (!sendATCommand("AT", "OK", 1000)) {
        Serial.println("Retrying AT...");
    }

    Serial.println("Enabling GPS...");
    while (!sendATCommand("AT+GPS=1", "OK", 2000)) {
        Serial.println("Retrying GPS...");
    }

    Serial.println("Setting SMS mode...");
    while (!sendATCommand("AT+CMGF=1", "OK", 2000)) {
        Serial.println("Retrying SMS mode...");
    }

    Serial.println("Device Ready!");
}

void loop() {
    if (isButtonPressed(BUTTON1, 3000)) {
        Serial.println("Button 1 Held for 3 sec: Sending location every 20 sec for 2 min");
        sendLocationEvery20Sec();
    }

    if (isButtonPressed(BUTTON2, 3000)) {
        Serial.println("Button 2 Held for 3 sec: Calling and sending SMS...");
        sendLocationAndCall();
    }

    checkIncomingMessages();
    delay(200);
}

// Function to check if a button is pressed for a certain duration
bool isButtonPressed(int button, int duration) {
    if (digitalRead(button) == LOW) {
        delay(duration);
        if (digitalRead(button) == LOW) {
            return true;
        }
    }
    return false;
}

// Function to send location every 20 sec for 2 min
void sendLocationEvery20Sec() {
    for (int i = 0; i < 6; i++) {
        sendLocationSMS();
        delay(20000);  // 20 sec delay
    }
}

// Function to send location SMS and make a call
void sendLocationAndCall() {
    Serial.println("Calling SOS number...");
    A9GSerial.println("ATD" + SOS_NUM + ";");  // Dial SOS number
    delay(20000);  // Wait for 20 seconds
    A9GSerial.println("ATH");  // Hang up call
    Serial.println("Call Ended...");
    sendLocationSMS();
}

// Function to fetch and send GPS location via SMS
void sendLocationSMS() {
    Serial.println("Fetching GPS location...");
    A9GSerial.println("AT+LOCATION=2");

    String response = readSerialResponse(5000);
    Serial.println("GPS Response:\n" + response);

    // Extract coordinates from the response
    String coordinates = extractCoordinates(response);

    if (coordinates.length() > 0) {
        String gmapsLink = "I'm Here: http://maps.google.com/maps?q=" + coordinates;
        Serial.println("Extracted Coordinates: " + coordinates);
        sendSMS(gmapsLink);
    } else {
        Serial.println("No valid location found.");
        sendSMS("No location found.");
    }
}

String extractCoordinates(String response) {
    String coordinates = "";
    bool locationCommandFound = false;

    int start = 0;
    while (start < response.length()) {
        int end = response.indexOf("\n", start);  // Find next newline
        if (end == -1) end = response.length();  // Handle last line case

        String line = response.substring(start, end);
        line.trim();  // Remove spaces and extra newlines

        // Detect the AT+LOCATION=2 command
        if (line.startsWith("AT+LOCATION=")) {
            locationCommandFound = true;  // Now we look for coordinates
        }
        // Capture the first valid line after AT+LOCATION=2
        else if (locationCommandFound && line.length() > 0 && line.indexOf(",") != -1) {
            coordinates = line;
            break;  // Stop once we extract the coordinates
        }

        start = end + 1;  // Move to next line
    }

    return coordinates;  // Returns valid coordinates or empty string
}

// Function to send SMS
void sendSMS(String message) {
    Serial.println("Sending SMS...");
    A9GSerial.println("AT+CMGS=\"" + SOS_NUM + "\"");
    delay(1000);
    A9GSerial.println(message);
    delay(1000);
    A9GSerial.write(26);  // End of SMS
    delay(3000);
}

// Function to send AT command and wait for response
bool sendATCommand(String command, String expectedResponse, int timeout) {
    A9GSerial.println(command);
    String response = readSerialResponse(timeout);
    return response.indexOf(expectedResponse) != -1;
}

// Function to read serial response
String readSerialResponse(int timeout) {
    String response = "";
    long startTime = millis();
    while ((millis() - startTime) < timeout) {
        while (A9GSerial.available()) {
            response += char(A9GSerial.read());
        }
    }
    return response;
}

// Function to check incoming SMS or call
void checkIncomingMessages() {
    if (A9GSerial.available()) {
        String message = readSerialResponse(3000);
        Serial.println("Incoming: " + message);

        // Look for "+CMT:" which indicates a new SMS
        int cmtIndex = message.indexOf("+CMT:");
        if (cmtIndex != -1) {
            // Extract sender's number
            int startQuote = message.indexOf("\"", cmtIndex + 5);
            int endQuote = message.indexOf("\"", startQuote + 1);

            if (startQuote != -1 && endQuote != -1) {
                String senderNumber = message.substring(startQuote + 1, endQuote);
                Serial.println("Message received from: " + senderNumber);

                // Check if the sender is the SOS number
                if (senderNumber == SOS_NUM) {
                    Serial.println("SOS Number detected! Sending location...");
                    sendLocationSMS();  // Automatically send location if message is from SOS number
                }
            } else {
                Serial.println("ERROR: Could not extract sender number.");
            }
        }

        // Look for "RING" in response to detect incoming call
        if (message.indexOf("RING") != -1) {
            Serial.println("Incoming call detected. Auto-answering...");
            A9GSerial.println("ATA");  // Answer the call
            delay(1000);
        }
    }
}
