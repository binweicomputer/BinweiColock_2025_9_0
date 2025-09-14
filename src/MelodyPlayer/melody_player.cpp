/***************************************************************************
 *   本文件是Melody Player库的一部分，该库用于Arduino平台通过压电蜂鸣器播放音符。*
 *                                                                         *
 *   版权所有 (C) 2020-2022  Fabiano Riccardi                             *
 *                                                                         *
 *   本库为自由软件；您可以根据自由软件基金会发布的GNU较宽松通用公共许可证条款 *
 *   重新发布或修改它；许可证版本可以是2.1版，或（根据您的选择）任何更高版本。*
 *                                                                         *
 *   本库的发布是希望它能有用，但没有任何担保；甚至没有对适销性或特定用途适用 *
 *   性的隐含担保。详情请参阅GNU较宽松通用公共许可证。                     *
 *                                                                         *
 *   您应该已经收到了一份GNU通用公共许可证的副本；如果没有，请访问           *
 *   <http://www.gnu.org/licenses/>                                       *
 ***************************************************************************/
#include "Melody/melody_player.h"
#include "Commons/Globals.h"
#include "Commons/Common.h"
/**
 * https://stackoverflow.com/questions/24609271/errormake-unique-is-not-a-member-of-std
 */
template <typename T, typename... Args>
std::unique_ptr<T> make_unique(Args &&...args)
{
  return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

void MelodyPlayer::play()
{
  if (melodyState == nullptr)
  {
    return;
  }

  turnOn();
  state = State::PLAY;

  melodyState->advance();
  while (melodyState->getIndex() + melodyState->isSilence() < melodyState->melody.getLength())
  {
    NoteDuration computedNote = melodyState->getCurrentComputedNote();
    if (debug)
      Serial.println(String("Playing: frequency:") + computedNote.frequency + " duration:" + computedNote.duration);
    if (melodyState->isSilence())
    {
#ifdef ESP32
      ledcWriteTone(pwmChannel, 0);
#else
      noTone(pin);
#endif
      delay(0.3f * computedNote.duration);
    }
    else
    {
#ifdef ESP32
      ledcWriteTone(pwmChannel, computedNote.frequency);
#else
      tone(pin, computedNote.frequency);
#endif
      delay(computedNote.duration);
    }
    melodyState->advance();
  }
  stop();
}

void MelodyPlayer::play(Melody &melody)
{
  if (!melody)
  {
    return;
  }
  melodyState = make_unique<MelodyState>(melody);
  play();
}

void changeTone(MelodyPlayer *player)
{
  // The last silence is not reproduced
  player->melodyState->advance();
  if (player->melodyState->getIndex() + player->melodyState->isSilence() < player->melodyState->melody.getLength())
  {
    NoteDuration computedNote(player->melodyState->getCurrentComputedNote());

    float duration = player->melodyState->getRemainingNoteDuration();
    if (duration > 0)
    {
      player->melodyState->resetRemainingNoteDuration();
    }
    else
    {
      if (player->melodyState->isSilence())
      {
        duration = 0.3f * computedNote.duration;
      }
      else
      {
        duration = computedNote.duration;
      }
    }
    if (player->debug)
      Serial.println(String("Playing async: freq=") + computedNote.frequency + " dur=" + duration + " iteration=" + player->melodyState->getIndex());

    if (player->melodyState->isSilence())
    {
      if (!player->muted)
      {
#ifdef ESP32
        ledcWriteTone(player->pwmChannel, 0);
#else
        tone(player->pin, 0);
#endif
      }

#ifdef ESP32
      player->ticker.once_ms(duration, changeTone, player);
#else
      player->ticker.once_ms_scheduled(duration, std::bind(changeTone, player));
#endif
    }
    else
    {
      if (!player->muted)
      {
#ifdef ESP32
        ledcWriteTone(player->pwmChannel, computedNote.frequency);
        if (BUZ_VOL)
          ledcWrite(player->pwmChannel, player->volume);
#else
        tone(player->pin, computedNote.frequency);
#endif
      }

#ifdef ESP32
      player->ticker.once_ms(duration, changeTone, player);
#else
      player->ticker.once_ms_scheduled(duration, std::bind(changeTone, player));
#endif
    }
    player->supportSemiNote = millis() + duration;
  }
  else
  {
    // End of the melody
    player->stop();
    if (player->loop)
    { // Loop mode => start over
      player->playAsync();
    }
    else if (player->stopCallback != NULL)
    {
      player->stopCallback();
    }
  }
}

void MelodyPlayer::playAsync()
{
  if (melodyState == nullptr)
  {
    return;
  }

  turnOn();
  state = State::PLAY;

  // Start immediately
#ifdef ESP32
  ticker.once(0, changeTone, this);
#else
  ticker.once_scheduled(0, std::bind(changeTone, this));
#endif
}

void MelodyPlayer::playAsync(Melody &melody, bool loopMelody, void (*callback)(void))
{
  if (!melody)
  {
    return;
  }
  melodyState = make_unique<MelodyState>(melody);
  loop = loopMelody;
  stopCallback = callback;
  playAsync();
}

void MelodyPlayer::stop()
{
  if (melodyState == nullptr)
  {
    return;
  }

  haltPlay();
  state = State::STOP;
  melodyState->reset();
}

void MelodyPlayer::pause()
{
  if (melodyState == nullptr)
  {
    return;
  }

  haltPlay();
  state = State::PAUSE;
  melodyState->saveRemainingNoteDuration(supportSemiNote);
}

void MelodyPlayer::transferMelodyTo(MelodyPlayer &destPlayer)
{
  if (melodyState == nullptr)
  {
    return;
  }

  destPlayer.stop();

  bool playing = isPlaying();

  haltPlay();
  state = State::STOP;
  melodyState->saveRemainingNoteDuration(supportSemiNote);
  destPlayer.melodyState = std::move(melodyState);

  if (playing)
  {
    destPlayer.playAsync();
  }
  else
  {
    destPlayer.state = state;
  }
}

void MelodyPlayer::duplicateMelodyTo(MelodyPlayer &destPlayer)
{
  if (melodyState == nullptr)
  {
    return;
  }

  destPlayer.stop();
  destPlayer.melodyState = make_unique<MelodyState>(*(this->melodyState));
  destPlayer.melodyState->saveRemainingNoteDuration(supportSemiNote);

  if (isPlaying())
  {
    destPlayer.playAsync();
  }
  else
  {
    destPlayer.state = state;
  }
}

#ifdef ESP32
MelodyPlayer::MelodyPlayer(unsigned char pin, unsigned char pwmChannel, bool offLevel)
    : pin(pin), pwmChannel(pwmChannel), offLevel(offLevel), state(State::STOP), melodyState(nullptr)
{
  pinMode(pin, OUTPUT);
  digitalWrite(pin, offLevel);
};
#else
MelodyPlayer::MelodyPlayer(unsigned char pin, bool offLevel)
    : pin(pin), offLevel(offLevel), state(State::STOP), melodyState(nullptr)
{
  pinMode(pin, OUTPUT);
  digitalWrite(pin, offLevel);
};
#endif

void MelodyPlayer::haltPlay()
{
  // Stop player, but do not reset the melodyState
  ticker.detach();
  turnOff();
}

void MelodyPlayer::turnOn()
{
#ifdef ESP32
  const int resolution = 8;
  // 2000 is a frequency, it will be changed at the first play
  ledcSetup(pwmChannel, 2000, resolution);
  ledcAttachPin(pin, pwmChannel);
  ledcWrite(pwmChannel, volume);
#endif
}

void MelodyPlayer::setVolume(byte newVolume)
{
  volume = newVolume / 2;
#ifdef ESP32
  if (state == State::PLAY)
  {
    ledcWrite(pwmChannel, volume);
  }
#endif
}

void MelodyPlayer::turnOff()
{
#ifdef ESP32
  ledcWrite(pwmChannel, 0);
  ledcDetachPin(pin);
#else
  // Remember that this will set LOW output, it doesn't mean that buzzer is off (look at offLevel
  // for more info).
  noTone(pin);
#endif

  pinMode(pin, OUTPUT);
  digitalWrite(pin, offLevel);
}

void MelodyPlayer::mute()
{
  muted = true;
}

void MelodyPlayer::unmute()
{
#ifdef ESP32
  ledcAttachPin(pin, pwmChannel);
#endif
  muted = false;
}

void MelodyPlayer::changeTempo(int newTempo)
{
  if (melodyState == nullptr)
  {
    return;
  }
  melodyState->changeTempo(newTempo);
}