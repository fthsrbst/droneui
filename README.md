# DroneUI - PX4 Drone Control Panel

A Qt5-based graphical interface for controlling PX4 SITL drones with MAVLink support.

## Features

- **Service Management**: Start/Stop PX4 SITL, MicroXRCEAgent, QGroundControl, Isaac Sim
- **Quick Actions**: ARM, DISARM, TAKEOFF, LAND, RTL buttons
- **Commander Menu**: Flight commands and flight mode selection
- **Telemetry Display**: Real-time position, velocity, battery, GPS status
- **ROS2 Topics**: Live display of available ROS2 topics
- **MAVLink Integration**: Direct MAVLink communication (works without ROS2 bridge)

## Requirements

- Ubuntu 22.04+ (tested on Ubuntu)
- Qt5 (qt5-default or qtbase5-dev)
- CMake 3.16+
- Python 3 with pymavlink (`pip3 install pymavlink`)
- PX4-Autopilot (for SITL simulation)
- ROS2 Jazzy (optional, for ROS2 features)

## Installation

```bash
# Install dependencies
sudo apt install qtbase5-dev cmake build-essential
pip3 install --user pymavlink

# Clone and build
git clone https://github.com/YOUR_USERNAME/droneui.git
cd droneui
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run
./droneui
# Or use the clean launcher script (avoids snap conflicts):
cd .. && ./run_clean.sh
```

## Usage

1. Start PX4 SITL from the Services tab
2. Use Quick Actions panel to ARM and TAKEOFF
3. Monitor telemetry in real-time
4. Use Commander menu for advanced commands

## Desktop Integration

To install as a desktop application:

```bash
# Copy desktop file
cp droneui.desktop ~/.local/share/applications/

# Make sure the paths in droneui.desktop are correct
# The application will appear in your application menu
```

## License

MIT License
