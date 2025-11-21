#include "op-panel.h"

#include "mcap-recorder.h"

#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <spdlog/fmt/chrono.h>

OpDockWidget::OpDockWidget(const QString& title, QWidget *parent, const Qt::WindowFlags flags)
    : DockWidget(title, parent, flags)
{
    setMaximumWidth(360);

    time_label_ = new QLabel("00:00", this);
    time_label_->setAlignment(Qt::AlignCenter);
    time_label_->setMargin(20);
    time_label_->setObjectName("time-label");
    layout_->addWidget(time_label_);

    list_ = new QListWidget();
    layout_->addWidget(list_);

    layout_->addStretch(1);

    auto hbox = new QHBoxLayout();
    hbox->setContentsMargins({ 20, 20, 20, 20 });
    hbox->setSpacing(20);
    layout_->addLayout(hbox);

    const auto cancel_button  = new QPushButton(tr("Cancel"));
    const auto control_button = new QPushButton(tr("Start"));
    control_button->setCheckable(true);
    hbox->addWidget(cancel_button);
    hbox->addWidget(control_button);

    // timer
    timer_ = new QTimer(this);
    timer_->start(500);

    connect(timer_, &QTimer::timeout, this, [this] {
        if (recorder_ && recorder_->running()) {
            time_label_->setText(fmt::format("{:%M:%S}", std::chrono::duration_cast<std::chrono::seconds>(
                                                             recorder_->duration()))
                                     .c_str());
        }
    });
    connect(control_button, &QPushButton::clicked, [=, this](const bool checked) {
        checked ? start() : stop();
        control_button->setText(checked ? tr("Stop") : tr("Start"));
    });
}

void OpDockWidget::start()
{
    recorder_ = std::make_shared<McapRecorder>();
    recorder_->subscribe_topics({
        // right hand camera
        { "/realsense/right_hand/color/image_raw", "sensor_msgs/msg/Image" },
        { "/realsense/right_hand/depth/image_rect_raw", "sensor_msgs/msg/Image" },
        // left hand camera
        { "/realsense/left_hand/color/image_raw", "sensor_msgs/msg/Image" },
        { "/realsense/left_hand/depth/image_rect_raw", "sensor_msgs/msg/Image" },
        // top camera
        { "/realsense/top/color/image_raw", "sensor_msgs/msg/Image" },
        { "/realsense/top/depth/image_rect_raw", "sensor_msgs/msg/Image" },
        // left hand tactile
        { "/inspire/left_hand/tactile_12", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_13", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_22", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_23", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_32", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_33", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_42", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_43", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_52", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_54", "sensor_msgs/msg/Image" },
        { "/inspire/left_hand/tactile_61", "sensor_msgs/msg/Image" },
        // right hand tactile
        { "/inspire/right_hand/tactile_12", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_13", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_22", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_23", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_32", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_33", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_42", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_43", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_52", "sensor_msgs/msg/Image" },
        { "/inspire/right_hand/tactile_54", "sensor_msgs/msg/Image" },
        // joint states
        { "/inspire/right_hand/joint_states", "sensor_msgs/msg/JointState" },
        { "/inspire/right_hand/joint_states", "sensor_msgs/msg/JointState" },
    });
    recorder_->record();
}

void OpDockWidget::stop() { recorder_.reset(); }