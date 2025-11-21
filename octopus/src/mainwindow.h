#ifndef SCANNER_MAINWINDOW_H
#define SCANNER_MAINWINDOW_H

#include "widgets/menu.h"

#include <mcap/writer.hpp>
#include <QMainWindow>
#include <QPointer>
#include <rclcpp/executors/single_threaded_executor.hpp>
#include <rclcpp/node.hpp>
#include <thread>

class McapRecorder;
class JointStateDockWidget;
class HandDockWidget;
class OpDockWidget;
class TopicsDockWidget;
class ImageDockWidget;
class QLabel;
class QSpinBox;
class QCheckBox;
class TitleBar;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());

    ~MainWindow() override;

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void initTitlebar();
    void initContextMenu();

    void subscribeTopics();

private:
    // titlebar
    QPointer<TitleBar>  titlebar_{};
    QPointer<QCheckBox> settings_{};
    QPointer<QCheckBox> layout_{};
    // QPointer<QCheckBox> add_panel_{};

    //
    QPointer<Menu> context_menu_{};
    QPointer<Menu> layout_menu_{};
    QPointer<Menu> add_panel_menu_{};

    QPointer<ImageDockWidget>      t_rgb_panel_{}; // top camera
    QPointer<ImageDockWidget>      r_rgb_panel_{}; // right hand camera
    QPointer<ImageDockWidget>      l_rgb_panel_{}; // left hand camera
    QPointer<HandDockWidget>       r_hand_panel_{};
    QPointer<HandDockWidget>       l_hand_panel_{};
    QPointer<JointStateDockWidget> joint_state_panel_{};

    // dock weights
    QPointer<TopicsDockWidget> topics_panel_{};
    QPointer<OpDockWidget>     op_panel_{};

    // display
    std::shared_ptr<rclcpp::Node>                                              sub_node_{};
    std::shared_ptr<rclcpp::executors::SingleThreadedExecutor>                 sub_executor_{};
    std::jthread                                                               sub_thread_{};
    std::unordered_map<std::string, std::shared_ptr<rclcpp::SubscriptionBase>> subscriptions_{};
};

#endif //! SCANNER_MAINWINDOW_H