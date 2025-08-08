#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>
#include <Overlay/OgreOverlay.h>
#include <Overlay/OgreOverlayContainer.h>
#include <Overlay/OgreOverlayElement.h>
#include <Overlay/OgreOverlayManager.h>
#include <Overlay/OgrePanelOverlayElement.h>

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>
#include <QVBoxLayout>
#include <QWidget>
#include <rviz_common/display_context.hpp>
#include <rviz_common/logging.hpp>
#include <rviz_common/properties/int_property.hpp>
#include <rviz_rendering/render_system.hpp>

#include "operation_overlay.hpp"

namespace misora2_operation_overlay_rviz_plugin
{

OperationOverlay::OperationOverlay()
: operation_mode_color_(QColor(176, 176, 176))
{
  property_width_ = new rviz_common::properties::IntProperty(
    "Width", 140, "Width of the overlay", this, SLOT(updateOverlaySize()));
  property_height_ = new rviz_common::properties::IntProperty(
    "Height", 140, "Height of the overlay", this, SLOT(updateOverlaySize()));
  property_left_ = new rviz_common::properties::IntProperty(
    "Left", 0, "Left position of the overlay", this, SLOT(updateOverlayPosition()));
  property_top_ = new rviz_common::properties::IntProperty(
    "Top", 20, "Top position of the overlay", this, SLOT(updateOverlayPosition()));
  property_background_color_ = new rviz_common::properties::ColorProperty(
    "Background Color", QColor(237, 238, 243), "Background color of the operation overlay", this,
    SLOT(updateOverlayColor()));
  property_text_color_ = new rviz_common::properties::ColorProperty(
    "Text Color", QColor(18, 17, 12), "Text color of the operation overlay", this,
    SLOT(updateOverlayColor()));

  speed_overlay_ = std::make_unique<SpeedOverlay>();
}

void OperationOverlay::onInitialize()
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  rviz_common::Display::onInitialize();
  rviz_rendering::RenderSystem::get()->prepareOverlays(scene_manager_);

  name_ = "Operation";
  Ogre::OverlayManager * overlay_manager = Ogre::OverlayManager::getSingletonPtr();
  overlay_ = overlay_manager->create(name_);

  panel_ = static_cast<Ogre::PanelOverlayElement *>(
    overlay_manager->createOverlayElement("Panel", name_ + "Panel"));
  panel_->setMetricsMode(Ogre::GMM_PIXELS);

  panel_material_ = Ogre::MaterialManager::getSingleton().create(
    name_ + "Material", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
  panel_->setMaterialName(panel_material_->getName());
  overlay_->add2D(panel_);

  if (!overlay_->isVisible()) {
    overlay_->show();
  }
  updateOverlaySize();
  updateOverlayPosition();

  auto rviz_ros_node = context_->getRosNodeAbstraction();

  operation_mode_topic_property_ = std::make_unique<rviz_common::properties::RosTopicProperty>(
    "Operation Mode Topic", "/operation_mode", "misora2_msgs/msg/OperationMode",
    "Topic for Operation Mode Data", this, SLOT(topicUpdatedOperationMode()));
  operation_mode_topic_property_->initialize(rviz_ros_node);
  speed_topic_property_ = std::make_unique<rviz_common::properties::RosTopicProperty>(
    "Speed Topic", "/speed", "geometry_msgs/msg/TwistWithCovarianceStamped",
    "Topic for Speed Data", this, SLOT(topicUpdatedSpeed()));
  speed_topic_property_->initialize(rviz_ros_node);
}

void OperationOverlay::setupRosSubscriptions()
{
  topicUpdatedOperationMode();
  topicUpdatedSpeed();
}

OperationOverlay::~OperationOverlay()
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  Ogre::OverlayManager * overlay_manager = Ogre::OverlayManager::getSingletonPtr();
  if (overlay_manager) {
    overlay_manager->destroyOverlayElement(panel_);
    overlay_manager->destroy(overlay_);
  }
  if (panel_material_) {
    panel_material_->unload();
    Ogre::MaterialManager::getSingleton().remove(panel_material_->getName());
  }

  sub_operation_mode_.reset();
  sub_twist_with_cov_.reset();
}

void OperationOverlay::update(float /* wall_dt */, float /* ros_dt */)
{
  if (!overlay_->isVisible()) {
    return;
  }

  int width = property_width_->getInt();
  int height = property_height_->getInt();

  QImage hud(width, height, QImage::Format_ARGB32_Premultiplied);
  hud.fill(Qt::transparent);

  drawWidget(hud);

  Ogre::Box update_box(0, 0, width, height);
  Ogre::PixelBox pixel_box(update_box, Ogre::PF_A8R8G8B8, const_cast<uchar *>(hud.constBits()));
  texture_->getBuffer()->blitFromMemory(pixel_box, update_box);
}

void OperationOverlay::onEnable()
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  if (!overlay_->isVisible()) {
    overlay_->show();
  }
  setupRosSubscriptions();
}

void OperationOverlay::onDisable()
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  sub_operation_mode_.reset();
  sub_twist_with_cov_.reset();

  if (overlay_->isVisible()) {
    overlay_->hide();
  }
}

void OperationOverlay::updateOperationModeData(
  const misora2_msgs::msg::OperationMode::ConstSharedPtr & msg)
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  if (msg->mode == misora2_msgs::msg::OperationMode::CRAWLER_MODE) {
    operation_mode_color_ = QColor(30, 136, 229);
  } else if (msg->mode == misora2_msgs::msg::OperationMode::ARM_MODE) {
    operation_mode_color_ = QColor(229, 57, 53);
  } else {
    operation_mode_color_ = QColor(176, 176, 176);
  }
}

void OperationOverlay::updateSpeedData(
  const geometry_msgs::msg::TwistWithCovarianceStamped::ConstSharedPtr & msg)
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  if (speed_overlay_) {
    speed_overlay_->updateSpeedData(msg);
    queueRender();
  }
}

void OperationOverlay::drawWidget(QImage & hud)
{
  std::lock_guard<std::mutex> lock(property_mutex_);

  if (!overlay_->isVisible() || hud.isNull()) {
    return;
  }

  QPainter painter(&hud);
  painter.setRenderHint(QPainter::Antialiasing, true);

  QRectF backgroundRect(0, 0, hud.width(), hud.height());
  drawHorizontalRoundedRectangle(painter, backgroundRect);

  if (speed_overlay_) {
    QColor color_from_hsv;
    color_from_hsv.setHsv(
      property_text_color_->getColor().hue(),
      property_text_color_->getColor().saturation(),
      property_text_color_->getColor().value());
    color_from_hsv.setAlphaF(1.0);
    speed_overlay_->drawSpeedOverlay(painter, backgroundRect, color_from_hsv);
  }

  painter.end();
}

void OperationOverlay::drawHorizontalRoundedRectangle(
  QPainter & painter, const QRectF & backgroundRect)
{
  painter.setRenderHint(QPainter::Antialiasing, true);

  int num_layers = 10;
  int max_alpha = 255;
  int min_alpha = 50;
  qreal borderWidth = 6;

  for (int i = 0; i < num_layers; ++i) {
    qreal factor = static_cast<qreal>(i) / num_layers;
    int alpha = static_cast<int>(min_alpha + (max_alpha - min_alpha) * factor);
    qreal inset = borderWidth * factor;

    QRectF layerRect = backgroundRect.adjusted(inset, inset, -inset, -inset);
    QPainterPath path;
    path.addRoundedRect(layerRect, layerRect.height() / 2, layerRect.height() / 2);

    QColor shadow_color = operation_mode_color_;
    shadow_color.setAlpha(alpha);
    painter.setPen(QPen(shadow_color, 1));
    painter.drawPath(path);
  }

  QRectF layerRect =
    backgroundRect.adjusted(borderWidth, borderWidth, -borderWidth, -borderWidth);
  QColor color_from_hsv;
  color_from_hsv.setHsv(
    property_background_color_->getColor().hue(),
    property_background_color_->getColor().saturation(),
    property_background_color_->getColor().value());
  color_from_hsv.setAlphaF(1.0);
  painter.setBrush(color_from_hsv);
  painter.setPen(Qt::NoPen);
  painter.drawRoundedRect(
    layerRect, layerRect.height() / 2, layerRect.height() / 2);
}

void OperationOverlay::reset()
{
  rviz_common::Display::reset();
  if (overlay_->isVisible()) {
    overlay_->hide();
  }
}

void OperationOverlay::updateOverlaySize()
{
  std::lock_guard<std::mutex> lock(mutex_);

  {
    int width = property_width_->getInt();
    int height = property_height_->getInt();
    if (width == 0) {
      RVIZ_COMMON_LOG_WARNING_STREAM("[OverlayObject] width=0 is specified as texture size");
      width = 1;
    }
    if (height == 0) {
      RVIZ_COMMON_LOG_WARNING_STREAM("[OverlayObject] height=0 is specified as texture size");
      height = 1;
    }
    if (
      !texture_ || (static_cast<Ogre::uint32>(width) != texture_->getWidth()) ||
      (static_cast<Ogre::uint32>(height) != texture_->getHeight())) {
      std::string texture_name = name_ + "Texture";
      if (texture_) {
        Ogre::TextureManager::getSingleton().remove(texture_name);
        panel_material_->getTechnique(0)->getPass(0)->removeAllTextureUnitStates();
      }

      texture_ = Ogre::TextureManager::getSingleton().createManual(
        texture_name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, Ogre::TEX_TYPE_2D,
        width, height, 0, Ogre::PF_A8R8G8B8, Ogre::TU_DEFAULT);
      panel_material_->getTechnique(0)->getPass(0)->createTextureUnitState(texture_name);
      panel_material_->getTechnique(0)->getPass(0)->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    }
    panel_->setDimensions(width, height);
  }

  queueRender();
}

void OperationOverlay::updateOverlayPosition()
{
  std::lock_guard<std::mutex> lock(mutex_);

  {
    panel_->setHorizontalAlignment(Ogre::GuiHorizontalAlignment::GHA_CENTER);
    panel_->setVerticalAlignment(Ogre::GuiVerticalAlignment::GVA_TOP);
    double left = property_left_->getInt() - panel_->getWidth() / 2;
    double top = property_top_->getInt();

    panel_->setPosition(left, top);
  }

  panel_->setPosition(property_left_->getInt(), property_top_->getInt());

  queueRender();
}

void OperationOverlay::updateOverlayColor()
{
  std::lock_guard<std::mutex> lock(mutex_);
  queueRender();
}

void OperationOverlay::topicUpdatedOperationMode()
{
  sub_operation_mode_.reset();
  auto rviz_ros_node = context_->getRosNodeAbstraction().lock();
  sub_operation_mode_ = rviz_ros_node->get_raw_node()->create_subscription<misora2_msgs::msg::OperationMode>(
    operation_mode_topic_property_->getTopicStd(),
    rclcpp::QoS(rclcpp::KeepLast(10)).durability_volatile().reliable(),
    [this](const misora2_msgs::msg::OperationMode::SharedPtr msg) {
      updateOperationModeData(msg);
    });
}

void OperationOverlay::topicUpdatedSpeed()
{
  sub_twist_with_cov_.reset();
  auto rviz_ros_node = context_->getRosNodeAbstraction().lock();
  sub_twist_with_cov_ = rviz_ros_node->get_raw_node()->create_subscription<geometry_msgs::msg::TwistWithCovarianceStamped>(
    speed_topic_property_->getTopicStd(),
    rclcpp::QoS(rclcpp::KeepLast(10)).durability_volatile().reliable(),
    [this](const geometry_msgs::msg::TwistWithCovarianceStamped::SharedPtr msg) {
      updateSpeedData(msg);
    });
}

}  // namespace misora2_operation_overlay_rviz_plugin

#include <pluginlib/class_list_macros.hpp>
PLUGINLIB_EXPORT_CLASS(misora2_operation_overlay_rviz_plugin::OperationOverlay, rviz_common::Display)
