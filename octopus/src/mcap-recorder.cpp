#define MCAP_IMPLEMENTATION

#include "mcap-recorder.h"

#include "utils/logging.h"

#include <chrono>
#include <mcap/writer.hpp>
#include <spdlog/fmt/chrono.h>

using namespace std::chrono_literals;

McapRecorder::McapRecorder()
{
    node_     = std::make_shared<rclcpp::Node>("recorder");
    executor_ = std::make_shared<rclcpp::executors::SingleThreadedExecutor>();
    executor_->add_node(node_);

    thread_ = std::jthread([this] { executor_->spin(); });
}

McapRecorder::~McapRecorder()
{
    executor_->cancel();
    if (thread_.joinable()) thread_.join();

    writer_->close();

    running_ = false;
}

void McapRecorder::subscribe_topics(const std::unordered_map<std::string, std::string>& topics)
{
    topics_ = topics;
}

void McapRecorder::create_channel(const std::string& topic, const std::string& type, const rclcpp::QoS& qos)
{
    mcap::SchemaId schema_id;
    if (!schemas_.contains(type)) {
        mcap::Schema schema(type, "ros2msg", get_message_definition(type));
        writer_->addSchema(schema);
        schemas_.emplace(type, schema.id);
        schema_id = schema.id;
    }
    else {
        schema_id = schemas_[type];
    }

    if (!channels_.contains(topic)) {
        mcap::Channel channel(topic, "cdr", schema_id);
        writer_->addChannel(channel);
        channels_.emplace(topic, channel.id);
    }

    create_subscription(topic, type, qos);
}

void McapRecorder::create_subscription(const std::string& topic, const std::string& type,
                                       const rclcpp::QoS& qos)
{
    if (subscriptions_.contains(topic)) {
        return;
    }

    auto subscription = node_->create_generic_subscription(
        topic, type, qos,
        [&, this](std::shared_ptr<rclcpp::SerializedMessage> message) {
            const auto timestamp = node_->get_clock()->now().nanoseconds();

            mcap::Message msg;
            msg.channelId   = channels_[topic];
            msg.logTime     = timestamp;
            msg.publishTime = timestamp;
            msg.dataSize    = message->get_rcl_serialized_message().buffer_length;
            msg.data        = reinterpret_cast<std::byte *>(message->get_rcl_serialized_message().buffer);
            if (!writer_->write(msg).ok()) {
                LOG_E("failed to write the message to the output file.");
            }
        });

    subscriptions_.insert(std::make_pair(topic, subscription));
}

int McapRecorder::record()
{
    if (running_.exchange(true)) {
        LOG_W("already in running, dismissing request.");
        return -1;
    }

    writer_ = std::make_unique<mcap::McapWriter>();

    mcap::McapWriterOptions options{ "ros2" };
    options.compression = mcap::Compression::Zstd;
    const auto filename = fmt::format("/home/s/{:%F_%T}.mcap", std::chrono::system_clock::now());
    if (!writer_->open(filename, options).ok()) {
        LOG_E("failed to open the output file: {}.", filename);
        return -1;
    }

    subscriptions_.clear();
    start_time_ = av::clock::ns();
    for (const auto& [name, type] : topics_) {
        create_channel(name, type, 10);
    }

    return 0;
}

std::chrono::nanoseconds McapRecorder::duration() const
{
    if (start_time_ == av::clock::nopts) return 0ns;

    return av::clock::ns() - start_time_;
}

std::string McapRecorder::get_message_definition(const std::string& type) const
{
    if (type == "sensor_msgs/msg/Image") {
        return R"(
            std_msgs/Header header

            uint32 height
            uint32 width

            string encoding
            uint8 is_bigendian
            uint32 step
            uint8[] data

            ================================================================================
            MSG: std_msgs/Header
            builtin_interfaces/Time stamp
            string frame_id

            ================================================================================
            MSG: builtin_interfaces/Time
            int32 sec
            uint32 nanosec
        )";
    }

    if (type == "sensor_msgs/msg/CompressedImage") {
        return R"(
            std_msgs/Header header

            string format
            uint8[] data

            ================================================================================
            MSG: std_msgs/Header
            builtin_interfaces/Time stamp
            string frame_id

            ================================================================================
            MSG: builtin_interfaces/Time
            int32 sec
            uint32 nanosec
        )";
    }

    if (type == "sensor_msgs/msg/JointState") {
        return R"(
            std_msgs/Header header

            string[] name
            float64[] position
            float64[] velocity
            float64[] effort

            ================================================================================
            MSG: std_msgs/Header
            builtin_interfaces/Time stamp
            string frame_id

            ================================================================================
            MSG: builtin_interfaces/Time
            int32 sec
            uint32 nanosec
        )";
    }

    LOG_E("unsupported type {}", type);
    return {};
}
