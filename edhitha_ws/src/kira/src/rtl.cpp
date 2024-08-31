#include <ros/ros.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/CommandTOL.h>
#include <mavros_msgs/CommandLong.h>
#include <sensor_msgs/NavSatFix.h>
#include <mavros_msgs/Waypoint.h>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>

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

        std::vector<std::string> tokens = split(line, ' ');
        if (tokens.size() < 10) {
            ROS_ERROR_STREAM("Invalid waypoint format in line: " << line);
            return false;
        }

        mavros_msgs::Waypoint wp;
        wp.frame = static_cast<uint8_t>(std::stoi(tokens[0]));
        wp.command = static_cast<uint16_t>(std::stoi(tokens[1]));
        wp.is_current = static_cast<bool>(std::stoi(tokens[2]));
        wp.autocontinue = static_cast<bool>(std::stoi(tokens[3]));
        wp.param1 = std::stof(tokens[4]);
        wp.param2 = std::stof(tokens[5]);
        wp.param3 = std::stof(tokens[6]);
        wp.param4 = std::stof(tokens[7]);
        wp.x_lat = std::stof(tokens[8]);
        wp.y_long = std::stof(tokens[9]);
        wp.z_alt = std::stof(tokens[10]);

        waypoints.push_back(wp);
    }

    infile.close();
    return true;
}

class DroneControl {
public:
    DroneControl() : current_lat(0.0), current_lon(0.0) {
        ros::NodeHandle nh;

        // Services
        set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
        arming_client = nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
        takeoff_client = nh.serviceClient<mavros_msgs::CommandTOL>("/mavros/cmd/takeoff");
        command_long_client = nh.serviceClient<mavros_msgs::CommandLong>("/mavros/cmd/command");

        // Subscribers
        current_pos_sub = nh.subscribe("/mavros/global_position/global", 10, &DroneControl::globalPositionCallback, this);

        // Read waypoints from file
        std::string waypoint_file = "/home/hari/edhitha_ws/src/kira/src/Random.waypoints";
        if (!readWaypointsFromFile(waypoint_file, waypoints)) {
            ROS_ERROR("Failed to read waypoints from file.");
            ros::shutdown();
        }

        // Start the mission
        startMission();
    }

private:
    ros::ServiceClient set_mode_client;
    ros::ServiceClient arming_client;
    ros::ServiceClient takeoff_client;
    ros::ServiceClient command_long_client;
    ros::Subscriber current_pos_sub;

    std::vector<mavros_msgs::Waypoint> waypoints;
    double current_lat, current_lon;

    void globalPositionCallback(const sensor_msgs::NavSatFix::ConstPtr& msg) {
        current_lat = msg->latitude;
        current_lon = msg->longitude;
    }

    double haversine(double lat1, double lon1, double lat2, double lon2) {
        double dlon = (lon2 - lon1) * M_PI / 180.0;
        double dlat = (lat2 - lat1) * M_PI / 180.0;

        double a = pow(sin(dlat / 2), 2) + cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * pow(sin(dlon / 2), 2);
        double c = 2 * asin(sqrt(a));
        double r = 6371000; // Radius of earth in meters
        return c * r;
    }

    void startMission() {
        // Loiter mode
        setMode("LOITER");

        // Arm the drone
        armDrone(true);

        // Guided mode
        setMode("GUIDED");

        // Takeoff
        takeoff(10); // Set desired takeoff altitude to 10 meters
        ros::Duration(5).sleep(); // Sleep for 5 seconds after takeoff

        // Start the mission
        startMissionCommand();

        // Monitor distance to the last waypoint and initiate RTL when reached
        monitorMission();
    }

    void setMode(const std::string& mode) {
        mavros_msgs::SetMode set_mode_srv;
        set_mode_srv.request.custom_mode = mode;
        if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
            ROS_INFO("Mode set to %s", mode.c_str());
        } else {
            ROS_ERROR("Failed to set mode to %s", mode.c_str());
        }
    }

    void armDrone(bool arm) {
        mavros_msgs::CommandBool arm_cmd;
        arm_cmd.request.value = arm;
        if (arming_client.call(arm_cmd) && arm_cmd.response.success) {
            ROS_INFO("Vehicle armed");
        } else {
            ROS_ERROR("Failed to arm vehicle");
        }
    }

    void takeoff(double altitude) {
        mavros_msgs::CommandTOL takeoff_cmd;
        takeoff_cmd.request.altitude = altitude;
        if (takeoff_client.call(takeoff_cmd) && takeoff_cmd.response.success) {
            ROS_INFO("Takeoff initiated");
        } else {
            ROS_ERROR("Failed to initiate takeoff");
        }
    }

    void startMissionCommand() {
        mavros_msgs::CommandLong command_long_srv;
        command_long_srv.request.command = 300; // MAV_CMD_MISSION_START
        command_long_srv.request.param1 = 0;
        command_long_srv.request.param2 = 0;
        command_long_srv.request.param3 = 0;
        command_long_srv.request.param4 = 0;
        command_long_srv.request.param5 = 0;
        command_long_srv.request.param6 = 0;
        command_long_srv.request.param7 = 0;

        if (command_long_client.call(command_long_srv) && command_long_srv.response.success) {
            ROS_INFO("Mission started");
        } else {
            ROS_ERROR("Failed to start mission");
        }
    }

    void monitorMission() {
        bool reached_last_waypoint = false;
        double last_lat = waypoints.back().x_lat;
        double last_lon = waypoints.back().y_long;

        while (ros::ok()) {
            ros::spinOnce();
            double distance_to_last_waypoint = haversine(current_lat, current_lon, last_lat, last_lon);
            ROS_INFO("Distance to the last waypoint: %f meters", distance_to_last_waypoint);

            if (distance_to_last_waypoint < 1.0) { // Threshold distance in meters
                if (!reached_last_waypoint) {
                    ROS_INFO("Reached the last waypoint. Initiating Return to Launch (RTL).");
                    reached_last_waypoint = true;
                    setMode("RTL");
                    break;
                }
            } else {
                reached_last_waypoint = false;
            }

            ros::Duration(1).sleep(); // Sleep for 1 second before checking again
        }
    }
};

int main(int argc, char **argv) {
    ros::init(argc, argv, "rtl_node");
    DroneControl droneControl;
    ros::spin();
    return 0;
}
