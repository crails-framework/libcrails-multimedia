#include "ffmpeg.hpp"
#include "convert_failure.hpp"
#include <boost/version.hpp>
#include <boost/process.hpp>
#include <boost/asio.hpp>
#include <crails/logger.hpp>
#include <crails/utils/split.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>

using namespace std;
using namespace Crails;

static string run_ffprocess(const string& program, const vector<string>& arguments)
{
  const string path = "/usr/bin/" + program;
  string output;
  int status;

#if BOOST_VERSION < 108800 || defined(LIBCRAILS_MULTIMEDIA_BOOST_PROCESS_V1)
  boost::process::ipstream stream;
  boost::process::child process(
    boost::process::exe = path,
    boost::process::args = arguments,
    boost::process::std_out > stream
  );

  output.assign(istreambuf_iterator<char>(stream), istreambuf_iterator<char>());
  process.wait();
  status = process.exit_code();
#else
  boost::asio::io_context ios;
  boost::asio::readable_pipe pipe(ios);
  boost::process::process process(ios, path, arguments, boost::process::process_stdio{{}, pipe, {}});
  boost::system::error_code error;

  boost::asio::read(pipe, boost::asio::dynamic_buffer(output), error);
  process.wait();
  status = process.exit_code();
#endif
  if (status != 0)
    throw MultimediaConvertFailure(program + " failed with status " + to_string(status));
  return output;
}

std::string Ffmpeg::run_ffmpeg(const std::vector<std::string>& arguments)
{
  return run_ffprocess("ffmpeg", arguments);
}

std::string Ffmpeg::run_ffprobe(const std::vector<std::string>& arguments)
{
  return run_ffprocess("ffprobe", arguments);
}

void Ffmpeg::convert(const string& source, const vector<string>& options, const string& temporary, const string& output)
{
  vector<string> arguments{"-v", "error", "-nostdin", "-y", "-i", source};

  arguments.insert(arguments.end(), options.begin(), options.end());
  arguments.push_back(temporary);
  logger << Logger::Info << "Generating video file " << output << Logger::endl;
  try
  {
    run_ffmpeg(arguments);
    filesystem::rename(temporary, output);
  }
  catch (...)
  {
    error_code error;

    filesystem::remove(temporary, error);
    throw;
  }
}

Ffmpeg::Dimensions Ffmpeg::probe_dimensions(const string& path)
{
  const string output = run_ffprobe({
    "-v", "error", "-select_streams", "V:0",
    "-show_entries", "stream=width,height,sample_aspect_ratio:stream_side_data=rotation",
    "-of", "default=noprint_wrappers=1", path
  });
  map<string, string> values;
  unsigned int width, height;

  for (const string& line : split(output, '\n'))
  {
    const auto position = line.find('=');

    if (position != string::npos)
      values[line.substr(0, position)] = line.substr(position + 1);
  }
  width  = atoi(values["width"].c_str());
  height = atoi(values["height"].c_str());
  // Non square pixels
  const string& ratio = values["sample_aspect_ratio"];
  const auto colon = ratio.find(':');

  if (colon != string::npos && atoi(ratio.c_str()) > 0 && atoi(ratio.c_str() + colon + 1) > 0)
    width = round(width * (static_cast<double>(atoi(ratio.c_str())) / atoi(ratio.c_str() + colon + 1)));
  // Phones record sideways and tell players to turn the image
  if (abs(atoi(values["rotation"].c_str())) % 180 == 90)
    swap(width, height);
  return {width, height};
}

// Encoders require even dimensions
static unsigned int to_even(double value)
{
  return max(2u, static_cast<unsigned int>(round(value / 2)) * 2);
}

Ffmpeg::Dimensions Ffmpeg::scale_to(Dimensions source, unsigned int size)
{
  const auto shortest = min(source.first, source.second);

  if (!shortest)
    return {0, 0};
  const double ratio = static_cast<double>(size) / shortest;

  return {to_even(source.first * ratio), to_even(source.second * ratio)};
}

string Ffmpeg::scale_filter(Dimensions dimensions)
{
  return "scale=" + to_string(dimensions.first) + ':' + to_string(dimensions.second) + ",setsar=1";
}
