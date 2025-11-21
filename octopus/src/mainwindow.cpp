#include "mainwindow.h"

#include "frameless/frameless-maker.h"
#include "frameless/titlebar.h"
#include "graphics/model.h"
#include "mcap-recorder.h"
#include "media/resampler.h"
#include "pages/hand-panel.h"
#include "pages/image-widget.h"
#include "pages/joint-state-panel.h"
#include "pages/op-panel.h"
#include "pages/settings-dialog.h"
#include "pages/topics-widget.h"
#include "scanner.h"
#include "utils/colormap.h"
#include "utils/config.h"
#include "utils/logging.h"

#include <memory>
#include <QCheckBox>
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QIcon>
#include <QLayout>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/joint_state.hpp>

static AVPixelFormat to_ffmpeg_pixfmt(const std::string& encoding)
{
    if (encoding == "mono8") {
        return AV_PIX_FMT_GRAY8;
    }
    if (encoding == "mono16" || encoding == "16UC1") {
        return AV_PIX_FMT_GRAY16;
    }
    if (encoding == "rgb8") {
        return AV_PIX_FMT_RGB24;
    }
    if (encoding == "bgr8") {
        return AV_PIX_FMT_BGR24;
    }
    if (encoding == "rgba8") {
        return AV_PIX_FMT_RGBA;
    }
    if (encoding == "bgra8") {
        return AV_PIX_FMT_BGRA;
    }

    LOG_E("unsupported ros2 image encoding: {}", encoding);
    return AV_PIX_FMT_RGB24;
}

static av::frame to_ffmpeg_frame(const sensor_msgs::msg::Image& img)
{
    av::frame frame{};
    frame->width  = img.width;
    frame->height = img.height;
    frame->format = to_ffmpeg_pixfmt(img.encoding);
    av_frame_get_buffer(frame.get(), 0);

    for (uint32_t i = 0; i < img.height; ++i) {
        std::memcpy(frame->data[0] + i * frame->linesize[0], img.data.data() + i * img.step,
                    frame->linesize[0]);
    }
    return frame;
}

MainWindow::MainWindow(QWidget *parent, const Qt::WindowFlags flags)
    : QMainWindow(parent, flags)
{
    setWindowFlags(windowFlags() & ~Qt::WindowFullscreenButtonHint);
    setAttribute(Qt::WA_DeleteOnClose);

    titlebar_ = new TitleBar(this);
    new FramelessMaker(titlebar_, this);

    setContentsMargins({});

    setWindowTitle(tr(""));
    titlebar_->setIcon(QIcon{ ":/icons/embosenx-light" });

    // dock widgets
    topics_panel_ = new TopicsDockWidget(tr("Topics"));
    op_panel_     = new OpDockWidget(tr("Operation"));
    topics_panel_->setVisible(false);

    addDockWidget(Qt::LeftDockWidgetArea, topics_panel_);
    addDockWidget(Qt::RightDockWidgetArea, op_panel_);

    //
    t_rgb_panel_       = new ImageDockWidget(tr("Top Camera"));
    r_rgb_panel_       = new ImageDockWidget(tr("Right Camera"));
    l_rgb_panel_       = new ImageDockWidget(tr("Left Camera"));
    r_hand_panel_      = new HandDockWidget(tr("Right Hand"), "R");
    l_hand_panel_      = new HandDockWidget(tr("Left Hand"), "L");
    joint_state_panel_ = new JointStateDockWidget(tr("Joint States"));

    addDockWidget(Qt::LeftDockWidgetArea, l_hand_panel_, Qt::Horizontal);
    splitDockWidget(l_hand_panel_, l_rgb_panel_, Qt::Vertical);
    addDockWidget(Qt::LeftDockWidgetArea, r_hand_panel_, Qt::Horizontal);
    splitDockWidget(r_hand_panel_, r_rgb_panel_, Qt::Vertical);
    addDockWidget(Qt::LeftDockWidgetArea, t_rgb_panel_, Qt::Horizontal);
    splitDockWidget(t_rgb_panel_, joint_state_panel_, Qt::Vertical);

    setDockNestingEnabled(true);

    // titlebar
    initTitlebar();

    // context menu
    initContextMenu();

    resize(1280, 960);

    //
    sub_node_     = std::make_shared<rclcpp::Node>("octopus");
    sub_executor_ = std::make_shared<rclcpp::executors::SingleThreadedExecutor>();
    sub_executor_->add_node(sub_node_);
    sub_thread_ = std::jthread([this] { sub_executor_->spin(); });

    subscribeTopics();
}

MainWindow::~MainWindow()
{
    if (sub_executor_) sub_executor_->cancel();
    if (sub_thread_.joinable()) sub_thread_.join();
}

void MainWindow::contextMenuEvent(QContextMenuEvent *event) { context_menu_->exec(event->globalPos()); }

void MainWindow::initTitlebar()
{
    layout_ = new QCheckBox();
    layout_->setObjectName("layout-btn");
    layout_->setToolTip(tr("Layout"));
    layout_->setCheckable(false);
    layout_->setContextMenuPolicy(Qt::PreventContextMenu);

    // menu
    {
        layout_menu_ = new Menu(this);

        {
            const auto visible = layout_menu_->addAction(tr("Topics Panel"));
            visible->setCheckable(true);
            visible->setChecked(config::layout::visibility::topics_panel);
            topics_panel_->setVisible(config::layout::visibility::topics_panel);
            connect(visible, &QAction::triggered, topics_panel_, &DockWidget::setAlive);
            connect(topics_panel_, &DockWidget::aliveChanged, visible, &QAction::setChecked);
            connect(topics_panel_, &DockWidget::aliveChanged,
                    [](auto&& v) { config::layout::visibility::topics_panel = v; });
        }
    }

    // settings button
    settings_ = new QCheckBox();
    settings_->setObjectName("settings-btn");
    settings_->setToolTip(tr("Settings"));
    settings_->setCheckable(false);
    settings_->setContextMenuPolicy(Qt::PreventContextMenu);

    // title bar
    // titlebar_->addWidget(add_panel_, 0, Qt::AlignRight | Qt::AlignVCenter);
    titlebar_->addWidget(layout_, 0, Qt::AlignRight | Qt::AlignVCenter);
    titlebar_->addWidget(settings_, 0, Qt::AlignRight | Qt::AlignVCenter);
    setMenuWidget(titlebar_);

    connect(settings_, &QCheckBox::clicked, [] {
        SettingsDialog dialog{};
        dialog.exec();
    });

    connect(layout_, &QCheckBox::clicked,
            [this] { layout_menu_->exec(mapToGlobal(layout_->geometry().bottomLeft()) + QPoint{ 0, 5 }); });
    connect(topics_panel_, &TopicsDockWidget::refresh,
            [this] { topics_panel_->update(sub_node_->get_topic_names_and_types()); });
}

void MainWindow::initContextMenu()
{
    context_menu_ = new Menu(this);
    //
    // context_menu_->addAction(open_action_);
    // context_menu_->addAction(disconnect_action_);
    //
    // context_menu_->addSeparator();
    //
    // context_menu_->addAction(pause_action_);
}

void MainWindow::subscribeTopics()
{
    const auto rs1 = sub_node_->create_subscription<sensor_msgs::msg::Image>(
        "/realsense/right_hand/color/image_raw", 10, [&, this](const sensor_msgs::msg::Image& img) {
            static auto resampler = std::make_shared<Resampler>(av::vformat_t{
                .width   = static_cast<int>(img.width),
                .height  = static_cast<int>(img.height),
                .pix_fmt = AV_PIX_FMT_BGRA,
            });

            r_rgb_panel_->preset(resampler->scale(to_ffmpeg_frame(img)));
        });
    subscriptions_["/realsense/right_hand/color/image_raw"] = rs1;

    const auto rs2 = sub_node_->create_subscription<sensor_msgs::msg::Image>(
        "/realsense/left_hand/color/image_raw", 10, [&, this](const sensor_msgs::msg::Image& img) {
            static auto resampler = std::make_shared<Resampler>(av::vformat_t{
                .width   = static_cast<int>(img.width),
                .height  = static_cast<int>(img.height),
                .pix_fmt = AV_PIX_FMT_BGRA,
            });

            l_rgb_panel_->preset(resampler->scale(to_ffmpeg_frame(img)));
        });
    subscriptions_["/realsense/left_hand/color/image_raw"] = rs2;

    const auto rs3 = sub_node_->create_subscription<sensor_msgs::msg::Image>(
        "/realsense/top/color/image_raw", 10, [&, this](const sensor_msgs::msg::Image& img) {
            static auto resampler = std::make_shared<Resampler>(av::vformat_t{
                .width   = static_cast<int>(img.width),
                .height  = static_cast<int>(img.height),
                .pix_fmt = AV_PIX_FMT_BGRA,
            });

            t_rgb_panel_->preset(resampler->scale(to_ffmpeg_frame(img)));
        });
    subscriptions_["/realsense/top/color/image_raw"] = rs3;

#define SUB_TACTILE(HAND, TOPIC, TYPE, QOS, ID, PANEL)                                                     \
    const auto HAND##_##TOPIC = sub_node_->create_subscription<TYPE>(                                      \
        fmt::format("/inspire/{}_hand/{}", #HAND, #TOPIC), QOS, [&, this](const TYPE& img) {               \
            av::frame frame{};                                                                             \
            frame->width  = img.width;                                                                     \
            frame->height = img.height;                                                                    \
            frame->format = AV_PIX_FMT_GRAY8;                                                              \
            av_frame_get_buffer(frame.get(), 0);                                                           \
                                                                                                           \
            for (int i = 0; i < frame->height; ++i) {                                                      \
                auto ptr = reinterpret_cast<const uint16_t *>(img.data.data() + i * img.step);             \
                for (int j = 0; j < frame->width; ++j) {                                                   \
                    frame->data[0][i * frame->linesize[0] + j] =                                           \
                        static_cast<uint8_t>(std::clamp<int>(ptr[j] / 8, 0, 255));                         \
                }                                                                                          \
            }                                                                                              \
            (PANEL)->preset(ID, frame);                                                                    \
        });                                                                                                \
    subscriptions_[fmt::format("/inspire/{}_hand/{}", #HAND, #TOPIC)] = HAND##_##TOPIC;

    SUB_TACTILE(right, tactile_12, sensor_msgs::msg::Image, 10, 0x12, r_hand_panel_);
    SUB_TACTILE(right, tactile_13, sensor_msgs::msg::Image, 10, 0x13, r_hand_panel_);

    SUB_TACTILE(right, tactile_22, sensor_msgs::msg::Image, 10, 0x22, r_hand_panel_);
    SUB_TACTILE(right, tactile_23, sensor_msgs::msg::Image, 10, 0x23, r_hand_panel_);

    SUB_TACTILE(right, tactile_32, sensor_msgs::msg::Image, 10, 0x32, r_hand_panel_);
    SUB_TACTILE(right, tactile_33, sensor_msgs::msg::Image, 10, 0x33, r_hand_panel_);

    SUB_TACTILE(right, tactile_42, sensor_msgs::msg::Image, 10, 0x42, r_hand_panel_);
    SUB_TACTILE(right, tactile_43, sensor_msgs::msg::Image, 10, 0x43, r_hand_panel_);

    SUB_TACTILE(right, tactile_52, sensor_msgs::msg::Image, 10, 0x52, r_hand_panel_);
    SUB_TACTILE(right, tactile_54, sensor_msgs::msg::Image, 10, 0x54, r_hand_panel_);

    SUB_TACTILE(right, tactile_61, sensor_msgs::msg::Image, 10, 0x61, r_hand_panel_);

    SUB_TACTILE(left, tactile_12, sensor_msgs::msg::Image, 10, 0x12, l_hand_panel_);
    SUB_TACTILE(left, tactile_13, sensor_msgs::msg::Image, 10, 0x13, l_hand_panel_);

    SUB_TACTILE(left, tactile_22, sensor_msgs::msg::Image, 10, 0x22, l_hand_panel_);
    SUB_TACTILE(left, tactile_23, sensor_msgs::msg::Image, 10, 0x23, l_hand_panel_);

    SUB_TACTILE(left, tactile_32, sensor_msgs::msg::Image, 10, 0x32, l_hand_panel_);
    SUB_TACTILE(left, tactile_33, sensor_msgs::msg::Image, 10, 0x33, l_hand_panel_);

    SUB_TACTILE(left, tactile_42, sensor_msgs::msg::Image, 10, 0x42, l_hand_panel_);
    SUB_TACTILE(left, tactile_43, sensor_msgs::msg::Image, 10, 0x43, l_hand_panel_);

    SUB_TACTILE(left, tactile_52, sensor_msgs::msg::Image, 10, 0x52, l_hand_panel_);
    SUB_TACTILE(left, tactile_54, sensor_msgs::msg::Image, 10, 0x54, l_hand_panel_);

    SUB_TACTILE(left, tactile_61, sensor_msgs::msg::Image, 10, 0x61, l_hand_panel_);

    const auto ljs = sub_node_->create_subscription<sensor_msgs::msg::JointState>(
        "/inspire/left_hand/joint_states", 10,
        [&, this](const sensor_msgs::msg::JointState& msg) { joint_state_panel_->preset(msg); });
    subscriptions_["/inspire/left_hand/joint_states"] = ljs;

    const auto rjs = sub_node_->create_subscription<sensor_msgs::msg::JointState>(
        "/inspire/right_hand/joint_states", 10,
        [&, this](const sensor_msgs::msg::JointState& msg) { joint_state_panel_->preset(msg); });
    subscriptions_["/inspire/right_hand/joint_states"] = rjs;
}
