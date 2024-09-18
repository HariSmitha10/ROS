#include <ros/ros.h>
#include <sensor_msgs/NavSatFix.h>
#include <mavros_msgs/WaypointClear.h>
#include <mavros_msgs/CommandHome.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/CommandTOL.h>
#include <mavros_msgs/GlobalPositionTarget.h>
#include <std_msgs/Float64.h> // For altitude data
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <unistd.h> // For sleep function

// Global variables
double current_latitude = 0.0;
double current_longitude = 0.0;
double current_altitude = 0.0; // Real-time altitude
bool gps_received = false;
bool altitude_received = false;

// Callback to store GPS data
void gpsCallback(const sensor_msgs::NavSatFix::ConstPtr& msg) {
    current_latitude = msg->latitude;
    current_longitude = msg->longitude;
    gps_received = true;
}

// Callback to store altitude data
void altitudeCallback(const std_msgs::Float64::ConstPtr& msg) {
    current_altitude = msg->data;
    altitude_received = true;
}

// Function to navigate to a specific latitude, longitude, and real-time altitude
void navigateTo(double lat, double lon, ros::Publisher& global_position_pub) {
    mavros_msgs::GlobalPositionTarget target;
    target.coordinate_frame = mavros_msgs::GlobalPositionTarget::FRAME_GLOBAL_REL_ALT;
    target.type_mask = mavros_msgs::GlobalPositionTarget::IGNORE_VX |
                       mavros_msgs::GlobalPositionTarget::IGNORE_VY |
                       mavros_msgs::GlobalPositionTarget::IGNORE_VZ |
                       mavros_msgs::GlobalPositionTarget::IGNORE_AFX |
                       mavros_msgs::GlobalPositionTarget::IGNORE_AFY |
                       mavros_msgs::GlobalPositionTarget::IGNORE_AFZ |
                       mavros_msgs::GlobalPositionTarget::IGNORE_YAW |
                       mavros_msgs::GlobalPositionTarget::IGNORE_YAW_RATE;
    target.latitude = lat;
    target.longitude = lon;
    target.altitude = current_altitude; // Use real-time altitude

    ROS_INFO("Navigating to Latitude: %f, Longitude: %f, Altitude: %f meters", lat, lon, current_altitude);
    global_position_pub.publish(target);
    ros::Duration(10.0).sleep(); // Adjust sleep time as needed
}

// Function to set flight mode
void setMode(const std::string& mode, ros::ServiceClient& set_mode_client) {
    mavros_msgs::SetMode set_mode_srv;
    set_mode_srv.request.custom_mode = mode;
    if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
        ROS_INFO("Set mode to %s", mode.c_str());
    } else {
        ROS_ERROR("Failed to set mode to %s", mode.c_str());
    }
}

// Function to arm the drone
bool armDrone(ros::ServiceClient& arming_client) {
    mavros_msgs::CommandBool arm_cmd;
    arm_cmd.request.value = true;
    if (arming_client.call(arm_cmd) && arm_cmd.response.success) {
        ROS_INFO("Vehicle armed.");
        return true;
    } else {
        ROS_ERROR("Failed to arm the vehicle.");
        return false;
    }
}

// Function to set the home position
bool setHome(ros::ServiceClient& set_home_client) {
    mavros_msgs::CommandHome set_home_srv;
    set_home_srv.request.current_gps = true; // Set home to current GPS location
    if (set_home_client.call(set_home_srv) && set_home_srv.response.success) {
        ROS_INFO("Home position was set to current GPS location.");
        return true;
    } else {
        ROS_ERROR("Failed to set home position.");
        return false;
    }
}

// Function to takeoff
bool takeoff(ros::ServiceClient& takeoff_client) {
    mavros_msgs::CommandTOL takeoff_cmd;
    takeoff_cmd.request.altitude = 10; // Set desired takeoff altitude
    takeoff_cmd.request.latitude = 0;  // Use current location
    takeoff_cmd.request.longitude = 0; // Use current location
    takeoff_cmd.request.min_pitch = 0;
    takeoff_cmd.request.yaw = 0;

    if (takeoff_client.call(takeoff_cmd) && takeoff_cmd.response.success) {
        ROS_INFO("Takeoff initiated.");
        ros::Duration(5.0).sleep(); // Sleep for 5 seconds to allow stabilization after takeoff
        return true;
    } else {
        ROS_ERROR("Failed to initiate takeoff.");
        return false;
    }
}

// Function to generate waypoints for different shapes
std::vector<std::pair<double, double>> generateWaypoints(const std::string& shape, double side_length) {
    std::vector<std::pair<double, double>> waypoints;
    double delta = side_length * 0.00001; // Conversion factor, adjust as needed

    if (shape == "square") {
        waypoints.push_back({current_latitude + delta, current_longitude});
        waypoints.push_back({current_latitude, current_longitude + delta});
        waypoints.push_back({current_latitude - delta, current_longitude});
        waypoints.push_back({current_latitude, current_longitude - delta});
    } else if (shape == "triangle") {
        waypoints.push_back({current_latitude + delta, current_longitude});
        waypoints.push_back({current_latitude - delta * 0.5, current_longitude + delta * 0.87}); // Approx. equilateral triangle
        waypoints.push_back({current_latitude - delta * 0.5, current_longitude - delta * 0.87});
    } else if (shape == "rectangle") {
        waypoints.push_back({current_latitude + delta, current_longitude});
        waypoints.push_back({current_latitude + delta, current_longitude + delta * 0.5});
        waypoints.push_back({current_latitude, current_longitude + delta * 0.5});
        waypoints.push_back({current_latitude, current_longitude});
    } else if (shape == "pentagon") {
        double angle = M_PI * 2 / 5;
        for (int i = 0; i < 5; ++i) {
            waypoints.push_back({
                current_latitude + delta * cos(i * angle),
                current_longitude + delta * sin(i * angle)
            });
        }
    } else if (shape == "hexagon") {
        double angle = M_PI * 2 / 6;
        for (int i = 0; i < 6; ++i) {
            waypoints.push_back({
                current_latitude + delta * cos(i * angle),
                current_longitude + delta * sin(i * angle)
            });
        }
    } else {
        ROS_ERROR("Unsupported shape: %s", shape.c_str());
    }

    return waypoints;
}

// Function to convert shape name to lowercase
std::string toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "integrated_drone_control");
    ros::NodeHandle nh;

    // ROS Services
    ros::ServiceClient wp_clear_client = nh.serviceClient<mavros_msgs::WaypointClear>("/mavros/mission/clear");
    ros::ServiceClient set_home_client = nh.serviceClient<mavros_msgs::CommandHome>("/mavros/cmd/set_home");
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    ros::ServiceClient arming_client = nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
    ros::ServiceClient takeoff_client = nh.serviceClient<mavros_msgs::CommandTOL>("/mavros/cmd/takeoff");

    // ROS Subscribers
    ros::Subscriber gps_sub = nh.subscribe("/mavros/global_position/global", 10, gpsCallback);
    ros::Subscriber alt_sub = nh.subscribe("/mavros/global_position/rel_alt", 10, altitudeCallback); // Subscribing to altitude

    ros::Publisher global_position_pub = nh.advertise<mavros_msgs::GlobalPositionTarget>("/mavros/setpoint_raw/global", 10);

    ROS_INFO("Waiting for GPS and altitude data...");
    while (ros::ok() && (!gps_received || !altitude_received)) {
        ros::spinOnce();
        ros::Duration(1.0).sleep();
    }

    ROS_INFO("Current Location: Latitude: %f, Longitude: %f, Altitude: %f meters", current_latitude, current_longitude, current_altitude);

    // Ask user for shape and side length
    std::string shape;
    std::cout << "Enter the shape (Square, Triangle, Rectangle, Pentagon, Hexagon): ";
    std::cin >> shape;
    shape = toLowerCase(shape);

    double side_length;
    std::cout << "Enter the side length (in meters): ";
    std::cin >> side_length;

    // Generate waypoints
    std::vector<std::pair<double, double>> waypoints = generateWaypoints(shape, side_length);
    if (waypoints.empty()) {
        ROS_ERROR("No waypoints generated. Exiting...");
        return 1;
    }

    // Clear waypoints
    mavros_msgs::WaypointClear wp_clear_srv;
    if (wp_clear_client.call(wp_clear_srv) && wp_clear_srv.response.success) {
        ROS_INFO("Waypoint list cleared.");
    } else {
        ROS_ERROR("Failed to clear waypoints.");
        return 1;
    }

    // Set home position
    if (!setHome(set_home_client)) {
        return 1;
    }

    // Set flight mode to LOITER
    setMode("LOITER", set_mode_client);

    // Arm the drone
    if (!armDrone(arming_client)) {
        return 1;
    }

    // Set flight mode to GUIDED
    setMode("GUIDED", set_mode_client);

    // Takeoff
    if (!takeoff(takeoff_client)) {
        return 1;
    }

    // Navigate through the waypoints
    for (const auto& waypoint : waypoints) {
        navigateTo(waypoint.first, waypoint.second, global_position_pub);
    }

    // Navigate back to the first waypoint
    ROS_INFO("Navigating back to the first waypoint...");
    navigateTo(waypoints[0].first, waypoints[0].second, global_position_pub);

    // Trigger RTL (Return to Launch)
    ROS_INFO("Triggering RTL (Return to Launch)...");
    setMode("RTL", set_mode_client);

    return 0;
}
