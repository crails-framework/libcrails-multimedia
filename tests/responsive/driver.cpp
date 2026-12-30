#include <crails/video/responsive.hpp>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace Crails;

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-responsive-video-test";

class TestVideo : public Video::Responsive
{
public:
  TestVideo(const string& uid) : Video::Responsive(uid) {}
  string get_store_path() const override { return storage.string(); }
  string get_url() const override { return "/attachments/" + get_filename(); }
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

  // Landscape, every format
  TestVideo video = make("landscape", "854x480");

  assert(video.get_renditions().empty());
  assert(probe(video.get_filepath(), "format_tags=location").find("48.85") != string::npos);
  assert(video.prepare_renditions({240, 360, 720}, {"mp4", "webm", "hevc"}));
  assert(video == "landscape~854x480~240-360-480~mp4-webm-hevc.video/quicktime.mov");
  assert(probe(video.get_filepath(), "format_tags=location").find("48.85") == string::npos);
  assert(probe(video.get_poster_filepath(), "stream=width,height") == "854,480\n");
  assert(video.get_poster_url() == "/attachments/landscape~854x480~240-360-480~mp4-webm-hevc~poster.webp");

  const auto renditions = TestVideo(video).get_renditions();

  assert(renditions.size() == 9);
  assert(renditions.front().format == "webm" && renditions.front().size == 480);
  assert(renditions.back().format == "mp4" && renditions.back().size == 240);
  assert(renditions.back().width == 428 && renditions.back().height == 240);
  video.generate_renditions();
  for (const auto& rendition : renditions)
  {
    const string expected = rendition.format == "mp4" ? "h264" : rendition.format == "webm" ? "vp9" : "hevc";
    const string path = video.get_rendition_filepath(rendition);

    assert(probe(path, "stream=codec_name,width,height").find(
      expected + ',' + to_string(rendition.width) + ',' + to_string(rendition.height)) == 0);
  }
  assert(count_files() == 11); // original, poster, 9 renditions and nothing temporary

  // Existing renditions are kept, missing ones generated
  const auto kept = filesystem::last_write_time(video.get_rendition_filepath(renditions[0]));
  filesystem::remove(video.get_rendition_filepath(renditions[1]));
  video.generate_renditions();
  assert(filesystem::last_write_time(video.get_rendition_filepath(renditions[0])) == kept);
  assert(filesystem::exists(video.get_rendition_filepath(renditions[1])));
  video.cleanup_files();
  assert(count_files() == 0);

  // A phone held upright: stored sideways, with a rotation
  TestVideo sideways = make("sideways", "640x360");
  shell("ffmpeg -v error -y -display_rotation 90 -i \"" + sideways.get_filepath() + "\" -c copy \""
        + (storage / "turned.mov").string() + '"');
  filesystem::rename(storage / "turned.mov", sideways.get_filepath());
  assert(sideways.prepare_renditions());
  assert(sideways == "sideways~360x640~240-360~mp4.video/quicktime.mov");
  sideways.generate_renditions();
  const auto upright = sideways.get_renditions();
  assert(upright.size() == 2 && upright.back().width == 240 && upright.back().height == 426);
  assert(probe(sideways.get_rendition_filepath(upright.back()), "stream=width,height").find("240,426") == 0);
  sideways.cleanup_files();

  // Without sound, shorter than the poster's position, odd dimensions
  TestVideo silent("silent.video/mp4.mp4");
  shell("ffmpeg -v error -y -f lavfi -i testsrc=size=321x201:rate=25 -t 0.4 -pix_fmt yuv444p -c:v libx264 \""
        + silent.get_filepath() + '"');
  assert(silent.prepare_renditions());
  silent.generate_renditions();
  assert(filesystem::exists(silent.get_poster_filepath()));
  assert(silent.get_renditions().size() == 1);
  assert(probe(silent.get_rendition_filepath(silent.get_renditions()[0]), "stream=width,height") == "322,202\n"
      || probe(silent.get_rendition_filepath(silent.get_renditions()[0]), "stream=width,height") == "320,202\n");
  silent.cleanup_files();

  // Not a video
  TestVideo text("text.video/mp4.mp4");
  shell("echo hello > \"" + text.get_filepath() + '"');
  assert(!text.prepare_renditions());
  text.cleanup_files();
  assert(count_files() == 0);

  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
