#include <ros/ros.h>
#include <mavros_msgs/Waypoint.h>
#include <mavros_msgs/WaypointPush.h>
#include <fstream>
#include <sstream>
#include <vector>

bool readWaypoints(const std::string &filename, std::vector<mavros_msgs::Waypoint> &waypoints) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        ROS_ERROR("Failed to open waypoint file: %s", filename.c_str());
        return false;
    }

    std::string line;
    int seq;
    mavros_msgs::Waypoint wp;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;  // Skip empty lines and comments

        std::stringstream ss(line);
        int coordinate_frame, command, current, autocontinue;
        float param1, param2, param3, param4;
        double x, y, z;

        if (!(ss >> coordinate_frame >> command >> current >> autocontinue
              >> param1 >> param2 >> param3 >> param4 >> x >> y >> z)) {
            ROS_ERROR("Error parsing waypoint line: %s", line.c_str());
            return false;
        }

        wp.frame = coordinate_frame;
        wp.command = command;
        wp.is_current = current;
        wp.autocontinue = autocontinue;
        wp.param1 = param1;
        wp.param2 = param2;
        wp.param3 = param3;
        wp.param4 = param4;
        wp.x_lat = x;
        wp.y_long = y;
        wp.z_alt = z;

        ROS_INFO("Read waypoint: frame=%d, command=%d, is_current=%d, autocontinue=%d, param1=%f, param2=%f, param3=%f, param4=%f, x_lat=%f, y_long=%f, z_alt=%f",
                 wp.frame, wp.command, wp.is_current, wp.autocontinue, wp.param1, wp.param2, wp.param3, wp.param4, wp.x_lat, wp.y_long, wp.z_alt);

        waypoints.push_back(wp);
    }

    file.close();
    return true;
}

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

    // Service client to upload waypoints
    ros::ServiceClient wp_client = nh.serviceClient<mavros_msgs::WaypointPush>("/mavros/mission/push");

    // Specify the input waypoint file path
    std::string waypoint_file = "/home/hari/edhitha_ws/src/kira/src/Random.waypoints";
    std::vector<mavros_msgs::Waypoint> waypoints;

    // Read waypoints from file
    if (!readWaypoints(waypoint_file, waypoints)) {
        return -1;
    }

    // Wait for FCU connection
    ros::Rate rate(10.0);
    while (ros::ok() && !wp_client.exists()) {
        ROS_INFO("Waiting for FCU connection...");
        ros::spinOnce();
        rate.sleep();
    }

    // Upload waypoints
    if (!uploadWaypoints(waypoints, wp_client)) {
        ROS_ERROR("Mission upload failed.");
        return -1;
    } else {
        ROS_INFO("Mission successful.");
    }

    return 0;
}