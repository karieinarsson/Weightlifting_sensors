Status: APPROVED
## Problem Statement

The user needs a weightlifting barbell sensor that can measure and record lift data, specifically focusing on vertical speed measurements during weightlifting exercises like bench press, squat, and deadlift. The sensor should collect data locally and sync it to Google Sheets for analysis, with the capability for real-time monitoring via Bluetooth or Wi-Fi.

## Solution

A VBT (Velocity-Based Training) sensor system consisting of:
1. An ESP32-C6 Touch LCD 1.54" board with integrated IMU sensor
2. Local data storage capability using TF card
3. Data synchronization to Google Sheets via Google AppScript
4. Direct Bluetooth or Wi-Fi communication for real-time monitoring capabilities
5. A web interface for data visualization and analysis

## User Stories

1. As a weightlifter, I want to measure the highest vertical speed during my lifts so that I can track performance improvements.
2. As a coach or user, I want to record lift data locally on the device before syncing to Google Sheets so that I have backup data even if network connectivity is lost.
3. As a user, I want to be able to use the sensor with multiple exercise types (bench press, squat, deadlift) so that I can track performance across different movements.
4. As a user, I want the sensor to display results after lift completion only so that I can focus on technique without real-time distractions.
5. As a coach or user, I want to view historical lift data in a web interface so that I can analyze training progress over time.
6. As a user, I want to be able to group lifters in the web interface so that I can easily organize and find specific athletes' data.
7. As a user, I want to choose different lifters in the web interface so that I can view individual performance metrics.
8. As a user, I want the system to be designed for multiple sensors connected simultaneously so that I can track multiple athletes at once.
9. As a user, I want to use the sensor with a battery-powered setup so that I can use it without being tethered to power outlets.
10. As a user, I want the sensor to work with my Samsung Tab A for data visualization so that I have access to larger screens for analysis.
11. As a developer, I want to use either Arduino IDE or ESP-IDF development frameworks so that I can choose the most suitable approach for my skill level and requirements.
12. As a user, I want to have secure data transmission between the sensor and device so that sensitive training data is protected.
13. As a user, I want Google Sheets to be protected from unauthorized access so that my training data remains private.
14. As a coach or user, I want to monitor lifts in real-time via Bluetooth or Wi-Fi connection so that I can provide immediate feedback during training sessions.
15. As a user, I want the system to support both local data storage and real-time communication for flexibility in different training environments.
16. As a user, I want to be able to connect multiple sensors simultaneously for group training sessions.

## Implementation Decisions

- The physical sensor will use the ESP32-C6-Touch-LCD-1.54 board with integrated QMI8658 6-axis IMU sensor for detecting motion and posture
- Data collection will be done through sending the data to the computer/tablet which then get saved to google sheets
- The system will support both Arduino IDE and ESP-IDF development frameworks as preferred by developers
- Communication with Google Sheets will be handled through Google AppScript APIs
- The web interface will use HTML, CSS, JavaScript for frontend and Node.js/Express.js for backend
- Data will be organized in Google Sheets with separate sheets or structured data for different lifters
- The sensor hardware will utilize the onboard 3.7V lithium battery charge/discharge interface for power management
- SPI communication protocol will be used for LCD display with specific GPIO pin assignments (GPIO1, GPIO2, GPIO3, etc.)
- I2C communication protocol will be used for IMU sensor with SCL=GPIO7 and SDA=GPIO8
- The device will use the onboard 1.54inch capacitive LCD screen (240 × 240 resolution) for result display
- Data processing will focus on vertical speed calculations from accelerometer data
- Bluetooth or Wi-Fi communication capabilities will be implemented to support real-time monitoring

## Testing Decisions

- Manual tests with the physical sensor hardware will be conducted to verify data collection accuracy
- Automated tests for data collection and processing logic will be implemented
- Testing will include verification of local storage functionality and Google Sheets synchronization
- Testing will cover different exercise types (bench press, squat, deadlift) to ensure consistent vertical speed measurement
- Integration testing will validate the complete data flow from sensor to Google Sheets
- Real-time monitoring capabilities will be tested with Bluetooth/Wi-Fi connectivity
- Multi-sensor connectivity testing will be performed for simultaneous operation

## Out of Scope

- Advanced analytics or predictive modeling features beyond basic speed measurements
- Complex mathematical models for calculating force or power from acceleration data
- Audio recording or voice recognition features (though hardware supports them)
- Direct integration with specific fitness platforms or services beyond Google Sheets

## Further Notes

The system should be designed to be extensible for future enhancements including multiple sensors, advanced analytics, and additional exercise types. The current focus is on reliable vertical speed measurement with proper local data storage capabilities before syncing to Google Sheets, supporting multiple exercise types and future expansion for multiple sensors. The addition of Bluetooth/Wi-Fi communication will enable real-time monitoring capabilities while maintaining the core functionality of local data storage and cloud synchronization.

The development environment will support both Arduino IDE and ESP-IDF frameworks as per the hardware specifications, ensuring flexibility for different developer preferences and requirements.