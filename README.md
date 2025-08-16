# RC Mower Diagnostics Utility

A comprehensive hardware testing utility for the RC Mower project running on NodeMCU 32-S ESP32. This diagnostic tool validates all peripheral components and provides visual feedback through LED status indicators.

## 🎯 Purpose

Before deploying the main RC mower control software, this utility ensures all hardware components are functioning correctly. It identifies potential issues with connections, components, or configuration that could affect mower operation.

## 🔧 Hardware Requirements

- **NodeMCU 32-S ESP32** development board
- **RC Receiver** with 3 channels (steering, throttle, direction)
- **DS1267B Digital Potentiometer** for motor speed control
- **Motor feedback circuits** (voltage dividers from potentiometer wipers)
- **Status LED** with current limiting resistor
- **Calibration button** (normally open, connects to ground)
- **Motor direction control MOSFETs**

## 📋 Test Coverage

### 1. Digital Pin Test
- Verifies all output pins can be controlled
- Tests motor direction pins (MOTOR_L_DIR, MOTOR_R_DIR)
- Tests motor enable pin (MOTOR_ENABLE_PIN)
- Tests DS1267B control pins (RST, CLK, DQ)

### 2. RC Input Test
- **10-second timeout** for signal detection
- Validates pulse width ranges (800-2200μs)
- Tests all three RC channels:
  - Steering (Pin 35)
  - Throttle (Pin 34)
  - Direction switch (Pin 39)

### 3. ADC Input Test
- Reads motor feedback channels
- Converts to voltage values (0-3.3V)
- Detects disconnected or shorted inputs
- Channels tested:
  - Left motor feedback (Pin 13)
  - Right motor feedback (Pin 4)

### 4. DS1267B Communication Test
- Tests digital potentiometer communication
- Cycles through different resistance values (0, 64, 128, 192, 255)
- Monitors feedback voltage changes
- Verifies SPI-like protocol implementation

### 5. Button Functionality Test
- Waits for 3-second button press
- Tests pull-up resistor configuration
- Validates debouncing and timing

### 6. Preferences Storage Test
- Tests ESP32 flash memory access
- Writes and reads test data
- Verifies data integrity
- Essential for calibration data storage

### 7. WiFi Capability Test
- Tests WiFi hardware (non-critical)
- Attempts connection to test network
- Required for OTA updates in main software

## 🚨 LED Status Indicators

The status LED provides instant visual feedback without requiring a serial connection:

| LED Pattern | Meaning | Description |
|-------------|---------|-------------|
| **Solid ON** | ✅ All Pass | All tests completed successfully |
| **Fast Blink** (100ms) | 🔄 Testing | Test in progress |
| **Medium Blink** (250ms) | ⚠️ Warning | Minor issues detected |
| **Slow Blink** (500ms) | ❌ Error | Hardware errors found |
| **Double Blink** | 🔴 Critical | Critical system errors |
| **Triple Blink** | ☠️ Fatal | Fatal errors - hardware failure |

## 🚀 Getting Started

### 1. Hardware Setup
1. Connect all RC mower hardware according to the pin definitions
2. Ensure RC receiver is powered and bound to transmitter
3. Connect status LED to Pin 21 with appropriate current limiting resistor
4. Connect calibration button between Pin 22 and ground

### 2. Software Installation
1. Install Arduino IDE with ESP32 board support
2. Install required libraries:
   - `Preferences` (built-in)
   - `WiFi` (built-in)
3. Upload the diagnostic sketch to your ESP32

### 3. Running Diagnostics

#### Serial Monitor Method (Recommended)
1. Open Serial Monitor (115200 baud)
2. Reset the ESP32 or power cycle
3. Watch detailed test results and follow prompts
4. For button test: Press and hold calibration button for 3 seconds when prompted

#### LED-Only Method (Field Testing)
1. Power on the system
2. Observe LED pattern after ~30 seconds
3. Refer to LED status table above
4. Press/hold calibration button when LED shows fast blinking during button test

## 📊 Understanding Results

### Test Status Levels
- **PASS**: Component working normally
- **WARNING**: Minor issue, may still function
- **ERROR**: Significant problem requiring attention
- **CRITICAL**: Major failure affecting core functionality
- **FATAL**: Complete component failure

### Common Issues and Solutions

| Problem | Likely Cause | Solution |
|---------|--------------|----------|
| No RC signals detected | Receiver not powered/bound | Check power, bind receiver |
| ADC readings at 0V or 3.3V | Disconnected feedback wires | Check motor feedback connections |
| DS1267B test fails | SPI wiring issue | Verify RST, CLK, DQ connections |
| Button test fails | Wiring or pull-up issue | Check button wiring to ground |
| Preferences test fails | Flash memory issue | Try different ESP32 board |

## 🔄 Continuous Monitoring Mode

After initial diagnostics, the system enters continuous monitoring mode, displaying:
- **Real-time RC pulse widths** for all channels
- **Live ADC readings** from motor feedback
- **Button state** (pressed/released)
- **Updates every 5 seconds** via serial output

This mode is useful for:
- Verifying RC transmitter calibration
- Monitoring signal quality during operation
- Debugging intermittent connection issues

## 🛠️ Pin Configuration

| Function | Pin | Type | Description |
|----------|-----|------|-------------|
| RC Steering | 35 | Input (Interrupt) | PWM signal from receiver |
| RC Throttle | 34 | Input (Interrupt) | PWM signal from receiver |
| RC Direction | 39 | Input (Interrupt) | PWM signal from receiver |
| Calibration Button | 22 | Input (Pull-up) | Normally open to ground |
| Status LED | 21 | Output | Visual status indicator |
| DS1267B Reset | 25 | Output | Digital pot reset line |
| DS1267B Data | 27 | Output | Digital pot data line |
| DS1267B Clock | 26 | Output | Digital pot clock line |
| Left Motor FB | 13 | Analog Input | Speed feedback voltage |
| Right Motor FB | 4 | Analog Input | Speed feedback voltage |
| Left Motor Dir | 33 | Output | Direction control MOSFET |
| Right Motor Dir | 32 | Output | Direction control MOSFET |
| Motor Enable | 14 | Output | Motor controller power |

## 🔍 Troubleshooting

### No Serial Output
- Check baud rate (115200)
- Verify USB cable connection
- Try pressing reset button

### LED Not Working
- Check LED polarity and current limiting resistor
- Verify Pin 21 connection
- Test LED with multimeter

### RC Signals Not Detected
- Ensure receiver is powered (usually 5V)
- Check receiver binding to transmitter
- Verify signal wire connections
- Test with oscilloscope if available

### ADC Readings Incorrect
- Check motor feedback circuit connections
- Verify voltage divider ratios
- Ensure potentiometer wipers are connected

## 📈 Next Steps

Once all diagnostics pass:
1. **Save test results** for reference
2. **Upload main RC mower software**
3. **Run calibration procedure** using main software
4. **Test basic movement** in safe area
5. **Proceed with field testing**

## ⚠️ Safety Notes

- Always test in a safe, controlled environment
- Ensure emergency stop procedures are in place
- Never leave autonomous systems unattended
- Verify all connections before powering motors
- Keep spare fuses for motor controllers

## 📝 Changelog

### v1.0
- Initial release with comprehensive hardware testing
- LED status indicator system
- Continuous monitoring mode
- Detailed error reporting and troubleshooting guides

---

**Note**: This diagnostic utility is designed to complement, not replace, proper hardware testing with multimeters and oscilloscopes. For critical applications, always verify results with appropriate test equipment.