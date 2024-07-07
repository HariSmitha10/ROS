#include <ros/ros.h>
#include <mavros_msgs/WaypointPush.h>
#include <mavros_msgs/WaypointClear.h>
#include <mavros_msgs/CommandHome.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/CommandTOL.h>
#include <mavros_msgs/CommandLong.h>
#include <std_msgs/String.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unistd.h> // For sleep function

// Function to split a string into tokens based on a delimiter
std::vector<std::string> split(const std::string &s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

// Function to read waypoints from a file
bool readWaypointsFromFile(const std::string& filepath, std::vector<mavros_msgs::Waypoint>& waypoints) {
    std::ifstream infile(filepath);
    if (!infile.is_open()) {
        ROS_ERROR_STREAM("Failed to open waypoint file: " << filepath);
        return false;
    }

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) {
            continue; // Skip empty lines
        }

        std::istringstream iss(line);
        mavros_msgs::Waypoint wp;
        int frame, command, is_current, autocontinue;
        if (!(iss >> frame >> command >> is_current >> autocontinue
                  >> wp.param1 >> wp.param2 >> wp.param3 >> wp.param4
                  >> wp.x_lat >> wp.y_long >> wp.z_alt)) {
            ROS_ERROR_STREAM("Error reading line: " << line);
            return false;
        }

        wp.frame = static_cast<uint8_t>(frame);
        wp.command = static_cast<uint16_t>(command);
        wp.is_current = static_cast<bool>(is_current);
        wp.autocontinue = static_cast<bool>(autocontinue);

        ROS_INFO_STREAM("Read waypoint: frame=" << (int)wp.frame << ", command=" << wp.command
                         << ", is_current=" << wp.is_current << ", autocontinue=" << wp.autocontinue
                         << ", param1=" << wp.param1 << ", param2=" << wp.param2
                         << ", param3=" << wp.param3 << ", param4=" << wp.param4
                         << ", x_lat=" << wp.x_lat << ", y_long=" << wp.y_long
                         << ", z_alt=" << wp.z_alt);

        waypoints.push_back(wp);
    }

    infile.close();
    return true;
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "waypoint_uploader");
    ros::NodeHandle nh;

    ros::ServiceClient wp_clear_client = nh.serviceClient<mavros_msgs::WaypointClear>("/mavros/mission/clear");
    ros::ServiceClient wp_srv_client = nh.serviceClient<mavros_msgs::WaypointPush>("/mavros/mission/push");
    ros::ServiceClient set_home_client = nh.serviceClient<mavros_msgs::CommandHome>("/mavros/cmd/set_home");
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    ros::ServiceClient arming_client = nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
    ros::ServiceClient takeoff_client = nh.serviceClient<mavros_msgs::CommandTOL>("/mavros/cmd/takeoff");
    ros::ServiceClient command_long_client = nh.serviceClient<mavros_msgs::CommandLong>("/mavros/cmd/command");

    mavros_msgs::WaypointPush wp_push_srv;
    mavros_msgs::WaypointClear wp_clear_srv;
    mavros_msgs::CommandHome set_home_srv;
    mavros_msgs::SetMode set_mode_srv;
    mavros_msgs::CommandBool arm_cmd;
    mavros_msgs::CommandTOL takeoff_cmd;
    mavros_msgs::CommandLong command_long_srv;

    // Set home position
    set_home_srv.request.current_gps = false;
    set_home_srv.request.latitude = 13.0309905;
    set_home_srv.request.longitude = 77.5654974;
    set_home_srv.request.altitude = 10;

    if (set_home_client.call(set_home_srv)) {
        ROS_INFO("Home was set to new value");
    } else {
        ROS_ERROR("Home position couldn't been changed");
    }

    // Clear existing waypoints
    if (wp_clear_client.call(wp_clear_srv)) {
        ROS_INFO("Waypoint list was cleared");
    } else {
        ROS_ERROR("Waypoint list couldn't been cleared");
    }

    // Read waypoints from file
    std::string waypoint_file = "/home/hari/edhitha_ws/src/kira/src/Random.waypoints"; //replace with path to your waypoints file
    std::vector<mavros_msgs::Waypoint> waypoints;
    if (!readWaypointsFromFile(waypoint_file, waypoints)) {
        ROS_ERROR("Failed to read waypoints from file.");
        return 1;
    }

    wp_push_srv.request.start_index = 0;
    wp_push_srv.request.waypoints = waypoints;

    ROS_INFO("Attempting to upload the following waypoints:");
    for (const auto& wp : waypoints) {
        ROS_INFO("Waypoint: frame: %d, command: %d, is_current: %d, autocontinue: %d, param1: %f, param2: %f, param3: %f, param4: %f, x_lat: %f, y_long: %f, z_alt: %f",
                 wp.frame, wp.command, wp.is_current, wp.autocontinue,
                 wp.param1, wp.param2, wp.param3, wp.param4,
                 wp.x_lat, wp.y_long, wp.z_alt);
    }

    // Push waypoints to drone
    if (wp_srv_client.call(wp_push_srv) && wp_push_srv.response.success) {
        ROS_INFO("Waypoints successfully uploaded");
    } else {
        ROS_ERROR("Failed to upload waypoints");
        ROS_INFO("Success:%d", (bool)wp_push_srv.response.success);
        return 1;
    }

    // Change mode to LOITER
    set_mode_srv.request.custom_mode = "LOITER";
    if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
        ROS_INFO("LOITER enabled");
    } else {
        ROS_ERROR("Failed to set mode to LOITER");
        return 1;
    }

    // Arm the drone
    arm_cmd.request.value = true;
    if (arming_client.call(arm_cmd) && arm_cmd.response.success) {
        ROS_INFO("Vehicle armed");
    } else {
        ROS_ERROR("Failed to arm vehicle");
        return 1;
    }

    // Change mode to GUIDED
    set_mode_srv.request.custom_mode = "GUIDED";
    if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
        ROS_INFO("GUIDED enabled");
    } else {
        ROS_ERROR("Failed to set mode to GUIDED");
        return 1;
    }

    // Takeoff
    takeoff_cmd.request.altitude = 10; // Set desired takeoff altitude
    takeoff_cmd.request.latitude = 0;  // Optional, use current location if 0
    takeoff_cmd.request.longitude = 0; // Optional, use current location if 0
    takeoff_cmd.request.min_pitch = 0;
    takeoff_cmd.request.yaw = 0;

    if (takeoff_client.call(takeoff_cmd) && takeoff_cmd.response.success) {
        ROS_INFO("Takeoff initiated");
    } else {
        ROS_ERROR("Failed to initiate takeoff");
        return 1;
    }

    // Sleep for 5 seconds to allow stabilization after takeoff
    ROS_INFO("Sleeping for 5 seconds to allow stabilization after takeoff");
    sleep(5);

    // Send MAV_CMD_MISSION_START command
    command_long_srv.request.command = 300; // MAV_CMD_MISSION_START
    command_long_srv.request.param1 = 0;
    command_long_srv.request.param2 = 0;
    command_long_srv.request.param3 = 0;
    command_long_srv.request.param4 = 0;
    command_long_srv.request.param5 = 0;
    command_long_srv.request.param6 = 0;
    command_long_srv.request.param7 = 0;

    if (command_long_client.call(command_long_srv) && command_long_srv.response.success) {
        ROS_INFO("Mission start command sent successfully");
    } else {
        ROS_ERROR("Failed to send mission start command");
        return 1;
    }

    ros::spinOnce();

    return 0;
}
