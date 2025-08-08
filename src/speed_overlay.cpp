#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <memory>
#include <string>

#include <QFontDatabase>
#include <QPainter>
#include <QSvgRenderer>
#include <ament_index_cpp/get_package_share_directory.hpp>

#include "speed_overlay.hpp"

namespace misora2_operation_overlay_rviz_plugin
{

SpeedOverlay::SpeedOverlay()
: blink_alpha_(255),
  vx_(0.0)
{
  std::string package_path = ament_index_cpp::get_package_share_directory("misora2_operation_overlay_rviz_plugin");

  // Font
  std::string font_path = package_path + "/assets/font/Poppins/Poppins-Regular.ttf";
  std::string font_path2 = package_path + "/assets/font/Poppins/Poppins-Bold.ttf";
  int font_id = QFontDatabase::addApplicationFont(font_path.c_str());
  int font_id2 = QFontDatabase::addApplicationFont(font_path2.c_str());
  if (font_id == -1 || font_id2 == -1) {
    std::cout << "Failed to load the Poppins font.";
  }

  // Icon
  forward_icon_path_ = package_path + "/icons/forward.svg";
  backward_icon_path_ = package_path + "/icons/backward.svg";

  // Start time for blinking
  blink_start_time_ = std::chrono::steady_clock::now();
}

void SpeedOverlay::updateSpeedData(
  const geometry_msgs::msg::TwistWithCovarianceStamped::ConstSharedPtr & msg)
{
  vx_ = msg->twist.twist.linear.x;
}

void SpeedOverlay::updateBlinkState()
{
  auto now = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
    now - blink_start_time_).count();

  // 1秒周期で点滅 (sin波で滑らかに変化)
  double alpha_factor = (std::sin(2.0 * M_PI * elapsed / 1200.0) + 1.0) / 2.0;
  blink_alpha_ = static_cast<int>(alpha_factor * 255);
}

void SpeedOverlay::drawSpeedOverlay(
  QPainter & painter, const QRectF & background_rect, const QColor & color)
{
  updateBlinkState();

  QString vx_number = QString::number(std::fabs(vx_), 'f', 2);
  QString vx_unit = "m/s";

  // 数字のフォント設定
  int number_font_size = 22;
  QFont number_font("Poppins", number_font_size, QFont::Medium);
  painter.setFont(number_font);
  QRect vx_number_rect = painter.fontMetrics().boundingRect(vx_number);

  // 単位のフォント設定
  int unit_font_size = 10;
  QFont unit_font("Poppins", unit_font_size, QFont::Medium);
  painter.setFont(unit_font);
  QRect vx_unit_rect = painter.fontMetrics().boundingRect(vx_unit);

  // 文字全体の幅
  int vertical_space = 5;
  int total_height = vx_number_rect.height() + vx_unit_rect.height() + vertical_space;

  QPointF number_pos(
    background_rect.center().x() - vx_number_rect.width() / 2.0,
    background_rect.center().y());

  QPointF unit_pos(
    background_rect.center().x() - vx_unit_rect.width() / 2.0,
    background_rect.center().y() + vx_unit_rect.height() + vertical_space);

  // SVG
  auto drawImage = [&](const std::string & path, const QPointF & pos, double scale, int alpha) {
    QString q_path = QString::fromStdString(path);
    QSvgRenderer renderer(q_path);
    if (!renderer.isValid()) {
      return;
    }

    // SVG のサイズを取得
    QRectF svg_rect = renderer.viewBoxF();
    QSize image_size(svg_rect.width() * scale, svg_rect.height() * scale);

    // QImage を作成して透明にする
    QImage image(image_size, QImage::Format_ARGB32);
    image.fill(Qt::transparent);

    // QPainter で QImage にレンダリング
    QPainter image_painter(&image);
    renderer.render(&image_painter);
    image_painter.end();

    // QPainter の CompositionMode を使って色を適用
    QPainter color_painter(&image);
    color_painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    color_painter.fillRect(image.rect(), QColor(18, 17, 12, alpha));
    color_painter.end();

    // 画像を描画
    QRectF target_rect(
      pos.x() - image.width() / 2.0,
      pos.y() - image.height() / 2.0,
      image.width(),
      image.height());

    painter.drawImage(target_rect, image);
  };

  double svg_scale = 1.0;
  QPointF forward_svg_pos(
    background_rect.center().x(),
    background_rect.center().y() - total_height / 1.5);
  QPointF backward_svg_pos(
    background_rect.center().x(),
    background_rect.center().y() + total_height / 1.5);

  if (vx_ > 0.0) {
    drawImage(forward_icon_path_, forward_svg_pos, svg_scale, blink_alpha_);
  } else if (vx_ < 0.0) {
    drawImage(backward_icon_path_, backward_svg_pos, svg_scale, blink_alpha_);
  }

  // 描画
  painter.setPen(color);
  painter.setFont(number_font);
  painter.drawText(number_pos, vx_number);

  painter.setFont(unit_font);
  painter.drawText(unit_pos, vx_unit);
}

}  // namespace misora2_operation_overlay_rviz_plugin
