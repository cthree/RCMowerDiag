/*
 * RC Mower Diagnostics Utility for NodeMCU 32-S ESP32
 * Tests all peripherals and hardware components
 * Uses status LED for visual feedback and error indication
 * 
 * LED Status Codes:
 * - Solid ON: System ready / All tests passed
 * - Fast blink (100ms): Test in progress
 * - Medium blink (250ms): Warning/Minor issue
 * - Slow blink (500ms): Error detected
 * - Double blink pattern: Critical error
 * - Triple blink pattern: Fatal error
 * 
 * Serial output provides detailed diagnostic information
 */

#include <Preferences.h>
#include <WiFi.h>

// Pin definitions (same as main sketch)
const int STEERING_PIN = 35;      // RC channel 0 (steering)
const int THROTTLE_PIN = 34;      // RC channel 2 (throttle)
const int DIRECTION_PIN = 39;     // RC channel for direction switch
const int CALIB_BUTTON = 22;      // Calibration button (to ground)
const int STATUS_LED = 21;        // Status LED
const int DS1267_RST = 25;        // DS1267B reset pin
const int DS1267_DQ = 27;         // DS1267B data pin
const int DS1267_CLK = 26;        // DS1267B clock pin
const int MOTOR_L_FB = 13;        // Left motor feedback
const int MOTOR_R_FB = 4;         // Right motor feedback
const int MOTOR_R_DIR = 32;       // Right motor direction control
const int MOTOR_L_DIR = 33;       // Left motor direction control
const int MOTOR_ENABLE_PIN = 14;  // Motor controller enable pin

// Test constants
const int TEST_INTERVAL = 100;    // Main test loop interval (ms)
const int RC_TIMEOUT = 3000;      // RC signal timeout (ms)
const int RC_MIN_PULSE = 800;     // Minimum expected RC pulse
const int RC_MAX_PULSE = 2200;    // Maximum expected RC pulse
const int ADC_MAX_12BIT = 4095;   // Maximum 12-bit ADC value
const int WIFI_TIMEOUT = 10000;   // WiFi connection timeout (ms)

// LED blink patterns
enum LEDPattern {
    LED_SOLID_ON,
    LED_FAST_BLINK,     // 100ms
    LED_MEDIUM_BLINK,   // 250ms
    LED_SLOW_BLINK,     // 500ms
    LED_DOUBLE_BLINK,   // Double blink pattern
    LED_TRIPLE_BLINK,   // Triple blink pattern
    LED_OFF
};

// Test status enumeration
enum TestStatus {
    TEST_PASS,
    TEST_WARNING,
    TEST_ERROR,
    TEST_CRITICAL_ERROR,
    TEST_FATAL_ERROR
};

// Global variables for RC pulse measurement
volatile unsigned long steer_pulse_start = 0;
volatile unsigned long throttle_pulse_start = 0;
volatile unsigned long direction_pulse_start = 0;
volatile int steer_pulse_width = 0;
volatile int throttle_pulse_width = 0;
volatile int direction_pulse_width = 0;
volatile bool steer_signal_detected = false;
volatile bool throttle_signal_detected = false;
volatile bool direction_signal_detected = false;

// Test tracking variables
LEDPattern current_led_pattern = LED_OFF;
unsigned long led_last_toggle = 0;
bool led_state = false;
int blink_count = 0;
unsigned long pattern_start_time = 0;

// Test results
struct TestResults {
    TestStatus overall_status = TEST_PASS;
    TestStatus pin_test = TEST_PASS;
    TestStatus rc_test = TEST_PASS;
    TestStatus adc_test = TEST_PASS;
    TestStatus ds1267_test = TEST_PASS;
    TestStatus wifi_test = TEST_PASS;
    TestStatus preferences_test = TEST_PASS;
    TestStatus button_test = TEST_PASS;
    int error_count = 0;
    int warning_count = 0;
} test_results;

Preferences preferences;

// Function prototypes
void IRAM_ATTR steerISR();
void IRAM_ATTR throttleISR();
void IRAM_ATTR directionISR();
void updateLED();
void setLEDPattern(LEDPattern pattern);
TestStatus testDigitalPins();
TestStatus testRCInputs();
TestStatus testADCInputs();
TestStatus testDS1267B();
TestStatus testWiFi();
TestStatus testPreferences();
TestStatus testButton();
void writeDS1267B(int pot0_val, int pot1_val, int stack_bit);
void printTestResults();
void runDiagnostics();

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("========================================");
    Serial.println("RC Mower Diagnostics Utility v1.0");
    Serial.println("========================================");
    Serial.println();
    
    // Initialize status LED
    pinMode(STATUS_LED, OUTPUT);
    setLEDPattern(LED_FAST_BLINK);
    
    Serial.println("Initializing pins...");
    
    // Initialize all pins
    pinMode(CALIB_BUTTON, INPUT_PULLUP);
    pinMode(DS1267_RST, OUTPUT);
    pinMode(DS1267_CLK, OUTPUT);
    pinMode(DS1267_DQ, OUTPUT);
    pinMode(MOTOR_L_DIR, OUTPUT);
    pinMode(MOTOR_R_DIR, OUTPUT);
    pinMode(MOTOR_ENABLE_PIN, OUTPUT);
    
    // Set initial states
    digitalWrite(DS1267_RST, LOW);
    digitalWrite(DS1267_CLK, LOW);
    digitalWrite(DS1267_DQ, LOW);
    digitalWrite(MOTOR_L_DIR, LOW);
    digitalWrite(MOTOR_R_DIR, LOW);
    digitalWrite(MOTOR_ENABLE_PIN, LOW);
    
    // Setup RC input interrupts
    attachInterrupt(digitalPinToInterrupt(STEERING_PIN), steerISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(THROTTLE_PIN), throttleISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(DIRECTION_PIN), directionISR, CHANGE);
    
    Serial.println("Starting diagnostic tests...");
    Serial.println();
    
    delay(1000);
    runDiagnostics();
}

void loop() {
    updateLED();
    
    static unsigned long last_status_update = 0;
    if (millis() - last_status_update >= 5000) {
        last_status_update = millis();
        Serial.println("--- Continuous Monitoring ---");
        
        // Continuous RC monitoring
        Serial.print("RC Signals - Steer: ");
        Serial.print(steer_signal_detected ? steer_pulse_width : 0);
        Serial.print("us, Throttle: ");
        Serial.print(throttle_signal_detected ? throttle_pulse_width : 0);
        Serial.print("us, Direction: ");
        Serial.print(direction_signal_detected ? direction_pulse_width : 0);
        Serial.println("us");
        
        // ADC monitoring
        Serial.print("ADC Values - Left FB: ");
        Serial.print(analogRead(MOTOR_L_FB));
        Serial.print(", Right FB: ");
        Serial.println(analogRead(MOTOR_R_FB));
        
        // Button status
        Serial.print("Button: ");
        Serial.println(digitalRead(CALIB_BUTTON) ? "Released" : "Pressed");
        
        Serial.println();
    }
    
    delay(TEST_INTERVAL);
}

void runDiagnostics() {
    Serial.println("=== HARDWARE DIAGNOSTICS ===");
    
    // Test 1: Digital Pin Test
    Serial.println("1. Testing Digital Pins...");
    test_results.pin_test = testDigitalPins();
    delay(500);
    
    // Test 2: RC Input Test
    Serial.println("2. Testing RC Inputs...");
    test_results.rc_test = testRCInputs();
    delay(500);
    
    // Test 3: ADC Test
    Serial.println("3. Testing ADC Inputs...");
    test_results.adc_test = testADCInputs();
    delay(500);
    
    // Test 4: DS1267B Test
    Serial.println("4. Testing DS1267B Digital Potentiometer...");
    test_results.ds1267_test = testDS1267B();
    delay(500);
    
    // Test 5: Button Test
    Serial.println("5. Testing Calibration Button...");
    test_results.button_test = testButton();
    delay(500);
    
    // Test 6: Preferences Test
    Serial.println("6. Testing Preferences Storage...");
    test_results.preferences_test = testPreferences();
    delay(500);
    
    // Test 7: WiFi Test (optional)
    Serial.println("7. Testing WiFi Capability...");
    test_results.wifi_test = testWiFi();
    delay(500);
    
    // Determine overall status
    TestStatus worst_status = TEST_PASS;
    if (test_results.pin_test > worst_status) worst_status = test_results.pin_test;
    if (test_results.rc_test > worst_status) worst_status = test_results.rc_test;
    if (test_results.adc_test > worst_status) worst_status = test_results.adc_test;
    if (test_results.ds1267_test > worst_status) worst_status = test_results.ds1267_test;
    if (test_results.button_test > worst_status) worst_status = test_results.button_test;
    if (test_results.preferences_test > worst_status) worst_status = test_results.preferences_test;
    // WiFi is not critical for mower operation
    
    test_results.overall_status = worst_status;
    
    // Set appropriate LED pattern based on results
    switch (worst_status) {
        case TEST_PASS:
            setLEDPattern(LED_SOLID_ON);
            break;
        case TEST_WARNING:
            setLEDPattern(LED_MEDIUM_BLINK);
            break;
        case TEST_ERROR:
            setLEDPattern(LED_SLOW_BLINK);
            break;
        case TEST_CRITICAL_ERROR:
            setLEDPattern(LED_DOUBLE_BLINK);
            break;
        case TEST_FATAL_ERROR:
            setLEDPattern(LED_TRIPLE_BLINK);
            break;
    }
    
    printTestResults();
}

TestStatus testDigitalPins() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Testing output pins...");
    
    // Test motor direction pins
    digitalWrite(MOTOR_L_DIR, HIGH);
    delay(10);
    digitalWrite(MOTOR_L_DIR, LOW);
    
    digitalWrite(MOTOR_R_DIR, HIGH);
    delay(10);
    digitalWrite(MOTOR_R_DIR, LOW);
    
    // Test motor enable pin
    digitalWrite(MOTOR_ENABLE_PIN, HIGH);
    delay(10);
    digitalWrite(MOTOR_ENABLE_PIN, LOW);
    
    // Test DS1267B control pins
    digitalWrite(DS1267_RST, HIGH);
    delay(10);
    digitalWrite(DS1267_RST, LOW);
    
    digitalWrite(DS1267_CLK, HIGH);
    delay(10);
    digitalWrite(DS1267_CLK, LOW);
    
    digitalWrite(DS1267_DQ, HIGH);
    delay(10);
    digitalWrite(DS1267_DQ, LOW);
    
    Serial.println("  Digital pin test completed");
    return status;
}

TestStatus testRCInputs() {
    TestStatus status = TEST_PASS;
    unsigned long test_start = millis();
    
    Serial.println("  Waiting for RC signals (10 second timeout)...");
    
    // Reset detection flags
    steer_signal_detected = false;
    throttle_signal_detected = false;
    direction_signal_detected = false;
    
    while (millis() - test_start < 10000) {
        delay(100);
        
        // Check for valid RC signals
        if (steer_pulse_width > RC_MIN_PULSE && steer_pulse_width < RC_MAX_PULSE) {
            steer_signal_detected = true;
        }
        if (throttle_pulse_width > RC_MIN_PULSE && throttle_pulse_width < RC_MAX_PULSE) {
            throttle_signal_detected = true;
        }
        if (direction_pulse_width > RC_MIN_PULSE && direction_pulse_width < RC_MAX_PULSE) {
            direction_signal_detected = true;
        }
        
        if (steer_signal_detected && throttle_signal_detected && direction_signal_detected) {
            break;
        }
    }
    
    // Evaluate results
    int detected_channels = 0;
    if (steer_signal_detected) {
        Serial.print("  ✓ Steering channel detected: ");
        Serial.print(steer_pulse_width);
        Serial.println("us");
        detected_channels++;
    } else {
        Serial.println("  ✗ Steering channel not detected");
    }
    
    if (throttle_signal_detected) {
        Serial.print("  ✓ Throttle channel detected: ");
        Serial.print(throttle_pulse_width);
        Serial.println("us");
        detected_channels++;
    } else {
        Serial.println("  ✗ Throttle channel not detected");
    }
    
    if (direction_signal_detected) {
        Serial.print("  ✓ Direction channel detected: ");
        Serial.print(direction_pulse_width);
        Serial.println("us");
        detected_channels++;
    } else {
        Serial.println("  ✗ Direction channel not detected");
    }
    
    if (detected_channels == 0) {
        Serial.println("  FATAL: No RC signals detected");
        status = TEST_FATAL_ERROR;
        test_results.error_count++;
    } else if (detected_channels < 3) {
        Serial.println("  ERROR: Not all RC channels detected");
        status = TEST_ERROR;
        test_results.error_count++;
    } else {
        Serial.println("  All RC channels detected successfully");
    }
    
    return status;
}

TestStatus testADCInputs() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Reading ADC channels...");
    
    int left_fb = analogRead(MOTOR_L_FB);
    int right_fb = analogRead(MOTOR_R_FB);
    
    Serial.print("  Left motor feedback (pin ");
    Serial.print(MOTOR_L_FB);
    Serial.print("): ");
    Serial.print(left_fb);
    Serial.print(" (");
    Serial.print((left_fb * 3.3) / ADC_MAX_12BIT, 2);
    Serial.println("V)");
    
    Serial.print("  Right motor feedback (pin ");
    Serial.print(MOTOR_R_FB);
    Serial.print("): ");
    Serial.print(right_fb);
    Serial.print(" (");
    Serial.print((right_fb * 3.3) / ADC_MAX_12BIT, 2);
    Serial.println("V)");
    
    // Check for reasonable ADC values (not stuck at 0 or max)
    if (left_fb == 0 || left_fb == ADC_MAX_12BIT) {
        Serial.println("  WARNING: Left feedback may be disconnected or shorted");
        status = TEST_WARNING;
        test_results.warning_count++;
    }
    
    if (right_fb == 0 || right_fb == ADC_MAX_12BIT) {
        Serial.println("  WARNING: Right feedback may be disconnected or shorted");
        if (status < TEST_WARNING) status = TEST_WARNING;
        test_results.warning_count++;
    }
    
    if (status == TEST_PASS) {
        Serial.println("  ADC inputs reading normally");
    }
    
    return status;
}

TestStatus testDS1267B() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Testing DS1267B communication...");
    
    // Reset DS1267B
    digitalWrite(DS1267_RST, LOW);
    delay(10);
    
    // Test different potentiometer values
    int test_values[] = {0, 64, 128, 192, 255};
    
    for (int i = 0; i < 5; i++) {
        Serial.print("  Setting pots to value ");
        Serial.println(test_values[i]);
        
        writeDS1267B(test_values[i], test_values[i], 0);
        delay(100);
        
        // Read feedback to verify (if connected)
        int left_fb = analogRead(MOTOR_L_FB);
        int right_fb = analogRead(MOTOR_R_FB);
        
        Serial.print("    Feedback - Left: ");
        Serial.print(left_fb);
        Serial.print(", Right: ");
        Serial.println(right_fb);
    }
    
    // Reset to zero
    writeDS1267B(0, 0, 0);
    Serial.println("  DS1267B test completed");
    
    return status;
}

TestStatus testButton() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Press and hold calibration button for 3 seconds...");
    
    unsigned long test_start = millis();
    bool button_pressed = false;
    unsigned long press_start = 0;
    bool press_detected = false;
    
    while (millis() - test_start < 5000) {
        bool current_state = !digitalRead(CALIB_BUTTON);
        
        if (current_state && !button_pressed) {
            button_pressed = true;
            press_start = millis();
            Serial.println("  Button press detected");
        } else if (!current_state && button_pressed) {
            button_pressed = false;
            unsigned long press_duration = millis() - press_start;
            Serial.print("  Button released after ");
            Serial.print(press_duration);
            Serial.println("ms");
            
            if (press_duration >= 3000) {
                press_detected = true;
                break;
            }
        }
        
        delay(50);
    }
    
    if (press_detected) {
        Serial.println("  ✓ Button test passed");
    } else {
        Serial.println("  ✗ Button test failed - no 3-second press detected");
        status = TEST_WARNING;
        test_results.warning_count++;
    }
    
    return status;
}

TestStatus testPreferences() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Testing Preferences storage...");
    
    // Try to open preferences
    if (!preferences.begin("diag_test", false)) {
        Serial.println("  ERROR: Could not open Preferences");
        status = TEST_ERROR;
        test_results.error_count++;
        return status;
    }
    
    // Write test data
    preferences.putInt("test_int", 12345);
    preferences.putFloat("test_float", 3.14159);
    preferences.putString("test_string", "diagnostics");
    
    // Read back test data
    int test_int = preferences.getInt("test_int", 0);
    float test_float = preferences.getFloat("test_float", 0.0);
    String test_string = preferences.getString("test_string", "");
    
    preferences.end();
    
    // Verify data
    if (test_int != 12345 || abs(test_float - 3.14159) > 0.001 || test_string != "diagnostics") {
        Serial.println("  ERROR: Preferences data corruption detected");
        status = TEST_ERROR;
        test_results.error_count++;
    } else {
        Serial.println("  ✓ Preferences test passed");
    }
    
    return status;
}

TestStatus testWiFi() {
    TestStatus status = TEST_PASS;
    
    Serial.println("  Testing WiFi capability (non-critical)...");
    
    WiFi.mode(WIFI_STA);
    WiFi.begin("test_network", "test_password");
    
    unsigned long wifi_start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - wifi_start < 5000) {
        delay(100);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("  ✓ WiFi connected to: ");
        Serial.println(WiFi.SSID());
        Serial.print("  IP address: ");
        Serial.println(WiFi.localIP());
        WiFi.disconnect();
    } else {
        Serial.println("  - WiFi not connected (expected if no network available)");
        // This is not an error since WiFi may not be available
    }
    
    return status;
}

void writeDS1267B(int pot0_val, int pot1_val, int stack_bit) {
    uint32_t word = 0;
    word |= (stack_bit & 0x01) << 16;
    word |= (pot1_val & 0xFF) << 8;
    word |= (pot0_val & 0xFF);
    
    digitalWrite(DS1267_RST, HIGH);
    delayMicroseconds(1);
    
    for (int i = 16; i >= 0; i--) {
        digitalWrite(DS1267_DQ, (word >> i) & 0x01);
        delayMicroseconds(1);
        digitalWrite(DS1267_CLK, HIGH);
        delayMicroseconds(1);
        digitalWrite(DS1267_CLK, LOW);
        delayMicroseconds(1);
    }
    
    digitalWrite(DS1267_RST, LOW);
    delayMicroseconds(1);
}

void updateLED() {
    unsigned long current_time = millis();
    
    switch (current_led_pattern) {
        case LED_SOLID_ON:
            digitalWrite(STATUS_LED, HIGH);
            break;
            
        case LED_OFF:
            digitalWrite(STATUS_LED, LOW);
            break;
            
        case LED_FAST_BLINK:
            if (current_time - led_last_toggle >= 100) {
                led_last_toggle = current_time;
                led_state = !led_state;
                digitalWrite(STATUS_LED, led_state);
            }
            break;
            
        case LED_MEDIUM_BLINK:
            if (current_time - led_last_toggle >= 250) {
                led_last_toggle = current_time;
                led_state = !led_state;
                digitalWrite(STATUS_LED, led_state);
            }
            break;
            
        case LED_SLOW_BLINK:
            if (current_time - led_last_toggle >= 500) {
                led_last_toggle = current_time;
                led_state = !led_state;
                digitalWrite(STATUS_LED, led_state);
            }
            break;
            
        case LED_DOUBLE_BLINK:
            if (current_time - pattern_start_time >= 2000) {
                pattern_start_time = current_time;
                blink_count = 0;
            }
            
            if (blink_count < 4) {
                if (current_time - led_last_toggle >= 150) {
                    led_last_toggle = current_time;
                    led_state = !led_state;
                    digitalWrite(STATUS_LED, led_state);
                    if (!led_state) blink_count++;
                }
            } else {
                digitalWrite(STATUS_LED, LOW);
            }
            break;
            
        case LED_TRIPLE_BLINK:
            if (current_time - pattern_start_time >= 2000) {
                pattern_start_time = current_time;
                blink_count = 0;
            }
            
            if (blink_count < 6) {
                if (current_time - led_last_toggle >= 120) {
                    led_last_toggle = current_time;
                    led_state = !led_state;
                    digitalWrite(STATUS_LED, led_state);
                    if (!led_state) blink_count++;
                }
            } else {
                digitalWrite(STATUS_LED, LOW);
            }
            break;
    }
}

void setLEDPattern(LEDPattern pattern) {
    current_led_pattern = pattern;
    led_last_toggle = millis();
    pattern_start_time = millis();
    blink_count = 0;
    led_state = false;
}

void printTestResults() {
    Serial.println();
    Serial.println("=== DIAGNOSTIC RESULTS ===");
    
    const char* status_strings[] = {"PASS", "WARNING", "ERROR", "CRITICAL", "FATAL"};
    
    Serial.print("Digital Pins: "); Serial.println(status_strings[test_results.pin_test]);
    Serial.print("RC Inputs: "); Serial.println(status_strings[test_results.rc_test]);
    Serial.print("ADC Inputs: "); Serial.println(status_strings[test_results.adc_test]);
    Serial.print("DS1267B: "); Serial.println(status_strings[test_results.ds1267_test]);
    Serial.print("Button: "); Serial.println(status_strings[test_results.button_test]);
    Serial.print("Preferences: "); Serial.println(status_strings[test_results.preferences_test]);
    Serial.print("WiFi: "); Serial.println(status_strings[test_results.wifi_test]);
    
    Serial.println();
    Serial.print("Overall Status: ");
    Serial.println(status_strings[test_results.overall_status]);
    Serial.print("Errors: ");
    Serial.println(test_results.error_count);
    Serial.print("Warnings: ");
    Serial.println(test_results.warning_count);
    
    Serial.println();
    Serial.println("LED Status Indicators:");
    Serial.println("- Solid ON: All tests passed");
    Serial.println("- Medium blink: Warnings detected");
    Serial.println("- Slow blink: Errors detected");
    Serial.println("- Double blink: Critical errors");
    Serial.println("- Triple blink: Fatal errors");
    Serial.println();
    
    if (test_results.overall_status == TEST_PASS) {
        Serial.println("✓ All systems operational - RC Mower ready!");
    } else {
        Serial.println("⚠ Issues detected - Check connections and hardware");
    }
    
    Serial.println();
    Serial.println("Entering continuous monitoring mode...");
    Serial.println("========================================");
}

// Interrupt service routines
void IRAM_ATTR steerISR() {
    if (digitalRead(STEERING_PIN) == HIGH) {
        steer_pulse_start = micros();
    } else {
        unsigned long pulse_time = micros() - steer_pulse_start;
        if (pulse_time >= 500 && pulse_time <= 2500) {
            steer_pulse_width = pulse_time;
        }
    }
}

void IRAM_ATTR throttleISR() {
    if (digitalRead(THROTTLE_PIN) == HIGH) {
        throttle_pulse_start = micros();
    } else {
        unsigned long pulse_time = micros() - throttle_pulse_start;
        if (pulse_time >= 500 && pulse_time <= 2500) {
            throttle_pulse_width = pulse_time;
        }
    }
}

void IRAM_ATTR directionISR() {
    if (digitalRead(DIRECTION_PIN) == HIGH) {
        direction_pulse_start = micros();
    } else {
        unsigned long pulse_time = micros() - direction_pulse_start;
        if (pulse_time >= 500 && pulse_time <= 2500) {
            direction_pulse_width = pulse_time;
        }
    }
}