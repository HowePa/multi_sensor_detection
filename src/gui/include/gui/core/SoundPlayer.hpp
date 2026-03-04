#ifndef GUI__CORE__SOUND_PLAYER_HPP_
#define GUI__CORE__SOUND_PLAYER_HPP_

#include <QMap>
#include <QObject>
#include <QString>
#include <memory>

class SoundPlayer : public QObject {
  Q_OBJECT

public:
  enum class AlertLevel { Info = 0, Warning = 1, Error = 2, Critical = 3 };
  Q_ENUM(AlertLevel)

  static SoundPlayer *instance();

  void initialize(const QString &soundDir = QString());

  void playAlertSound(AlertLevel level);
  void playSound(const QString &soundName);

  void setEnabled(bool enabled);
  bool isEnabled() const { return enabled_; }

  void setVolume(float volume);
  float volume() const { return volume_; }

  void stopAll();

  void setSoundPath(AlertLevel level, const QString &path);
  QString soundPath(AlertLevel level) const;

public slots:
  void onAlertReceived(uint8_t level);

signals:
  void soundPlayed(QString soundName);
  void errorOccurred(QString error);

private:
  SoundPlayer();
  ~SoundPlayer() = default;

  QString levelToSoundName(AlertLevel level) const;

  static SoundPlayer *instance_;

  bool enabled_;
  float volume_;
  QString soundDir_;

  QMap<AlertLevel, QString> soundPaths_;
};

#endif
