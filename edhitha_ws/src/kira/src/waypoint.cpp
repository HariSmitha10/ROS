#include <ros/ros.h>
#include <mavros_msgs/WaypointReached.h>
#include <std_srvs/Trigger.h>  // Make sure this header is included

class WaypointMonitor {
public:
    WaypointMonitor() {
        waypoint_sub = nh.subscribe("/mavros/mission/reached", 10, &WaypointMonitor::waypointCallback, this);
        camera_client = nh.serviceClient<std_srvs::Trigger>("camera_trigger");
    }

private:
    ros::NodeHandle nh;
    ros::Subscriber waypoint_sub;
    ros::ServiceClient camera_client;
    int last_waypoint_reached = -1;

    void waypointCallback(const mavros_msgs::WaypointReached::ConstPtr& msg) {
        int current_wp = msg->wp_seq;
        if (current_wp != last_waypoint_reached) {
            ROS_INFO("Waypoint %d reached", current_wp);
            last_waypoint_reached = current_wp;

            // Trigger camera at the 10th waypoint
            if (current_wp == 10) {
                std_srvs::Trigger srv;
                if (camera_client.call(srv)) {
                    ROS_INFO("Camera triggered successfully");
                } else {
                    ROS_ERROR("Failed to trigger camera");
                }
            }
        }
    }
};

int main(int argc, char **argv) {
    ros::init(argc, argv, "waypoint_node");
    WaypointMonitor wm;
    ros::spin();
    return 0;
}
