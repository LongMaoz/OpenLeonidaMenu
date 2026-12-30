#include "misc/my_music.hpp"

#include "misc/radio_songs.hpp"

using namespace ol;

bool myMusicShuffle;

namespace {

/* One that the game does not offer to the player. It has nothing but songs, so there is always a sound to replace. */
constexpr StationId station = 0x3844b720;

/* The songs in the order in which they play. */
class PlayOrder {
  public:
    /* The song that plays stays the one that plays. */
    void arrange(int32_t count, bool isMixed, int32_t playing) {
        size_ = clamp<int32_t>(count, 0, most);
        for (int32_t i = 0; i < size_; i++) {
            const int32_t other = isMixed ? randomBelow(i + 1) : i;
            songs_[i] = songs_[other];
            songs_[other] = static_cast<uint8_t>(i);
        }
        moveTo(playing);
    }

    void moveTo(int32_t song) {
        place_ = 0;
        for (int32_t i = 0; i < size_; i++) {
            if (int32_t{songs_[i]} == song) {
                place_ = i;
            }
        }
    }

    /* The song so many places further, or -1 without songs. */
    int32_t step(int32_t places) {
        if (size_ == 0) {
            return -1;
        }
        place_ = (place_ + places + size_) % size_;
        return songs_[place_];
    }

    [[nodiscard]] int32_t size() const { return size_; }

  private:
    static constexpr int32_t most = mostSongRows;

    uint8_t songs_[most] = {};
    int32_t size_ = 0;
    int32_t place_ = 0;
};

/* Shows the name of the song where the game names the one that the station really plays. */
class SongTexts {
  public:
    /* Many files are called "Artist - Title". */
    void set(const char *name) {
        const char *title = name;
        for (const char *rest = name; *rest != '\0'; rest++) {
            if (rest[0] == ' ' && rest[1] == '-' && rest[2] == ' ') {
                title = rest + 3;
                break;
            }
        }
        TextWriter(title_).append(title);
        TextWriter artist(artist_);
        for (const char *letter = name; letter + 3 < title; letter++) {
            artist.append(*letter);
        }
    }

    void update(bool isHeard) {
        const Entity owner = isHeard ? radioOwner() : Entity();
        const auto title = isHeard ? menu::natives::radioSongTitle.call<uint32_t>(owner) : 0;
        const auto artist = isHeard ? menu::natives::radioSongArtist.call<uint32_t>(owner) : 0;
        replace(shownTitle_, title, title_);
        replace(shownArtist_, artist, artist_);
    }

  private:
    static void replace(TextReplacement &shown, uint32_t key, const char *text) {
        if (key != 0) {
            shown.show(key, text);
        } else {
            shown.undo();
        }
    }

    char title_[64] = {};
    char artist_[64] = {};
    TextReplacement shownTitle_;
    TextReplacement shownArtist_;
};

class MyMusic {
  public:
    void update() {
        const bool isReading = Music::isReadingFolder(); /* there are no songs meanwhile */
        if (!isReading && (wasReading_ || order_.size() != Music::songCount())) {
            arrange();
        }
        wasReading_ = isReading;
        texts_.update(state_ == State::On && stationNow() == station);
        switch (state_) {
        case State::Off:
            break;
        case State::Tuning:
            waitForStation();
            break;
        case State::On:
            if (!isReading) {
                goOn();
            }
            break;
        case State::Leaving:
            if (stationNow() != station || hasWaited()) {
                leave();
            }
            break;
        }
    }

    /* Returns whether it is on now. */
    bool turnOn() {
        if (state_ == State::On || state_ == State::Tuning) {
            return true;
        }
        if (Music::songCount() == 0) {
            char text[96];
            TextWriter(text).append("Put songs into ", files::music, " first.");
            showProblem(text);
            return false;
        }
        if (state_ == State::Off) {
            before_ = stationNow() != station ? stationNow() : 0;
        }
        const uint16_t number = soundNumberOf(station);
        if (number == 0 || !setOnTheWheel(station, true) || !tuneRadio(station)) {
            leave();
            return false;
        }
        Music::replaceStation(number);
        begin(State::Tuning);
        if (Music::state() == Music::State::Stopped) {
            play(myMusicShuffle ? order_.step(randomBelow(order_.size())) : order_.step(0));
        }
        return true;
    }

    /* The station stays silent until the radio has left it. */
    void turnOff() {
        if (state_ == State::Off || state_ == State::Leaving) {
            return;
        }
        Music::stop();
        song_ = -1;
        if (stationNow() == station) {
            using Power = RadioRequest::Power;
            askRadio(before_ != 0 ? RadioRequest{.station = before_}
                                  : RadioRequest{.power = Power::Off, .sound = Power::Off});
        }
        begin(State::Leaving);
    }

    void choose(int32_t song) {
        if (state_ == State::On && stationNow() != station) {
            tuneRadio(station);
        }
        order_.moveTo(song);
        play(song);
    }

    void skip(int32_t places) { play(order_.step(places)); }

    /* After the songs or their order changed. */
    void arrange() {
        if (song_ >= 0) {
            song_ = find(name_);
        }
        order_.arrange(Music::songCount(), myMusicShuffle, song_);
    }

    [[nodiscard]] bool isOn() const { return state_ == State::On || state_ == State::Tuning; }
    [[nodiscard]] const char *songName() const { return Music::state() == Music::State::Stopped ? "-" : name_; }

  private:
    enum class State : uint8_t { Off, Tuning, On, Leaving };

    void begin(State state) {
        state_ = state;
        began_ = frameNumber();
    }

    [[nodiscard]] bool hasWaited() const {
        constexpr uint32_t patience = 180; /* frames */
        return frameNumber() - began_ > patience;
    }

    void waitForStation() {
        if (stationNow() == station) {
            begin(State::On);
        } else if (hasWaited()) {
            turnOff();
            showProblem(Player::current().vehicle() ? "The radio did not change to your music."
                                                    : "On foot this works once a radio has played in a vehicle.");
        }
    }

    /* A file that does not work is left out, unless none of them does. */
    void goOn() {
        const Music::State now = Music::state();
        if (now == Music::State::Playing) {
            failures_ = 0;
            return;
        }
        if (now != Music::State::Ended && now != Music::State::Failed) {
            return;
        }
        failures_ += now == Music::State::Failed ? 1 : 0;
        if (failures_ < order_.size()) {
            skip(1);
        } else {
            failures_ = 0;
            turnOff();
            showProblem("None of the songs can be played.");
        }
    }

    void leave() {
        Music::replaceStation(0);
        setOnTheWheel(station, false);
        state_ = State::Off;
    }

    void play(int32_t song) {
        if (song >= 0) {
            song_ = song;
            TextWriter(name_).append(Music::songName(song));
            texts_.set(name_);
            Music::play(song);
        }
    }

    static int32_t find(const char *name) {
        for (int32_t i = 0; i < Music::songCount(); i++) {
            if (sameText(Music::songName(i), name)) {
                return i;
            }
        }
        return -1;
    }

    PlayOrder order_;
    SongTexts texts_;
    char name_[64] = {};
    int32_t song_ = -1;
    int32_t failures_ = 0;
    uint32_t began_ = 0;
    StationId before_ = 0;
    State state_ = State::Off;
    bool wasReading_ = false;
};

MyMusic music;
bool isOn;
bool isPaused;

void pause(bool isWanted) {
    isPaused = isWanted;
    Music::setPaused(isWanted);
}

void turnOnOrOff() {
    pause(false);
    if (isOn) {
        isOn = music.turnOn();
    } else {
        music.turnOff();
    }
}

/* Also starts the music when it is off. */
void playSong(const Item &item) {
    const auto song = static_cast<int32_t>(&item - songRowItems);
    isOn = music.turnOn();
    if (isOn) {
        pause(false);
        music.choose(song);
    }
}

void writeMinutes(TextWriter &out, int32_t seconds) {
    constexpr int32_t minute = 60;
    out.append(seconds / minute, seconds % minute < 10 ? ":0" : ":", seconds % minute);
}

void writeTime(TextWriter &out) {
    if (Music::state() != Music::State::Playing) {
        out.append("-");
        return;
    }
    writeMinutes(out, Music::time());
    if (Music::length() > 0) {
        out.append(" / ");
        writeMinutes(out, Music::length());
    }
}

void openSongs(const Page &page);

Page songsPage = {.title = "选择歌曲", .opened = openSongs};

void openSongs(const Page & /*page*/) {
    static constexpr Item none[] = {
        Info("无歌曲", [](TextWriter &out) { out.append("in the folder"); }),
    };
    const auto count = clamp<int32_t>(Music::songCount(), 0, mostSongRows);
    for (int32_t i = 0; i < count; i++) {
        songRowItems[i] = Action(Music::songName(i), playSong);
    }
    songsPage.items = count > 0 ? List<const Item>(songRowItems, count) : List<const Item>(none);
}

constexpr Item items[] = {
    Toggle("电台播放我的音乐", isOn)
        .onChange(turnOnOrOff)
        .about("播放下面文件夹中的歌曲而不是电台"),
    Submenu("选择歌曲", songsPage).about("以下文件夹中的所有歌曲"),
    Section("正在播放"),
    Info("歌曲", [](TextWriter &out) { out.append(music.songName()); }),
    Info("时间", writeTime),
    Toggle("暂停", isPaused)
        .onChange([] { Music::setPaused(isPaused); })
        .about("我的音乐会停止，直到你将其关闭"),
    Action("下一首",
           [] {
               if (music.isOn()) {
                   music.skip(1);
               }
           }),
    Action("上一首",
           [] {
               if (music.isOn()) {
                   music.skip(-1);
               }
           }),
    Toggle("随机播放", myMusicShuffle).onChange([] { music.arrange(); }).about("以随机顺序播放歌曲"),
    Section("文件夹"),
    Info("文件夹", [](TextWriter &out) { out.append(files::music); }).about("您的歌曲在控制台上的位置"),
    Info("歌曲", [](TextWriter &out) { out.append(Music::songCount()); }).about("文件夹里有多少个"),
    Action("查找新歌曲", Music::readFolder).about("将歌曲放入文件夹后按此键"),
};

} // namespace

const Page myMusicPage = {.title = "我的音乐", .items = items};

void updateMyMusic() {
    if (areKnown(needs<myMusicNeeds>)) {
        music.update();
        isOn = music.isOn();
    }
}
