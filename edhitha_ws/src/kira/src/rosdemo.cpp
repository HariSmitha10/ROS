#include <ros/ros.h>
#include <sensor_msgs/NavSatFix.h>
#include <mavros_msgs/GlobalPositionTarget.h>
#include <mavros_msgs/SetMode.h>
#include <iostream>
#include <vector>
#include <algorithm>

double current_latitude = 0.0;
double current_longitude = 0.0;
double altitude = 10.0; // Fixed altitude of 10 meters
bool gps_received = false;

// Callback to store GPS data
void gpsCallback(const sensor_msgs::NavSatFix::ConstPtr& msg) {
    current_latitude = msg->latitude;
    current_longitude = msg->longitude;
    gps_received = true;
}

// Function to navigate to a specific latitude, longitude, and altitude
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
    target.altitude = altitude; // Altitude set to 10 meters
    ROS_INFO("Navigating to Latitude: %f, Longitude: %f, Altitude: %f meters", lat, lon, altitude);
    global_position_pub.publish(target);
    // Wait to ensure the drone reaches the waypoint (adjust sleep time based on distance and speed)
    ros::Duration(10.0).sleep();
}

// Function to set flight mode
void setMode(const std::string& mode, ros::ServiceClient& set_mode_client) {
    mavros_msgs::SetMode set_mode;
    set_mode.request.custom_mode = mode;
    if (set_mode_client.call(set_mode) && set_mode.response.mode_sent) {
        ROS_INFO("Set mode to %s", mode.c_str());
    } else {
        ROS_ERROR("Failed to set mode to %s", mode.c_str());
    }
}

// Function to trigger RTL (Return to Launch)
void triggerRTL(ros::ServiceClient& set_mode_client) {
    setMode("RTL", set_mode_client);
}

// Function to convert shape name to lowercase
std::string toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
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
    }
    
    return waypoints;
}

int main(int argc, char** argv) {
    ros::init(argc, argv, "rosdemo_node");
    ros::NodeHandle nh;
    
    // Subscriber for GPS data
    ros::Subscriber gps_sub = nh.subscribe("/mavros/global_position/global", 10, gpsCallback);
    
    // Publisher to send navigation goals (using GlobalPositionTarget)
    ros::Publisher global_position_pub = nh.advertise<mavros_msgs::GlobalPositionTarget>("/mavros/setpoint_raw/global", 10);
    
    // Service client to set flight mode
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    
    ROS_INFO("Waiting for GPS data...");
    while (ros::ok() && !gps_received) {
        ros::spinOnce();
        ros::Duration(1.0).sleep();
    }
    
    ROS_INFO("Current Location: Latitude: %f, Longitude: %f", current_latitude, current_longitude);
    
    // Ask user for shape input (Square, Triangle, Rectangle, Pentagon, Hexagon, Star)
    std::string shape;
    std::cout << "Enter the shape (Square, Triangle, Rectangle, Pentagon, Hexagon): ";
    std::cin >> shape;
    shape = toLowerCase(shape);
    
    double side_length;
    std::cout << "Enter the side length (in meters): ";
    std::cin >> side_length;
    
    // Calculate waypoints based on the shape
    std::vector<std::pair<double, double>> waypoints = generateWaypoints(shape, side_length);
    
    // Navigate to all waypoints
    for (size_t i = 0; i < waypoints.size(); ++i) {
        navigateTo(waypoints[i].first, waypoints[i].second, global_position_pub);
    }
    
    // Navigate back to the first waypoint
    ROS_INFO("Navigating back to the first waypoint...");
    navigateTo(waypoints[0].first, waypoints[0].second, global_position_pub);
    
    // Trigger RTL after reaching the first waypoint again
    ROS_INFO("Triggering RTL (Return to Launch)...");
    triggerRTL(set_mode_client);
    
    return 0;
}
