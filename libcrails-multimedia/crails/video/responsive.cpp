#include "responsive.hpp"
#include "../multimedia/ffmpeg.hpp"
#include "../multimedia/convert_failure.hpp"
#include <crails/media_description.hpp>
#include <algorithm>
#include <filesystem>
#include <map>
#include <mutex>

using namespace std;
using namespace Crails;
using namespace Crails::Video;

const vector<unsigned int> Responsive::default_rendition_sizes{240, 360, 480, 720, 1080};
const vector<string> Responsive::default_rendition_formats{"mp4"};

namespace
{
  struct RenditionFormat
  {
    const char* suffix; // appended to <name>~v<size>
    const char* mimetype;
    vector<string> options;
  };
}

static const map<string, RenditionFormat> rendition_formats{
  {"mp4",  {".mp4",      "video/mp4",
    {"-c:v", "libx264", "-crf", "23", "-c:a", "aac", "-movflags", "+faststart"}}},
  {"hevc", {".hevc.mp4", "video/mp4; codecs=\"hvc1\"",
    {"-c:v", "libx265", "-crf", "28", "-tag:v", "hvc1", "-c:a", "aac", "-movflags", "+faststart"}}},
  {"webm", {".webm",     "video/webm",
    {"-c:v", "libvpx-vp9", "-crf", "33", "-b:v", "0", "-row-mt", "1", "-c:a", "libopus"}}}
};

static const RenditionFormat& find_format(const string& name)
{
  const auto it = rendition_formats.find(name);

  if (it == rendition_formats.end())
    throw MultimediaConvertFailure("unknown video format: " + name);
  return it->second;
}

string Responsive::get_rendition_mimetype(const string& format)
{
  return find_format(format).mimetype;
}

vector<string> Responsive::get_encoding_options(const string& format) const
{
  return find_format(format).options;
}

bool Responsive::prepare_renditions(const vector<unsigned int>& sizes, const vector<string>& formats)
{
  for (const string& format : formats)
    find_format(format);

  const auto dimensions = size();
  const auto selected = MediaDescription::select_sizes(sizes, min(dimensions.first, dimensions.second));
  MediaDescription description;
  vector<string> selected_sizes;

  if (selected.empty() || formats.empty() || !strip_metadata())
    return false;
  for (const unsigned int size : selected)
    selected_sizes.push_back(to_string(size));
  description.width = dimensions.first;
  description.height = dimensions.second;
  description.lists = {selected_sizes, formats};
  set_suffix(description.to_string());
  generate_poster(selected.back());
  return true;
}

void Responsive::generate_renditions()
{
  static mutex encoding;
  const auto dimensions = get_dimensions();
  auto renditions = get_renditions();

  // mp4 first, as every browser can play it, and smallest first, to be available early
  reverse(renditions.begin(), renditions.end());
  for (const Rendition& rendition : renditions)
  {
    const string output = get_rendition_filepath(rendition);
    const auto target = Ffmpeg::scale_to(dimensions, rendition.size);
    vector<string> options{
      "-map", "0:V:0", "-map", "0:a:0?", "-pix_fmt", "yuv420p",
      "-vf", Ffmpeg::scale_filter(target)
    };
    const auto encoding_options = get_encoding_options(rendition.format);
    const lock_guard<mutex> lock(encoding); // one at a time: each uses every core

    // The video may have been deleted while we were encoding the previous one
    if (!filesystem::exists(get_filepath()))
      return ;
    if (filesystem::exists(output))
      continue ;
    options.insert(options.end(), encoding_options.begin(), encoding_options.end());
    Ffmpeg::convert(get_filepath(), options, get_derived_filepath("tmp.v" + output.substr(output.rfind("~v") + 2)), output);
    if (!filesystem::exists(get_filepath()))
      filesystem::remove(output);
  }
}

pair<unsigned int, unsigned int> Responsive::get_dimensions() const
{
  const auto description = MediaDescription::parse(get_suffix());

  return {description.width, description.height};
}

// <width>x<height>~<size>-<size>~<format>-<format>
vector<Responsive::Rendition> Responsive::get_renditions() const
{
  const auto description = MediaDescription::parse(get_suffix());
  vector<Rendition> renditions;

  if (description.lists.size() == 2)
  {
    auto sizes = description.numbers(0);
    auto formats = description.lists[1];

    reverse(sizes.begin(), sizes.end());
    stable_partition(formats.begin(), formats.end(), [](const string& format) { return format != "mp4"; });
    for (const string& format : formats)
    {
      if (!rendition_formats.count(format))
        continue ;
      for (const unsigned int size : sizes)
      {
        const auto target = Ffmpeg::scale_to({description.width, description.height}, size);

        renditions.push_back({size, target.first, target.second, format});
      }
    }
  }
  return renditions;
}

static string rendition_filename(const Responsive::Rendition& rendition)
{
  return 'v' + to_string(rendition.size) + find_format(rendition.format).suffix;
}

string Responsive::get_rendition_filepath(const Rendition& rendition) const
{
  return get_derived_filepath(rendition_filename(rendition));
}

string Responsive::get_rendition_url(const Rendition& rendition) const
{
  return get_derived_url(rendition_filename(rendition));
}
