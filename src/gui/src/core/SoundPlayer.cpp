#include "gui/core/SoundPlayer.hpp"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>

SoundPlayer *SoundPlayer::instance_ = nullptr;

SoundPlayer::SoundPlayer()
    : enabled_(true), volume_(0.8f), soundDir_(":/sounds") {
  soundPaths_[AlertLevel::Info] = "alert_info.wav";
  soundPaths_[AlertLevel::Warning] = "alert_warning.wav";
  soundPaths_[AlertLevel::Error] = "alert_error.wav";
  soundPaths_[AlertLevel::Critical] = "alert_critical.wav";
}

SoundPlayer *SoundPlayer::instance() {
  if (!instance_) {
    instance_ = new SoundPlayer();
  }
  return instance_;
}

void SoundPlayer::initialize(const QString &soundDir) {
  if (!soundDir.isEmpty()) {
    soundDir_ = soundDir;
  }
}

void SoundPlayer::playAlertSound(AlertLevel level) {
  if (!enabled_) {
    return;
  }

  QString soundName = levelToSoundName(level);
  playSound(soundName);
}

void SoundPlayer::playSound(const QString &soundName) {
  if (!enabled_) {
    return;
  }

  // 由于缺少Qt Multimedia模块，暂不播放声音
  emit soundPlayed(soundName);
}

void SoundPlayer::setEnabled(bool enabled) { enabled_ = enabled; }

void SoundPlayer::setVolume(float volume) {
  volume_ = qBound(0.0f, volume, 1.0f);
}

void SoundPlayer::stopAll() {
  // 由于缺少Qt Multimedia模块，暂不实现
}

void SoundPlayer::setSoundPath(AlertLevel level, const QString &path) {
  soundPaths_[level] = path;
}

QString SoundPlayer::soundPath(AlertLevel level) const {
  return soundPaths_.value(level);
}

QString SoundPlayer::levelToSoundName(AlertLevel level) const {
  return soundPaths_.value(level, "alert_info.wav");
}

void SoundPlayer::onAlertReceived(uint8_t level) {
  AlertLevel alertLevel = static_cast<AlertLevel>(level);
  playAlertSound(alertLevel);
}
