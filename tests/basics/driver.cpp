#include <crails/videofile.hpp>
#include <crails/audiofile.hpp>
#include <crails/multimedia/convert_failure.hpp>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace Crails;

// The former name remains valid
static_assert(is_same_v<VideoFile, Video::Basic>);

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-video-test";

class TestVideo : public Video::Basic
{
public:
  TestVideo(const string& uid) : Video::Basic(uid) {}
  string get_store_path() const override { return storage.string(); }
  string get_url() const override { return "/attachments/" + get_filename(); }
};

class TestAudio : public AudioFile
{
public:
  TestAudio(const string& uid) : AudioFile(uid) {}
  string get_store_path() const override { return storage.string(); }
};

static void shell(const string& command)
{
  assert(system(command.c_str()) == 0);
}

static string probe(const string& path, const string& entries)
{
  const string command = "ffprobe -v error -show_entries " + entries + " -of csv=p=0 \"" + path + '"';
  FILE* pipe = popen(command.c_str(), "r");
  char buffer[256];
  string result;

  while (fgets(buffer, sizeof(buffer), pipe))
    result += buffer;
  pclose(pipe);
  return result;
}

static TestVideo make(const string& name, const string& size, const string& options = "")
{
  TestVideo video(name + ".video/quicktime.mov");

  shell("ffmpeg -v error -y -f lavfi -i testsrc=size=" + size + ":rate=25 -f lavfi -i sine"
        " -t 2 -c:v libx264 -c:a aac -shortest -metadata location=+48.85+002.35/ "
        + options + " \"" + video.get_filepath() + '"');
  return video;
}

static size_t count_files()
{
  return distance(filesystem::directory_iterator(storage), filesystem::directory_iterator());
}

int main()
{
  filesystem::remove_all(storage);
  filesystem::create_directories(storage);

  TestVideo video = make("video", "640x360");

  assert(video.size() == (pair<unsigned int, unsigned int>{640, 360}));
  assert(probe(video.get_filepath(), "format_tags=location").find("48.85") != string::npos);
  assert(video.strip_metadata());
  assert(probe(video.get_filepath(), "format_tags=location").find("48.85") == string::npos);
  video.generate_poster();
  assert(probe(video.get_poster_filepath(), "stream=width,height") == "640,360\n");
  video.generate_poster(180);
  assert(probe(video.get_poster_filepath(), "stream=width,height") == "320,180\n");
  assert(video.get_poster_url() == "/attachments/video~poster.webp");
  assert(count_files() == 2); // nothing temporary
  video.cleanup_files();
  assert(count_files() == 0);

  // Conversion to another format, leaving the source untouched
  TestVideo source = make("source", "320x180");
  const VideoFile converted = source.as_format(VideoFile::WebmFormat);

  assert(converted == "source.video/webm.webm");
  assert(filesystem::exists(storage / "source.mov"));
  assert(probe((storage / "source.webm").string(), "stream=codec_name").find("vp9") == 0);

  TestAudio audio("audio.audio/x-wav.wav");
  shell("ffmpeg -v error -y -f lavfi -i sine -t 1 \"" + (storage / "audio.wav").string() + '"');
  const AudioFile encoded = audio.as_format(AudioFile::Mp3Format);

  assert(encoded == "audio.audio/mpeg.mp3");
  assert(probe((storage / "audio.mp3").string(), "stream=codec_name") == "mp3\n");

  // Neither video nor audio
  TestVideo text("text.video/mp4.mp4");
  shell("echo hello > \"" + text.get_filepath() + '"');
  assert(text.size().first == 0);
  assert(!text.strip_metadata());
  bool thrown = false;
  try { text.generate_poster(); }
  catch (const MultimediaConvertFailure&) { thrown = true; }
  assert(thrown);

  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
