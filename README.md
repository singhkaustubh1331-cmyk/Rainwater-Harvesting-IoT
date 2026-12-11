# Rainwater Harvesting and Smart Filtration System Using IoT

An IoT-based rainwater harvesting and water quality monitoring system designed to collect rainwater, monitor important water parameters, and demonstrate a smart filtration approach for sustainable water management.

## Project Overview

This project combines rainwater collection, sensor-based monitoring, filtration, and an online dashboard.

The system uses an ESP8266 NodeMCU to collect sensor readings and sends the data to Google Sheets for monitoring and storage.

## Objectives

- Develop an IoT-based rainwater collection system.
- Monitor water level using an ultrasonic sensor.
- Detect rainfall using a rain sensor.
- Monitor water quality using pH and TDS sensors.
- Demonstrate water filtration using an activated carbon filter.
- Display sensor readings through a web dashboard.
- Store sensor data in Google Sheets.

## Hardware Components

- NodeMCU ESP8266
- JSN-SR04T Ultrasonic Sensor
- Rain Sensor
- pH Sensor
- TDS Sensor
- ADS1115 Analog-to-Digital Converter
- Activated Carbon Filter
- Connecting wires and supporting components

## Technologies Used

- Arduino IDE
- Embedded C/C++
- HTML
- CSS
- JavaScript
- Google Apps Script
- Google Sheets
- ESP8266 Wi-Fi

## System Workflow

1. Rainwater is collected through the collection structure.
2. The ultrasonic sensor monitors the water level.
3. The rain sensor detects rainfall.
4. The pH and TDS sensors measure selected water-quality parameters.
5. NodeMCU processes the sensor readings.
6. Data is transmitted to Google Sheets.
7. The web dashboard displays the collected readings.
8. Water passes through the filtration unit for the filtration demonstration.

## Project Structure

```text
Rainwater-Harvesting-IoT/
├── Arduino_Code/
├── Web_Dashboard/
├── Google_Sheets_Integration/
├── Documentation/
├── Images/
├── README.md
└── .gitignore
```

## Dashboard and Monitoring

The web dashboard provides a visual interface for monitoring sensor readings.

Google Sheets is used to store the sensor data, including:

- Timestamp
- Distance (cm)
- Rain Value
- Rain Status
- pH
- pH Voltage
- TDS (ppm)
- TDS Voltage

## Project Screenshots
<img width="1280" height="960" alt="Circuit_!" src="https://github.com/user-attachments/assets/c82014e8-91c0-4e21-8733-98ead3a022b8" />

Project photographs and dashboard screenshots are available in the `Images` directory.


## Future Scope

- Improve sensor calibration and measurement accuracy.
- Introduce automated filtration control.
- Add water-quality alerts.
- Improve dashboard visualization.
- Conduct laboratory testing to assess water quality and suitability for intended uses.

## Note

This is an academic prototype. Sensor readings and filtration alone do not establish that water is safe for drinking. Appropriate laboratory testing and treatment validation are necessary.

## Author

Developed as an academic IoT project.

## License

This project is available for educational and learning purposes.
