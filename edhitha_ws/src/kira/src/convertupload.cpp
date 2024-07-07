#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <ros/ros.h>
#include <mavros_msgs/WaypointPush.h>
#include <mavros_msgs/WaypointClear.h>
#include <mavros_msgs/CommandHome.h>
#include <std_msgs/String.h>
#include <cstdlib>
#include <mavros_msgs/Waypoint.h>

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

void convertQGCToCustomFormat(const std::string &inputFile, const std::string &outputFile) {
    std::ifstream infile(inputFile);
    std::ofstream outfile(outputFile);
    
    if (!infile.is_open()) {
        std::cerr << "Error opening input file" << std::endl;
        return;
    }
    if (!outfile.is_open()) {
        std::cerr << "Error opening output file" << std::endl;
        return;
    }

    std::string line;
    std::getline(infile, line); // Skip the header line

    while (std::getline(infile, line)) {
        std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 12) {
            std::cerr << "Error: Line does not have enough parts" << std::endl;
            continue;
        }

        int frame = std::stoi(parts[2]); // Coordinate frame from input
        int command = std::stoi(parts[3]);
        int is_current = std::stoi(parts[1]);
        int autocontinue = std::stoi(parts[11]);
        float param1 = std::stof(parts[4]);
        float param2 = std::stof(parts[5]);
        float param3 = std::stof(parts[6]);
        float param4 = std::stof(parts[7]);
        double x_lat = std::stod(parts[8]);
        double y_long = std::stod(parts[9]);
        float z_alt = std::stof(parts[10]);

        outfile << frame << " " << command << " " << is_current << " " << autocontinue << " " 
                << param1 << " " << param2 << " " << param3 << " " << param4 << " " 
                << x_lat << " " << y_long << " " << z_alt << std::endl;
    }

    infile.close();
    outfile.close();
}

bool readWaypointsFromFile(const std::string& filepath, std::vector<mavros_msgs::Waypoint>& waypoints)
{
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

int main(int argc, char **argv)
{
    ros::init(argc, argv, "srv_waypoint");
    ros::NodeHandle p;
    ros::NodeHandle n;
    ros::NodeHandle l;

    ros::ServiceClient wp_clear_client = p.serviceClient<mavros_msgs::WaypointClear>("/mavros/mission/clear");
    ros::ServiceClient wp_srv_client = n.serviceClient<mavros_msgs::WaypointPush>("/mavros/mission/push");
    ros::ServiceClient set_home_client = l.serviceClient<mavros_msgs::CommandHome>("/mavros/cmd/set_home");

    mavros_msgs::WaypointPush wp_push_srv;
    mavros_msgs::WaypointClear wp_clear_srv;
    mavros_msgs::CommandHome set_home_srv;

    // Set home position
    set_home_srv.request.current_gps = false;
    set_home_srv.request.latitude = 13.0309905;
    set_home_srv.request.longitude = 77.5654974;
    set_home_srv.request.altitude = 250;

    if (set_home_client.call(set_home_srv))
    {
        ROS_INFO("Home was set to new value ");
    }
    else
    {
        ROS_ERROR("Home position couldn't been changed");
    }

    // Clear existing waypoints
    if (wp_clear_client.call(wp_clear_srv))
    {
        ROS_INFO("Waypoint list was cleared");
    }
    else
    {
        ROS_ERROR("Waypoint list couldn't been cleared");
    }

    // Convert QGC waypoints to custom format
    std::string qgc_waypoint_file = "/home/hari/edhitha_ws/src/kira/src/input.waypoints"; // QGC waypoints file path
    std::string custom_waypoint_file = "/home/hari/edhitha_ws/src/kira/src/Random.waypoints"; // Custom waypoints file path
    convertQGCToCustomFormat(qgc_waypoint_file, custom_waypoint_file);

    // Read waypoints from custom format file
    std::vector<mavros_msgs::Waypoint> waypoints;
    if (!readWaypointsFromFile(custom_waypoint_file, waypoints)) {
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
    if (wp_srv_client.call(wp_push_srv) && wp_push_srv.response.success)
    {
        ROS_INFO("Waypoints successfully uploaded");
    }
    else
    {
        ROS_ERROR("Failed to upload waypoints");
        ROS_INFO("Success:%d", (bool)wp_push_srv.response.success);
    }

    ros::spinOnce();

    return 0;
}
