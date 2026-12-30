#include <crails/multimedia/ffmpeg.hpp>
#include <crails/multimedia/convert_failure.hpp>
#include <cassert>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace Crails;

static const filesystem::path storage = filesystem::temp_directory_path() / "crails-ffmpeg-test";

template<typename CALL>
static bool fails(CALL call)
{
  try { call(); }
  catch (const MultimediaConvertFailure&) { return true; }
  return false;
}

int main()
{
  const string source = (storage / "it's a \"video\".mp4").string();
  const string output = (storage / "output.mp4").string();
  const string temporary = (storage / "temporary.mp4").string();

  filesystem::remove_all(storage);
  filesystem::create_directories(storage);

  assert(Ffmpeg::run_ffmpeg({"-version"}).rfind("ffmpeg version", 0) == 0);
  Ffmpeg::run_ffmpeg({"-v", "error", "-f", "lavfi", "-i", "testsrc=size=64x48", "-t", "1", source});
  assert(Ffmpeg::probe_dimensions(source) == Ffmpeg::Dimensions(64, 48));

  Ffmpeg::convert(source, {"-vf", Ffmpeg::scale_filter({32, 24})}, temporary, output);
  assert(Ffmpeg::probe_dimensions(output) == Ffmpeg::Dimensions(32, 24));
  assert(!filesystem::exists(temporary));

  // A failure leaves neither the output nor the temporary file
  filesystem::remove(output);
  assert(fails([&]() { Ffmpeg::convert(source, {"-c:v", "no-such-codec"}, temporary, output); }));
  assert(!filesystem::exists(output) && !filesystem::exists(temporary));
  assert(fails([&]() { Ffmpeg::probe_dimensions(source + ".missing"); }));

  assert(Ffmpeg::scale_to({1920, 1080}, 240) == Ffmpeg::Dimensions(426, 240));
  assert(Ffmpeg::scale_to({1080, 1920}, 240) == Ffmpeg::Dimensions(240, 426));
  assert(Ffmpeg::scale_to({321, 201}, 201) == Ffmpeg::Dimensions(322, 202));
  assert(Ffmpeg::scale_to({0, 0}, 240) == Ffmpeg::Dimensions(0, 0));

  filesystem::remove_all(storage);
  cout << "OK" << endl;
  return 0;
}
