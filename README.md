# ROS
Install ROS1 Noetic in Ubuntu 20.04 <br>
Install MAVROS and other necessary dependencies <br>

Terminal 1 - SITL<br>
sim_vehicle.py -v ArduCopter --map --console<br>

Terminal 2 - ROS Master<br>
roscore<br>

Terminal 3 - MAVROS launch<br>
source ~/edhitha_ws/devel/setup.bash<br>
cd <workspace_name> <br>
roslaunch <package_name> apm.launch <br>

Terminal 4 - ROSNode<br>
cd <workspace_name><br>
source ~/edhitha_ws/devel/setup.bash<br>
catkin_make<br>
rosrun <package_name> <node_name>_node <br>

Terminal 5 <br>
cd <workspace_name> <br>
rostopic list<br>
rostopic echo <node_name> <br>
