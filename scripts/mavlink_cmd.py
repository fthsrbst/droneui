#!/usr/bin/env python3
"""
MAVLink command sender for PX4 SITL
Usage: mavlink_cmd.py <command> [args...]
Commands: arm, disarm, takeoff [alt], land, rtl, mode <mode_name>
"""

import sys
import time
from pymavlink import mavutil

# PX4 SITL default UDP port
MAVLINK_CONNECTION = "udpin:0.0.0.0:14550"

def get_connection():
    """Connect to MAVLink."""
    try:
        mav = mavutil.mavlink_connection(MAVLINK_CONNECTION, source_system=255)
        mav.wait_heartbeat(timeout=5)
        print(f"Connected to system {mav.target_system}, component {mav.target_component}")
        return mav
    except Exception as e:
        print(f"Connection failed: {e}")
        sys.exit(1)

def arm(mav):
    """Arm the vehicle."""
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
        0,  # confirmation
        1,  # arm
        21196,  # force arm (magic number)
        0, 0, 0, 0, 0
    )
    print("ARM command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def disarm(mav):
    """Disarm the vehicle."""
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
        0,  # confirmation
        0,  # disarm
        21196,  # force
        0, 0, 0, 0, 0
    )
    print("DISARM command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def takeoff(mav, altitude=10):
    """Takeoff to specified altitude."""
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_NAV_TAKEOFF,
        0,
        0, 0, 0, 0, 0, 0,
        float(altitude)
    )
    print(f"TAKEOFF to {altitude}m command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def land(mav):
    """Land the vehicle."""
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_NAV_LAND,
        0,
        0, 0, 0, 0, 0, 0, 0
    )
    print("LAND command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def rtl(mav):
    """Return to launch."""
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_NAV_RETURN_TO_LAUNCH,
        0,
        0, 0, 0, 0, 0, 0, 0
    )
    print("RTL command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def set_mode(mav, mode_name):
    """Set flight mode."""
    mode_map = {
        'manual': 0,
        'stabilized': 7,
        'altitude': 2,
        'position': 3,
        'offboard': 6,
        'acro': 5,
        'rattitude': 8,
        'mission': 4,
        'loiter': 3,
        'rtl': 5,
        'land': 6,
        'takeoff': 2,
    }
    
    mode = mode_map.get(mode_name.lower())
    if mode is None:
        print(f"Unknown mode: {mode_name}")
        print(f"Available modes: {', '.join(mode_map.keys())}")
        return False
    
    # PX4 custom mode
    mav.mav.command_long_send(
        mav.target_system, mav.target_component,
        mavutil.mavlink.MAV_CMD_DO_SET_MODE,
        0,
        mavutil.mavlink.MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,
        mode,
        0, 0, 0, 0, 0
    )
    print(f"MODE {mode_name} command sent")
    ack = mav.recv_match(type='COMMAND_ACK', blocking=True, timeout=3)
    if ack:
        print(f"ACK: result={ack.result}")
        return ack.result == 0
    return False

def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    
    cmd = sys.argv[1].lower()
    
    mav = get_connection()
    
    if cmd == 'arm':
        arm(mav)
    elif cmd == 'disarm':
        disarm(mav)
    elif cmd == 'takeoff':
        alt = float(sys.argv[2]) if len(sys.argv) > 2 else 10
        takeoff(mav, alt)
    elif cmd == 'land':
        land(mav)
    elif cmd == 'rtl':
        rtl(mav)
    elif cmd == 'mode':
        if len(sys.argv) < 3:
            print("Usage: mavlink_cmd.py mode <mode_name>")
            sys.exit(1)
        set_mode(mav, sys.argv[2])
    elif cmd.startswith('mode:'):
        # Support mode:posctl format from Qt app
        mode_name = cmd.split(':', 1)[1]
        set_mode(mav, mode_name)
    else:
        print(f"Unknown command: {cmd}")
        print(__doc__)
        sys.exit(1)

if __name__ == '__main__':
    main()
