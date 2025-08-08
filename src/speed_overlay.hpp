#ifndef SPEED_OVERLAY_HPP_
#define SPEED_OVERLAY_HPP_

#include <OgreColourValue.h>
#include <OgreMaterial.h>
#include <OgreTexture.h>

#include <chrono>
#include <string>

#include <geometry_msgs/msg/twist_with_covariance_stamped.hpp>

#include <QImage>
#include <QString>
#include <rviz_common/properties/color_property.hpp>
#include <rviz_common/properties/float_property.hpp>
#include <rviz_common/properties/int_property.hpp>
#include <rviz_common/ros_topic_display.hpp>

namespace misora2_operation_overlay_rviz_plugin
{

class SpeedOverlay
{
public:
  SpeedOverlay();
  void updateSpeedData(const geometry_msgs::msg::TwistWithCovarianceStamped::ConstSharedPtr & msg);
  void updateBlinkState();
  void drawSpeedOverlay(QPainter & painter, const QRectF & background_rect, const QColor & color);

private:
  int blink_alpha_;
  double vx_;
  std::string forward_icon_path_;
  std::string backward_icon_path_;
  std::chrono::steady_clock::time_point blink_start_time_;
  
};

}  // namespace misora2_operation_overlay_rviz_plugin

#endif  // SPEED_OVERLAY_HPP_
