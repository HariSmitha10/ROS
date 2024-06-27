# ROS
Install ROS1 Noetic in Ubuntu 20.04
Install MAVROS and other necessary dependencies

Terminal 1 - SITL
sim_vehicle.py -v ArduCopter --map --console

Terminal 2 - ROS Master
roscore

Terminal 3 - MAVROS launch
source ~/edhitha_ws/devel/setup.bash
cd <workspace_name>
roslaunch <package_name> apm.launch

Terminal 4 - ROSNode
cd <workspace_name>
source ~/edhitha_ws/devel/setup.bash
catkin_make
rosrun <package_name> <node_name>_node

Terminal 5 
cd <workspace_name>
rostopic list
rostopic echo <node_name>
