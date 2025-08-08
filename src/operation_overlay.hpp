#ifndef OPERATION_OVERLAY_HPP_
#define OPERATION_OVERLAY_HPP_

#ifndef Q_MOC_RUN
#include <OgreColourValue.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterial.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>
#include <Overlay/OgreOverlay.h>
#include <Overlay/OgreOverlayContainer.h>
#include <Overlay/OgreOverlayElement.h>
#include <Overlay/OgreOverlayManager.h>
#include <Overlay/OgrePanelOverlayElement.h>
#include <Overlay/OgreTextAreaOverlayElement.h>

#include <memory>
#include <mutex>
#include <string>

#include <geometry_msgs/msg/twist_with_covariance_stamped.hpp>
#include "misora2_msgs/msg/operation_mode.hpp"

#include <QColor>
#include <QImage>
#include <QLabel>
#include <QString>
#include <rviz_common/display.hpp>
#include <rviz_common/properties/color_property.hpp>
#include <rviz_common/properties/int_property.hpp>
#include <rviz_common/properties/ros_topic_property.hpp>

#include "speed_overlay.hpp"
#endif

namespace misora2_operation_overlay_rviz_plugin
{

class OperationOverlay : public rviz_common::Display
{
  Q_OBJECT

public:
  OperationOverlay();
  ~OperationOverlay() override;

protected:
  void onInitialize() override;
  void update(float wall_dt, float ros_dt) override;
  void reset() override;
  void onEnable() override;
  void onDisable() override;

private Q_SLOTS:
  void updateOverlaySize();
  void updateOverlayPosition();
  void updateOverlayColor();
  void topicUpdatedOperationMode();
  void topicUpdatedSpeed();

private:
  void setupRosSubscriptions();
  void updateOperationModeData(const misora2_msgs::msg::OperationMode::ConstSharedPtr & msg);
  void updateSpeedData(
    const geometry_msgs::msg::TwistWithCovarianceStamped::ConstSharedPtr & msg);
  void drawWidget(QImage & hud);
  void drawHorizontalRoundedRectangle(QPainter & painter, const QRectF & backgroundRect);

  std::mutex mutex_;
  std::mutex property_mutex_;
  std::string name_;
  Ogre::Overlay * overlay_;
  Ogre::PanelOverlayElement * panel_;
  Ogre::MaterialPtr panel_material_;
  Ogre::TexturePtr texture_;
  QColor operation_mode_color_;
  rviz_common::properties::IntProperty * property_width_;
  rviz_common::properties::IntProperty * property_height_;
  rviz_common::properties::IntProperty * property_left_;
  rviz_common::properties::IntProperty * property_top_;
  rviz_common::properties::ColorProperty * property_background_color_;
  rviz_common::properties::ColorProperty * property_text_color_;

  std::unique_ptr<rviz_common::properties::RosTopicProperty> operation_mode_topic_property_;
  std::unique_ptr<rviz_common::properties::RosTopicProperty> speed_topic_property_;

  std::unique_ptr<SpeedOverlay> speed_overlay_;

  rclcpp::Subscription<misora2_msgs::msg::OperationMode>::SharedPtr sub_operation_mode_;
  rclcpp::Subscription<geometry_msgs::msg::TwistWithCovarianceStamped>::SharedPtr sub_twist_with_cov_;
};

}  // namespace misora2_operation_overlay_rviz_plugin

#endif  // OPERATION_OVERLAY_HPP_
