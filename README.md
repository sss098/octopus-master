<p align="center">
    <img src="octopus.png"  height="480">
</p>

<h1 align="center"> Octopus - EmbosenX 数据采集系统</h1>

<p>
    <p align="center">
         多模态数据采集系统
    </p>
</p>

## Topics

- `/realsense/left_hand/color/image_raw`: 左手相机 - 彩色
- `/realsense/right_hand/color/image_raw`: 右手相机 - 彩色
- `/realsense/top/color/image_raw`: 主相机 - 彩色
- `/realsense/left_hand/depth/image_rect_raw`: 左手相机 - 深度
- `/realsense/right_hand/depth/image_rect_raw`: 右手相机 - 深度
- `/realsense/top/depth/image_rect_raw`: 主相机 - 深度
- `/inspire/left_hand/tactile_12`: 因时四代手 - 指尖触觉
- `/inspire/left_hand/tactile_13`: 因时四代手 - 指腹触觉
- `/inspire/left_hand/tactile_22`: 因时四代手 - 指尖触觉
- `/inspire/left_hand/tactile_23`: 因时四代手 - 指腹触觉
- `/inspire/left_hand/tactile_32`: 因时四代手 - 指尖触觉
- `/inspire/left_hand/tactile_33`: 因时四代手 - 指腹触觉
- `/inspire/left_hand/tactile_42`: 因时四代手 - 指尖触觉
- `/inspire/left_hand/tactile_43`: 因时四代手 - 指腹触觉
- `/inspire/left_hand/tactile_52`: 因时四代手 - 指尖触觉
- `/inspire/left_hand/tactile_54`: 因时四代手 - 指腹触觉
- `/inspire/left_hand/tactile_61`: 因时四代手 - 掌心触觉
- `/inspire/right_hand/tactile_12`: 因时四代手 - 指尖触觉
- `/inspire/right_hand/tactile_13`: 因时四代手 - 指腹触觉
- `/inspire/right_hand/tactile_22`: 因时四代手 - 指尖触觉
- `/inspire/right_hand/tactile_23`: 因时四代手 - 指腹触觉
- `/inspire/right_hand/tactile_32`: 因时四代手 - 指尖触觉
- `/inspire/right_hand/tactile_33`: 因时四代手 - 指腹触觉
- `/inspire/right_hand/tactile_42`: 因时四代手 - 指尖触觉
- `/inspire/right_hand/tactile_43`: 因时四代手 - 指腹触觉
- `/inspire/right_hand/tactile_52`: 因时四代手 - 指尖触觉
- `/inspire/right_hand/tactile_54`: 因时四代手 - 指腹触觉
- `/inspire/right_hand/tactile_61`: 因时四代手 - 掌心触觉
- `/joint_states`: 手 + 机械臂关节状态

## Realsense cameras

### Check Serial Number

```bash
rs-enumerate-devices | grep Serial
```

### Start multiple cameras

```bash
ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=left_hand serial_no:=_348522073348
```

## Dependencies

### Qt 6.8+

Downlaod Qt `.run` installer from [Qt Download](https://download.qt.io/archive/online_installers/4.10/)

```bash
./qt-online-installer-linux-x64-4.10.0.run
```

### FFmpeg 8.0

```bash
sudo add-apt-repository ppa:ubuntuhandbook1/ffmpeg8
sudo apt install ffmpeg
```

`3. source install/setup.bash
    4. 运行：./install/octopus/lib/octopus/octopus
    5. cd /home/s/octopus-master/octopus-master/octopus
    6. source /opt/ros/humble/setup.bash
    7. 运行：./build/bin/octopus
    8. ros2 run octopus octopus`

ros2 launch realsense2_camera rs_launch.py   camera_namespace:=realsense   camera_name:=left_hand   serial_no:=_405622074264 & ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=right_hand serial_no:=_348522073348 & ros2 launch realsense2_camera rs_launch.py camera_namespace:=realsense camera_name:=top serial_no:=_233522072433



已为你添加一键启动脚本 start_all.sh（所在目录：/home/s/octopus-master/octopus-
  master）。

  使用方法：

  1. cd /home/s/octopus-master/octopus-master
  2. 直接运行：./start_all.sh
      - 会按顺序启动：Realsense 相机（3 个 launch）、延时 3 秒、遥操作节点、延时
        5 秒、再启动 Octopus 上位机。
      - 运行期间按 Ctrl+C 会自动清理脚本中拉起的进程。

  备注：

  - 脚本默认工作空间路径：/home/s/realsense_ws、/home/s/ros2_ws、/home/s/
    octopus-master/octopus-master/octopus，需要这些路径存在且已完成编译。
  - Octopus 生成的数据（mcap 录制文件）仍按代码写入 /home/ffiirree/*.mcap。如果
    要改路径需要改 src/mcap-recorder.cpp 中的文件名格式。
