#include <ros/ros.h>
#include <mavros_msgs/Waypoint.h>
#include <mavros_msgs/WaypointPush.h>
#include <mavros_msgs/WaypointClear.h>
#include <mavros_msgs/CommandHome.h>
#include <fstream>
#include <sstream>
#include <vector>

// Function to read waypoints from a file
bool readWaypoints(const std::string &filename, std::vector<mavros_msgs::Waypoint> &waypoints) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        ROS_ERROR("Failed to open waypoint file: %s", filename.c_str());
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;  // Skip empty lines and comments

        std::stringstream ss(line);
        mavros_msgs::Waypoint wp;
        int frame, command, is_current, autocontinue;

        if (!(ss >> frame >> command >> is_current >> autocontinue
              >> wp.param1 >> wp.param2 >> wp.param3 >> wp.param4
              >> wp.x_lat >> wp.y_long >> wp.z_alt)) {
            ROS_ERROR("Error parsing waypoint line: %s", line.c_str());
            return false;
        }

        wp.frame = static_cast<uint8_t>(frame);
        wp.command = static_cast<uint16_t>(command);
        wp.is_current = static_cast<bool>(is_current);
        wp.autocontinue = static_cast<bool>(autocontinue);

        ROS_INFO("Read waypoint: frame=%d, command=%d, is_current=%d, autocontinue=%d, param1=%f, param2=%f, param3=%f, param4=%f, x_lat=%f, y_long=%f, z_alt=%f",
                 wp.frame, wp.command, wp.is_current, wp.autocontinue, wp.param1, wp.param2, wp.param3, wp.param4, wp.x_lat, wp.y_long, wp.z_alt);

        waypoints.push_back(wp);
    }

    file.close();
    return true;
}

// Function to upload waypoints to the FCU
bool uploadWaypoints(const std::vector<mavros_msgs::Waypoint> &waypoints, ros::ServiceClient &client) {
    mavros_msgs::WaypointPush srv;
    srv.request.start_index = 0;
    srv.request.waypoints = waypoints;

    if (client.call(srv)) {
        if (srv.response.success) {
            ROS_INFO("Waypoints uploaded successfully. %d waypoints transferred.", srv.response.wp_transfered);
            return true;
        } else {
            ROS_ERROR("Failed to upload waypoints. Only %d waypoints transferred.", srv.response.wp_transfered);
            return false;
        }
    } else {
        ROS_ERROR("Service call failed.");
        return false;
    }
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "waypoint_uploader");
    ros::NodeHandle nh;

    // Service clients for various tasks
    ros::ServiceClient wp_clear_client = nh.serviceClient<mavros_msgs::WaypointClear>("/mavros/mission/clear");
    ros::ServiceClient wp_srv_client = nh.serviceClient<mavros_msgs::WaypointPush>("/mavros/mission/push");
    ros::ServiceClient set_home_client = nh.serviceClient<mavros_msgs::CommandHome>("/mavros/cmd/set_home");

    mavros_msgs::WaypointPush wp_push_srv;
    mavros_msgs::WaypointClear wp_clear_srv;
    mavros_msgs::CommandHome set_home_srv;

    // Set home position
    set_home_srv.request.current_gps = false;
    set_home_srv.request.latitude = 13.0309905;
    set_home_srv.request.longitude = 77.5654974;
    set_home_srv.request.altitude = 250;

    if (set_home_client.call(set_home_srv)) {
        ROS_INFO("Home was set to new value.");
    } else {
        ROS_ERROR("Home position couldn't been changed.");
    }

    // Clear existing waypoints
    if (wp_clear_client.call(wp_clear_srv)) {
        ROS_INFO("Waypoint list was cleared.");
    } else {
        ROS_ERROR("Waypoint list couldn't been cleared.");
    }

    // Read waypoints from file
    std::string waypoint_file = "/home/hari/edhitha_ws/src/kira/src/mission.waypointfile"; //replace with path to your waypoints file
    std::vector<mavros_msgs::Waypoint> waypoints;
    if (!readWaypoints(waypoint_file, waypoints)) {
        ROS_ERROR("Failed to read waypoints from file.");
        return 1;
    }

    // Wait for FCU connection
    ros::Rate rate(10.0);
    while (ros::ok() && !wp_srv_client.exists()) {
        ROS_INFO("Waiting for FCU connection...");
        ros::spinOnce();
        rate.sleep();
    }

    // Push waypoints to drone
    if (!uploadWaypoints(waypoints, wp_srv_client)) {
        ROS_ERROR("Mission upload failed.");
        return 1;
    } else {
        ROS_INFO("Mission successful.");
    }

    return 0;
}