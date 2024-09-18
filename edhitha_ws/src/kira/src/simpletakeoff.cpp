#include <ros/ros.h>
#include <mavros_msgs/WaypointClear.h>
#include <mavros_msgs/CommandHome.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/CommandTOL.h>
#include <unistd.h> // For sleep function

int main(int argc, char **argv) {
    ros::init(argc, argv, "simple_drone_control");
    ros::NodeHandle nh;

    ros::ServiceClient wp_clear_client = nh.serviceClient<mavros_msgs::WaypointClear>("/mavros/mission/clear");
    ros::ServiceClient set_home_client = nh.serviceClient<mavros_msgs::CommandHome>("/mavros/cmd/set_home");
    ros::ServiceClient set_mode_client = nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    ros::ServiceClient arming_client = nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
    ros::ServiceClient takeoff_client = nh.serviceClient<mavros_msgs::CommandTOL>("/mavros/cmd/takeoff");

    mavros_msgs::WaypointClear wp_clear_srv;
    mavros_msgs::CommandHome set_home_srv;
    mavros_msgs::SetMode set_mode_srv;
    mavros_msgs::CommandBool arm_cmd;
    mavros_msgs::CommandTOL takeoff_cmd;

    // Set home position
    set_home_srv.request.current_gps = false;
    set_home_srv.request.latitude = 13.0309905;
    set_home_srv.request.longitude = 77.5654974;
    set_home_srv.request.altitude = 10;

    if (set_home_client.call(set_home_srv)) {
        ROS_INFO("Home position was set to new values.");
    } else {
        ROS_ERROR("Failed to set home position.");
        return 1;
    }

    // Clear existing waypoints
    if (wp_clear_client.call(wp_clear_srv)) {
        ROS_INFO("Waypoint list was cleared.");
    } else {
        ROS_ERROR("Failed to clear waypoint list.");
        return 1;
    }

    // Change mode to LOITER
    set_mode_srv.request.custom_mode = "LOITER";
    if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
        ROS_INFO("LOITER mode enabled.");
    } else {
        ROS_ERROR("Failed to set mode to LOITER.");
        return 1;
    }

    // Arm the drone
    arm_cmd.request.value = true;
    if (arming_client.call(arm_cmd) && arm_cmd.response.success) {
        ROS_INFO("Vehicle armed.");
    } else {
        ROS_ERROR("Failed to arm the vehicle.");
        return 1;
    }

    // Change mode to GUIDED
    set_mode_srv.request.custom_mode = "GUIDED";
    if (set_mode_client.call(set_mode_srv) && set_mode_srv.response.mode_sent) {
        ROS_INFO("GUIDED mode enabled.");
    } else {
        ROS_ERROR("Failed to set mode to GUIDED.");
        return 1;
    }

    // Takeoff
    takeoff_cmd.request.altitude = 10; // Set desired takeoff altitude
    takeoff_cmd.request.latitude = 0;  // Use current location
    takeoff_cmd.request.longitude = 0; // Use current location
    takeoff_cmd.request.min_pitch = 0;
    takeoff_cmd.request.yaw = 0;

    if (takeoff_client.call(takeoff_cmd) && takeoff_cmd.response.success) {
        ROS_INFO("Takeoff initiated.");
    } else {
        ROS_ERROR("Failed to initiate takeoff.");
        return 1;
    }

    // Sleep for 5 seconds to allow stabilization after takeoff
    ROS_INFO("Sleeping for 5 seconds to allow stabilization after takeoff.");
    sleep(5);

    ros::spinOnce();

    return 0;
}

