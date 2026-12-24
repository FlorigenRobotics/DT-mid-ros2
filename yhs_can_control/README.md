# Motion command input

The node accepts exactly one selected motion input. The launch argument
`command_source` defaults to `cmd_vel`, using Nav2's
`geometry_msgs/msg/Twist` output. To use the existing `ctrl_cmd` input instead,
start it with:

```sh
ros2 launch yhs_can_control yhs_can_control.launch.py command_source:=ctrl_cmd
```

When the node is run directly without the launch file, its `command_source`
parameter defaults to `ctrl_cmd`.

In `cmd_vel` mode the node subscribes to `cmd_vel`, does not subscribe to
`ctrl_cmd`, and ignores front/rear free-wheel control commands. In `ctrl_cmd`
mode it retains the existing `ctrl_cmd` and free-wheel inputs; it does not
subscribe to `cmd_vel`. Topic names are relative and can be remapped. The
source is fixed at startup. Only one motion-command node should control a CAN
interface at a time; this selection cannot prevent another process or device
from sending CAN commands.

`linear.x` is m/s. `angular.z` is rad/s and is converted to degrees/s for
`CtrlCmd`. Both signs are preserved, and zero linear velocity with nonzero
angular velocity requests rotation. DT-mid's supplied ROS driver manual
(section 4.1) specifies gear 3 for four-wheel differential kinematic control,
gear 1 for park, and degrees/s for the angular command. This model-specific
manual matches the message fields; the repository's general README describes
a different set of control fields and gear values. Other Twist components
are unused.

With the supplied `params/cfg.yaml` the symmetric limits are 1.5 m/s and 1.0 rad/s
(0.2 m/s and 1.0 rad/s when the node runs without that file). They are planner
settings, not measured hardware capabilities. Review
and set `cmd_vel_max_linear` and `cmd_vel_max_angular` in `params/cfg.yaml`
for the actual chassis before use. Commands are clamped. These parameters,
`command_timeout`, and `command_source` are read-only after node startup.
The upper parameter bounds only protect CAN integer encoding; they are not
physical speed limits. `/ctrl_cmd` retains its original units and is checked
for finite, representable values but is not clamped to the cmd_vel limits.

Before the first valid command the node sends park with zero speeds. For either
selected source, after `command_timeout` seconds (default 0.5, steady clock),
or after a non-finite or unrepresentable command, it repeatedly sends zero
linear and angular speed in kinematic mode. A fresh valid command is required
to move again. A failed motion-frame write also clears the last command.
On normal shutdown the node makes one best-effort zero-speed transmission.
Zero-speed frames cannot be guaranteed to reach or stop the chassis during CAN
failure, process termination, or power loss. Verify the chassis controller's
independent watchdog and emergency stop before use. Free-wheel commands in
`ctrl_cmd` mode use their existing separate path and are not covered by this
motion-input watchdog.

Build only this package in the normal workspace, then source the new install:

```sh
cd ~/ros2_ws
source install/setup.bash
colcon build --packages-select yhs_can_control
source install/setup.bash
```

Before testing real motion, secure the vehicle with its wheels raised and
verify emergency stop and the controller watchdog. Check topic types and
selection with `ros2 topic info /cmd_vel` and `ros2 topic info /ctrl_cmd`.
Confirm low-speed forward/reverse and both rotation directions, then stop the
publisher and verify the zero-speed CAN frame and actual chassis response.

## Odometry TF

`params/cfg.yaml` controls the startup-only odometry parameters:

```yaml
publish_odom_tf: false
odom_frame_id: "odom"
base_frame_id: "base_link"
```

The node always publishes `odom`. When `publish_odom_tf` is true it also
broadcasts the transform from `odom_frame_id` to `base_frame_id`, using the
same timestamp, position, and orientation as each odometry message. It does
not publish `map -> odom`. These parameters are read-only after startup.

To enable it with the supplied launch file, set `publish_odom_tf: true` in
`params/cfg.yaml` and rebuild, or copy that file, edit the copy and pass it
without changing the installed default:

```sh
ros2 launch yhs_can_control yhs_can_control.launch.py params_file:=/absolute/path/to/cfg.yaml
```

For direct execution, parameters can instead be supplied on the command line:

```sh
ros2 run yhs_can_control yhs_can_control_node --ros-args \
  --params-file /absolute/path/to/cfg.yaml -p publish_odom_tf:=true
```

After sourcing the rebuilt workspace and restarting the node, check the
odometry and transform (use the configured frame names if different):

```sh
ros2 topic echo /odom
ros2 run tf2_ros tf2_echo odom base_link
ros2 topic info /tf --verbose
ros2 run tf2_tools view_frames
```

Odometry and TF are produced when valid chassis feedback arrives; without CAN
feedback there may be no transform to echo. Inspect the TF publishers and the
generated frame graph, then verify their configurations: `odom -> base_link`
must have exactly one publisher. Leave this parameter false when an EKF,
FAST-LIO, or another node already publishes that transform. The `/tf` publisher
list alone does not identify which frame each publisher provides. SLAM or AMCL
may separately publish `map -> odom`; configure only one source for that edge.
