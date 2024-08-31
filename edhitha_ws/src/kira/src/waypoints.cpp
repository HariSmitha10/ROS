#include <ros/ros.h>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctime>
#include <mavros_msgs/WaypointReached.h>
#include <mavros_msgs/WaypointList.h>
#include <sensor_msgs/NavSatFix.h>
#include <cmath>

bool createDirectory(const std::string& directory) {
    struct stat info;
    if (stat(directory.c_str(), &info) != 0) {
        // Directory does not exist, attempt to create it
        if (mkdir(directory.c_str(), 0777) != 0) {
            std::cerr << "Error: Could not create directory " << directory << std::endl;
            return false;
        }
    } else if (!(info.st_mode & S_IFDIR)) {
        // Not a directory
        std::cerr << "Error: " << directory << " exists but is not a directory." << std::endl;
        return false;
    }
    return true;
}

std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d_%H-%M-%S");
    return ss.str();
}

class WaypointMonitor {
public:
    WaypointMonitor() : output_path("/home/hari/edhitha_ws/src/kira/src/output_images") {
        // Subscribing to necessary topics
        waypoint_sub = nh.subscribe("/mavros/mission/reached", 10, &WaypointMonitor::waypointCallback, this);
        gps_sub = nh.subscribe("/mavros/global_position/global", 10, &WaypointMonitor::gpsCallback, this);
        waypoint_list_sub = nh.subscribe("/mavros/mission/waypoints", 10, &WaypointMonitor::waypointListCallback, this);

        // Check if the directory exists, if not, create it
        if (!createDirectory(output_path)) {
            ROS_ERROR("Failed to create or access directory: %s", output_path.c_str());
            ros::shutdown();
        }

        // Open the default camera
        if (!cap.open(0)) {
            ROS_ERROR("Could not open the camera.");
            ros::shutdown();
        }
    }

    ~WaypointMonitor() {
        // Release the camera
        cap.release();
    }

private:
    ros::NodeHandle nh;
    ros::Subscriber waypoint_sub;
    ros::Subscriber gps_sub;
    ros::Subscriber waypoint_list_sub;

    sensor_msgs::NavSatFix current_position; // Holds the current GPS position of the drone
    std::vector<mavros_msgs::Waypoint> waypoints; // Stores the waypoints in the mission
    bool mission_received = false;
    int last_waypoint_reached = -1;
    bool capturing_images = false; // Flag to indicate whether images are being captured
    cv::VideoCapture cap; // OpenCV video capture object

    std::string output_path; // Full path to the output_images directory

    // Callback for when a waypoint is reached
    void waypointCallback(const mavros_msgs::WaypointReached::ConstPtr& msg) {
        int current_wp = msg->wp_seq;
        if (current_wp != last_waypoint_reached) {
            ROS_INFO("Waypoint %d reached", current_wp);
            last_waypoint_reached = current_wp;

            // Stop capturing images when the 15th waypoint is reached
            if (current_wp == 15 && capturing_images) {
                ROS_INFO("15th waypoint reached. Stopping image capture.");
                capturing_images = false;
            }
        }
    }

    // Callback for receiving GPS data
    void gpsCallback(const sensor_msgs::NavSatFix::ConstPtr& msg) {
        current_position = *msg;

        // Continuously check distance to the 11th waypoint
        if (mission_received && waypoints.size() >= 11) {
            mavros_msgs::Waypoint waypoint_11 = waypoints[10];
            double waypoint_lat = waypoint_11.x_lat;
            double waypoint_lon = waypoint_11.y_long;

            // Calculate distance between the current position and the 11th waypoint
            double distance = haversine(current_position.latitude, current_position.longitude, waypoint_lat, waypoint_lon);
            ROS_INFO("Distance to 11th waypoint: %f meters", distance);

            // Trigger the image capture if the distance is less than 2 meters
            if (distance < 2.0) {
                if (!capturing_images) {
                    ROS_INFO("Distance to 11th waypoint is less than 2 meters. Starting image capture.");
                    capturing_images = true;
                    std::thread(&WaypointMonitor::captureImages, this).detach(); // Start capturing images in a separate thread
                }
            } else {
                if (capturing_images) {
                    ROS_INFO("Distance to 11th waypoint is greater than 2 meters. Stopping image capture.");
                    capturing_images = false;
                }
            }
        }
    }

    // Callback for receiving the list of waypoints
    void waypointListCallback(const mavros_msgs::WaypointList::ConstPtr& msg) {
        waypoints = msg->waypoints;
        mission_received = true;
        ROS_INFO("Waypoint list received. Total waypoints: %lu", waypoints.size());
    }

    // Function to calculate the great-circle distance between two points on the Earth's surface
    double haversine(double lat1, double lon1, double lat2, double lon2) {
        double R = 6371000; // Radius of Earth in meters
        double dLat = (lat2 - lat1) * M_PI / 180.0;
        double dLon = (lon2 - lon1) * M_PI / 180.0;
        lat1 = lat1 * M_PI / 180.0;
        lat2 = lat2 * M_PI / 180.0;

        double a = sin(dLat / 2) * sin(dLat / 2) +
                   sin(dLon / 2) * sin(dLon / 2) * cos(lat1) * cos(lat2);
        double c = 2 * atan2(sqrt(a), sqrt(1 - a));
        double distance = R * c;

        return distance;
    }

    // Function to capture images at 1Hz
    void captureImages() {
        ros::Rate loop_rate(1);  // 1Hz

        while (ros::ok() && capturing_images) {
            cv::Mat frame;
            cap >> frame;  // Capture the image

            // Check if frame is empty
            if (frame.empty()) {
                ROS_ERROR("Could not capture an image.");
                break;
            }

            // Generate filename with timestamp
            std::string filename = output_path + "/image_" + getCurrentTimestamp() + ".jpg";

            // Save the captured image
            if (!cv::imwrite(filename, frame)) {
                ROS_ERROR("Could not save the image to %s", filename.c_str());
                break;
            }

            ROS_INFO("Image captured and saved to %s", filename.c_str());

            loop_rate.sleep();  // Wait for the next iteration
        }
    }
};

int main(int argc, char **argv) {
    ros::init(argc, argv, "camtrig_node");
    WaypointMonitor wm;
    ros::spin();
    return 0;
}
