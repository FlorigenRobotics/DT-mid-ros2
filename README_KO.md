# DT-mid ROS 2 구동 패키지 (Florigen 배포판)

DT-mid 차체를 ROS 2 Humble에서 움직이는 패키지입니다. 제조사 [YUHESEN-Robot/DT-mid-ros2](https://github.com/YUHESEN-Robot/DT-mid-ros2)를 바탕으로, 표준 속도 명령 `/cmd_vel`로 바로 움직일 수 있게 하고 통신이 끊겼을 때 멈추는 기능을 더했습니다.

| 브랜치 | 내용 |
|---|---|
| `florigen` | 이 배포판. 실제로 쓰실 브랜치 |
| `main` | 제조사 원본 그대로 |

기준: 제조사 2026-08-10판(`bc8aa97`)

## 제조사 원본과 다른 점

| 항목 | 원본 | 이 배포판 |
|---|---|---|
| 움직임 명령 | 제조사 전용 메시지 `ctrl_cmd` | `/cmd_vel`(`geometry_msgs/Twist`)이 기본. `ctrl_cmd`도 골라 쓸 수 있음 |
| 명령이 끊겼을 때 | 마지막 명령을 계속 보냄 | 0.5초 동안 새 명령이 없으면 속도 0을 보냄 |
| 잘못된 값(NaN 등) | 검사 없음 | 속도 0을 보냄 |
| 속도 상한 | 없음 | `/cmd_vel`에 직진과 회전 상한을 적용 |
| CAN 전송 실패 | 처리 없음 | 마지막 명령을 지우고 오류를 남김 |
| 오도메트리 TF | 없음 | 켜고 끌 수 있음(기본 꺼짐) |

메시지 정의(`yhs_can_interfaces`)는 제조사 원본과 같습니다.

## 준비

Ubuntu 22.04, ROS 2 Humble, USB CAN 어댑터가 필요합니다. 배선과 부팅 설정은 [제조사 설명서](README.md)를 따르세요.

```bash
sudo ip link set can0 up type can bitrate 500000
```

## 빌드

```bash
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src
git clone -b florigen https://github.com/FlorigenRobotics/DT-mid-ros2.git
cd ~/ros2_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --packages-up-to yhs_can_control
source install/setup.bash
```

## 실행

```bash
ros2 launch yhs_can_control yhs_can_control.launch.py
```

제조사 전용 명령으로 움직이려면 다음과 같이 실행합니다.

```bash
ros2 launch yhs_can_control yhs_can_control.launch.py command_source:=ctrl_cmd
```

## 토픽

| 방향 | 토픽 | 형식 | 설명 |
|---|---|---|---|
| 입력 | `/cmd_vel` | `geometry_msgs/Twist` | `linear.x`(m/s), `angular.z`(rad/s). 나머지 값은 쓰지 않음 |
| 입력 | `/io_cmd` | `yhs_can_interfaces/IoCmd` | 조명, 경적 등 |
| 출력 | `/odom` | `nav_msgs/Odometry` | 바퀴 오도메트리 |
| 출력 | `/chassis_info_fb` | `yhs_can_interfaces/ChassisInfoFb` | 차체, 배터리 상태 |
| 출력 | `/odo_fb` | `yhs_can_interfaces/OdoFb` | 주행 거리 |

## 설정 (`yhs_can_control/params/cfg.yaml`)

| 이름 | 값 | 설명 |
|---|---|---|
| `can_name` | `can0` | CAN 장치 이름 |
| `command_timeout` | 0.5 | 새 명령이 이 시간(초) 동안 없으면 정지 |
| `cmd_vel_max_linear` | 1.5 | 직진 상한(m/s) |
| `cmd_vel_max_angular` | 1.0 | 회전 상한(rad/s) |
| `publish_odom_tf` | false | `odom → base_link` TF 송출. 다른 노드가 이 TF를 내면 켜지 마세요 |

값은 노드를 시작할 때만 읽습니다. 바꾼 뒤에는 노드를 다시 시작하세요.

## 안전하게 쓰기

- **처음에는 상한을 낮추세요.** 1.5 m/s는 소프트웨어 상한일 뿐, 차체나 현장에 안전한 속도라는 뜻이 아닙니다.
- 첫 시험은 바퀴를 띄운 상태에서 하고, 비상정지 버튼이 되는지 먼저 확인하세요.
- 소프트웨어 정지는 CAN이 끊기거나 전원이 꺼지면 차체에 닿지 못합니다. **비상정지를 대신하지 않습니다.**
- 장애물을 피하는 기능은 들어 있지 않습니다.
- 움직임 명령을 보내는 프로그램은 한 번에 하나만 켜세요.

자세한 동작은 [yhs_can_control/README.md](yhs_can_control/README.md)(영문)에 있습니다.

## 제조사 업데이트 받기

제조사 새 버전은 `main`에 받은 뒤 `florigen`에 합칩니다.
